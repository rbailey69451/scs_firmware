/*
 * J1939_DTC.h
 *
 *  Created on: Oct 22, 2020
 *      Author: RBailey
 */

#ifndef SHARED_J1939_DTC_H_
#define SHARED_J1939_DTC_H_

#include <stdbool.h>
#include <stdint.h>
#include "utilities.h"

/*Function List*/
void boardTestStatus(bool pass);
void valveTestStatus(bool pass, uint8_t valve, uint8_t TestType);

void 	j1939Transmit(uint32_t DestinationADD , uint8_t* Message, uint8_t MSGLen, uint16_t PGN);
void	GetActiveFaults(uint8_t* Message, uint8_t *MesLen);
void	GetInActiveFaults(uint8_t* Message, uint8_t *MesLen);
void 	VehicleUsageCycle();

void J1939_DTC_Init();
uint8_t	Get_Valve_Record(uint32_t ValveDTC);
bool	ValveTestInProgress;

void DTC_ClearDiagnosticInformation(const uint8_t payload[], uint16_t size);
void DTC_ReadDTCInformation(const uint8_t payload[], uint16_t size);
void DTCUpdateINGCounter(void);
void ClearPreviouslyActiveDTCs(void);
void ClearActiveDTCs(void);
void PowerLowsetdtc();
void PowerLowcleardtc();
void PowerHighsetdtc();
void PowerHighcleardtc();
void VSMsetdtc();
void VSMcleardtc();
void bcmsetdtc();
void bcmcleardtc();
void ecmsetdtc();
void ecmcleardtc();
void PressureStatusMessageNotReceivedsetdtc();
void PressureStatusMessageNotReceivedcleardtc();

/*Value Defines*/
typedef enum
{

	SPNImproperVSM	= 2033,
	SPNPowerHigh	= 158,
	SPNPowerLow	= 158,
	SPNCANCommsFailure	= 524032,
	SPNLossOfCommsWithECM	= 2000,
	SPNLossOfCommsWithBCM	= 2033,
	SPNNVMFailure	= 2216,
	SPNLiftAxle1FillSolenoidOpen	= 516099,
	SPNLiftAxle1FillSolenoidShorted	= 516099,
	SPNLiftAxle1ExhaustSolenoidOpen	= 516100,
	SPNLiftAxle1ExhaustSolenoidShorted	= 516100,
	SPNLiftAxle2FillSolenoidOpen	= 516101,
	SPNLiftAxle2FillSolenoidShorted	= 516101,
	SPNLiftAxle2ExhaustSolenoidOpen	= 516102,
	SPNLiftAxle2ExhaustSolenoidShorted	= 516102,
	SPNLiftAxle3FillSolenoidOpen	= 516103,
	SPNLiftAxle3FillSolenoidShorted	= 516103,
	SPNLiftAxle3ExhaustSolenoidOpen	= 516104,
	SPNLiftAxle3ExhaustSolenoidShorted	= 516104,
	SPNPressureStatusMessageNotReceived = 516105,
} DTCSPNDefines;

typedef enum
{
	FMIImproperVSM	= 12,
	FMIPowerHigh	= 3,
	FMIPowerLow	= 4,
	FMICANCommsFailure	= 9,
	FMILossOfCommsWithECM	= 9,
	FMILossOfCommsWithBCM	= 9,
	FMINVMFailure	= 12,
	FMILiftAxle1FillSolenoidOpen	= 5,
	FMILiftAxle1FillSolenoidShorted	= 6,
	FMILiftAxle1ExhaustSolenoidOpen	= 5,
	FMILiftAxle1ExhaustSolenoidShorted	= 6,
	FMILiftAxle2FillSolenoidOpen	= 5,
	FMILiftAxle2FillSolenoidShorted	= 6,
	FMILiftAxle2ExhaustSolenoidOpen	= 5,
	FMILiftAxle2ExhaustSolenoidShorted	= 6,
	FMILiftAxle3FillSolenoidOpen	= 5,
	FMILiftAxle3FillSolenoidShorted	= 6,
	FMILiftAxle3ExhaustSolenoidOpen	= 5,
	FMILiftAxle3ExhaustSolenoidShorted	= 6,
	FMIPressureStatusMessageNotReceived = 9,

} DTCFMIDefines;


/*Structure Defines*/

typedef union
{
	struct
	{
		uint8_t SPNLSB: 8; //
		uint8_t SPNMID: 8;
		uint8_t SPNMSB: 3; // not used
		uint8_t FMI: 5; //
		uint8_t CM: 1; //
		uint8_t OccurrenceCount: 7;//
	} values;
	uint32_t data_reg;
} DTCJ1939Record;

typedef union
{
	struct
	{
		uint8_t TestFailed: 1; //
		uint8_t TestHasFailed: 1;
		uint8_t PendingDTC: 1; // not used
		uint8_t ConfirmedDTC: 1; //
		uint8_t TestNotCompletedSinceLastClear: 1; //
		uint8_t TestFailedSinceLastClear: 1; //
		uint8_t TestNotCompletedThisOperationCycle: 1; //
		uint8_t WarningIndicatorRequested: 1; // not used
		uint8_t IgnCount: 8;
	} values;
	uint8_t data_reg;
} DTCStatus;

typedef struct
{
	DTCJ1939Record	j1939DTCRecord;
	DTCStatus		j1939DTCStatus;
	uint8_t			IgnitionCycleCounter;
} DTCRecord;

uint32_t	ValveDTCMapping[6];
uint32_t	ECPDTCMapping[3];

// DTCRecord	DTCRAMRecord[19];


uint16_t	dtc_odometer;
uint8_t		ing_switch_status, ing_switch_status_last;

#endif /* SHARED_J1939_DTC_H_ */
