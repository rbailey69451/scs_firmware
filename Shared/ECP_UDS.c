/*
 * ECP_UDS.c
 *
 *  Created on: Jun 26, 2019
 *      Author: RBailey
 */

#include "string.h"
#include "FreeRTOS.h"
#include "S32K144_Functions.h"
#include "flexcan_driver.h"
#include "CAN1.h"
#include "ECP_MASTER_DEFS.h"
#include "canCom1.h"
#include "pins_driver.h"
#include "CANMapping.h"
#include "Valves.h"
#include "pwrMan1.h"
#include "timers.h"
#include "flash_driver.h"
#include "isotp_user.h"
#include "isotp.h"
#include "isotp_link.h"
#include "ECP_UDS.h"
#include "securityAccess.h"
#include "IMI_NM.h"
#include "ConfigSettings.h"
#include "semphr.h"
#include "pFlashStorage.h"
#include "utilities.h"
#include "UDS_DTC.h"

#ifdef FLASHLOADER
#include "bootloaderSeedKey.h"
#include "UdsFlashProgramming.h"
#include "queue.h" //Used for testing Message Queues (Possibly useful for future Dev)
#endif
/*--Defines--*/

// time to wait before reset after reset request
// Should provide enough time for messages to get sent should be less than time out P2 (10761 figure 15.3-2)
#define RESET_WAIT pdMS_TO_TICKS(1000)

/* Function declarations */
void	UDS_parse (uint8_t *, uint16_t *);
void	UDS_parse_response (uint8_t * data, uint16_t *Msg_Size, WhatAmI_states child);

int	ret;
uint16_t payload_size, out_size, tempp;
bool isCRCValid = true;


#ifdef FLASHLOADER

// variable for tracking Download/upload data transfers
static uint8_t  ExpectedTransferDataSequenceNumber = 0;
static uint8_t  LastTransferDataSequenceNumber = 0;
static uint8_t  SameSequenceNumberCounter = 0;

#endif

// child tracking
static bool Child1Present = false;
static bool Child2Present = false;
static bool ParentPresent = false;
static int ParentCheck = 0;
#define PARENTCHECK_DELAY 500  // 500 is about 1 second as measured in lab

// link for sending UDS Responses
static IsoTpLink *mySendLink = NULL;

/*--Prototypes--*/
void PositiveResponseMessageDiagnosticSessionControl(uint8_t);
void PositiveResponseMessageSecurityAccessWithSeed(uint8_t, uint16_t);
void PositiveResponseMessageBootloaderSecurityAccessWithSeed(uint8_t SubFunction, uint64_t Seed);
void PositiveResponseMessageReadDataByIdentifier( uint16_t dataIdentifier, uint8_t *data, int dataSize);
void PositiveResponseMessageSoftwarePartNumber();
void NegativeResponseMessageSoftwarePartNumber();

void WriteDataByIdentifierWriteSWFingerPrint(  uint8_t * data, uint16_t * Msg_Size  );
void RoutineControlRoutineEraseMemory( uint8_t * data, uint16_t* Msg_Size  );
void RoutineControlRoutineCheckMemory( uint8_t * data,uint16_t* Msg_Size  );
void RoutineControlRoutineControlFailSafeReaction( uint8_t * data, uint16_t* Msg_Size  );
void RoutineControlRoutineCheckCompatibilityDependencies( uint8_t * data, uint16_t* Msg_Size  );
void PositiveResponseMessageSimple(uint8_t ServiceID, uint8_t SubFunction);
bool security_isAccessTypeRequestSeed(uint8_t accessType);
SecurityAccessTypes_t security_AccessToSecurityAccessType(uint8_t accessType);
void checkAndSendRestartMessage();
void ReadDataByIdentifierReadSoftwareFingerPrint( uint8_t * data, uint16_t * Msg_Size);
void ReadDataByIdentifierReadConfigurationFingerPrint( uint8_t * data, uint16_t * Msg_Size);
void RoutineControlRoutineReloadOriginalSupplierConfiguration( uint8_t * data, uint16_t* Msg_Size  );
void RoutineControlRoutineReloadSupplierDeliveryState( uint8_t * data, uint16_t* Msg_Size  );
void WriteDataByIdentifierWriteConfigurationFingerPrint( uint8_t * data, uint16_t * Msg_Size );
void sendKeyToChild_16(uint8_t subFunction, uint32_t key, WhatAmI_states child);
void sendKeyToChild_32(uint8_t subFunction, uint32_t key, WhatAmI_states child);
void sendTesterPresentToChild (WhatAmI_states child);
void aggregateAndSendSecurityResponse(uint8_t *data);
void SwPartNumberAggregatorSendMessage();
void manageSecurityAccessRSI(uint8_t * data, uint16_t *Msg_Size, WhatAmI_states child);
bool isSystemLocked();
void RoutineControlRoutineReloadOriginalSupplierConfiguration(uint8_t * data, uint16_t* Msg_Size  );
void RoutineControlRoutineReloadSupplierDeliveryState( uint8_t * data, uint16_t* Msg_Size  );
/*--Private Structures--*/
struct
{
	uint8_t requiredNumberOfPositiveResponses; //How many security accesses are needed (ex. 1 for main and 2 children = 3)
	uint8_t numberOfPositiveResponses;
	uint8_t numberOfNegativeResponses;
}securityAccessAgregator;

struct
{
	uint8_t requiredNumberOfPositiveResponses; //How many Version responses are needed (ex. 1 for main and 2 children = 3)
	uint8_t numberOfPositiveResponses;
	uint8_t mainVersion[13];
	uint8_t Child1Version[13];
	uint8_t Child2Version[13];
}SwPartNumberAggregator;

/*--CODE--*/


/* RTOS task that constantly checks to see if a
 *
 * Function: IMIUds
 * Input: 	RTOS parameters (none)
 * Return: 	none
 * Notes: 	Execute ISO-TP polling and check for received messages
 */
void IMI_UDS(void * argument)
{
	payload_size = 0;

	UDSMode = DefaultSession;
	ComMode = EnableRxAndTx;
	TesterPresentStat = false;
	DTCSetting = On;

	WhoAmI = utillities_GetEcpBankId ();
	if ( WhoAmI == DontKnow) {
		// if we can not determine who we are assume main_ecp
		WhoAmI = main_ecp;
	}

	switch (WhoAmI)
	{
	default:
	case main_ecp:	mySendLink = &g_phylink;		break;
	case child1:	mySendLink = &g_Can2PtoC1Link;	break;
	case child2:	mySendLink = &g_Can2PtoC2Link;	break;
	}


	/* Depending on what caused the processor to restart
	 * we may need to send a positive response.
	 */
	checkAndSendRestartMessage();


#ifndef FLASHLOADER
	//If in the application, Start the NM items. This sends a hello message
//	IMI_NM_Init();
#endif

	if (WhoAmI == main_ecp) {
		/* NOTE: Do not use the UDS_sendToChildren() function
		 * that relies on BOOLEANS that are set ONLY after
		 * we receive a response from tester present.
		 */
		sendTesterPresentToChild(child1);
		sendTesterPresentToChild(child2);
	}


	for( ;; )
	{
		switch (WhoAmI)
		{
		default:
		case main_ecp:
			/* Poll link to handle multiple frame transmission */
			isotp_poll_ts(&g_phylink);
			isotp_poll_ts(&g_funclink);
			isotp_poll_ts(&g_Can2PtoC1Link);
			isotp_poll_ts(&g_Can2PtoC2Link);

			payload_size = UDS_GetIsotpLinkRecvBufSize(&g_phylink);
			ret = isotp_receive_ts(&g_phylink, UDS_GetIsotpLinkRecvBuf(&g_phylink), payload_size, &out_size);
			if (ISOTP_RET_OK == ret) {
				UDS_parse(UDS_GetIsotpLinkRecvBuf(&g_phylink),&out_size);
				/* Handle physical addressing message */
			} else
			{
				payload_size = 8;
			}

			payload_size = UDS_GetIsotpLinkRecvBufSize(&g_funclink);
			ret = isotp_receive_ts(&g_funclink, UDS_GetIsotpLinkRecvBuf(&g_funclink), payload_size, &out_size);
			if (ISOTP_RET_OK == ret) {
				/* Handle functional addressing message */
				UDS_parse(UDS_GetIsotpLinkRecvBuf(&g_funclink),&out_size);
			} else
			{
				payload_size = 0;
			}

			payload_size = UDS_GetIsotpLinkRecvBufSize(&g_Can2PtoC1Link);
			ret = isotp_receive_ts(&g_Can2PtoC1Link, UDS_GetIsotpLinkRecvBuf(&g_Can2PtoC1Link), payload_size, &out_size);
			if (ISOTP_RET_OK == ret) {
				/* Handle child1 response messages */
				UDS_parse_response(UDS_GetIsotpLinkRecvBuf(&g_Can2PtoC1Link),&out_size, child1);
			} else
			{
				payload_size = 0;
			}

			payload_size = UDS_GetIsotpLinkRecvBufSize(&g_Can2PtoC2Link);
			ret = isotp_receive_ts(&g_Can2PtoC2Link, UDS_GetIsotpLinkRecvBuf(&g_Can2PtoC2Link), payload_size, &out_size);
			if (ISOTP_RET_OK == ret) {
				/* Handle child2 response messages */
				UDS_parse_response(UDS_GetIsotpLinkRecvBuf(&g_Can2PtoC2Link),&out_size, child2);
			} else
			{
				payload_size = 0;
			}
			break;
		case child1:
			/* Poll link to handle multiple frame transmission */
			isotp_poll_ts(&g_Can2PtoC1Link);

			payload_size = UDS_GetIsotpLinkRecvBufSize(&g_Can2PtoC1Link);
			ret = isotp_receive_ts(&g_Can2PtoC1Link, UDS_GetIsotpLinkRecvBuf(&g_Can2PtoC1Link), payload_size, &out_size);
			if (ISOTP_RET_OK == ret) {
				/* Messages are UDS Requests from parent */
				UDS_parse(UDS_GetIsotpLinkRecvBuf(&g_Can2PtoC1Link),&out_size);
				ParentPresent = true;
			} else
			{
				payload_size = 8;
			}

			// Send Tester present response until we hear from parent (main_ecp)
			if ((ParentPresent == false) && (ParentCheck-- <= 0))
			{
				PositiveResponseMessageSimple(0x7E, TesterPresentPPR);
				ParentCheck = PARENTCHECK_DELAY;
			}
			break;

		case child2:
			/* Poll link to handle multiple frame transmission */
			isotp_poll_ts(&g_Can2PtoC2Link);

			payload_size = UDS_GetIsotpLinkRecvBufSize(&g_Can2PtoC2Link);
			ret = isotp_receive_ts(&g_Can2PtoC2Link, UDS_GetIsotpLinkRecvBuf(&g_Can2PtoC2Link), payload_size, &out_size);
			if (ISOTP_RET_OK == ret) {
				/* Messages are UDS Requests from parent */
				UDS_parse(UDS_GetIsotpLinkRecvBuf(&g_Can2PtoC2Link),&out_size);
				ParentPresent = true;
			} else
			{
				payload_size = 8;
			}

			// Send Tester present response until we hear from parent (main_ecp)
			if ((ParentPresent == false) && (ParentCheck-- <= 0))
			{
				PositiveResponseMessageSimple(0x7E, TesterPresentPPR);
				ParentCheck = PARENTCHECK_DELAY;
			}
			break;
		}

		//A value of zero allows another task to run, but will come back to this one the others are done.
		vTaskDelay(1);
	}
}

void	UDS_parse(uint8_t data[], uint16_t* Msg_Size )
{
	uint16_t	DataIdentifier,ServiceIdentifier;

	ServiceIdentifier = data[0];
	switch (ServiceIdentifier)
	{
	case DiagnosticSessionControl:
	{
		UDS_sendToChildren(data, *Msg_Size);
		bool resetRequired = false;
		// set resetRequired to be true when reset is needed
		// See 10761 figure 15.3-1 and 15.3-2
		switch (data[1])
		{
		case DefaultSessionPPR:
			UDSMode = DefaultSession;
			ConfigSettings_SetSessionControl(UDSMode);
			PositiveResponseMessageDiagnosticSessionControl(DefaultSessionPPR);
			break;
		case DefaultSessionNPPR:
			UDSMode = DefaultSession;
			ConfigSettings_SetSessionControl(UDSMode);
			break;
		case ProgrammingSessionPPR:
			UDSMode = ProgrammingSession;
			ConfigSettings_SetSessionControl(UDSMode);
			ConfigSettings_SetReasonForRestart(RestartReason_SessionControl_DefaultSession);
			NegativeResponseMessage(DiagnosticSessionControl, RequestCorrectRecievedResponsePending);
			resetRequired =true;
			break;
		case ProgrammingSessionNPPR:
			UDSMode = ProgrammingSession;
			ConfigSettings_SetSessionControl(UDSMode);
			resetRequired =true;
			break;
		case ExtendedDiagnosticSessionPPR:
			UDSMode = ExtendedDiagnosticSession;
			ConfigSettings_SetSessionControl(UDSMode);
			PositiveResponseMessageDiagnosticSessionControl(ExtendedDiagnosticSessionPPR);
			break;
		case ExtendedDiagnosticSessionNPPR:
			UDSMode = ExtendedDiagnosticSession;
			ConfigSettings_SetSessionControl(UDSMode);
			break;
		default:
			NegativeResponseMessage(DiagnosticSessionControl,SubFunctionNotSupported);
			break;
		} //End Switch data[1]

		/* Reset the security every time the mode is changed */
		securityAccess_ResetSecurity();
#ifdef FLASHLOADER
		BootloaderSeedKey_ResetSecurity();
#endif
		/* If a reset is required, we will now restart the device */
		if (resetRequired) {
			vTaskDelay ( RESET_WAIT );
			S32K144_SystemSoftwareReset();
		}
	}
	break;
	case EcuReset:
		UDS_sendToChildren(data, *Msg_Size);
		switch (data[1])
		{
		case HardResetPPR:
			// change to default session per FLASH-992
			// 10747 section 8.1.3.1 - ECU starts in Default after power up (Hard reset)
			ConfigSettings_SetSessionControl(DefaultSession);

			ConfigSettings_SetReasonForRestart(RestartReason_ECUReset_HardReset);
			NegativeResponseMessage(EcuReset, RequestCorrectRecievedResponsePending);
			vTaskDelay ( RESET_WAIT );
			S32K144_SystemSoftwareReset();

			break;
		case HardResetNPPR:
			// change to default session per FLASH-992
			// 10747 section 8.1.3.1 - ECU starts in Default after power up (Hard reset)
			ConfigSettings_SetSessionControl(DefaultSession);
			// no response needed just reset
			vTaskDelay ( RESET_WAIT );
			S32K144_SystemSoftwareReset();
			break;
		default:
			NegativeResponseMessage(EcuReset,SubFunctionNotSupported);
		}
		break;
		case CommunicationControl:
			UDS_sendToChildren(data, *Msg_Size);
			switch (data[1])
			{
			case EnableRxAndTxPPR:
				ComMode = EnableRxAndTx;
				PositiveResponseMessageSimple(0x68, EnableRxAndTxPPR);
				break;
			case EnableRxAndDisableTxPPR:
				ComMode = EnableRxAndDisableTx;
				PositiveResponseMessageSimple(0x68, EnableRxAndDisableTxPPR);
				break;
			case EnableRxAndTxNPPR:
				ComMode = EnableRxAndTx;
				break;
			case EnableRxAndDisableTxNPPR:
				ComMode = EnableRxAndDisableTx;
				break;
			default:
				NegativeResponseMessage(CommunicationControl,SubFunctionNotSupported);
				break;
			} //End Switch data[1]
			break;
			case TesterPresent:
				UDS_sendToChildren(data, *Msg_Size);
				switch (data[1])
				{
				case TesterPresentPPR:
					TesterPresentStat = true;
					PositiveResponseMessageSimple(0x7E, TesterPresentPPR);
					break;
				case TesterPresentNPPR:
					TesterPresentStat = true;
					break;
				default:
					NegativeResponseMessage(TesterPresent, SubFunctionNotSupported);
					break;
				} //End Switch data[1]
				break;
				case ClearDiagnosticInformation:
					DTC_ClearDiagnosticInformation(data, *Msg_Size);
					break;
				case ReadDTCInformation:
					DTC_ReadDTCInformation(data, *Msg_Size);
					break;
				case ControlDtcSetting:
					UDS_sendToChildren(data, *Msg_Size);
					switch (data[1])
					{
					case ControlDTCSettingOnPPR:
						DTCSetting = On;
						PositiveResponseMessageSimple(0xC5, ControlDTCSettingOnPPR);
						break;
					case ControlDTCSettingOffPPR:
						DTCSetting = Off;
						PositiveResponseMessageSimple(0xC5, ControlDTCSettingOffPPR);
						break;
					case ControlDTCSettingOnNPPR:
						DTCSetting = On;
						break;
					case ControlDTCSettingOffNPPR:
						DTCSetting = Off;
						break;
					default:
						NegativeResponseMessage(ControlDtcSetting,SubFunctionNotSupported);
						break;
					} //End Switch data[1]
					break;
					case SecurityAccess:
					{
						uint8_t accessType = data[1];
						// Security Access sub-functions described in table found in 10746 section 11.2

						if(true == security_isAccessTypeRequestSeed(accessType))
						{
							SecurityAccessResponse_t outputResponse;
							uint16_t seed16 = 0xFFFF;
							uint64_t seed64 = 0xFFFFFFFFFFFFFFFF;
							SecurityAccessTypes_t securityTypeEnum = security_AccessToSecurityAccessType(accessType);
							if(securityTypeEnum == SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9)
							{
#ifdef FLASHLOADER
								seed64 = BootloaderSeedKey_RequestSeed(&outputResponse);
#else
								outputResponse = SA_DENIED;
#endif
							}
							else
							{
								seed16 = securityAccess_RequestSeed(security_AccessToSecurityAccessType(accessType),&outputResponse);
							}
							switch(outputResponse)
							{
							case SA_SEED_GENERATED:
								/* Send the correct positive response depending on the type of access requested */
								if(securityTypeEnum == SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9)
								{
									PositiveResponseMessageBootloaderSecurityAccessWithSeed(accessType, seed64);
								}
								else
								{
									PositiveResponseMessageSecurityAccessWithSeed(accessType, seed16);
								}
								break;
							case SA_TIME_DELAY_NOT_EXPIRED: 	NegativeResponseMessage(SecurityAccess,RequiredTimeDelayNotExpired); 	break;
							case SA_REQUEST_SEQUENCE_ERROR: 	NegativeResponseMessage(SecurityAccess,RequestSequenceError); 			break;
							case SA_DENIED:
								//This error will appear if the system is asked to generate a
								//seed for a not implemented/allowed security access.
								//UDS 677
								NegativeResponseMessage(SecurityAccess,SubFunctionNotSupported);
								break;
							default: NegativeResponseMessage(SecurityAccess,ConditionsNotCorrect); break;
							}
						}
						else
						{

							/* We received a request to check the KEY.
							 * Respond to that request, and send it to any
							 * children ECP's
							 */
							if (WhoAmI == main_ecp)
							{
								uint8_t tempBuf[3];
								tempBuf[0] = SecurityAccess;
								tempBuf[1] = accessType-1; //Currently sending the key, so -1 is the request for seed.
								/* Send a request for seed to the children */
								UDS_sendToChildren(tempBuf, 2);
							}

							/* reset the securityAccessAgregator structure */
							securityAccessAgregator.requiredNumberOfPositiveResponses = UDS_numberOfChildrenPresent()+1; //Plus one for master and number of children
							securityAccessAgregator.numberOfNegativeResponses = 0;
							securityAccessAgregator.numberOfPositiveResponses = 0;

							uint8_t responseBuffer[3];

							SecurityAccessTypes_t securityTypeEnum = security_AccessToSecurityAccessType(accessType);

							SecurityAccessResponse_t response;
							if(securityTypeEnum == SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9)
							{
#ifdef FLASHLOADER
								if(*Msg_Size != 6){ response = SA_INCORRECT_MSG_LENGTH; }
								else
								{
									uint32_t key = (uint64_t)data[2]<<24 | (uint64_t)data[3]<<16 | (uint64_t)data[4]<<8 | (uint64_t)data[5];
									response = BootloaderSeedKey_SendKey(key);
								}
#else
								response = SA_REQUEST_SEQUENCE_ERROR;

#endif
							}
							else
							{
								if(*Msg_Size != 4){ response = SA_INCORRECT_MSG_LENGTH; }
								else
								{
									uint16_t key = (uint16_t)data[2]<<8 | data[3];
									response = securityAccess_SendKey(securityTypeEnum, key);
								}
							}
							switch(response)
							{
							//				case SA_POSITIVE_RESPONSE: 		PositiveResponseMessageSimple(0x67, accessType); 																	break;
							case SA_POSITIVE_RESPONSE: 		responseBuffer[0]=0x67; responseBuffer[1]=accessType; 																break;
							//				case SA_INVALID_KEY: 			NegativeResponseMessage(SecurityAccess,InvalidKey); 																break;
							case SA_INVALID_KEY: 			responseBuffer[0]=0x7F; responseBuffer[1]=SecurityAccess; responseBuffer[2]=InvalidKey;								break;
							//				case SA_REQUEST_SEQUENCE_ERROR: NegativeResponseMessage(SecurityAccess,RequestSequenceError); 														break;
							case SA_REQUEST_SEQUENCE_ERROR: responseBuffer[0]=0x7F; responseBuffer[1]=SecurityAccess; responseBuffer[2]=RequestSequenceError;					break;
							//				case SA_INCORRECT_MSG_LENGTH:   NegativeResponseMessage(SecurityAccess,IncorrectMessageLengthOrInvalidFormat); 										break;
							case SA_INCORRECT_MSG_LENGTH:   responseBuffer[0]=0x7F; responseBuffer[1]=SecurityAccess; responseBuffer[2]=IncorrectMessageLengthOrInvalidFormat; 	break;
							//				default: 						NegativeResponseMessage(SecurityAccess,ConditionsNotCorrect); 														break;
							default: 						responseBuffer[0]=0x7F; responseBuffer[1]=SecurityAccess; responseBuffer[2]=ConditionsNotCorrect; 					break;
							}

							/* Add the response to the Key to the aggregated responses */
							aggregateAndSendSecurityResponse(responseBuffer);
						}

						break;
					} //End CaseSecurityAccess
					case WriteDataByIdentifier:
					{
						DataIdentifier = ((uint16_t)data[1]) << 8 | ((uint16_t)data[2]);
						if(isSystemLocked())
						{
							NegativeResponseMessage(WriteDataByIdentifier,SecurityAccessDenied);
						}
						else
						{
							switch ( DataIdentifier )
							{
							case WriteSWFingerPrint: WriteDataByIdentifierWriteSWFingerPrint(data, Msg_Size); break;

							case WriteConfigurationFingerprint: WriteDataByIdentifierWriteConfigurationFingerPrint(data, Msg_Size); break;

							case AdjustBlockSizeandSTminParameter:
								// TODO: See FLASH 258 through 262 chapter 15 10761 Richard Question
								break;

							case MapingTable:
							{
								uint8_t solenoidMap[DISCRETE_MAP_SIZE];
								ConfigSettings_GetDiscreteMap(solenoidMap);

								memcpy (solenoidMap,&data[3],(size_t)(*Msg_Size-3));

								ConfigSettings_SetDiscreteMap(solenoidMap);

								PositiveResponseMessageWriteDataByIdentifier(DataIdentifier);
								break;
							}
							case ECUSerialNumber:
							{
								uint8_t ECUSN[10];
								memcpy (ECUSN,&data[3],(size_t)(*Msg_Size-3));
								ConfigSettings_SetSerialNumber(ECUSN);
								PositiveResponseMessageWriteDataByIdentifier(DataIdentifier);
								break;
							}
							case NavistarELAMPartNumber:
							{
								uint8_t ECUSN[10];
								memcpy (ECUSN,&data[3],(size_t)(*Msg_Size-3));
								ConfigSettings_SetNavistarELAMPartNumber(ECUSN);
								PositiveResponseMessageWriteDataByIdentifier(DataIdentifier);
								break;
							}
							case VESPTable:
							{
								uint8_t solenoidMap[SOLENOID_MAP_SIZE];
								ConfigSettings_GetSolenoidMap(solenoidMap);

								memcpy (solenoidMap,&data[3],(size_t)(*Msg_Size-3));

								ConfigSettings_SetSolenoidMap(solenoidMap);

								for(uint32_t i = 0; i < TOT_NUM_SOLINOIDS; i++)
								{
									//for each in the VEPSING table check if this valve exists in the ECP
									valveCurrentStates[i].valveState = VALVE_UNKNOWN;
									valveCurrentStates[i].valveTransitionState = VALVE_IDLE;
									valveCurrentStates[i].controlName = solenoidMap[i];
								}
								PositiveResponseMessageWriteDataByIdentifier(DataIdentifier);
								break;
							}
							case HeightTable:
							{
								float heightMap[HEIGHT_MAP_SIZE];
								memcpy (heightMap, &data[3], (size_t)(*Msg_Size-3));

								ConfigSettings_SetHeightMap(heightMap);
								//this updates the currently used values
								setHighAndLowHeights(heightMap);


								PositiveResponseMessageWriteDataByIdentifier(DataIdentifier);
								break;
							}
							case TrailerTable:
							{
								//forward this message to child1
								if (WhoAmI == main_ecp)
								{
									UDS_sendToChildren(data, *Msg_Size);
								}
								else
								{
									float heightMap[HEIGHT_MAP_SIZE];
									memcpy (heightMap, &data[3], (size_t)(*Msg_Size-3));

									ConfigSettings_SetHeightMap(heightMap);
									//this updates the currently used values
									setHighAndLowHeights(heightMap);


									PositiveResponseMessageWriteDataByIdentifier(DataIdentifier);

								}
								break;
							}
							/*
							 * VIN code start here
							 */
							case VINCurrent:
							{
								//uint8_t ECUDVer[VIN_SIZE]; //size of VIN
								ConfigSettings_SetVINCurrent(&data[3]);
								PositiveResponseMessageWriteDataByIdentifier(DataIdentifier);
								break;
							}

							case VINOdometerCounter:
							{
								uint8_t ECUDVer[4]; //size of VIN odometer
								ECUDVer[0] = 0;
								ECUDVer[1] = 0;
								ECUDVer[2] = 0;
								ECUDVer[3] = data[3];
								ConfigSettings_SetVINOdometerCounter(ECUDVer);
								PositiveResponseMessageWriteDataByIdentifier(DataIdentifier);
								break;
							}
							case VINOdometerCounterLimit:
							{
								uint8_t ECUDVer[4]; //size of VIN odometer
								ECUDVer[0] = 0;
								ECUDVer[1] = 0;
								ECUDVer[2] = 0;
								ECUDVer[3] = data[3];
								ConfigSettings_SetVINOdometerCounterLimit(ECUDVer);
								PositiveResponseMessageWriteDataByIdentifier(DataIdentifier);
								break;
							}

							default:
								NegativeResponseMessage(WriteDataByIdentifier,RequestOutOfRange);
								break;
							} //End Switch DataIdentifier
						}
						break;
					} //End Case WriteDataByIdentifier
					case ReadDataByIdentifier:
					{
						uint16_t DataIdentifier;
						DataIdentifier = ((uint16_t)data[1]) << 8 | ((uint16_t)data[2]);
						switch(DataIdentifier)
						{
						case ReprogrammingAttemptCounter:
						{
							uint8_t buf[4];
							uint16_t attempts = ConfigSettings_GetReprogrammingAttemptCounter();
							buf[0] = (attempts >> 8) & 0xFF;
							buf[1] = (attempts >> 0) & 0xFF;
							buf[2] = (MAX_REPROGRAM_ATTEMPT >> 8) & 0xFF;
							buf[2] = (MAX_REPROGRAM_ATTEMPT >> 0) & 0xFF;
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, buf, 4);
						}
						case NumberOfAvailableDiscreteValueBytes:
						{
							uint8_t ECUDiscrete[1];
							ECUDiscrete[0] = 0;
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDiscrete, 1);
							break;
						}
						case NumberOfAvailableAnalogValues:
						{
							uint8_t ECUAnalog[1];
							ECUAnalog[0] = 0;
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUAnalog, 1);
							break;
						}
						case ActiveDiagnosticInformation:
						{
							uint8_t ECUDSI[4];
							ECUDSI[0] = utillities_Get_StatusOfECU_states();
							ECUDSI[1] = 0x00;
							ECUDSI[2] = 0x01; // This is the diagnostic version??? according to jeremiah.west@daimler.com should be starting at 0x01
							ECUDSI[3] = ConfigSettings_GetSessionControl();
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDSI, 4);
							break;
						}
						case FreightlinerECUIdentificationHWPartNumber:
						{

							uint8_t ECUDSI[13] = {'0', '6', '-', '9', '6', '3', '6', '3', '-', '0', '0', '0', ' '};
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDSI, 13);
							break;
						}
						case FreightlinerECUIdentificationSWPartNumber:
						{
							SwPartNumberAggregator.requiredNumberOfPositiveResponses = UDS_numberOfChildrenPresent()+1; //Plus one for master and number of children
							SwPartNumberAggregator.numberOfPositiveResponses = 0;

							pFlashStorage_getFreightlinerECUIdentificationSWPartNumber(SwPartNumberAggregator.mainVersion);
							SwPartNumberAggregator.numberOfPositiveResponses++;

							if(SwPartNumberAggregator.numberOfPositiveResponses == SwPartNumberAggregator.requiredNumberOfPositiveResponses)
							{
								SwPartNumberAggregatorSendMessage();
							}

							if (WhoAmI == main_ecp)
							{
								uint8_t tempBuf[3];
								tempBuf[0] = ReadDataByIdentifier;
								tempBuf[1] = (FreightlinerECUIdentificationSWPartNumber>>8)&0xFF;
								tempBuf[2] = (FreightlinerECUIdentificationSWPartNumber)&0xFF;
								/* Send a request for seed to the children */
								UDS_sendToChildren(tempBuf, 3);
							}
							break;
						}
						case HardwareVersionInformation:
						{
							HardwareVersion_t hardwareVersion;
							ConfigSettings_GetHardwareVersion(&hardwareVersion);
							uint8_t HWdata[3];
							memcpy(&HWdata, &hardwareVersion, 3);
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, HWdata, 3);
							break;
						}
						case SoftwareVersionInformation:
						{
							uint8_t SWdata[3];
							SoftwareVersion_t softwareVersion;
							pFlashStorage_getApplicationSoftwareVersion(&softwareVersion);
							memcpy(SWdata,&softwareVersion,3);
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, SWdata, 3);
							break;
						}
						case BootSoftwareVersionInformation:
						{
							uint8_t SWdata[3];
							SoftwareVersion_t softwareVersion;
							pFlashStorage_getBootLoaderSoftwareVersion(&softwareVersion);
							memcpy(SWdata,&softwareVersion,3);
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, SWdata, 3);
							break;
						}
						case ECUModelType:
						{
							uint8_t ECUModel[1];
							ECUModel[0] = ECUModel_NUMBER;
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUModel, 1);
							break;
						}
						case ECUSerialNumber:
						{
							uint8_t ECUSN[10];
							ConfigSettings_GetSerialNumber(&ECUSN);
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUSN, 10);
							break;
						}
						case NavistarELAMPartNumber:
						{
							uint8_t ECUSN[10];
							ConfigSettings_GetNavistarELAMPartNumber(&ECUSN);
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUSN, 10);
							break;
						}
						case SystemSupplierECUHardwarePartNumber:
						{
							uint8_t ECUSN[10];
							ECUSN[0] = 2;
							ECUSN[1] = 0;
							ECUSN[2] = 0x0f;
							ECUSN[3] = 0x0e;
							ECUSN[4] = 0x0e;
							ECUSN[5] = 0x0b;
							ECUSN[6] = 0x0d;
							ECUSN[7] = 0x0a;
							ECUSN[8] = 0x0e;
							ECUSN[9] = 0x0d;
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUSN, 10);
							break;
						}
						case SystemSupplierECUHardwareVersionNumber:
						{
							uint8_t ECUSN[10];
							ECUSN[0] = 3;
							ECUSN[1] = 0;
							ECUSN[2] = 0x0f;
							ECUSN[3] = 0x0e;
							ECUSN[4] = 0x0e;
							ECUSN[5] = 0x0b;
							ECUSN[6] = 0x0d;
							ECUSN[7] = 0x0a;
							ECUSN[8] = 0x0e;
							ECUSN[9] = 0x0d;
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUSN, 10);
							break;
						}
						case SystemSupplierECUSoftwarePartNumber:
						{
							uint8_t ECUSN[10];
							ECUSN[0] = 4;
							ECUSN[1] = 0;
							ECUSN[2] = 0x0f;
							ECUSN[3] = 0x0e;
							ECUSN[4] = 0x0e;
							ECUSN[5] = 0x0b;
							ECUSN[6] = 0x0d;
							ECUSN[7] = 0x0a;
							ECUSN[8] = 0x0e;
							ECUSN[9] = 0x0d;
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUSN, 10);
							break;
						}
						case SystemSupplierECUSoftwareVersionNumber:
						{
							uint8_t ECUSN[10];
							ECUSN[0] = 5;
							ECUSN[1] = 0;
							ECUSN[2] = 0x0f;
							ECUSN[3] = 0x0e;
							ECUSN[4] = 0x0e;
							ECUSN[5] = 0x0b;
							ECUSN[6] = 0x0d;
							ECUSN[7] = 0x0a;
							ECUSN[8] = 0x0e;
							ECUSN[9] = 0x0d;
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUSN, 10);
							break;
						}
						case DiagnosticSpecificationInformation:
						{
							uint8_t ECUDSI[3];
							ECUDSI[0] = 0x0d;	//MBN 10747 2013-02
							ECUDSI[1] = 0x6d;	//MBN 10761 2013-02
							ECUDSI[2] = 0xbf;	//MBN 10746-2 2013-04 (Truck)
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDSI, 3);
							break;
						}
						case DiagnosticSpecificationVersionInformationStandardizedDiagnosticData:
						{
							uint8_t ECUDVer[2];
							ECUDVer[0] = 0x0;	//A001 002 30 99 release 2.8
							ECUDVer[1] = 0x1b;	//
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDVer, 2);
							break;
						}
						case HardwareSupplierIdentification:
						{
							uint8_t ECUDVer[2];	//Supplier code 0x0102 is assigned to IMI: email 8/7
							ECUDVer[0] = 0x01;
							ECUDVer[1] = 0x02;
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDVer, 2);
							break;
						}
						case SoftwareSupplierIdentification:
						{
							uint8_t ECUDVer[2]; //Supplier code 0x0102 is assigned to IMI: email 8/7
							ECUDVer[0] = 0x01;
							ECUDVer[1] = 0x02;
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDVer, 2);
							break;
						}
						/*
						 * VIN code start here
						 */
						case VINOriginal:
						{
							uint8_t ECUDVer[VIN_SIZE]; //size of VIN
							ConfigSettings_GetVINOriginal(ECUDVer);
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDVer, VIN_SIZE);
							break;
						}
						case VINCurrent:
						{
							uint8_t ECUDVer[VIN_SIZE]; //size of VIN
							ConfigSettings_GetVINCurrent(ECUDVer);
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDVer, VIN_SIZE);
							break;
						}
						case VINOdometerCounter:
						{
							uint8_t ECUDVer[1]; //size of VIN odometer
							ECUDVer[0] = ConfigSettings_GetVINOdometerCounter();
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDVer, 1);
							break;
						}
						case VINOdometerCounterLimit:
						{
							uint8_t ECUDVer[1]; //size of VIN odometer
							ECUDVer[0] = (uint8_t) ConfigSettings_GetVINOdometerCounterLimit();
							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDVer, 1);
							break;
						}

						case VESPTable:
						{
							uint8_t solenoidMap[SOLENOID_MAP_SIZE];
							ConfigSettings_GetSolenoidMap(solenoidMap);

							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, solenoidMap, 18);
							break;
						}
						case MapingTable:
						{
							uint8_t solenoidMap[DISCRETE_MAP_SIZE];
							ConfigSettings_GetDiscreteMap(solenoidMap);

							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, solenoidMap, 18);
							break;
						}
						case HeightTable:
						{
							float heightMap[HEIGHT_MAP_SIZE];
							ConfigSettings_GetHeightMap(heightMap);


							PositiveResponseMessageReadDataByIdentifier(DataIdentifier, heightMap, sizeof(float) * HEIGHT_MAP_SIZE);
							break;
						}
						case TrailerTable:
						{

							break;
						}
						case ReadSoftwareFingerprint:
							ReadDataByIdentifierReadSoftwareFingerPrint( data, Msg_Size );
							break;
						case ReadConfigurationFingerprint:
						{
							ReadDataByIdentifierReadConfigurationFingerPrint( data, Msg_Size );
						}
						break;
						default:
							NegativeResponseMessage(ReadDataByIdentifier,RequestOutOfRange);
							break;
						}
					}
					break;
					case RoutineControl:
					{
						uint16_t RoutineIdentifier;
						RoutineIdentifier = (((uint32_t)data[2]) << 8) | ((uint32_t)data[3]);
						if(isSystemLocked())
						{
							NegativeResponseMessage(RoutineControl,SecurityAccessDenied);
						}
						else
						{
							switch (RoutineIdentifier)
							{
							case RoutineEraseMemory: RoutineControlRoutineEraseMemory(data, Msg_Size); break;
							/* note: RoutineCheckMemory and RoutineCheckRoutine use same process */
							case RoutineCheckMemory: RoutineControlRoutineCheckMemory(data, Msg_Size); break;
							case RoutineCheckRoutine: RoutineControlRoutineCheckMemory(data, Msg_Size); break;
							case RoutineControlFailSafeReaction: RoutineControlRoutineControlFailSafeReaction(data, Msg_Size); break;
							case RoutineCheckCompatibilityDependencies: RoutineControlRoutineCheckCompatibilityDependencies(data, Msg_Size); break;
							case RoutineControlLimpHome: break; //TODO: I cannot find documentation for this command, however it is sent with data[1] == 0x81 so it needs no Positive Response
							case RoutineReloadOriginalSupplierConfiguration: RoutineControlRoutineReloadOriginalSupplierConfiguration(data, Msg_Size); break;
							case RoutineReloadSupplierDeliveryState: RoutineControlRoutineReloadSupplierDeliveryState(data, Msg_Size); break;
							default:   NegativeResponseMessage(RoutineControl,RequestOutOfRange); break;
							}
						}
					}
					break;
					case RequestDownload:
#ifdef FLASHLOADER
						/* Request download Record definition
						 * See 10747 tables 85 and 87 section 8.13
						 * data[0]   - Request Download
						 * data[1]   - Data format identifier
						 * data[2]   - Address and Length Format Identifier
						 * data[3-n] - Memory Address
						 * data[(n+1) - k]   - Memory Size
						 */
					{
						uint8_t DataFormatIdentifier = data[1];
						uint8_t MemoryAddressSize = data[2] & 0x0F;
						uint8_t MemoryDataSize = (data[2] & 0xF0) >> 4;
						uint8_t DataIndex;
						uint32_t MemoryAddess = 0;
						uint32_t MemorySize = 0;
						uint8_t ExpectedMessageSize = 3 + MemoryAddressSize + MemoryDataSize;

						if ( ExpectedMessageSize != *Msg_Size) {
							// Invalid message size UDS 934
							NegativeResponseMessage(RequestDownload, IncorrectMessageLengthOrInvalidFormat);
							break;
						}

						if (UdsFlashProgramming_DownloadActive()) {
							// Download in progress UDS 935
							NegativeResponseMessage(RequestDownload, ConditionsNotCorrect);
							break;
						}

						// if data format is not 0x00 ( no compression, no encryption ) send negative response
						if (DataFormatIdentifier != 0x00) {
							// unsupported Data format Identifier UDS 936
							NegativeResponseMessage(RequestDownload, RequestOutOfRange);
							break;
						}

						if (BootloaderSeedKey_isLocked() ) {
							// FlashLoader is locked UDS 937
							NegativeResponseMessage(RequestDownload, SecurityAccessDenied);
							break;
						}

						// Parse memory address and size
						DataIndex = 3;
						for ( int i = 0; i < MemoryAddressSize; i++ ) {
							MemoryAddess = MemoryAddess << 8;
							MemoryAddess = MemoryAddess | data[DataIndex++];
						}
						for ( int i = 0; i < MemoryDataSize; i++ ) {
							MemorySize = MemorySize << 8;
							MemorySize = MemorySize | data[DataIndex++];
						}

						if ( (MemoryAddess % 8) != 0u) {
							// invalid address, Must be multiple of 8
							// use UDS 938 and return 0x70 Not accepted
							NegativeResponseMessage(RequestDownload, UploadDownloadNotAccepted);
							break;
						}

						fl_message_t message;
						message.ID = FL_MESS_REQUEST_DOWNLOAD;
						/* Get a new buffer, and copy data to it */
						message.p_buffer = UdsFlashProgramming_GetBufferFromPool(*Msg_Size);
						if(message.p_buffer != NULL)
						{
							memcpy(message.p_buffer->data, data, *Msg_Size);
							message.p_buffer->data_size = *Msg_Size;
							message.p_buffer->debug = FL_MESS_REQUEST_DOWNLOAD;
						}
						else
						{
							//Couldn't get a buffer from the pool
							NegativeResponseMessage(RoutineControl,BusyRepeatRequest);
							break;
						}


						if (UdsFlashProgramming_SendMessage(&message) == STATUS_SUCCESS) {
							// send negative Response with positive response pending, flash task will send postive response
							NegativeResponseMessage(RequestDownload, RequestCorrectRecievedResponsePending);
							// ExpectedTransferDataSequenceNumber starts at 1  UDS 978, uDS 979
							ExpectedTransferDataSequenceNumber = 1;
							SameSequenceNumberCounter = 0;
							LastTransferDataSequenceNumber = 0;
						} else {
							// Unable to handle request UDS 938
							NegativeResponseMessage(RequestDownload, UploadDownloadNotAccepted);
						}
					}
#else
					NegativeResponseMessage(RequestDownload, ServiceNotSupportedInActiveSession);
#endif
					break; // end case RequestDownload

					case TransferData:
#ifdef FLASHLOADER
					{

						/* Transfer Data Record definition
						 * See 10747 tables 93 and 94 section 8.15
						 * data[0]   - TransferData
						 * data[1]   - SequenceNumber
						 * data[2-n] - data
						 */
						uint8_t SequenceNumber = data[1];

						if(isSystemLocked())
						{
							NegativeResponseMessage(TransferData,SecurityAccessDenied);
						}
						else
						{
							if (  *Msg_Size > (uint32_t)UDS_GetIsotpLinkRecvBufSize( mySendLink)) {
								// data was too big for link's receive buffer
								// Invalid message size UDS 1010, FLASH 152
								NegativeResponseMessage(TransferData, IncorrectMessageLengthOrInvalidFormat);
								break;
							}

							// Note: UDS 1011 is for both download and upload, only download is implemented.
							if (!UdsFlashProgramming_DownloadActive()) {
								// no Download Request in progress UDS 1011
								NegativeResponseMessage(TransferData, ConditionsNotCorrect);
								break;
							}

							if (( SequenceNumber != LastTransferDataSequenceNumber) && (SequenceNumber != ExpectedTransferDataSequenceNumber))  {
								// Invalid sequence number UDS 983, 1015
								NegativeResponseMessage(TransferData, WrongBlockSequenceNumber);
								break;
							}

							if ( SequenceNumber == LastTransferDataSequenceNumber) {
								// same sequence number UDS 983, 984
								SameSequenceNumberCounter++;
								if (SameSequenceNumberCounter > 5 ) {
									// send suspended
									NegativeResponseMessage(TransferData, TransferDataSuspended);
									// Send abort to flash task to abort transfer
									fl_message_t message;
									message.ID = FL_MESS_ABORT;
									UdsFlashProgramming_SendMessage(&message);

								} else {
									// send positive response
									PositiveResponseMessageTransferData(SequenceNumber, NULL , 0);
								}
							}

							if ( SequenceNumber == ExpectedTransferDataSequenceNumber) {
								// process data block UDS 985
								fl_message_t message;
								/* Get a new buffer, and copy data to it */
								message.p_buffer = UdsFlashProgramming_GetBufferFromPool(*Msg_Size);
								if(message.p_buffer != NULL)
								{
									message.p_buffer->data_size = *Msg_Size;
									if (message.p_buffer->data_size > message.p_buffer->buffer_size) {
										/* There may be a better error handling than just trimming data
										 * But the message size is check above so there shouldn't be buffer overrun here
										 * This check is just a sanity check before actual copy.
										 * If the data is actually trimmed then the CRC will fail protecting the process.
										 */
										message.p_buffer->data_size = message.p_buffer->buffer_size;
									}
									memcpy(message.p_buffer->data, data, message.p_buffer->data_size);
									message.ID = FL_MESS_TRANSFER_DATA;
									message.p_buffer->debug = FL_MESS_TRANSFER_DATA;
									if (UdsFlashProgramming_SendMessage(&message) == STATUS_SUCCESS ) {
										// Sequence number wrap to 0 from 0xFF
										if ( ExpectedTransferDataSequenceNumber == 0xFF) {
											ExpectedTransferDataSequenceNumber = 0;
										} else {
											ExpectedTransferDataSequenceNumber = SequenceNumber + 1;
										}
										LastTransferDataSequenceNumber = SequenceNumber;
										SameSequenceNumberCounter = 0;
										// Debug for testing at DTNA
										NegativeResponseMessage(TransferData, RequestCorrectRecievedResponsePending);
									} else {
										// Unable to post message UDS 1013
										NegativeResponseMessage(TransferData, BusyRepeatRequest);
										UdsFlashProgramming_ReturnBufferToPool(message.p_buffer);
									}
								} else {
									// Unable get data buffer UDS 1013
									// NOTE: with one buffer in the pool this is also the case where the previous transfer is not complete
									NegativeResponseMessage(TransferData, BusyRepeatRequest);
									UdsFlashProgramming_ReturnBufferToPool(message.p_buffer);
								}
							}
						}
					}

#else
					NegativeResponseMessage(RequestDownload, ServiceNotSupportedInActiveSession);
#endif
					break; // end case TransferData
					case RequestTransferExit:
#ifdef FLASHLOADER
					{
						if ( *Msg_Size != 1) {
							// Invalid message size UDS 1037
							NegativeResponseMessage(RequestTransferExit, IncorrectMessageLengthOrInvalidFormat);
							break;
						}

						if (!UdsFlashProgramming_DownloadComplete()) {
							// Invalid message size UDS 1038
							NegativeResponseMessage(RequestTransferExit, RequestSequenceError);
							break;
						}

						if (!UdsFlashProgramming_DownloadActive()) {
							// Invalid message size UDS 1040
							NegativeResponseMessage(RequestTransferExit, RequestSequenceError);
							break;
						}
						if (BootloaderSeedKey_isLocked())
						{
							NegativeResponseMessage(RequestTransferExit, SecurityAccessDenied);
						}

						fl_message_t message;
						/* Get a new buffer, and copy data to it */
						message.p_buffer = UdsFlashProgramming_GetBufferFromPool(*Msg_Size);
						if(message.p_buffer != NULL)
						{
							message.p_buffer->data_size = *Msg_Size;
							memcpy(message.p_buffer->data, data, message.p_buffer->data_size);
							message.ID = FL_MESS_TRANSFER_EXIT;
							message.p_buffer->debug = FL_MESS_TRANSFER_EXIT;
							if (UdsFlashProgramming_SendMessage(&message) == STATUS_SUCCESS) {
								NegativeResponseMessage(RequestTransferExit, RequestCorrectRecievedResponsePending);
							} else {
								// Unable to post message UDS 1036
								NegativeResponseMessage(RequestTransferExit, BusyRepeatRequest);
							}
						}
					}
#else
					NegativeResponseMessage(RequestTransferExit, ServiceNotSupportedInActiveSession);
#endif
					break; // end case RequestTransferExit

					default:
						NegativeResponseMessage(ServiceIdentifier,SubFunctionNotSupported);
						break;
	}
}

bool UDS_isChild1Present( void )
{
	return Child1Present;

}

bool UDS_isChild2Present( void )
{
	return Child2Present;
}

int UDS_numberOfChildrenPresent( void )
{
	int numPresent = 0;
	if(Child1Present == true) numPresent++;
	if(Child2Present == true) numPresent++;
	return numPresent;
}

void UDS_sendToChildren(const uint8_t payload[], uint16_t size)
{
	if(UDS_isChild1Present())
	{
		isotpSendToChild(child1, payload, size );
	}
	if(UDS_isChild2Present())
	{
		isotpSendToChild(child2, payload, size );
	}
}

void WriteDataByIdentifierWriteSWFingerPrint( uint8_t * data, uint16_t * Msg_Size )
{
	/* Write Data by Identifier SW FingerPrint Record definition
	 * See 10747 table 75 and A0010023099 Table 29 section 5.2.16
	 * data[0]    - Write data by identifier
	 * data[1-2]  - Data Identifier
	 * data[3-22] - FingerPrint
	 */

#ifdef FLASHLOADER

	if (BootloaderSeedKey_isLocked())
	{
		// FlashLoader is locked
		NegativeResponseMessage(WriteDataByIdentifier,SecurityAccessDenied);
	}
	else
	{
		fl_message_t message;

		message.p_buffer = UdsFlashProgramming_GetBufferFromPool(*Msg_Size);

		if(message.p_buffer != NULL)
		{
			//Monaco is not running REV D and Later, and is sending the
			//Logical block with its Finger Print. This modifies a Rev C message to Rev D
			if(*Msg_Size ==  (1 + 2 + 1 + sizeof(FingerPrint_t)))
			{
				//Shift the array by 1 to remove the "Logical Block" byte.
				memcpy(&data[3], &data[4],sizeof(FingerPrint_t));
				*Msg_Size = *Msg_Size - 1;
			}

			//if Msg_Size != WriteDataByIdentifier(1) + Data Identifier(2) + Finger Print (9)
			if(*Msg_Size ==  (1 + 2 + sizeof(FingerPrint_t)))
			{

				message.ID = FL_MESS_WRITE_FINGERPRINT;
				memcpy(message.p_buffer->data, &data[0],*Msg_Size);
				message.p_buffer->data_size = *Msg_Size;
				message.p_buffer->debug = FL_MESS_WRITE_FINGERPRINT;

				if (UdsFlashProgramming_SendMessage(&message) == STATUS_SUCCESS) {
					// send negative response with positive response pending and let flash task handle response
					NegativeResponseMessage(WriteDataByIdentifier,RequestCorrectRecievedResponsePending);
				} else {
					// couldn't queue message
					NegativeResponseMessage(RoutineControl,BusyRepeatRequest);
					UdsFlashProgramming_ReturnBufferToPool(message.p_buffer);
				}
			}
			else
			{
				NegativeResponseMessage(WriteDataByIdentifier,IncorrectMessageLengthOrInvalidFormat);
				UdsFlashProgramming_ReturnBufferToPool(message.p_buffer);
			}
		}
		else
		{
			NegativeResponseMessage(RoutineControl,BusyRepeatRequest);
		}
	}
#else
	// Application handling goes here
#endif
}

void WriteDataByIdentifierWriteConfigurationFingerPrint( uint8_t * data, uint16_t * Msg_Size )
{
	/* Write Data by Identifier Configrutation FingerPrint Record definition
	 * See A0010023099 Table 29 section 5.2.18
	 * data[0]    - Write data by identifier
	 * data[1-2]  - Data Identifier
	 * data[3]    - Configuration Block # (should be 0)
	 * data[4-13] - FingerPrint
	 */
	uint16_t dataIdentifier;

	dataIdentifier = ((uint16_t)data[1]) << 8 | ((uint16_t)data[2]);
	if (securityAccess_isLocked(SA_LEVEL_ENGINEERING_DEVELOPMENT))
	{
		// FlashLoader is locked
		NegativeResponseMessage(WriteDataByIdentifier,SecurityAccessDenied);
	}
	else
	{
		//if Msg_Size != WriteDataByIdentifier(1) + Data Identifier(2) + Block #(1) + Finger Print (9)
		if(*Msg_Size ==  (1 + 2 + 1 + sizeof(FingerPrint_t)))
		{
			ConfigSettings_SetConfigFingerPrint(&data[4]);
			PositiveResponseMessageWriteDataByIdentifier(dataIdentifier);
		}
		else
		{
			NegativeResponseMessage(WriteDataByIdentifier,IncorrectMessageLengthOrInvalidFormat);
		}
	}
}

void ReadDataByIdentifierReadSoftwareFingerPrint( uint8_t * data, uint16_t * Msg_Size )
{
	uint16_t dataIdentifier;
	dataIdentifier = ((uint16_t)data[1]) << 8 | ((uint16_t)data[2]);

	int size = sizeof(LogicalBlockStatus_t) * NUMBER_OF_LOGICAL_BLOCKS;
	uint8_t buffer[size];
	ConfigSettings_GetFingerPrints(buffer);
	PositiveResponseMessageReadDataByIdentifier(dataIdentifier, buffer, size);
}

void ReadDataByIdentifierReadConfigurationFingerPrint( uint8_t * data, uint16_t * Msg_Size )
{
	uint16_t dataIdentifier;
	dataIdentifier = ((uint16_t)data[1]) << 8 | ((uint16_t)data[2]);

	int size = sizeof(FingerPrint_t);
	uint8_t buffer[size];
	ConfigSettings_SetConfigFingerPrint(buffer);
	PositiveResponseMessageReadDataByIdentifier(dataIdentifier, buffer, size);
}

void RoutineControlRoutineReloadOriginalSupplierConfiguration( uint8_t * data, uint16_t* Msg_Size  )
{
	/* Routine Control Erase Memory Record definition
	 * See 10746 table 82 section 8.12 and A0010023099 Table 65 section 6.2
	 * data[0]   - Routine Control
	 * data[1]   - subfunction
	 * data[2-3] - RoutineIdentifier
	 */
	uint8_t subFunction = data[1];
	uint16_t routineIdentifier = ((uint16_t)data[2]) << 8 | ((uint16_t)data[3]);
	setDefaultsParameters();
	PositiveResponseMessageRoutineControl(subFunction,routineIdentifier, NULL, 0);
}


void RoutineControlRoutineReloadSupplierDeliveryState( uint8_t * data, uint16_t* Msg_Size  )
{
	/* Routine Control Erase Memory Record definition
	 * See 10746 table 82 section 8.12 and A0010023099 Table 65 section 6.2
	 * data[0]   - Routine Control
	 * data[1]   - subfunction
	 * data[2-3] - RoutineIdentifier
	 */
	uint8_t subFunction = data[1];
	uint16_t routineIdentifier = ((uint16_t)data[2]) << 8 | ((uint16_t)data[3]);
	setDefaults();
	PositiveResponseMessageRoutineControl(subFunction, routineIdentifier, NULL, 0);
}



void RoutineControlRoutineEraseMemory( uint8_t * data, uint16_t* Msg_Size  )
{
	/* Routine Control Erase Memory Record definition
	 * See 10747 table 82 section 8.12 and A0010023099 Table 65 section 6.2
	 * data[0]   - Routine Control
	 * data[1]   - subfunction
	 * data[2-3] - RoutineIdentifier
	 * Rev D and later contain the following
	 * data[4]   - addressFormatIdentifier (always 0x01)
	 * data[5]   - MemoryAddressIndex
	 */

#ifdef FLASHLOADER
	uint8_t subFunction = data[1];

	// handle Rev C
	if (*Msg_Size == 4 ) {
		data[4] = 0x1;	/*addressFormatIdentifier (always 0x01) */
		data[5] = 0x0;	/* assume Logical Block 0 */
		*Msg_Size = 6;
	}
	//UDS 848: If the length of the request message is incorrect the ECU shall respond with the negative response code [13 hex] - Incorrect Message Length / Invalid Format.
	if (*Msg_Size != 6) {
		NegativeResponseMessage(RoutineControl, IncorrectMessageLengthOrInvalidFormat);
		return;
	}

	if (BootloaderSeedKey_isLocked() ) {
		// FlashLoader is locked
		NegativeResponseMessage(RoutineControl,SecurityAccessDenied);
		return;
	}

	// FLASH 132 - Subfunctions StopRoutine and RequestRoutineResult not supported
	// Table 10.1-1 only lists StartRoutinePPR, StartRoutineNPPR is treated as StartRoutinePPR
	if ((subFunction != StartRoutinePPR) && (subFunction != StartRoutineNPPR)) {
		NegativeResponseMessage(RoutineControl,SubFunctionNotSupported);
	}

	fl_message_t message;

	/* Get a new buffer, and copy data to it */
	message.p_buffer = UdsFlashProgramming_GetBufferFromPool(*Msg_Size);
	message.ID = FL_MESS_CHECK;
	if(message.p_buffer != NULL)
	{
		memcpy(message.p_buffer->data, data, *Msg_Size);
		message.p_buffer->data_size = *Msg_Size;
	}
	else
	{
		//Couldn't get a buffer from the pool
		NegativeResponseMessage(RoutineControl,BusyRepeatRequest);
		return;
	}



	message.ID = FL_MESS_ERASE;
	message.p_buffer->debug = FL_MESS_ERASE;
	if (UdsFlashProgramming_SendMessage(&message) == STATUS_SUCCESS) {
		//  Negative Response with pending positive response
		NegativeResponseMessage(RoutineControl,RequestCorrectRecievedResponsePending);
	} else {
		// couldn't queue message
		NegativeResponseMessage(RoutineControl,BusyRepeatRequest);
		UdsFlashProgramming_ReturnBufferToPool(message.p_buffer);
	}
#else
	// FLASH-137 serviceNotSupportedInActiceSession ECU is not in
	// a) BootMode - ExtendedDiagnosticSession or
	// b) BootMode - ProgrammingSession
	NegativeResponseMessage(RoutineControl,ServiceNotSupportedInActiveSession);

#endif
}
void RoutineControlRoutineCheckMemory( uint8_t * data, uint16_t* Msg_Size  )
{
	/* Routine Control Check Memory Record definition
	 * See 10747 table 82 section 8.12 and A0010023099 Table 76 section 6.2
	 * data[0]     - Routine Control
	 * data[1]     - subfunction
	 * data[2-3]   - RoutineIdentifier
	 * data[4-5]   - number of CRC bytes (always 4)
	 * data[6-9]   - CRC value (high byte first)
	 * data[10-11] - number of Signature bytes ( 128 for Class CCC )
	 * data[12-n]  - signature
	 *
	 * Above shows both CRC present, message may contain neither, both or either one.
	 * If both CRC is first
	 * CRC is always 4 bytes
	 * If just Signature Signature number of bytes starts at data[4]
	 * Signature is either 20 bytes for Security class C or 128 bytes for Security Class CCC
	 */

#ifdef FLASHLOADER
	uint8_t subFunction = data[1];
	uint16_t routineIdentifier = ((uint16_t)data[2]) << 8 | ((uint16_t)data[3]);
	uint16_t numSignatureBytes = 0;
	uint8_t * pSignature = NULL;
	uint16_t numCrcBytes = 0;
	uint8_t * pCRC = NULL;
	uint16_t computedMsgSize = 4;  /* min Size is 4 bytes CRC and signature may not be there */



	/*
	 * Get a UDS flash buffer, fill the buffer with data from
	 * the CAN buffer.
	 * Use large buffer as there may be a signature
	 */
	fl_message_t message;
	message.p_buffer = UdsFlashProgramming_GetBufferFromPool(*Msg_Size);
	message.ID = FL_MESS_CHECK;
	if(message.p_buffer != NULL)
	{
		memcpy(message.p_buffer->data, data, *Msg_Size);
		message.p_buffer->data_size = *Msg_Size;
		message.p_buffer->debug = FL_MESS_CHECK;
	}
	else
	{
		//Couldn't get a buffer from the pool
		NegativeResponseMessage(RoutineControl,BusyRepeatRequest);
		return;
	}

	/*
	 * Check to see if there is a CRC
	 */
	if (*Msg_Size > computedMsgSize) {
		/* if CRC data[4] and data[5] should be value 4 */
		numCrcBytes = ((uint16_t)message.p_buffer->data[4]) << 8 | ((uint16_t)message.p_buffer->data[5]);
		if (numCrcBytes == 4) {
			/* CRC is present */
			computedMsgSize += 2 + numCrcBytes;
			pCRC = &message.p_buffer->data[6];

		} else {
			/* extra data is a signature not CRC */
			numCrcBytes = 0;
		}
	}
	/*
	 * Check for presence of Signature.
	 */
	if (*Msg_Size > computedMsgSize ) {
		numSignatureBytes = ((uint16_t)message.p_buffer->data[computedMsgSize]) << 8 | ((uint16_t)message.p_buffer->data[computedMsgSize+1]);
		pSignature = &message.p_buffer->data[computedMsgSize+2];
		computedMsgSize += 2 + numSignatureBytes;
	}

	//UDS 848: If the length of the request message is incorrect the ECU shall respond with the negative response code [13 hex] - Incorrect Message Length / Invalid Format.
	// Basic check memory + 2 for size of CRC + 2 for size of sig. + numCrcBytes + numSignatureBytes
	if (*Msg_Size != computedMsgSize) {
		NegativeResponseMessage(RoutineControl, IncorrectMessageLengthOrInvalidFormat);
		UdsFlashProgramming_ReturnBufferToPool(message.p_buffer);
		return;
	}
	// FLASH 132 - Subfunctions StopRoutine and RequestRoutineResult not supported
	// Table 10.1-1 only lists StartRoutinePPR,  StartRoutineNPPR is treated as a StartRoutinePPR
	if ((subFunction != StartRoutinePPR) && (subFunction != StartRoutineNPPR)) {
		NegativeResponseMessage(RoutineControl,SubFunctionNotSupported);
		UdsFlashProgramming_ReturnBufferToPool(message.p_buffer);
	}

	//  FLASH 140 - No valid security access sequence was executed in the past. Security access is not granted.
	if (BootloaderSeedKey_isLocked() ) {
		NegativeResponseMessage(RoutineControl,SecurityAccessDenied);
		UdsFlashProgramming_ReturnBufferToPool(message.p_buffer);
		return;
	}

	// FLASH - 140  sequenceError - No diagnostic service request RequestTransferExit was received in the past.
	if (UdsFlashProgramming_DownloadActive()) {
		NegativeResponseMessage(RoutineControl, RequestSequenceError);
		UdsFlashProgramming_ReturnBufferToPool(message.p_buffer);
		return;
	}

	message.payload.checkMemory.routineIdentifier = routineIdentifier;
	message.payload.checkMemory.numCrcBytes = numCrcBytes;
	if (( numCrcBytes > 0 ) && (pCRC != NULL)) {
		message.payload.checkMemory.CrcBytes = pCRC;
	}
	message.payload.checkMemory.numSignatureBytes = numSignatureBytes;
	if ((numSignatureBytes > 0 ) && (pSignature != NULL)) {
		message.payload.checkMemory.signatureBytes = pSignature;
	}
	if (UdsFlashProgramming_SendMessage(&message) == STATUS_SUCCESS) {
		//  Negative Response with pending positive response
		NegativeResponseMessage(RoutineControl,RequestCorrectRecievedResponsePending);
	} else {
		// couldn't queue message
		NegativeResponseMessage(RoutineControl,BusyRepeatRequest);
		UdsFlashProgramming_ReturnBufferToPool(message.p_buffer);
	}
#else
	// FLASH-140 serviceNotSupportedInActiceSession ECU is not in
	// a) BootMode – ExtendedDiagnosticSession or
	// b) BootMode – ProgrammingSession
	NegativeResponseMessage(RoutineControl,ServiceNotSupportedInActiveSession);

#endif


}
void RoutineControlRoutineControlFailSafeReaction( uint8_t * data, uint16_t* Msg_Size  )
{
	// TODO: need to implement both start and stop with and without PPR (see table 10.1-1 in 10761)
	// Richard question ??

}
void RoutineControlRoutineCheckCompatibilityDependencies( uint8_t * data, uint16_t* Msg_Size  )
{

	/* Routine Control Check Compatibility Record definition
	 * See 10747 table 82 section 8.12 and A0010023099 section 6.2.7
	 * data[0]   - Routine Control
	 * data[1]   - subfunction
	 * data[2-3] - RoutineIdentifier
	 */

#ifdef FLASHLOADER
	uint8_t subFunction = data[1];

	//UDS 848: If the length of the request message is incorrect the ECU shall respond with the negative response code [13 hex] - Incorrect Message Length / Invalid Format.
	if (*Msg_Size != 4) {
		NegativeResponseMessage(RequestDownload, IncorrectMessageLengthOrInvalidFormat);
		return;
	}

	// FLASH 132 - Subfunctions StopRoutine and RequestRoutineResult not supported
	// Table 10.1-1 only lists StartRoutinePPR,  StartRoutineNPPR is treated as StartRoutinePPR
	if ((subFunction != StartRoutinePPR) && (subFunction != StartRoutineNPPR)) {
		NegativeResponseMessage(RoutineControl,SubFunctionNotSupported);
	}

	//  FLASH 143 - No valid security access sequence was executed in the past. Security access is not granted.
	if (BootloaderSeedKey_isLocked() ) {
		NegativeResponseMessage(RoutineControl,SecurityAccessDenied);
		return;
	}

	// FLASH - 143  sequenceError - No diagnostic service request RoutineControl – Start Routine – CheckMemory" was received in the past..
	if (UdsFlashProgramming_MemoryCheckComplete()) {
		NegativeResponseMessage(RoutineControl, RequestSequenceError);
	}

	fl_message_t message;
	message.ID = FL_MESS_COMPATIBILITY;
	message.p_buffer = UdsFlashProgramming_GetBufferFromPool(*Msg_Size);
	if(message.p_buffer != NULL)
	{
		memcpy(message.p_buffer->data, data, *Msg_Size);
		message.p_buffer->data_size = *Msg_Size;
		message.p_buffer->debug = FL_MESS_COMPATIBILITY;
		if (UdsFlashProgramming_SendMessage(&message) == STATUS_SUCCESS) {
			//  Negative Response with pending positive response
			NegativeResponseMessage(RoutineControl,RequestCorrectRecievedResponsePending);
		} else {
			// couldn't queue message
			NegativeResponseMessage(RoutineControl,BusyRepeatRequest);
		}
	}
	else
	{
		//Couldn't get a buffer from the pool
		NegativeResponseMessage(RoutineControl,BusyRepeatRequest);
		return;
	}
#else
	// FLASH-140 serviceNotSupportedInActiceSession ECU is not in
	// a) BootMode – ExtendedDiagnosticSession or
	// b) BootMode – ProgrammingSession
	NegativeResponseMessage(RoutineControl,ServiceNotSupportedInActiveSession);

#endif
}

/**
 * Send this message if the version numbers between children and parents do not match.
 * This will indicate to the tester that there is an issue, and that we should
 * flash the latest software for ALL ECPs.
 */
void NegativeResponseMessageSoftwarePartNumber()
{
	uint16_t DataIdentifier = FreightlinerECUIdentificationSWPartNumber;
	uint8_t ECUDSI[13];
	memset(ECUDSI,0xFF,13);
	PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDSI, 13);
}

/**
 * Standard positive response for the Software Version Number.
 */
void PositiveResponseMessageSoftwarePartNumber()
{
	uint16_t DataIdentifier = FreightlinerECUIdentificationSWPartNumber;
	//0004480078001
	uint8_t ECUDSI[13];
	pFlashStorage_getFreightlinerECUIdentificationSWPartNumber(ECUDSI);
	PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDSI, 13);
}

void PositiveResponseMessageDiagnosticSessionControl(uint8_t SubFunction)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( mySendLink);
	buf[0]= 0x50;
	buf[1]= SubFunction;
	buf[2]= 0;
	buf[3]= 50;  // 50 mSec (lsb = 1mSec)
	buf[4]= 0x02;	// bu4 and buf5 is one unit16_t
	buf[5]= 0x58; // 0x258 = 6000mSec (lsb = 10mSec)
	payload_size = 6;
	ret = isotp_send_ts(mySendLink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( mySendLink);
}

void PositiveResponseMessageSecurityAccessWithSeed(uint8_t SubFunction, uint16_t Seed)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( mySendLink);
	buf[0]= 0x67;
	buf[1]= SubFunction;
	// NOTE: seed is sent high byte first
	buf[2] = (uint8_t)((Seed & 0xFF00) >> 8) ;
	buf[3] = (uint8_t)((Seed & 0x00FF)) ;
	payload_size = 4;
	ret = isotp_send_ts(mySendLink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( mySendLink);
}

void PositiveResponseMessageBootloaderSecurityAccessWithSeed(uint8_t SubFunction, uint64_t Seed)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( mySendLink);
	buf[0]= 0x67;
	buf[1]= SubFunction;
	// NOTE: seed is sent high byte first
	buf[2] = (uint8_t)((Seed & 0xFF00000000000000) >> 56);
	buf[3] = (uint8_t)((Seed & 0x00FF000000000000) >> 48);
	buf[4] = (uint8_t)((Seed & 0x0000FF0000000000) >> 40);
	buf[5] = (uint8_t)((Seed & 0x000000FF00000000) >> 32);
	buf[6] = (uint8_t)((Seed & 0x00000000FF000000) >> 24);
	buf[7] = (uint8_t)((Seed & 0x0000000000FF0000) >> 16);
	buf[8] = (uint8_t)((Seed & 0x000000000000FF00) >>  8);
	buf[9] = (uint8_t)((Seed & 0x00000000000000FF) >>  0);
	payload_size = 10;
	ret = isotp_send_ts(mySendLink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( mySendLink);
}

void PositiveResponseMessageWriteDataByIdentifier( uint16_t dataIdentifier)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( mySendLink);
	// requirements UDS 795, UDS 798
	buf[0]= 0x6E;
	// NOTE: dataIdentifier is sent high byte first
	buf[1] = (uint8_t)((dataIdentifier & 0xFF00) >> 8) ;
	buf[2] = (uint8_t)((dataIdentifier & 0x00FF)) ;
	payload_size = 3;
	ret = isotp_send_ts(mySendLink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( mySendLink);
}

void PositiveResponseMessageReadDataByIdentifier( uint16_t dataIdentifier, uint8_t* data, int dataSize)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( mySendLink);
	// requirements UDS 579
	buf[0]= 0x62;
	// NOTE: dataIdentifier is sent high byte first
	buf[1] = (uint8_t)((dataIdentifier & 0xFF00) >> 8) ;
	buf[2] = (uint8_t)((dataIdentifier & 0x00FF)) ;

	// Perform some error checking around dataSize
	if ((dataSize + 2) > UDS_GetIsotpLinkSendBufSize( mySendLink)) {
		dataSize = UDS_GetIsotpLinkSendBufSize( mySendLink) - 2;
	}
	memcpy(&buf[3],data,dataSize);
	payload_size = 3 + dataSize;
	ret = isotp_send_ts(mySendLink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( mySendLink);
}

void PositiveResponseMessageRoutineControl( uint8_t subFunction, uint16_t routineIdentifier, uint8_t * status, uint8_t statusLen)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( mySendLink);
	// requirements UDS 1452, UDS 887, UDS 888,
	buf[0]= 0x71;
	buf[1]= subFunction;
	// NOTE: routineIdentifier is sent high byte first
	buf[2] = (uint8_t)((routineIdentifier & 0xFF00) >> 8) ;
	buf[3] = (uint8_t)((routineIdentifier & 0x00FF)) ;
	payload_size = 4;
	if (status != NULL) {
		if (statusLen > (UDS_GetIsotpLinkSendBufSize( mySendLink)-payload_size)) {
			// status too big trim
			statusLen = UDS_GetIsotpLinkSendBufSize( mySendLink)-payload_size;
		}
		for (int i=0; i < statusLen; i++){
			buf[payload_size++] = status[i];
		}
	}
	ret = isotp_send_ts(mySendLink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( mySendLink);
}

void PositiveResponseMessageDownloadRequest( void )
{
	// MaxBlockLength is the MAX length of the TransferData message that can be received
	// MaxBlockLength the size of the whole message including header and data
	// Format identifier is 0xn0 where n = number bytes used for MaxBlockLength
	// Format Identifier 0x20 indicates 2 bytes for MaxBlockLength,
	// NOTE: tester doens't seem to like more than 2 bytes for MaxBlockLength

	uint8_t LengthFormat = 0x20;
	uint8_t MaxBlockLengthSize = LengthFormat >> 4;
	uint8_t shift;

	uint8_t *buf = UDS_GetIsotpLinkSendBuf( mySendLink);
	uint32_t MaxBlockLength = UDS_GetIsotpLinkRecvBufSize( &g_phylink);
	/* it seems tester like to keep it below 4090 */
	if (MaxBlockLength > 4090) {
		MaxBlockLength = 4090;
	}

	// requirements UDS 926, 929,
	// table 86 in 10747 defines LengthFromat
	buf[0]= 0x74;
	buf[1]= LengthFormat;
	// Store MaxBlockLength MSB first
	shift = 8*(MaxBlockLengthSize - 1);
	payload_size = 2;
	for (int i = 0; i < MaxBlockLengthSize; i++) {
		buf[payload_size++] = (uint8_t)((MaxBlockLength >> shift) & 0xFF);
		shift -= 8;
	}
	ret = isotp_send_ts(mySendLink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( mySendLink);
}

void PositiveResponseMessageTransferData( uint8_t SequenceNumber, uint8_t * data, uint32_t DataLen)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( mySendLink);
	// requirements UDS 998, 1004
	buf[0]= 0x76;
	buf[1]= SequenceNumber;
	payload_size = 2;
	// upload data
	if ((data != NULL) && (DataLen != 0)) {
		if (DataLen > (sizeof(buf)-payload_size)) {
			// Data too big trim
			DataLen = sizeof(buf)-payload_size;
		}
		for (int i = 0; i < DataLen; i++) {
			buf[payload_size++] = data[i];
		}
	}
	ret = isotp_send_ts(mySendLink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( mySendLink);
}
void PositiveResponseMessageTransferExit( void )
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( mySendLink);
	// requirements UDS 1029
	buf[0]= 0x77;
	payload_size = 1;
	ret = isotp_send_ts(mySendLink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( mySendLink);
}

void PositiveResponseMessageSuperSimple( void )
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( mySendLink);
	// requirements UDS xxxx
	buf[0]= 0x54;
	payload_size = 1;
	ret = isotp_send_ts(mySendLink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( mySendLink);
}

void DTCReadNegativeResponseMessage(void)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( mySendLink);
	buf[0]= 0x7F;
	buf[1]= 0x19;
	buf[2]= 0x12;
	payload_size = 3;
	ret = isotp_send_ts(mySendLink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( mySendLink);
}

void NegativeResponseMessage( uint8_t SubFunction, uint8_t ResponseCode)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( mySendLink);
	buf[0]= 0x7F;
	buf[1]= SubFunction;
	buf[2]= ResponseCode;
	payload_size = 3;
	ret = isotp_send_ts(mySendLink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( mySendLink);
}

void PositiveResponseMessageSimple(uint8_t ServiceID, uint8_t SubFunction)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( mySendLink);
	buf[0]= ServiceID;
	buf[1]= SubFunction;
	payload_size = 2;
	ret = isotp_send_ts(mySendLink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( mySendLink);
}

void PositiveResponseMessageReportNumberOfDTCByStatusMask(uint8_t DTCStatusAvailabilityMask, uint16_t count)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( mySendLink);
	buf[0]= 0x59;
	buf[1]= 1;
	buf[2]= DTCStatusAvailabilityMask;
	buf[4]= 1;
	buf[4]= (uint8_t) (count>>8);
	buf[5]= (uint8_t) count;
	payload_size = 2;
	ret = isotp_send_ts(mySendLink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( mySendLink);
}

void PositiveResponseMessageReportDTCbyStatus(uint8_t DTCStatusAvailabilityMask, uint16_t count, uint8_t* DTCRAMReportRecordPtr)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( mySendLink);
	buf[0]= 0x59;
	buf[1]= 2;
	buf[2]= DTCStatusAvailabilityMask;
	memcpy(&buf[3],DTCRAMReportRecordPtr,count*4);
	payload_size = count*4 + 3;
	ret = isotp_send_ts(mySendLink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( mySendLink);
}

void PositiveResponseMessageReportExtendedDataRecordByDTCNumber(uint8_t* DTCRAMReportRecordPtr)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( mySendLink);
	buf[0]= 0x59;
	buf[1]= 6;
	memcpy(&buf[2],DTCRAMReportRecordPtr,11);
	payload_size = 14;
	ret = isotp_send_ts(mySendLink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( mySendLink);
}

bool security_isAccessTypeRequestSeed(uint8_t accessType)
{
	if(accessType%2 == 1)
	{
		return true;
	}
	return false;
}

SecurityAccessTypes_t security_AccessToSecurityAccessType(uint8_t accessType)
{
	SecurityAccessTypes_t type = SA_NOT_APPLICABLE;

	if(accessType == 1 || accessType == 2)
	{
		type = SA_PROTECTED_ENGINEERING_ACCESS;
	}
	else if(accessType == 3 || accessType == 4)
	{
		type = SA_ANTI_THEFT_ECU_INITALIZATION;
	}
	else if(accessType == 5 || accessType == 6)
	{
		type = SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9;
	}
	else if(accessType == 7 || accessType == 8)
	{
		type = SA_SPECIAL_VEHICLE_ASSEMBLY_PLANT_FUNCTIONS;
	}
	else if(accessType == 9 || accessType == 0xA)
	{
		type = SA_SPECIAL_FUNCTIONS;
	}
	else if(accessType == 0xB || accessType == 0xC)
	{
		type = SA_ONLINE_SEED_AND_KEY_PROCESS;
	}
	else if(accessType == 0x11 || accessType == 0x12)
	{
		type = SA_ECU_FLASH_MEMORY_REPROGRAMMING;
	}
	else if(accessType == 0x5F || accessType == 0x60)
	{
		type = SA_END_OF_LIFE_ACTIVATION_OF_PYROTECHNIC_DEVICES;
	}

	return type;
}

void checkAndSendRestartMessage()
{
	switch(ConfigSettings_GetReasonForRestart())
	{
	//case RestartReason_ClearReason:
	case RestartReason_None:
		break;
	case RestartReason_ECUReset_HardReset:
		PositiveResponseMessageSimple(0x51, HardResetPPR);
		ConfigSettings_SetReasonForRestart(RestartReason_ClearReason);
		break;
	case RestartReason_SessionControl_DefaultSession:
		PositiveResponseMessageDiagnosticSessionControl(ProgrammingSessionPPR);
		ConfigSettings_SetReasonForRestart(RestartReason_ClearReason);
		break;
	default:
		ConfigSettings_SetReasonForRestart(RestartReason_ClearReason);
		break;
	}
}

/**
 * This should not be used for bootloader specific functions. This should
 * only be used to check if we are allowed to read/write identifiers and
 * other trivial items.
 *
 * BECASUE: the security for the flashloader is more complex than the
 * normal security, so we need to make sure flashloading is still protected
 * by ONLY the flashloader access.
 */
bool isSystemLocked()
{
#ifdef FLASHLOADER
	return (BootloaderSeedKey_isLocked() && securityAccess_isLocked(SA_LEVEL_ENGINEERING_DEVELOPMENT));
#else
	return securityAccess_isLocked(SA_LEVEL_ENGINEERING_DEVELOPMENT);
#endif
}

// DEBUG
static volatile bool child1Response = false;
static volatile bool child2Response = false;
static volatile int  missedMessages = 0;

/* UDS Parser for UDS response coming from children
 *
 * Function: UDS_parse_response
 * Input: 	data - pointer to the UDS message
 * 			Msg_Size - pointer to size of data
 * 			child - Child response came from
 * Return: 	none
 * Notes:
 */
void	UDS_parse_response (uint8_t * data, uint16_t *Msg_Size, WhatAmI_states child)
{
	uint16_t	ResponseServiceIdentifier;

#ifdef FLASHLOADER
	fl_message_t message;
	message.ID = FL_MESS_NO_MESS;
#endif

	ResponseServiceIdentifier = data[0];
	switch (ResponseServiceIdentifier)
	{
	// debug use tester present to kick off test task, this is used for debug
	case TesterPresent:
		break;
	case DiagnosticSessionControlRSI:
		break;
	case EcuResetRSI:
		break;
	case ClearDiagnosticInformationRSI:
		break;
	case ReadDTCInformationRSI:
		break;
	case ReadDataByIdentifierRSI:
	{
		uint16_t RoutineIdentifier = ((uint16_t)data[1]) << 8 | ((uint16_t)data[2]);
		switch(RoutineIdentifier)
		{
		case FreightlinerECUIdentificationSWPartNumber:
		{
			if(child == child1)
			{
				memcpy(SwPartNumberAggregator.Child1Version, &data[3],13);
				SwPartNumberAggregator.numberOfPositiveResponses++;
			}
			else if(child == child2)
			{
				memcpy(SwPartNumberAggregator.Child2Version, &data[3],13);
				SwPartNumberAggregator.numberOfPositiveResponses++;
			}
			if(SwPartNumberAggregator.numberOfPositiveResponses == SwPartNumberAggregator.requiredNumberOfPositiveResponses)
			{
				SwPartNumberAggregatorSendMessage();
			}
			break;
		}
		default: break;
		}
	}
	break;
	case SecurityAccessRSI: manageSecurityAccessRSI(data, Msg_Size, child); break;
	break;
	case CommunicationControlRSI:
		break;

	case WriteDataByIdentifierRSI:
	{
		uint16_t DataIdentifier = ((uint16_t)data[1]) << 8 | ((uint16_t)data[2]);
		if (DataIdentifier == WriteSWFingerPrint) {
#ifdef FLASHLOADER
			message.ID = FL_MESS_RSI_WRITE_FINGERPRINT;
#endif
		}
	}
	break;

	case RoutineControlRSI:
	{
		uint16_t RoutineIdentifier = ((uint16_t)data[2]) << 8 | ((uint16_t)data[3]);
		switch (RoutineIdentifier)
		{
#ifdef FLASHLOADER
		case RoutineEraseMemory:
			message.ID = FL_MESS_RSI_ERASE;
			//DEBUG
			if (child == child1) child1Response = true;
			if (child == child2) child2Response = true;
			break;
		case RoutineCheckRoutine: message.ID = FL_MESS_RSI_CHECK; break;
		case RoutineCheckMemory: message.ID = FL_MESS_RSI_CHECK; break;
		case RoutineCheckCompatibilityDependencies: message.ID = FL_MESS_RSI_COMPATIBILITY; break;
#endif
		default: break;
		}
	}
	break;
	case RequestDownloadRSI:
#ifdef FLASHLOADER
		message.ID = FL_MESS_RSI_REQUEST_DOWNLOAD;
#endif
		break;
	case TransferDataRSI:
#ifdef FLASHLOADER
		message.ID = FL_MESS_RSI_TRANSFER_DATA;
#endif
		break;
	case RequestTransferExitRSI:
#ifdef FLASHLOADER
		message.ID = FL_MESS_RSI_TRANSFER_EXIT;
#endif
		break;
	case TesterPresentRSI:
	{
		/*
		 * Children will send TesterPresentRSI at about 1 second intervals until it hears from parent
		 * so on first reception of TesterPresentRSI send the tester present command so child stops sending
		 */
		if (child == child1)
		{
			if (Child1Present == false)
			{
				sendTesterPresentToChild(child1);
				Child1Present = true;
			}
		}
		if (child == child2)
		{
			if (Child2Present == false)
			{
				sendTesterPresentToChild(child2);
				Child2Present = true;
			}
		}
	}
	break;
	case ControlDtcSettingRSI:
		break;
	case NegativeResponseSerivceID:
		/* negative response
		 * data[0] 0x7f
		 */
		if(data[1] == SecurityAccess)
		{
			aggregateAndSendSecurityResponse(data);
		}
#ifdef FLASHLOADER
		if (data[2])
			message.ID = FL_MESS_RSI_NEGATIVE_RESPONSE;
#endif
		break;
	default:
		break;

	}

#ifdef FLASHLOADER
	if ( message.ID != FL_MESS_NO_MESS) {
		message.child = child;
		message.p_buffer = UdsFlashProgramming_GetBufferFromPool(*Msg_Size);
		if(message.p_buffer != NULL)
		{
			memcpy(message.p_buffer->data, data, *Msg_Size);
			message.p_buffer->data_size = *Msg_Size;
			message.p_buffer->debug = message.ID;
			UdsFlashProgramming_SendMessage(&message);
		} else {
			/* buffer wasn't available */
			missedMessages++;
		}
	}
#endif
}

void manageSecurityAccessRSI(uint8_t * data, uint16_t *Msg_Size, WhatAmI_states child)
{
	/* This is either a returned seed, or it is a response about if the key we gave was correct. */
	uint8_t accessType = data[1];
	// Security Access sub-functions described in table found in 10746 section 11.2
	if(true == security_isAccessTypeRequestSeed(accessType))
	{
		SecurityAccessTypes_t securityTypeEnum = security_AccessToSecurityAccessType(accessType);
		//Is the seed 64 bits or 16 bits?
		if(securityTypeEnum == SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9)
		{
#ifdef FLASHLOADER
			/*If the generated SEED is 0's that means the system is already
			 * unlocked and a message doesn't need to be sent
			 */
			static uint8_t zeros[8] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
			if(strncmp((char *)zeros,(char *)&data[2],8) == 0)
			{
				/* Instead of sending a key to the child we will just set
				 * the aggregate messages saying that this child has
				 * been successfully unlocked.
				 */
				uint8_t tempGoodResponse[3] = {0x67, 0x06, 0x00};
				tempGoodResponse[1] = data[1]+1; //Set the access Type in the positive response
				aggregateAndSendSecurityResponse(tempGoodResponse);
			}
			else
			{
				uint32_t key = BootloaderSeedKey_GetKeyForChild(&data[2], child);
				sendKeyToChild_32(accessType, key, child);
			}
			/* No need for an ELSE here -- we should never get a SA_ECU_FLASH_MEMEORY request
			 * it should respond with a negative the moment it is requested above.
			 */
#endif
		}
		else
		{
			/*If the generated SEED is 0's that means the system is already
			 * unlocked and a message doesn't need to be sent
			 */
			static uint8_t zeros[4] = {0x00,0x00,0x00,0x00};
			if(strncmp((char *)zeros,(char *)&data[2],4) == 0)
			{
				/* Instead of sending a key to the child we will just set
				 * the aggregate messages saying that this child has
				 * been successfully unlocked.
				 */
				uint8_t tempGoodResponse[3] = {0x67, 0x01, 0x00};
				tempGoodResponse[1] = data[1]+1; //Set the access Type in the positive response
				aggregateAndSendSecurityResponse(tempGoodResponse);
			}
			else
			{
				uint16_t key = Security_GetKeyForChild(&data[2], accessType);
				sendKeyToChild_16(accessType, key, child);
			}
		}
	}
	else /* Is this a response to sending a key? */
	{
		aggregateAndSendSecurityResponse(data);
	}
}

void sendKeyToChild_32(uint8_t subFunction, uint32_t key, WhatAmI_states child)
{
	uint8_t *buf = NULL;
	IsoTpLink * childLink = NULL;

	if(child == child1) {
		childLink = &g_Can2PtoC1Link;

	} else {

		childLink = &g_Can2PtoC2Link;
	}


	buf = UDS_GetIsotpLinkSendBuf( childLink);
	buf[0]= SecurityAccess;
	buf[1]= subFunction+1; //Note the plus 1 is to say the same access level, but here is the key
	buf[2]= (uint8_t)((key&0xFF000000) >> 24);
	buf[3]= (uint8_t)((key&0x00FF0000) >> 16);
	buf[4]= (uint8_t)((key&0x0000FF00) >>  8);
	buf[5]= (uint8_t)((key&0x000000FF) >>  0);
	payload_size = 6;

	isotpSendToChild(child, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( childLink);
}

void sendKeyToChild_16(uint8_t subFunction, uint32_t key, WhatAmI_states child)
{
	uint8_t *buf = NULL;
	IsoTpLink * childLink = NULL;

	if(child == child1) {
		childLink = &g_Can2PtoC1Link;

	} else {

		childLink = &g_Can2PtoC2Link;
	}


	buf = UDS_GetIsotpLinkSendBuf( childLink);
	if ( buf != NULL ) {
		buf[0]= SecurityAccess;
		buf[1]= subFunction+1; //Note the plus 1 is to say the same access level, but here is the key
		buf[2]= (uint8_t)((key&0xFF00) >>  8);
		buf[3]= (uint8_t)((key&0x00FF) >>  0);
		payload_size = 4;

		isotp_send_ts(childLink, buf, payload_size);
		UDS_ReturnIsotpLinkSendBuf( childLink);
	}
}

void sendTesterPresentToChild(WhatAmI_states child)
{
	uint8_t *buf = NULL;
	IsoTpLink * childLink = NULL;

	if(child == child1) {
		childLink = &g_Can2PtoC1Link;

	} else {

		childLink = &g_Can2PtoC2Link;
	}


	buf = UDS_GetIsotpLinkSendBuf( childLink);
	if ( buf != NULL ) {
		buf[0]= TesterPresent;
		buf[1]= 0;
		payload_size = 2;

		isotpSendToChild(child, buf, payload_size);
		UDS_ReturnIsotpLinkSendBuf( childLink);
	}
}

void aggregateAndSendSecurityResponse(uint8_t *data)
{
	//Either we get a positive or negative response.
	if(data[0] == 0x67) /*Is positive response? */
	{
		securityAccessAgregator.numberOfPositiveResponses++;
	}
	/*We received a bad security message, we should
	 * send this bad response to the tester, via CAN1
	 */
	else
	{
		securityAccessAgregator.numberOfNegativeResponses++;
		/* Send the negative response only if this is the first negative response*/
		if(securityAccessAgregator.numberOfNegativeResponses == 1)
		{
			NegativeResponseMessage(SecurityAccess,data[2]);
		}
	}

	/*If this is the last positive response we need to send
	 * a message back to the tester.
	 */
	if(securityAccessAgregator.numberOfPositiveResponses == securityAccessAgregator.requiredNumberOfPositiveResponses)
	{
		//SEND positive response to tester over CAN 1
		PositiveResponseMessageSimple(0x67, data[1]);
	}
}

void SwPartNumberAggregatorSendMessage()
{
	bool mismatch = false; //Assume everything is good.
	if(SwPartNumberAggregator.numberOfPositiveResponses == SwPartNumberAggregator.requiredNumberOfPositiveResponses)
	{
		//Alright we have received the correct number of responses. Do the responses from the children match "main"?
		if(Child1Present == true)
		{
			if(memcmp(SwPartNumberAggregator.Child1Version, SwPartNumberAggregator.mainVersion,3) != 0)
			{
				//They do not match!
				mismatch = true;
			}
		}
		if(Child2Present == true)
		{
			if(memcmp(SwPartNumberAggregator.Child2Version, SwPartNumberAggregator.mainVersion,3) != 0)
			{
				//They do not match!
				mismatch = true;
			}
		}

		//Alright now send a message based on mismatch.
		if((mismatch == true) || (isCRCValid == false))
		{
			NegativeResponseMessageSoftwarePartNumber();
		}
		else
		{
			PositiveResponseMessageSoftwarePartNumber();
		}
	}
}


