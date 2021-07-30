/*
 * J1938_DTC.c
 *
 *  Created on: Oct 22, 2020
 *      Author: RBailey
 */

#include "J1939_DTC.h"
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

#define DTC_RECORD_COUNT 20
#define ValveOffsetInDataRecord 7

DTCRecord	DTCRAMRecordj1939[DTC_RECORD_COUNT];
uint8_t		ValveMap[6];

/*
 * 		Code
 */
void DTCUpdateINGCounter(void)
{
	uint8_t i;
	for (i=0; i<DTC_RECORD_COUNT; i++)
	{
		if (DTCRAMRecordj1939[i].j1939DTCStatus.values.ConfirmedDTC == true &&
				DTCRAMRecordj1939[i].j1939DTCStatus.values.TestFailed == false)
			{
			DTCRAMRecordj1939[i].IgnitionCycleCounter++;
			}
	}
}

void DTC_ClearDiagnosticInformation(const uint8_t payload[], uint16_t size)
{
	bool match = false;
	bool room = false;
	uint8_t i;


		for (i=0; i<DTC_RECORD_COUNT; i++)
		{
			DTCRAMRecordj1939[i].j1939DTCRecord.values.CM = 1;
			DTCRAMRecordj1939[i].j1939DTCRecord.values.OccurrenceCount=0;
		}

//	PositiveResponseMessageSuperSimple();
}

void DTC_ReadDTCInformation(const uint8_t data[], uint16_t size)
{

	uint8_t 	DTCHighByte,DTCMiddleByte,DTCLowByte;
	uint8_t i;
	uint16_t	DTC_count = 0;


}


/*
void boardTestStatus(bool pass)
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
*/

// pass = 1 = valve passed the test
// pass = 0 = valve failed the test
void valveTestStatus(bool pass, uint8_t valve, uint8_t TestType)
{
	uint8_t	record;

	if (ValveMap[valve] != NONE)
	{
		record = ValveOffsetInDataRecord+valve*2+TestType;
		if (record <21)
		{
			if (DTCRAMRecordj1939[record].j1939DTCStatus.values.TestFailed == 0 && ((uint8_t) !pass) == 1)
			{
				DTCRAMRecordj1939[record].j1939DTCStatus.values.TestFailed = 1;
				DTCRAMRecordj1939[record].j1939DTCRecord.values.OccurrenceCount++;
				DTCRAMRecordj1939[record].j1939DTCStatus.values.IgnCount =0;
				DTCRAMRecordj1939[record].j1939DTCStatus.values.TestHasFailed =0;
			}

			if (DTCRAMRecordj1939[record].j1939DTCStatus.values.TestFailed == pass)  //not failed
			{
				DTCRAMRecordj1939[record].j1939DTCStatus.values.TestFailed = 0;
				DTCRAMRecordj1939[record].j1939DTCStatus.values.IgnCount =0;
				DTCRAMRecordj1939[record].j1939DTCStatus.values.TestHasFailed = 1;
			}
		}
	}

}

void PowerLowsetdtc()
{
	uint8_t	record;

	if (DTCRAMRecordj1939[2].j1939DTCStatus.values.TestFailed == 0)
	{
		DTCRAMRecordj1939[2].j1939DTCRecord.values.OccurrenceCount++;
		DTCRAMRecordj1939[2].j1939DTCStatus.values.IgnCount =0;
	}

	DTCRAMRecordj1939[2].j1939DTCStatus.values.TestFailed =1;
	DTCRAMRecordj1939[2].j1939DTCStatus.values.IgnCount =0;
	DTCRAMRecordj1939[2].j1939DTCStatus.values.TestHasFailed = 0;
}

void PowerLowcleardtc()
{
	uint8_t	record;

	if (DTCRAMRecordj1939[2].j1939DTCStatus.values.TestFailed ==1)
	{
		DTCRAMRecordj1939[2].j1939DTCStatus.values.TestFailed =0;
		DTCRAMRecordj1939[2].j1939DTCStatus.values.TestHasFailed = 1;
	}


}

void PowerHighsetdtc()
{
	uint8_t	record;

	if (DTCRAMRecordj1939[1].j1939DTCStatus.values.TestFailed == 0)
	{
		DTCRAMRecordj1939[1].j1939DTCRecord.values.OccurrenceCount++;
		DTCRAMRecordj1939[1].j1939DTCStatus.values.IgnCount =0;
	}

	DTCRAMRecordj1939[1].j1939DTCStatus.values.TestFailed =1;
	DTCRAMRecordj1939[1].j1939DTCStatus.values.TestHasFailed = 0;
	DTCRAMRecordj1939[1].j1939DTCStatus.values.IgnCount =0;
}

void PowerHighcleardtc()
{
	uint8_t	record;

	if (DTCRAMRecordj1939[1].j1939DTCStatus.values.TestFailed == 1)
	{
		DTCRAMRecordj1939[1].j1939DTCStatus.values.TestFailed =0;
		DTCRAMRecordj1939[1].j1939DTCStatus.values.TestHasFailed = 1;
	}

}

void VSMsetdtc()
{
	uint8_t	record;

	if (DTCRAMRecordj1939[0].j1939DTCStatus.values.TestFailed == 0)
	{
		DTCRAMRecordj1939[0].j1939DTCRecord.values.OccurrenceCount++;
	}

	DTCRAMRecordj1939[0].j1939DTCStatus.values.TestFailed =1;
	DTCRAMRecordj1939[0].j1939DTCStatus.values.TestHasFailed = 0;
	DTCRAMRecordj1939[0].j1939DTCStatus.values.IgnCount =0;
}

void VSMcleardtc()
{
	uint8_t	record;

	if (DTCRAMRecordj1939[0].j1939DTCStatus.values.TestFailed == 1)
	{
		DTCRAMRecordj1939[0].j1939DTCStatus.values.TestFailed =0;
		DTCRAMRecordj1939[0].j1939DTCStatus.values.TestHasFailed = 1;
	}

}

void bcmsetdtc()
{
	uint8_t	record;

	if (DTCRAMRecordj1939[5].j1939DTCStatus.values.TestFailed == 0)
	{
		DTCRAMRecordj1939[5].j1939DTCRecord.values.OccurrenceCount++;
	}

	DTCRAMRecordj1939[5].j1939DTCStatus.values.TestFailed =1;
	DTCRAMRecordj1939[5].j1939DTCStatus.values.TestHasFailed = 0;
	DTCRAMRecordj1939[5].j1939DTCStatus.values.IgnCount =0;
}

void bcmcleardtc()
{
	uint8_t	record;

	if (DTCRAMRecordj1939[5].j1939DTCStatus.values.TestFailed == 1)
	{
		DTCRAMRecordj1939[5].j1939DTCStatus.values.TestFailed =0;
		DTCRAMRecordj1939[5].j1939DTCStatus.values.TestHasFailed = 1;
	}

}

void ecmsetdtc()
{
	uint8_t	record;

	if (DTCRAMRecordj1939[4].j1939DTCStatus.values.TestFailed == 0)
	{
		DTCRAMRecordj1939[4].j1939DTCRecord.values.OccurrenceCount++;
	}

	DTCRAMRecordj1939[4].j1939DTCStatus.values.TestFailed =1;
	DTCRAMRecordj1939[4].j1939DTCStatus.values.TestHasFailed = 0;
	DTCRAMRecordj1939[4].j1939DTCStatus.values.IgnCount =0;
}

void ecmcleardtc()
{
	uint8_t	record;
	if (DTCRAMRecordj1939[4].j1939DTCStatus.values.TestFailed == 1)
	{
		DTCRAMRecordj1939[4].j1939DTCStatus.values.TestFailed =0;
		DTCRAMRecordj1939[4].j1939DTCStatus.values.TestHasFailed = 1;
	}
}

// pressure reading DTC set and clear
void PressureStatusMessageNotReceivedsetdtc()
{
	uint8_t	record;

	if (DTCRAMRecordj1939[19].j1939DTCStatus.values.TestFailed == 0)
	{
		DTCRAMRecordj1939[19].j1939DTCRecord.values.OccurrenceCount++;
	}

	DTCRAMRecordj1939[19].j1939DTCStatus.values.TestFailed =1;
	DTCRAMRecordj1939[19].j1939DTCStatus.values.TestHasFailed = 0;
	DTCRAMRecordj1939[19].j1939DTCStatus.values.IgnCount =0;
}

void PressureStatusMessageNotReceivedcleardtc()
{
	uint8_t	record;
	if (DTCRAMRecordj1939[19].j1939DTCStatus.values.TestFailed == 1)
	{
		DTCRAMRecordj1939[19].j1939DTCStatus.values.TestFailed =0;
		DTCRAMRecordj1939[19].j1939DTCStatus.values.TestHasFailed = 1;
	}
}

void VehicleUsageCycle()
{
	uint8_t	i;
	for (i=0; i<DTC_RECORD_COUNT; i++)
	{
		if (DTCRAMRecordj1939[i].j1939DTCStatus.values.TestHasFailed == 1)
		{
			if ((DTCRAMRecordj1939[i].j1939DTCStatus.values.TestHasFailed == 1) &&
					DTCRAMRecordj1939[i].j1939DTCStatus.values.TestFailed != 1)
			{
				DTCRAMRecordj1939[i].j1939DTCStatus.values.IgnCount++;
				if (DTCRAMRecordj1939[i].j1939DTCStatus.values.IgnCount == 20)
				{
					DTCRAMRecordj1939[i].j1939DTCStatus.values.TestHasFailed = 0;
					DTCRAMRecordj1939[i].j1939DTCRecord.values.OccurrenceCount =0;
					DTCRAMRecordj1939[i].j1939DTCStatus.values.IgnCount =0;
				}
			}
		}
	}
}


void	GetActiveFaults(uint8_t* msgDTC, uint8_t *MesLen)
{
	uint8_t	MsgIndex=0,i;
	*MesLen=2;
	msgDTC[0] = 0xc0;
	msgDTC[1] = 0xc0;
	msgDTC[2] = 0x0;
	msgDTC[3] = 0x0;
	msgDTC[4] = 0x0;
	msgDTC[5] = 0x0;
	for (i=0; i<DTC_RECORD_COUNT; i++)
	{
		if (DTCRAMRecordj1939[i].j1939DTCStatus.values.TestFailed == 1)
		{
			msgDTC[*MesLen ] = DTCRAMRecordj1939[i].j1939DTCRecord.values.SPNLSB;
			msgDTC[*MesLen +1] = DTCRAMRecordj1939[i].j1939DTCRecord.values.SPNMID;
			msgDTC[*MesLen +2] = ((DTCRAMRecordj1939[i].j1939DTCRecord.values.SPNMSB << 0x05) & 0x0E0) |
					(DTCRAMRecordj1939[i].j1939DTCRecord.values.FMI) & 0x1f;
			msgDTC[*MesLen +3] = DTCRAMRecordj1939[i].j1939DTCRecord.values.OccurrenceCount & 0x7f;
			*MesLen=*MesLen+4;
		}
	}
}

void	GetInActiveFaults(uint8_t* msgDTC, uint8_t *MesLen)
{
	uint8_t	MsgIndex=0,i;
	*MesLen=2;
	msgDTC[0] = 0xc0;
	msgDTC[1] = 0xc0;
	msgDTC[2] = 0x0;
	msgDTC[3] = 0x0;
	msgDTC[4] = 0x0;
	msgDTC[5] = 0x0;
	for (i=0; i<DTC_RECORD_COUNT; i++)
	{
		if (DTCRAMRecordj1939[i].j1939DTCStatus.values.TestHasFailed == 1)
		{
			msgDTC[*MesLen ] = DTCRAMRecordj1939[i].j1939DTCRecord.values.SPNLSB;
			msgDTC[*MesLen +1] = DTCRAMRecordj1939[i].j1939DTCRecord.values.SPNMID;
			msgDTC[*MesLen +2] = ((DTCRAMRecordj1939[i].j1939DTCRecord.values.SPNMSB << 0x05) & 0x0E0) |
					(DTCRAMRecordj1939[i].j1939DTCRecord.values.FMI) & 0x1f;
			msgDTC[*MesLen +3] = DTCRAMRecordj1939[i].j1939DTCRecord.values.OccurrenceCount & 0x7f ;
			*MesLen=*MesLen+4;
		}
	}
}

void ClearPreviouslyActiveDTCs()
{
	uint8_t	i;
	for (i=0; i<DTC_RECORD_COUNT; i++)
	{
		if (DTCRAMRecordj1939[i].j1939DTCStatus.values.TestHasFailed == 1)
		{
			 DTCRAMRecordj1939[i].j1939DTCStatus.values.TestHasFailed = 0;
			 DTCRAMRecordj1939[i].j1939DTCRecord.values.OccurrenceCount =0;
			 DTCRAMRecordj1939[i].j1939DTCStatus.values.IgnCount =0;

		}

	}
}


void ClearActiveDTCs()
{
	uint8_t	i;
	for (i=0; i<DTC_RECORD_COUNT; i++)
	{
		if (DTCRAMRecordj1939[i].j1939DTCStatus.values.TestFailed == 1)
		{
			DTCRAMRecordj1939[i].j1939DTCStatus.values.TestFailed = 0;
			DTCRAMRecordj1939[i].j1939DTCRecord.values.OccurrenceCount =0;
			DTCRAMRecordj1939[i].j1939DTCStatus.values.IgnCount =0;
		}
	}
}

void J1939_DTC_Init()
{
	/**
	 * Set the Navistar part number map to EEPROM
	 * 4240729C1 single  axle v1-sol	v2-sol v3-xxx v4-xxx v5-xxx v6-xxx
	 * 4240730C1 dual    axle v1-sol	v2-sol v3-sol v4-sol v5-xxx v6-xxx
	 * 4240731C1 triple axle v1-sol	v2-sol v3-sol v4-sol v5-sol v6-sol
	 *
	 * this code will default to triple if it is not set
	 */
	uint8_t	single[9] = "4240729C1";
	uint8_t	dual[9] = "4240730C1";
	uint8_t	triple[9] = "4240731C1";
	uint8_t ECUSN[10];
	ConfigSettings_GetNavistarELAMPartNumber(ECUSN);

	if(strncmp(ECUSN, single, 9))
		{
			ValveMap[0] = 1;
			ValveMap[1] = 1;
			ValveMap[2] = 0;
			ValveMap[3] = 0;
			ValveMap[4] = 0;
			ValveMap[5] = 0;
		}
	else if(strncmp(ECUSN, dual, 9))
	{
		ValveMap[0] = 1;
		ValveMap[1] = 1;
		ValveMap[2] = 1;
		ValveMap[3] = 1;
		ValveMap[4] = 0;
		ValveMap[5] = 0;
	}
	else
	{
		ValveMap[0] = 1;
		ValveMap[1] = 1;
		ValveMap[2] = 1;
		ValveMap[3] = 1;
		ValveMap[4] = 1;
		ValveMap[5] = 1;
	}



					/*--Variables initialization--*/

	DTCRAMRecordj1939[0].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNImproperVSM;
	DTCRAMRecordj1939[0].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNImproperVSM>>8);
	DTCRAMRecordj1939[0].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNImproperVSM>>16);
	DTCRAMRecordj1939[0].j1939DTCRecord.values.FMI= FMIImproperVSM;
	DTCRAMRecordj1939[0].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[0].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[1].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNPowerHigh;
	DTCRAMRecordj1939[1].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNPowerHigh>>8);
	DTCRAMRecordj1939[1].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNPowerHigh>>16);
	DTCRAMRecordj1939[1].j1939DTCRecord.values.FMI= FMIPowerHigh;
	DTCRAMRecordj1939[1].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[1].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[2].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNPowerLow;
	DTCRAMRecordj1939[2].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNPowerLow>>8);
	DTCRAMRecordj1939[2].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNPowerLow>>16);
	DTCRAMRecordj1939[2].j1939DTCRecord.values.FMI= FMIPowerLow;
	DTCRAMRecordj1939[2].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[2].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[3].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNCANCommsFailure;
	DTCRAMRecordj1939[3].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNCANCommsFailure>>8);
	DTCRAMRecordj1939[3].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNCANCommsFailure>>16);
	DTCRAMRecordj1939[3].j1939DTCRecord.values.FMI= FMICANCommsFailure;
	DTCRAMRecordj1939[3].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[3].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[4].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNLossOfCommsWithECM;
	DTCRAMRecordj1939[4].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNLossOfCommsWithECM>>8);
	DTCRAMRecordj1939[4].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNLossOfCommsWithECM>>16);
	DTCRAMRecordj1939[4].j1939DTCRecord.values.FMI= FMILossOfCommsWithECM;
	DTCRAMRecordj1939[4].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[4].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[5].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNLossOfCommsWithBCM;
	DTCRAMRecordj1939[5].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNLossOfCommsWithBCM>>8);
	DTCRAMRecordj1939[5].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNLossOfCommsWithBCM>>16);
	DTCRAMRecordj1939[5].j1939DTCRecord.values.FMI= FMILossOfCommsWithBCM;
	DTCRAMRecordj1939[5].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[5].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[6].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNNVMFailure;
	DTCRAMRecordj1939[6].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNNVMFailure>>8);
	DTCRAMRecordj1939[6].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNNVMFailure>>16);
	DTCRAMRecordj1939[6].j1939DTCRecord.values.FMI= FMINVMFailure;
	DTCRAMRecordj1939[6].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[6].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[7].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNLiftAxle1FillSolenoidOpen;
	DTCRAMRecordj1939[7].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNLiftAxle1FillSolenoidOpen>>8);
	DTCRAMRecordj1939[7].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNLiftAxle1FillSolenoidOpen>>16);
	DTCRAMRecordj1939[7].j1939DTCRecord.values.FMI= FMILiftAxle1FillSolenoidOpen;
	DTCRAMRecordj1939[7].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[7].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[8].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNLiftAxle1FillSolenoidShorted;
	DTCRAMRecordj1939[8].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNLiftAxle1FillSolenoidShorted>>8);
	DTCRAMRecordj1939[8].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNLiftAxle1FillSolenoidShorted>>16);
	DTCRAMRecordj1939[8].j1939DTCRecord.values.FMI= 	FMILiftAxle1FillSolenoidShorted;
	DTCRAMRecordj1939[8].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[8].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[9].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNLiftAxle1ExhaustSolenoidOpen;
	DTCRAMRecordj1939[9].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNLiftAxle1ExhaustSolenoidOpen>>8);
	DTCRAMRecordj1939[9].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNLiftAxle1ExhaustSolenoidOpen>>16);
	DTCRAMRecordj1939[9].j1939DTCRecord.values.FMI= 	FMILiftAxle1ExhaustSolenoidOpen;
	DTCRAMRecordj1939[9].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[9].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[10].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNLiftAxle1ExhaustSolenoidShorted;
	DTCRAMRecordj1939[10].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNLiftAxle1ExhaustSolenoidShorted>>8);
	DTCRAMRecordj1939[10].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNLiftAxle1ExhaustSolenoidShorted>>16);
	DTCRAMRecordj1939[10].j1939DTCRecord.values.FMI= 	FMILiftAxle1ExhaustSolenoidShorted;
	DTCRAMRecordj1939[10].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[10].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[11].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNLiftAxle2FillSolenoidOpen;
	DTCRAMRecordj1939[11].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNLiftAxle2FillSolenoidOpen>>8);
	DTCRAMRecordj1939[11].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNLiftAxle2FillSolenoidOpen>>16);
	DTCRAMRecordj1939[11].j1939DTCRecord.values.FMI= 	FMILiftAxle2FillSolenoidOpen;
	DTCRAMRecordj1939[11].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[11].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[12].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNLiftAxle2FillSolenoidShorted;
	DTCRAMRecordj1939[12].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNLiftAxle2FillSolenoidShorted>>8);
	DTCRAMRecordj1939[12].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNLiftAxle2FillSolenoidShorted>>16);
	DTCRAMRecordj1939[12].j1939DTCRecord.values.FMI= 	FMILiftAxle2FillSolenoidShorted;
	DTCRAMRecordj1939[12].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[12].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[13].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNLiftAxle2ExhaustSolenoidOpen;
	DTCRAMRecordj1939[13].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNLiftAxle2ExhaustSolenoidOpen>>8);
	DTCRAMRecordj1939[13].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNLiftAxle2ExhaustSolenoidOpen>>16);
	DTCRAMRecordj1939[13].j1939DTCRecord.values.FMI= 	FMILiftAxle2ExhaustSolenoidOpen;
	DTCRAMRecordj1939[13].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[13].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[14].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNLiftAxle2ExhaustSolenoidShorted;
	DTCRAMRecordj1939[14].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNLiftAxle2ExhaustSolenoidShorted>>8);
	DTCRAMRecordj1939[14].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNLiftAxle2ExhaustSolenoidShorted>>16);
	DTCRAMRecordj1939[14].j1939DTCRecord.values.FMI= 	FMILiftAxle2ExhaustSolenoidShorted;
	DTCRAMRecordj1939[14].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[14].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[15].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNLiftAxle3FillSolenoidOpen;
	DTCRAMRecordj1939[15].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNLiftAxle3FillSolenoidOpen>>8);
	DTCRAMRecordj1939[15].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNLiftAxle3FillSolenoidOpen>>16);
	DTCRAMRecordj1939[15].j1939DTCRecord.values.FMI= 	FMILiftAxle3FillSolenoidOpen;
	DTCRAMRecordj1939[15].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[15].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[16].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNLiftAxle3FillSolenoidShorted;
	DTCRAMRecordj1939[16].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNLiftAxle3FillSolenoidShorted>>8);
	DTCRAMRecordj1939[16].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNLiftAxle3FillSolenoidShorted>>16);
	DTCRAMRecordj1939[16].j1939DTCRecord.values.FMI= 	FMILiftAxle3FillSolenoidShorted;
	DTCRAMRecordj1939[16].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[16].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[17].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNLiftAxle3ExhaustSolenoidOpen;
	DTCRAMRecordj1939[17].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNLiftAxle3ExhaustSolenoidOpen>>8);
	DTCRAMRecordj1939[17].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNLiftAxle3ExhaustSolenoidOpen>>16);
	DTCRAMRecordj1939[17].j1939DTCRecord.values.FMI= 	FMILiftAxle3ExhaustSolenoidOpen;
	DTCRAMRecordj1939[17].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[17].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[18].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNLiftAxle3ExhaustSolenoidShorted;
	DTCRAMRecordj1939[18].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNLiftAxle3ExhaustSolenoidShorted>>8);
	DTCRAMRecordj1939[18].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNLiftAxle3ExhaustSolenoidShorted>>16);
	DTCRAMRecordj1939[18].j1939DTCRecord.values.FMI= 	FMILiftAxle3ExhaustSolenoidShorted;
	DTCRAMRecordj1939[18].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[18].j1939DTCRecord.values.OccurrenceCount= 0;

	DTCRAMRecordj1939[19].j1939DTCRecord.values.SPNLSB= (uint8_t)SPNPressureStatusMessageNotReceived;
	DTCRAMRecordj1939[19].j1939DTCRecord.values.SPNMID= (uint8_t)(SPNPressureStatusMessageNotReceived>>8);
	DTCRAMRecordj1939[19].j1939DTCRecord.values.SPNMSB= (uint8_t)(SPNPressureStatusMessageNotReceived>>16);
	DTCRAMRecordj1939[19].j1939DTCRecord.values.FMI= 	FMIPressureStatusMessageNotReceived;
	DTCRAMRecordj1939[19].j1939DTCRecord.values.CM= 1;
	DTCRAMRecordj1939[19].j1939DTCRecord.values.OccurrenceCount= 0;
}
