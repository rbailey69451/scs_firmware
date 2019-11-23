/*
 * UDS_DTC.c
 *
 *  Created on: Oct 22, 2019
 *      Author: RBailey
 */

#include "UDS_DTC.h"
#include "string.h"
#include "FreeRTOS.h"
#include "flexcan_driver.h"
#include "CAN1.h"
#include "CAN2.h"
#include "ADC.h"
#include "utilities.h"
#include "ECP_MASTER_DEFS.h"
#include "canCom1.h"
#include "pins_driver.h"
#include "CANMapping.h"
#include "ConfigSettings.h"
#include "Valves.h"
#include "pwrMan1.h"
#include "timers.h"
#include "flash_driver.h"
#include "IMI_NM.h"
#include "ECP_UDS.h"
#include "SEGGER_SYSVIEW.h"
#include "isotp_link.h"

#define DTC_RECORD_COUNT 21

DTCRecord	DTCRAMRecord[DTC_RECORD_COUNT];
DTCRecord	ChronoStackRAM[8];

/*
 * 		Code
 */
void DTCUpdateINGCounter(void)
{
	uint8_t i;
	for (i=0; i<DTC_RECORD_COUNT; i++)
	{
		if (DTCRAMRecord[i].DTCStatus.values.ConfirmedDTC == true &&
				DTCRAMRecord[i].DTCStatus.values.TestFailed == false)
			{
				DTCRAMRecord[i].IgnitionCycleCounter++;
			}
	}
	for (i=0; i<=7; i++)
	{
		if (ChronoStackRAM[i].DTCStatus.values.ConfirmedDTC == true &&
				ChronoStackRAM[i].DTCStatus.values.TestFailed == false)
			{
			ChronoStackRAM[i].IgnitionCycleCounter++;
			}
	}
}

void DTC_ClearDiagnosticInformation(const uint8_t payload[], uint16_t size)
{
	bool match = false;
	bool room = false;
	uint8_t i;
	uint8_t	MatchNumber=10;
	uint8_t	RoomNumber=0;
	uint8_t 	DTCHighByte = payload[1];
	uint8_t 	DTCMiddleByte = payload[2];
	uint8_t 	DTCLowByte = payload[3];

	if ((DTCHighByte == 0x0ff) && (DTCMiddleByte == 0x0ff) && (DTCLowByte == 0x0ff))
	{
		memset(ChronoStackRAM,0,sizeof (ChronoStackRAM));
		for (i=0; i<DTC_RECORD_COUNT; i++)
		{
			DTCRAMRecord[i].DTCStatus.data_reg = 0;
			DTCRAMRecord[i].EnhancedDTCInformation.data_reg=0;
			DTCRAMRecord[i].FrequencyCounter = 0;
			DTCRAMRecord[i].IgnitionCycleCounter = 0;
			DTCRAMRecord[i].MostRecentOdometerValue = 0;
			DTCRAMRecord[i].OriginalOdometerValue=0;
		}
	} else
	{
/*
* check for existing DTC in stack and delete record
*/
	for (i=0; i<=7; i++)
		{
			if (ChronoStackRAM[i].DTCLowByte == DTCLowByte &&
				ChronoStackRAM[i].DTCMiddleByte == DTCMiddleByte &&
				ChronoStackRAM[i].DTCHighByte == DTCHighByte )
				{
					match = true;
					MatchNumber = i;
				}
			if (ChronoStackRAM[i].DTCLowByte == 0 &&
				ChronoStackRAM[i].DTCMiddleByte == 0 &&
				ChronoStackRAM[i].DTCHighByte == 0 &&
				room == false)
				{
					room = true;
					RoomNumber = i;
				}
		}
	if (match == true && room == true)
		{
			for (i=MatchNumber; i<=RoomNumber; i++)
			{
				ChronoStackRAM[i]=ChronoStackRAM[i+1];
			}
			DTCRAMRecord[RoomNumber].DTCHighByte =0;
			DTCRAMRecord[RoomNumber].DTCLowByte =0;
			DTCRAMRecord[RoomNumber].DTCMiddleByte =0;
			DTCRAMRecord[RoomNumber].DTCStatus.data_reg = 0;
			DTCRAMRecord[RoomNumber].EnhancedDTCInformation.data_reg=0;
			DTCRAMRecord[RoomNumber].FrequencyCounter = 0;
			DTCRAMRecord[RoomNumber].IgnitionCycleCounter = 0;
			DTCRAMRecord[RoomNumber].MostRecentOdometerValue = 0;
			DTCRAMRecord[RoomNumber].OriginalOdometerValue=0;
		}
		DTCRAMRecord[7].DTCHighByte =0;
		DTCRAMRecord[7].DTCLowByte =0;
		DTCRAMRecord[7].DTCMiddleByte =0;
		DTCRAMRecord[7].DTCStatus.data_reg = 0;
		DTCRAMRecord[7].EnhancedDTCInformation.data_reg=0;
		DTCRAMRecord[7].FrequencyCounter = 0;
		DTCRAMRecord[7].IgnitionCycleCounter = 0;
		DTCRAMRecord[7].MostRecentOdometerValue = 0;
		DTCRAMRecord[7].OriginalOdometerValue=0;
	}

	PositiveResponseMessageSuperSimple();
}

void DTC_ReadDTCInformation(const uint8_t data[], uint16_t size)
{

	uint8_t 	DTCHighByte,DTCMiddleByte,DTCLowByte;
	uint8_t i;
	uint16_t	DTC_count = 0;

	switch (data[1])
	{
		case DTCReportNumberOfDTCByStatusMask:
			for (i=0; i<DTC_RECORD_COUNT; i++)
			{
				if ((DTCRAMRecord[i].DTCStatus.data_reg & data[2]) != 0)
						{
							DTC_count++;
						}
			}
			PositiveResponseMessageReportNumberOfDTCByStatusMask(data[2], DTC_count);
			break;
		case DTCReportDTCByStatusMask:
			for (i=0; i<DTC_RECORD_COUNT; i++)
			{
				if ((DTCRAMRecord[i].DTCStatus.data_reg & data[2]) != 0)
					{
						DTCRAMReportRecord[DTC_count].DTCHighByte = DTCRAMRecord[i].DTCHighByte;
						DTCRAMReportRecord[DTC_count].DTCLowByte = DTCRAMRecord[i].DTCLowByte;
						DTCRAMReportRecord[DTC_count].DTCMiddleByte = DTCRAMRecord[i].DTCMiddleByte;
						DTCRAMReportRecord[DTC_count].DTCStatus.data_reg = DTCRAMRecord[i].DTCStatus.data_reg;
						DTC_count++;
					}
			}
			PositiveResponseMessageReportDTCbyStatus(data[2], DTC_count, (uint8_t*) DTCRAMReportRecord);
			break;
		case DTCReportDTCExtendedDataRecordByDTCNumber:
			DTCHighByte = data[2];
			DTCMiddleByte = data[3];
			DTCLowByte = data[4];
			for (i=0; i<=7; i++)
				{
					if (ChronoStackRAM[i].DTCLowByte == DTCLowByte &&
						ChronoStackRAM[i].DTCMiddleByte == DTCMiddleByte &&
						ChronoStackRAM[i].DTCHighByte == DTCHighByte )
						{
							break;
						}
				}
			PositiveResponseMessageReportExtendedDataRecordByDTCNumber(&ChronoStackRAM[i].DTCHighByte);
			break;
		case DTCReportSupportedDTCs:
			for (i=0; i<DTC_RECORD_COUNT; i++)
			{
				DTCRAMReportRecord[DTC_count].DTCHighByte = DTCRAMRecord[i].DTCHighByte;
				DTCRAMReportRecord[DTC_count].DTCLowByte = DTCRAMRecord[i].DTCLowByte;
				DTCRAMReportRecord[DTC_count].DTCMiddleByte = DTCRAMRecord[i].DTCMiddleByte;
				DTCRAMReportRecord[DTC_count].DTCStatus.data_reg = DTCRAMRecord[i].DTCStatus.data_reg;
				DTC_count++;
			}
			PositiveResponseMessageReportDTCbyStatus(data[2], DTC_count, (uint8_t*) DTCRAMReportRecord);
			break;
		default:
			DTCReadNegativeResponseMessage();
			break;
	} //End Switch data[1]

}


void AddToChronoStackRAM(int8_t DTCRecordNum)
{
		bool match = false;
		bool room = false;
		uint8_t i;
		uint8_t	MatchNumber=10;
		uint8_t	RoomNumber=0;
/*
 * check for existing DTC in stack and room in the stack
 */
		for (i=0; i<=7; i++)
		{
			if (ChronoStackRAM[i].DTCLowByte == DTCRAMRecord[DTCRecordNum].DTCLowByte &&
				ChronoStackRAM[i].DTCMiddleByte == DTCRAMRecord[DTCRecordNum].DTCMiddleByte &&
				ChronoStackRAM[i].DTCHighByte == DTCRAMRecord[DTCRecordNum].DTCHighByte )
				{
					match = true;
					MatchNumber = i;
				}
			if (ChronoStackRAM[i].DTCLowByte == 0 &&
				ChronoStackRAM[i].DTCMiddleByte == 0 &&
				ChronoStackRAM[i].DTCHighByte == 0 &&
				room == false)
				{
					room = true;
					RoomNumber = i;
				}
			}
		if (room == true && match == false)	//there is room in the stack and not a duplicate
		{
/*
 * Move everyone down one and insert new DTC record
 */
			for (i=RoomNumber; i>=1; i--)
			{
				ChronoStackRAM[i] = ChronoStackRAM[i-1];
			}
			ChronoStackRAM[0] = DTCRAMRecord[DTCRecordNum];
		}
		if (match == true)	//we have a match....time to update
		{
/*
 * Move everyone down one to overwrite existing DTC and then add updated DTC to the top
 */
			for (i=MatchNumber; i>=0 ; i--)
			{
				ChronoStackRAM[i] = ChronoStackRAM[i-1];
			}
			ChronoStackRAM[0] = DTCRAMRecord[DTCRecordNum];
		}
}


void boardTestStatus(bool pass)
{
	WhoAmI = utillities_GetEcpBankId();
	if (WhoAmI == child1)
	{
		CAN2_SendParentFromChild1DTC1Message(pass);
	}
	else if (WhoAmI == child2)
	{
		CAN2_SendParentFromChild2DTC1Message(pass);
	}
	else
	{
		if (DTCRAMRecord[0].DTCStatus.values.TestFailed == 0 && ((uint8_t) !pass) == 1 && DTCRAMRecord[0].FrequencyCounter == 0)
		{
			DTCRAMRecord[0].OriginalOdometerValue=dtc_odometer;
			DTCRAMRecord[0].MostRecentOdometerValue=dtc_odometer;
		}

		if (DTCRAMRecord[0].DTCStatus.values.TestFailed == 0 && ((uint8_t) !pass) == 1)
		{
			DTCRAMRecord[0].FrequencyCounter++;
			DTCRAMRecord[0].MostRecentOdometerValue=dtc_odometer;
		}
		DTCRAMRecord[0].DTCStatus.values.TestFailed = (uint8_t) !pass;
		DTCRAMRecord[0].DTCStatus.values.TestFailedThisOperationCycle = DTCRAMRecord[0].DTCStatus.values.TestFailedThisOperationCycle | (uint8_t) !pass;
		DTCRAMRecord[0].DTCStatus.values.ConfirmedDTC = DTCRAMRecord[0].DTCStatus.values.ConfirmedDTC | (uint8_t) !pass;
		DTCRAMRecord[0].DTCStatus.values.TestNotCompletedSinceLastClear = 0;
		DTCRAMRecord[0].DTCStatus.values.TestFailedSinceLastClear = DTCRAMRecord[0].DTCStatus.values.TestFailedSinceLastClear | (uint8_t) !pass;
		DTCRAMRecord[0].DTCStatus.values.TestNotCompletedThisOperationCycle = 0;
		DTCRAMRecord[0].EnhancedDTCInformation.values.ExternalTesterPresentFlag = TesterPresentStat;
		if (DTCRAMRecord[0].DTCStatus.values.TestFailed != !pass)
		{
			DTCRAMRecord[0].DTCStatus.values.TestFailed = (uint8_t) !pass;
			AddToChronoStackRAM(0);
		}
	}
}

void boardTestStatusChild(WhatAmI_states WhoAmI, bool pass)
{
	if(WhoAmI == child1)
	{
		if (DTCRAMRecord[1].DTCStatus.values.TestFailed == 0 && ((uint8_t) !pass) == 1 && DTCRAMRecord[1].FrequencyCounter == 0)
		{
			DTCRAMRecord[1].OriginalOdometerValue=dtc_odometer;
			DTCRAMRecord[1].MostRecentOdometerValue=dtc_odometer;
		}

		if (DTCRAMRecord[1].DTCStatus.values.TestFailed == 0 && ((uint8_t) !pass) == 1)
		{
			DTCRAMRecord[1].FrequencyCounter++;
			DTCRAMRecord[1].MostRecentOdometerValue=dtc_odometer;
		}
		DTCRAMRecord[1].DTCStatus.values.TestFailed = (uint8_t) !pass;
		DTCRAMRecord[1].DTCStatus.values.TestFailed = DTCRAMRecord[0].DTCStatus.values.TestFailed | (uint8_t) !pass;
		DTCRAMRecord[1].DTCStatus.values.ConfirmedDTC = DTCRAMRecord[0].DTCStatus.values.ConfirmedDTC | (uint8_t) !pass;
		DTCRAMRecord[1].DTCStatus.values.TestNotCompletedSinceLastClear = 0;
		DTCRAMRecord[1].DTCStatus.values.TestFailedSinceLastClear = DTCRAMRecord[0].DTCStatus.values.TestFailedSinceLastClear | (uint8_t) !pass;
		DTCRAMRecord[1].DTCStatus.values.TestNotCompletedThisOperationCycle = 0;
		DTCRAMRecord[1].EnhancedDTCInformation.values.ExternalTesterPresentFlag = TesterPresentStat;
		if (DTCRAMRecord[1].DTCStatus.values.TestFailed != !pass)
		{
			DTCRAMRecord[1].DTCStatus.values.TestFailed = (uint8_t) !pass;
			AddToChronoStackRAM(1);
		}
	}
	else
	{
		if (DTCRAMRecord[2].DTCStatus.values.TestFailed == 0 && ((uint8_t) !pass) == 1 && DTCRAMRecord[2].FrequencyCounter == 0)
		{
			DTCRAMRecord[2].OriginalOdometerValue=dtc_odometer;
			DTCRAMRecord[2].MostRecentOdometerValue=dtc_odometer;
		}

		if (DTCRAMRecord[2].DTCStatus.values.TestFailed == 0 && ((uint8_t) !pass) == 1)
		{
			DTCRAMRecord[2].FrequencyCounter++;
			DTCRAMRecord[2].MostRecentOdometerValue=dtc_odometer;
		}
		DTCRAMRecord[2].DTCStatus.values.TestFailed = (uint8_t) !pass;
		DTCRAMRecord[2].DTCStatus.values.TestFailed = DTCRAMRecord[0].DTCStatus.values.TestFailed | (uint8_t) !pass;
		DTCRAMRecord[2].DTCStatus.values.ConfirmedDTC = DTCRAMRecord[0].DTCStatus.values.ConfirmedDTC | (uint8_t) !pass;
		DTCRAMRecord[2].DTCStatus.values.TestNotCompletedSinceLastClear = 0;
		DTCRAMRecord[2].DTCStatus.values.TestFailedSinceLastClear = DTCRAMRecord[0].DTCStatus.values.TestFailedSinceLastClear | (uint8_t) !pass;
		DTCRAMRecord[2].DTCStatus.values.TestNotCompletedThisOperationCycle = 0;
		DTCRAMRecord[2].EnhancedDTCInformation.values.ExternalTesterPresentFlag = TesterPresentStat;
		if (DTCRAMRecord[2].DTCStatus.values.TestFailed != !pass)
		{
			DTCRAMRecord[2].DTCStatus.values.TestFailed = (uint8_t) !pass;
			AddToChronoStackRAM(2);
		}
	}
}

// pass = 1 = valve passed the test
// pass = 0 = valve failed the test
void valveTestStatus(bool pass, uint8_t valve)
{
	uint8_t	record;
	uint32_t ValveDTC;
	WhoAmI = utillities_GetEcpBankId();
	uint8_t solenoidMap[SOLENOID_MAP_SIZE];
	ConfigSettings_GetSolenoidMap(solenoidMap);
	if (WhoAmI == child1)
	{
		CAN2_SendParentFromChild1DTCMessage(pass, valve);
	}
	else if (WhoAmI == child2)
	{
		CAN2_SendParentFromChild2DTCMessage(pass, valve);
	}
	else
	{
		if (solenoidMap[valve] != NONE)
		{
			ValveDTC = ValveDTCMapping[valve];
			record = Get_Valve_Record(ValveDTC);
			if (record <21)
			{
				if (DTCRAMRecord[record].DTCStatus.values.TestFailed == 0 && ((uint8_t) !pass) == 1 && DTCRAMRecord[record].FrequencyCounter == 0)
				{
					DTCRAMRecord[record].OriginalOdometerValue=dtc_odometer;
					DTCRAMRecord[record].MostRecentOdometerValue=dtc_odometer;
				}

				if (DTCRAMRecord[record].DTCStatus.values.TestFailed == 0 && ((uint8_t) !pass) == 1)
				{
					DTCRAMRecord[record].FrequencyCounter++;
					DTCRAMRecord[record].MostRecentOdometerValue=dtc_odometer;
				}

				DTCRAMRecord[record].DTCStatus.values.TestFailedThisOperationCycle = DTCRAMRecord[0].DTCStatus.values.TestFailedThisOperationCycle | (uint8_t) !pass;
				DTCRAMRecord[record].DTCStatus.values.ConfirmedDTC = DTCRAMRecord[0].DTCStatus.values.ConfirmedDTC | (uint8_t) !pass;
				DTCRAMRecord[record].DTCStatus.values.TestNotCompletedSinceLastClear = 0;
				DTCRAMRecord[record].DTCStatus.values.TestFailedSinceLastClear = DTCRAMRecord[0].DTCStatus.values.TestFailedSinceLastClear | (uint8_t) !pass;
				DTCRAMRecord[record].DTCStatus.values.TestNotCompletedThisOperationCycle = 0;
				DTCRAMRecord[record].EnhancedDTCInformation.values.ExternalTesterPresentFlag = TesterPresentStat;

				if (DTCRAMRecord[record].DTCStatus.values.TestFailed != !pass)
				{
					DTCRAMRecord[record].DTCStatus.values.TestFailed = (uint8_t) !pass;
					AddToChronoStackRAM(record);
				}
			}
		}

	}

}

uint8_t	Get_Valve_Record(uint32_t ValveDTC)
{
   uint8_t i;
   for (i=0; i<=20; i++)
   {
	if (DTCRAMRecord[i].DTCLowByte == (uint8_t)ValveDTC &&
		DTCRAMRecord[i].DTCMiddleByte == (uint8_t)(ValveDTC>>8) &&
		DTCRAMRecord[i].DTCHighByte == (uint8_t)(ValveDTC>>16))
	{
		break;
	}
   }
   return i;
}

void UDS_DTC_Init()
{
	/*--Variables initialivation--*/
	ValveDTCMapping[0] = Solenoid1Fault;
	ValveDTCMapping[1] = Solenoid2Fault;
	ValveDTCMapping[2] = Solenoid3Fault;
	ValveDTCMapping[3] = Solenoid4Fault;
	ValveDTCMapping[4] = Solenoid5Fault;
	ValveDTCMapping[5] = Solenoid6Fault;
	ValveDTCMapping[6] = Solenoid7Fault;
	ValveDTCMapping[7] = Solenoid8Fault;
	ValveDTCMapping[8] = Solenoid9Fault;
	ValveDTCMapping[9] = Solenoid10Fault;
	ValveDTCMapping[10] = Solenoid11Fault;
	ValveDTCMapping[11] = Solenoid12Fault;
	ValveDTCMapping[12] = Solenoid13Fault;
	ValveDTCMapping[13] = Solenoid14Fault;
	ValveDTCMapping[14] = Solenoid15Fault;
	ValveDTCMapping[15] = Solenoid16Fault;
	ValveDTCMapping[16] = Solenoid17Fault;
	ValveDTCMapping[17] = Solenoid18Fault;

	ECPDTCMapping[0] = ECP1Fault;
	ECPDTCMapping[1] = ECP2Fault;
	ECPDTCMapping[2] = ECP3Fault;

	DTCRAMRecord[0].DTCLowByte= (uint8_t)ECP1Fault;
	DTCRAMRecord[0].DTCMiddleByte= (uint8_t)(ECP1Fault>>8);
	DTCRAMRecord[0].DTCHighByte= (uint8_t)(ECP1Fault>>16);

	DTCRAMRecord[1].DTCLowByte= (uint8_t)ECP2Fault;
	DTCRAMRecord[1].DTCMiddleByte= (uint8_t)(ECP2Fault>>8);
	DTCRAMRecord[1].DTCHighByte= (uint8_t)(ECP2Fault>>16);

	DTCRAMRecord[2].DTCLowByte= (uint8_t)ECP3Fault;
	DTCRAMRecord[2].DTCMiddleByte= (uint8_t)(ECP3Fault>>8);
	DTCRAMRecord[2].DTCHighByte= (uint8_t)(ECP3Fault>>16);

	DTCRAMRecord[3].DTCLowByte= (uint8_t)Solenoid1Fault;
	DTCRAMRecord[3].DTCMiddleByte= (uint8_t)(Solenoid1Fault>>8);
	DTCRAMRecord[3].DTCHighByte= (uint8_t)(Solenoid1Fault>>16);

	DTCRAMRecord[4].DTCLowByte= (uint8_t)Solenoid2Fault;
	DTCRAMRecord[4].DTCMiddleByte= (uint8_t)(Solenoid2Fault>>8);
	DTCRAMRecord[4].DTCHighByte= (uint8_t)(Solenoid2Fault>>16);

	DTCRAMRecord[5].DTCLowByte= (uint8_t)Solenoid3Fault;
	DTCRAMRecord[5].DTCMiddleByte= (uint8_t)(Solenoid3Fault>>8);
	DTCRAMRecord[5].DTCHighByte= (uint8_t)(Solenoid3Fault>>16);

	DTCRAMRecord[6].DTCLowByte= (uint8_t)Solenoid4Fault;
	DTCRAMRecord[6].DTCMiddleByte= (uint8_t)(Solenoid4Fault>>8);
	DTCRAMRecord[6].DTCHighByte= (uint8_t)(Solenoid4Fault>>16);

	DTCRAMRecord[7].DTCLowByte= (uint8_t)Solenoid5Fault;
	DTCRAMRecord[7].DTCMiddleByte= (uint8_t)(Solenoid5Fault>>8);
	DTCRAMRecord[7].DTCHighByte= (uint8_t)(Solenoid5Fault>>16);

	DTCRAMRecord[8].DTCLowByte= (uint8_t)Solenoid6Fault;
	DTCRAMRecord[8].DTCMiddleByte= (uint8_t)(Solenoid6Fault>>8);
	DTCRAMRecord[8].DTCHighByte= (uint8_t)(Solenoid6Fault>>16);

	DTCRAMRecord[9].DTCLowByte= (uint8_t)Solenoid7Fault;
	DTCRAMRecord[9].DTCMiddleByte= (uint8_t)(Solenoid7Fault>>8);
	DTCRAMRecord[9].DTCHighByte= (uint8_t)(Solenoid7Fault>>16);

	DTCRAMRecord[10].DTCLowByte= (uint8_t)Solenoid8Fault;
	DTCRAMRecord[10].DTCMiddleByte= (uint8_t)(Solenoid8Fault>>8);
	DTCRAMRecord[10].DTCHighByte= (uint8_t)(Solenoid8Fault>>16);

	DTCRAMRecord[11].DTCLowByte= (uint8_t)Solenoid9Fault;
	DTCRAMRecord[11].DTCMiddleByte= (uint8_t)(Solenoid9Fault>>8);
	DTCRAMRecord[11].DTCHighByte= (uint8_t)(Solenoid9Fault>>16);

	DTCRAMRecord[12].DTCLowByte= (uint8_t)Solenoid10Fault;
	DTCRAMRecord[12].DTCMiddleByte= (uint8_t)(Solenoid10Fault>>8);
	DTCRAMRecord[12].DTCHighByte= (uint8_t)(Solenoid10Fault>>16);

	DTCRAMRecord[13].DTCLowByte= (uint8_t)Solenoid11Fault;
	DTCRAMRecord[13].DTCMiddleByte= (uint8_t)(Solenoid11Fault>>8);
	DTCRAMRecord[13].DTCHighByte= (uint8_t)(Solenoid11Fault>>16);

	DTCRAMRecord[14].DTCLowByte= (uint8_t)Solenoid12Fault;
	DTCRAMRecord[14].DTCMiddleByte= (uint8_t)(Solenoid12Fault>>8);
	DTCRAMRecord[14].DTCHighByte= (uint8_t)(Solenoid12Fault>>16);

	DTCRAMRecord[15].DTCLowByte= (uint8_t)Solenoid13Fault;
	DTCRAMRecord[15].DTCMiddleByte= (uint8_t)(Solenoid13Fault>>8);
	DTCRAMRecord[15].DTCHighByte= (uint8_t)(Solenoid13Fault>>16);

	DTCRAMRecord[16].DTCLowByte= (uint8_t)Solenoid14Fault;
	DTCRAMRecord[16].DTCMiddleByte= (uint8_t)(Solenoid14Fault>>8);
	DTCRAMRecord[16].DTCHighByte= (uint8_t)(Solenoid14Fault>>16);

	DTCRAMRecord[17].DTCLowByte= (uint8_t)Solenoid15Fault;
	DTCRAMRecord[17].DTCMiddleByte= (uint8_t)(Solenoid15Fault>>8);
	DTCRAMRecord[17].DTCHighByte= (uint8_t)(Solenoid15Fault>>16);

	DTCRAMRecord[18].DTCLowByte= (uint8_t)Solenoid16Fault;
	DTCRAMRecord[18].DTCMiddleByte= (uint8_t)(Solenoid16Fault>>8);
	DTCRAMRecord[18].DTCHighByte= (uint8_t)(Solenoid16Fault>>16);

	DTCRAMRecord[19].DTCLowByte= (uint8_t)Solenoid17Fault;
	DTCRAMRecord[19].DTCMiddleByte= (uint8_t)(Solenoid17Fault>>8);
	DTCRAMRecord[19].DTCHighByte= (uint8_t)(Solenoid17Fault>>16);

	DTCRAMRecord[20].DTCLowByte= (uint8_t)Solenoid18Fault;
	DTCRAMRecord[20].DTCMiddleByte= (uint8_t)(Solenoid18Fault>>8);
	DTCRAMRecord[20].DTCHighByte= (uint8_t)(Solenoid18Fault>>16);
}
