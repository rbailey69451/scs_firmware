/*
 * ECP_UDS.h
 *
 *  Created on: Jun 26, 2019
 *      Author: RBailey
 */

#ifndef SOURCES_ECP_UDS_H_
#define SOURCES_ECP_UDS_H_

/*--Includes--*/
#include <ECP_MASTER_DEFS.h>
#include "CANMapping.h"
#include "canCom1.h"
#include "timers.h"
#include "flash1.h"
#include "isotp.h"

/*
 * Defines for hardware and software version number
 */
#define SWYEAR	19
#define SWWEEK	31
#define SWPATCH	0

#define	ECUModel_NUMBER 1


/*
 * Variable declares
 */
uint8_t	UDSMode,ComMode,TesterPresentStat,DTCSetting;
bool isCRCValid;

/* Diagnostic Session Types */
typedef enum {
	DefaultSession = 0x01,
	ProgrammingSession = 0x02,
	ExtendedDiagnosticSession = 0x03,
	StandBySession = 0x49
} DiagnosticSessionTypes;

/* Negative Response Message Definition - Diagnostic Session Control types table 122 in 10747*/
typedef enum {
	SubFunctionNotSupported = 0x12,
	IncorrectMessageLengthOrInvalidFormat = 0x13,
	ConditionsNotCorrect = 0x22,
	RequestOutOfRange = 0x31,
	BusyRepeatRequest = 0x21,
	RequestSequenceError =0x24,
	SecurityAccessDenied = 0x33,
	InvalidKey = 0x35,
	RequiredTimeDelayNotExpired = 0x37,
	UploadDownloadNotAccepted = 0x70,
	TransferDataSuspended = 0x71,
	GeneralPromgrammingFailure = 0x72,
	WrongBlockSequenceNumber = 0x73,
	RequestCorrectRecievedResponsePending = 0x78,
	ServiceNotSupportedInActiveSession = 0x7F,
} DiagnosticSessionControlNegativeResponseTroubleCode;


/* Communication Control Types */
typedef enum {
	EnableRxAndTx,
	EnableRxAndDisableTx,
} CommunicationControlTypes;

/* data Identifiers Types */
typedef enum {
	ReprogrammingAttemptCounter = 0x100, 			// EEPROM
	HistoricalInterrogationRecord = 0x101, 			// EEPROM Page 99 of 10746
	VINOdometerCounter = 0x103,						// EEPROM
	VINOdometerCounterLimit = 0x104,				// EEPROM
	ConfigurationWriteCounter = 0x109,				// EEPROM
	AdjustBlockSizeandSTminParameter = 0x10b,		// EEPROM 10761 15.1.1.2
	NumberOfAvailableAnalogValues = 0x1d00,			// Not certain EEPROM or #define?
	NumberOfAvailableDiscreteValueBytes = 0x1e00,	// Not certain EEPROM or #define?
	CompatibilityList = 0xe000,						// EEPROM
	ActiveDiagnosticInformation = 0xf100,			// EEPROM
	ECUConfiguration = 0xf10b,						// EEPROM
	DiagnosticSpecificationInformation = 0xf10d,	// EEPROM
	MBTruckECUIdentificationHWPartNumber = 0xf116,			// Not certain OTP? OR define
	FreightlinerECUIdentificationHWPartNumber = 0xf117,		// Not certain OTP? OR define
	MFTBCECUIdentificationHWPartNumber = 0xf118,			// Not certain OTP? OR define
	MBTruckECUIdentificationSWPartNumber = 0xf126,			// Not certain OTP? OR define
	FreightlinerECUIdentificationSWPartNumber = 0xf127,		// Not certain OTP? OR define
	MFTBCECUIdentificationSWPartNumber = 0xf128,			// Not certain OTP? OR define
	NavistarELAMPartNumber = 0xf129,				// EEPROM
	HardwareVersionInformation = 0xf150,			// EEPROM
	SoftwareVersionInformation = 0xf151,			// PFlash
	BootSoftwareVersionInformation = 0xf153,		// PFlash
	HardwareSupplierIdentification = 0xf154,		// OTP
	SoftwareSupplierIdentification = 0xf155,		// #define or PFlash (Does this need to be accessible from Bootloader)
	ECUModelType = 0xf159,							// I believe this is OTP b/c its about hardware
	WriteSWFingerPrint = 0xf15a,					// EEPROM
	ReadSoftwareFingerprint = 0xf15b,				// Really confused How is this different from above.
	WriteConfigurationFingerprint = 0xf15c,			// EEPROM
	ReadConfigurationFingerprint = 0xf15d,			// Really confused How is this different from above.
	ECUSerialNumber = 0xF18c,						// OTP or EEPROM 10 bytes
	VINOriginal = 0xF190,							// OTP or EEPROM 16 bytes
	SystemSupplierECUHardwarePartNumber = 0xF192,	//done   ????
	SystemSupplierECUHardwareVersionNumber = 0xF193,	//done   ????
	SystemSupplierECUSoftwarePartNumber = 0xF194,	//done   ????
	SystemSupplierECUSoftwareVersionNumber = 0xF195,	//done   ????
	VINCurrent = 0xF1a0,							// OTP or EEPROM 16 bytes
	DiagnosticSpecificationVersionInformationStandardizedDiagnosticData = 0xF1a2,	//done    ????
	RemoteDiagnosisInformation = 0xF200, //    ????



	VESPTable = 0x200,	// EEPROM Solenoid Map
	MapingTable = 0x201,
	HeightTable = 0x202,
	TrailerTable = 0x203,

} DataIdentifierTypes;

/* Control DTC Setting */
typedef enum {
	On,
	Off,
} DTCSettingTypes;

/* UDS SID Codes */
typedef enum {
	DiagnosticSessionControl = 0x10,
	EcuReset = 0x11,
	ClearDiagnosticInformation = 0x14,
	ReadDTCInformation = 0x19,
	ReadDataByIdentifier = 0x22,
	SecurityAccess = 0x27,
	CommunicationControl = 0x28,
	WriteDataByIdentifier = 0x2e,
	RoutineControl = 0x31,
	RequestDownload = 0x34,
	TransferData = 0x36,
	RequestTransferExit = 0x37,
	TesterPresent = 0x3e,
	ControlDtcSetting = 0x85,
} UdsSidCodes;

/* UDS Response Service IDs */
typedef enum {
	DiagnosticSessionControlRSI = 0x50,
	EcuResetRSI = 0x51,
	ClearDiagnosticInformationRSI = 0x54,
	ReadDTCInformationRSI = 0x59,
	ReadDataByIdentifierRSI = 0x62,
	SecurityAccessRSI = 0x67,
	CommunicationControlRSI = 0x68,
	WriteDataByIdentifierRSI = 0x6E,
	RoutineControlRSI = 0x71,
	RequestDownloadRSI = 0x74,
	TransferDataRSI = 0x76,
	RequestTransferExitRSI = 0x77,
	TesterPresentRSI = 0x7E,
	ControlDtcSettingRSI = 0xC5,
	NegativeResponseSerivceID = 0x7F,
}UdsRsiCodes;

/*
 * 	UDS Sub Functions
 * 	note: 	PPR = Positive Response Required
 * 			NPPR = No Positive Response Required
 */
typedef enum {
	DefaultSessionPPR = 0x01,
	DefaultSessionNPPR = 0x81,
	ProgrammingSessionPPR = 0x02,
	ProgrammingSessionNPPR = 0x82,
	ExtendedDiagnosticSessionPPR = 0x03,
	ExtendedDiagnosticSessionNPPR = 0x83,

	HardResetPPR = 0x01,
	HardResetNPPR = 0x81,

	ReportNumberOfDTCByStatusMask = 0x01,
	ReportDTCByStatusMask = 0x02,
	ReportDTCExtendedDataByDTCNumber = 0x06,
	ReportSupportedDTCs = 0x0a,
	ReportMirrorMemoryDTCByStatusMask = 0x0f,
	ReportMirrorMemoryDTCExtendedDataByDTCNumber = 0x10,
	ReportNumberOfMirrorMemoryDTCByStatusMask = 0x11,

	EnableRxAndTxPPR = 0x00,
	EnableRxAndDisableTxPPR = 0x01,
	EnableRxAndTxNPPR = 0x80,
	EnableRxAndDisableTxNPPR = 0x81,

	StartRoutinePPR = 0x01,
	StartRoutineNPPR = 0x81,

	TesterPresentPPR = 0x00,
	TesterPresentNPPR = 0x80,

	ControlDTCSettingOnPPR = 0x01,
	ControlDTCSettingOffPPR = 0x02,
	ControlDTCSettingOnNPPR = 0x81,
	ControlDTCSettingOffNPPR = 0x82,

	SecurityAccessRequestSeedProgrammingPPR = 0x11,
	SecurityAccessSendKeyProgrammingPPR = 0x12,
	StopRoutinePPR  = 0x02,
	RequestRoutineResults = 0x03,
	StopRoutineNPPR  = 0x82,

} UdsSubFunctions;

#ifdef FLASHLOADER
typedef struct{
	uint8_t data[524];
	uint16_t size;
}UDS_message_t;
#endif

// Data Identifiers section 12.1 Table 12.1-1 in 10761
/*
typedef enum {
	ActiveDiagnosticInfo = 0xF100,  // same for application and boot mode
	// HW and SW part numbers need further definition ( see table 12.1-1 in 10761 )
	HardwarePartNumber = 0xF110,	// defined as 0xF11x
	SoftwarePartNumber = 0xF120,	// defined as 0xF12x
	HardwareVersionInformation = 0xF150,
	SoftwareVersionInformation = 0xF151,
	BootSoftwareVersionInformation = 0xF153,
	SoftwareSupplierIdentification = 0xF154,
	HardwareSupplierIdentification = 0xF155,
	WriteSWFingerPrint = 0xF15A,
	ReadSWFingerPrint  = 0xF15B,
	ProgrammingAttemptCounter = 0x0100,
	StandardFBLSWPackageInformation = 0xEF02,
	BootloaderImplementationSpecification = 0xF10D,
	BootloaderImplementationSpecificationSDD = 0xF1A2,
} UdsDataIdentifier;
*/
typedef enum {
	RoutineEraseMemory = 0xFF00,
	RoutineCheckRoutine = 0xFF01,
	RoutineCheckMemory = 0xFF04,
	RoutineControlFailSafeReaction = 0xFF05,
	RoutineCheckCompatibilityDependencies = 0xFF06,
	RoutineControlLimpHome = 0x022B,
	RoutineReloadOriginalSupplierConfiguration = 0x0223,
	RoutineReloadSupplierDeliveryState = 0x0224,
	RoutinecheckProgrammingPreconditions = 0x0201,
	RoutinecalculateChecksum = 0x0200,
}UdsRoutineIdentifier;

typedef enum {
	SuccessfullyRunToCompletion = 0x00,
	InProgress = 0x01,
	StoppedWithoutResults = 0x02,

	// Erase memory table 66 in A0010023099
	EraseFailedGeneral = 0x01, 		// Erase Failed (general failure)

} UdsRoutineStatus;


void IMI_UDS(void * argument);


// exported Response functions
void PositiveResponseMessageWriteDataByIdentifier( uint16_t dataIdentifier);
void PositiveResponseMessageDownloadRequest(void);
void PositiveResponseMessageRoutineControl( uint8_t SubFunction, uint16_t RoutineIdentifier, uint8_t * status, uint8_t statusLen);
void PositiveResponseMessageTransferData( uint8_t SequenceNumber, uint8_t * data, uint32_t DataSize);
void PositiveResponseMessageTransferExit( void );
void NegativeResponseMessage( uint8_t SubFunction, uint8_t ResponseCode);
void PositiveResponseMessageSuperSimple( void );
void DTCReadNegativeResponseMessage(void);
void PositiveResponseMessageReportNumberOfDTCByStatusMask(uint8_t DTCStatusAvailabilityMask, uint16_t count);
void PositiveResponseMessageReportDTCbyStatus(uint8_t DTCStatusAvailabilityMask, uint16_t count, uint8_t* DTCRAMReportRecordPtr);
void PositiveResponseMessageReportExtendedDataRecordByDTCNumber(uint8_t* DTCRAMReportRecordPtr);

// child tracking
bool UDS_isChild1Present( void );
bool UDS_isChild2Present( void );
int UDS_numberOfChildrenPresent( void );
void UDS_sendToChildren(const uint8_t payload[], uint16_t size);

#ifdef FLASHLOADER
int UDS_SendMessage(UDS_message_t* message);
#endif

#endif /* SOURCES_ECP_UDS_H_ */
