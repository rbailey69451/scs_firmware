/*
 * UDS_DTC.h
 *
 *  Created on: Oct 22, 2019
 *      Author: RBailey
 */

#ifndef SHARED_UDS_DTC_H_
#define SHARED_UDS_DTC_H_

#include <stdbool.h>
#include <stdint.h>
#include "utilities.h"

/*Function List*/
void boardTestStatus(bool pass);
void valveTestStatus(bool pass, uint8_t valve);
void boardTestStatusChild(WhatAmI_states WhoAmI, bool pass);
void UDS_DTC_Init();
uint8_t	Get_Valve_Record(uint32_t ValveDTC);
void AddToChronoStackRAM(int8_t DTCRecordNum);
void UpdateToChronoStackRAM(int8_t DTCRecordNum);
void DTC_ClearDiagnosticInformation(const uint8_t payload[], uint16_t size);
void DTC_ReadDTCInformation(const uint8_t payload[], uint16_t size);
void DTCUpdateINGCounter(void);

/*Value Defines*/
typedef enum
{

	ECP1Fault = 0x5AFDFF,
	Solenoid1Fault = 0x5BFDE5,
	Solenoid2Fault = 0x5CFDE5,
	Solenoid3Fault = 0x5DFDE5,
	Solenoid4Fault = 0x5EFDE5,
	Solenoid5Fault = 0x5FFDE5,
	Solenoid6Fault = 0x60FDE5,
	ECP2Fault = 0x64FDFF,
	Solenoid7Fault = 0x65FDE5,
	Solenoid8Fault = 0x66FDE5,
	Solenoid9Fault = 0x67FDE5,
	Solenoid10Fault = 0x68FDE5,
	Solenoid11Fault = 0x69FDE5,
	Solenoid12Fault = 0x6AFDE5,
	ECP3Fault = 0x6EFDFF,
	Solenoid13Fault = 0x6FFDE5,
	Solenoid14Fault = 0x70FDE5,
	Solenoid15Fault = 0x71FDE5,
	Solenoid16Fault = 0x72FDE5,
	Solenoid17Fault = 0x73FDE5,
	Solenoid18Fault = 0x74FDE5,
} DTCValueDefines;

/*Structure Defines*/

typedef union
{
	struct
	{
		uint8_t TestFailed: 1; //
		uint8_t TestFailedThisOperationCycle: 1;
		uint8_t PendingDTC: 1; // not used
		uint8_t ConfirmedDTC: 1; //
		uint8_t TestNotCompletedSinceLastClear: 1; //
		uint8_t TestFailedSinceLastClear: 1; //
		uint8_t TestNotCompletedThisOperationCycle: 1; //
		uint8_t WarningIndicatorRequested: 1; // not used
	} values;
	uint8_t data_reg;
} DTCStatus;

typedef union
{
	struct
	{
		uint8_t OccurrenceFlag: 1; //(0 = Fault / 1 = Occurrence)
		uint8_t ExternalTesterPresentFlag: 1; //(0 = Not Present / 1 = Present)
		uint8_t Spare: 6; //(set to 0)
	} values;
	uint8_t data_reg;
} EnhancedDTCInformation;

typedef struct
{
	uint8_t 	DTCHighByte;
	uint8_t 	DTCMiddleByte;
	uint8_t 	DTCLowByte;
	DTCStatus	DTCStatus;
	EnhancedDTCInformation		EnhancedDTCInformation;
	uint16_t	OriginalOdometerValue;
	uint16_t	MostRecentOdometerValue;
	uint8_t		FrequencyCounter;
	uint8_t		IgnitionCycleCounter;
	uint8_t		spare; //cause Levi likes it
} DTCRecord;

typedef struct
{
	uint8_t 	DTCHighByte;
	uint8_t 	DTCMiddleByte;
	uint8_t 	DTCLowByte;
	DTCStatus	DTCStatus;
} DTCReportRecord;

/* UDS SID Codes */
typedef enum {
	DTCReportNumberOfDTCByStatusMask = 0x01,
	DTCReportDTCByStatusMask = 0x02,
	DTCReportDTCExtendedDataRecordByDTCNumber = 0x06,
	DTCReportSupportedDTCs = 0x0a,
} DTCReadCodes;

uint32_t	ValveDTCMapping[18];
uint32_t	ECPDTCMapping[3];

DTCRecord	DTCRAMRecord[21];
DTCRecord	ChronoStackRAM[8];

DTCReportRecord	DTCRAMReportRecord[21];

uint16_t	dtc_odometer;
uint8_t		ing_switch_status, ing_switch_status_last;

#endif /* SHARED_UDS_DTC_H_ */
