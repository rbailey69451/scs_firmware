/*
 * ConfigSettings.c
 *
 *  Created on: Jul 26, 2019
 *      Author: jcrannell-ash
 */


#include <stdbool.h>
#include <string.h>
#include "string.h"
#include "rtwtypes.h"
#include "ConfigSettings.h"
#include "flashAccess.h"
#include "flash1.h"
#include "ECP_UDS.h" // DiagnosticSessionTypes

#ifdef FLASHLOADER
#include "UdsFlashProgramming.h"
#include "crc_util.h"
#endif

/* #Defines */
#define MAX_EEPROM_SIZE 4096


/* Private Structure */
typedef struct __attribute__ ((packed))
{
	uint8_t EEPromVersion;
	uint16_t EEPromSize;
	uint8_t solenoidMap[SOLENOID_MAP_SIZE];
	uint8_t uds_nmTiming[TIMING_SIZE];
	uint8_t Security_FalseAccessAttempt; //DPRS 1352
	uint32_t Security_ExtraSeedValueForRand;
	uint8_t SessionControl; //DiagnosticSessionTypes
	LogicalBlockStatus_t FingerPrint[NUMBER_OF_LOGICAL_BLOCKS];
	uint16_t ReprogrammingAttemptCounter;
	uint32_t HistoricalInterrogationRecord; //Turn into a struct so we get get only 3 bytes
	uint32_t VINOdometerCounter;
	uint32_t VINOdometerCounterLimit;
	uint16_t ConfigurationWriteCounter;
	uint16_t AdjustBlockSizeandSTminParameter;
	uint16_t CompatibilityList;
	uint32_t ActiveDiagnosticInformation;
	uint16_t ECUConfiguration;
	uint32_t DiagnosticSpecificationInformation;
	uint8_t ECUSerialNumber[SERIAL_NUMBER_SIZE]; //10 bytes A0010023099 page 36
	HardwareVersion_t HardwareVerion;
	RestartReason_t ReasonForRestart; //Flash-179
	FingerPrint_t ConfigurationFingerPrint;
	uint8_t	VINCurrent[VIN_SIZE];
	uint8_t	VINOriginal[VIN_SIZE];
	uint8_t discreteMap[DISCRETE_MAP_SIZE];
	float heightMap[HEIGHT_MAP_SIZE];
	uint8_t highSpeed;
	uint8_t lowSpeed;
	uint8_t	NavistarPartNumber[10];
	uint8_t	extra[30];



	/******** READ ME: ***********
	 * In production Data should only be added to the end of the EEPROM To
	 * avoid any and all failures of data being misaligned
	 */
}EEPROMData_t;

/* Private Variables */
EEPROMData_t EEPROMData;

/* Function declarations */
bool readEEPROM();
void writeEEPROM();
void setDefaults();
void readOnlyVersionAndSize();
void manageBlankBoardEEPROM();

/* Function implementations */

int ConfigSettings_init()
{
	setDefaults();

	bool isEEPROMValid = readEEPROM();

#ifdef FLASHLOADER
	/* the EEPROM is Blank or bad --> Update defaults based on presence of Application*/
	if(isEEPROMValid == false)
	{
		//Check the CRC of the various logical blocks
		if (CRCUtil_ValidateBootloaderCRC() ) {
			// Clear and set Finger print to supplier per A0010023099 section 5.2.17
			memset(&EEPROMData.FingerPrint[MemoryAddressIndexBootlock], 0x0, sizeof(LogicalBlockStatus_t));
			// set supplier
			//Supplier code 0x0102 is assigned to IMI: email 8/7
			EEPROMData.FingerPrint[MemoryAddressIndexBootlock].fingerPrint.SupplierIdentification[0] = 0x01;
			EEPROMData.FingerPrint[MemoryAddressIndexBootlock].fingerPrint.SupplierIdentification[1] = 0x02;
			//If the CRC is good we should assume the Bootlock code is good
			EEPROMData.FingerPrint[MemoryAddressIndexBootlock].statusInformation = isSoftwareValid;
		}
		if (CRCUtil_ValidateApplicationCRC() ) {
			//If the CRC is good we should assume the application is present
			// and set the bits such that we will boot into the application

			// Clear and set Finger print to supplier per A0010023099 section 5.2.17
			memset(&EEPROMData.FingerPrint[MemoryAddressIndexApplication], 0x0, sizeof(LogicalBlockStatus_t));
			// set supplier
			//Supplier code 0x0102 is assigned to IMI: email 8/7
			EEPROMData.FingerPrint[MemoryAddressIndexApplication].fingerPrint.SupplierIdentification[0] = 0x01;
			EEPROMData.FingerPrint[MemoryAddressIndexApplication].fingerPrint.SupplierIdentification[1] = 0x02;
			// set application valid
			EEPROMData.FingerPrint[MemoryAddressIndexApplication].statusInformation = isSoftwareValid;

		}
	}
#endif

	/* Update size and version of the EEPROM */
	EEPROMData.EEPromSize = sizeof(EEPROMData_t);
	EEPROMData.EEPromVersion = EEPROM_VERSION;

	//Write the EEPROM so our structure and
	//EEPROM match.
	writeEEPROM();

	return STATUS_SUCCESS;
}

/**
 * Access function for getting the "FalseAccessAttempts" variable
 * which is stored in the EEPROM.
 *
 * @return current value of the variables in NVM.
 */
bool ConfigSettings_GetFalseAccessAttempt()
{
	return (bool)EEPROMData.Security_FalseAccessAttempt;
}

/**
 * Access function for storing the "FalseAccessAttempts" variable
 * which is stored in the EEPROM/NVM.
 *
 * @param input - The input value to be stored in NVM.
 */
void ConfigSettings_SetFalseAccessAttempt(bool input)
{
	EEPROMData.Security_FalseAccessAttempt = (uint8_t)input;
	writeEEPROM();
}

/**
 * Access function for getting some extra randomness for
 * rand() seed value.
 *
 * @return The extra seed value
 */
int ConfigSettings_GetExtraSeedValueForRand()
{
	return (int)EEPROMData.Security_ExtraSeedValueForRand;
}

/**
 * Set the extra random seed value for rand
 *
 * @param value to write.
 */
void ConfigSettings_SetExtraSeedValueForRand(int value)
{
	EEPROMData.Security_ExtraSeedValueForRand = (uint32_t)value;
	writeEEPROM();
}

/**
 * get the serial number from the EEPROM
 *
 * @param solenoidMap this is the output value for the solenoid map.
 */
void ConfigSettings_GetSerialNumber(uint8_t* ECUSN)
{
//	byte_T msgECUID1[] = {"123456789a"};
	byte_T msgECUID1[] = {"noserialpg"};
	memcpy(ECUSN, EEPROMData.ECUSerialNumber, 10);
	if (ECUSN[0] == 0)
	{
		memcpy(ECUSN, msgECUID1, 10);;
	}
}

/**
 * Set the solenoid map to EEPROM
 *
 * @param solenoidMap This is the input for the
 * storing data in the EEPROM.
 */
void ConfigSettings_SetSerialNumber(uint8_t* ECUSN)
{
	memcpy(EEPROMData.ECUSerialNumber, ECUSN, 10);
	writeEEPROM();
}

/**
 * Set the Navistar part number map to EEPROM
 * 4240729C1 single  axle v1-sol	v2-sol v3-xxx v4-xxx v5-xxx v6-xxx
 * 4240730C1 dual    axle v1-sol	v2-sol v3-sol v4-sol v5-xxx v6-xxx
 * 4240731C1 tripple axle v1-sol	v2-sol v3-sol v4-sol v5-sol v6-sol
 */
void ConfigSettings_SetNavistarELAMPartNumber(uint8_t* ECUSN)
{
	memcpy(EEPROMData.NavistarPartNumber, ECUSN, 10);
	writeEEPROM();
}
/**
 * get the Navistar number from the EEPROM
 *
 * @param solenoidMap this is the output value for the solenoid map.
 */
void ConfigSettings_GetNavistarELAMPartNumber(uint8_t* ECUSN)
{
	memcpy(ECUSN, EEPROMData.NavistarPartNumber, 10);
}

/**
 * get the Solenoid Map from the EEPROM
 *
 * @param solenoidMap this is the output value for the solenoid map.
 */
void ConfigSettings_GetSolenoidMap(uint8_t* solenoidMap)
{
	memcpy(solenoidMap, EEPROMData.solenoidMap, SOLENOID_MAP_SIZE);
}

/**
 * Set the solenoid map to EEPROM
 *
 * @param solenoidMap This is the input for the
 * storing data in the EEPROM.
 */
void ConfigSettings_SetSolenoidMap(uint8_t* solenoidMap)
{
	memcpy(EEPROMData.solenoidMap, solenoidMap, SOLENOID_MAP_SIZE);
	writeEEPROM();
}

/**
 * get the Discrete Map from the EEPROM
 *
 * @param solenoidMap this is the output value for the solenoid map.
 */
void ConfigSettings_GetDiscreteMap(uint8_t* solenoidMap)
{
	memcpy(solenoidMap, EEPROMData.discreteMap, DISCRETE_MAP_SIZE);
}

/**
 * Set the discrete map to EEPROM
 *
 * @param discreteMap This is the input for the
 * storing data in the EEPROM.
 */
void ConfigSettings_SetDiscreteMap(uint8_t* solenoidMap)
{
	memcpy(EEPROMData.discreteMap, solenoidMap, DISCRETE_MAP_SIZE);
	writeEEPROM();
}

/**
 * get the height Map from the EEPROM
 *
 * @param HeightMap this is the output value for the Height map.
 */
void ConfigSettings_GetHeightMap(float* heightMap)
{
	memcpy(heightMap, EEPROMData.heightMap, sizeof(float) * HEIGHT_MAP_SIZE);
}

/**
 * Set the height map to EEPROM
 *
 * @param heightMap This is the input for the
 * storing data in the EEPROM.
 */
void ConfigSettings_SetHeightMap(float* heightMap)
{
	memcpy(EEPROMData.heightMap, heightMap, sizeof(float) * HEIGHT_MAP_SIZE);
	writeEEPROM();
}

/**
 * get the nmTiming Map from the EEPROM
 *
 * @param nmTiming this is the output value for the nmTiming map.
 */
void ConfigSettings_GetNmTiming(uint8_t* nmTiming)
{
	memcpy(nmTiming, EEPROMData.uds_nmTiming, TIMING_SIZE);
}

/**
 * Set the nmTiming map to EEPROM
 *
 * @param nmTiming This is the input for the
 * storing data in the EEPROM.
 */
void ConfigSettings_SetNmTiming(uint8_t* nmTiming)
{
	memcpy(EEPROMData.uds_nmTiming, nmTiming, TIMING_SIZE);
	writeEEPROM();
}


/**
 * Get the session control
 *
 *
 * @return The extra seed value
 */
DiagnosticSessionTypes ConfigSettings_GetSessionControl()
{
	return EEPROMData.SessionControl;
}

/**
 * Set the session control
 *
 * @param value to write.
 */
void ConfigSettings_SetSessionControl(DiagnosticSessionTypes value)
{
	EEPROMData.SessionControl = value;
	writeEEPROM();
}

/*
 * VIN tasks
 */

void ConfigSettings_GetVINCurrent(uint8_t * VINData)
{
	memcpy(VINData,EEPROMData.VINCurrent, VIN_SIZE);
}
void ConfigSettings_SetVINCurrent(uint8_t * VINData)
{
	memcpy(&EEPROMData.VINCurrent, VINData, VIN_SIZE);
	writeEEPROM();
}
void ConfigSettings_GetVINOriginal(uint8_t * VINData)
{
	memcpy(VINData,EEPROMData.VINOriginal, VIN_SIZE);
}
void ConfigSettings_SetVINOriginal(uint8_t * VINData)
{
	memcpy(&EEPROMData.VINOriginal, VINData, VIN_SIZE);
	writeEEPROM();
}
uint8_t ConfigSettings_GetVINOdometerCounter()
{
	return (uint8_t) EEPROMData.VINOdometerCounter;
}
void ConfigSettings_SetVINOdometerCounter(uint8_t * VINData)
{
	memcpy(&EEPROMData.VINOdometerCounter, VINData, 4);
	writeEEPROM();
}
uint8_t ConfigSettings_GetVINOdometerCounterLimit()
{
	return (uint8_t) EEPROMData.VINOdometerCounterLimit;
}
void ConfigSettings_SetVINOdometerCounterLimit(uint8_t * VINData)
{
	memcpy(&EEPROMData.VINOdometerCounterLimit, VINData, 4);
	writeEEPROM();
}

/**
 * Get the Status Information
 *
 *
 * @return The extra seed value
 */
uint8_t ConfigSettings_StatusInformation(uint32_t logicalBlk)
{
	return EEPROMData.FingerPrint[logicalBlk].statusInformation;
}


int ConfigSettings_SetFingerPrint(uint8_t logicalBlock, uint8_t * fingerPrint)
{
	int status = STATUS_SUCCESS;
	if(logicalBlock >= 0 && logicalBlock < NUMBER_OF_LOGICAL_BLOCKS)
	{
		memcpy(&EEPROMData.FingerPrint[logicalBlock].fingerPrint, fingerPrint, sizeof(FingerPrint_t));
		writeEEPROM();
	}
	else
	{
		status = STATUS_UNSUPPORTED;
	}

	return status;
}

/**
 * Get the status information and finger print of all
 * logical blocks. Make sure the fingerPrintsOut is
 * large enough to hold all data.
 *
 * sizeof(LogicalBlockStatus_t)*NUMBER_OF_LOGICAL_BLOCKS
 */
void ConfigSettings_GetFingerPrints(uint8_t * fingerPrintsOut)
{
	memcpy(fingerPrintsOut,EEPROMData.FingerPrint, sizeof(LogicalBlockStatus_t)*NUMBER_OF_LOGICAL_BLOCKS);
}


void ConfigSettings_SetHardwareVersion(HardwareVersion_t *hardwareVersion)
{
	memcpy(&EEPROMData.HardwareVerion, hardwareVersion, sizeof(HardwareVersion_t));
	writeEEPROM();
}
void ConfigSettings_GetHardwareVersion(HardwareVersion_t *hardwareVersionOut)
{
	memcpy(hardwareVersionOut, &EEPROMData.HardwareVerion, sizeof(HardwareVersion_t));
}

void ConfigSettings_SetStatusInformation(uint32_t logicalBlk, StatusInformationCommand_t command)
{
	switch(command)
	{
		case LogicalBlk_SetSoftwareValid:
			EEPROMData.FingerPrint[logicalBlk].statusInformation |= isSoftwareValid;
			break;
		case LogicalBlk_SetSoftwareInvalid:
			EEPROMData.FingerPrint[logicalBlk].statusInformation &= ~isSoftwareValid;
			break;
		case LogicalBlk_SetSoftwareMismatch:
			EEPROMData.FingerPrint[logicalBlk].statusInformation |= isSoftwareMismatch;
			break;
		case LogicalBlk_SetSoftwareNoMismatch:
			EEPROMData.FingerPrint[logicalBlk].statusInformation &= ~isSoftwareMismatch;
			break;
		case LogicalBlk_SetHardwareMismatch:
			EEPROMData.FingerPrint[logicalBlk].statusInformation |= isHardwareMismatch;
			break;
		case LogicalBlk_SetHardwareNoMismatch:
			EEPROMData.FingerPrint[logicalBlk].statusInformation &= ~isHardwareMismatch;
			break;
		case LogicalBlk_SetMemeoryErased:
			EEPROMData.FingerPrint[logicalBlk].statusInformation |= isMemeoryErased;
			break;
		case LogicalBlk_SetMemeoryProgrammed:
			EEPROMData.FingerPrint[logicalBlk].statusInformation &= ~isMemeoryErased;
			break;
	}
	writeEEPROM();
}

void ConfigSettings_SetReasonForRestart(RestartReason_t reason)
{
	EEPROMData.ReasonForRestart = reason;
	writeEEPROM();
}

RestartReason_t ConfigSettings_GetReasonForRestart()
{
	return EEPROMData.ReasonForRestart;
}

/**
 * increment the Reprogramming attempt counter,
 * and let the caller know if programming is still allowed or not.
 *
 * Return true if programming is allowed
 * Return false if programming is not allowed
 */
bool ConfigSettings_IncrementReprogrammingAttemptCounter()
{
	bool isProgrammingAllowed = false;
	if(MAX_REPROGRAM_ATTEMPT != EEPROMData.ReprogrammingAttemptCounter)
	{
		isProgrammingAllowed = true;
		EEPROMData.ReprogrammingAttemptCounter++;
		writeEEPROM();
	}
	return isProgrammingAllowed;
}

uint16_t ConfigSettings_GetReprogrammingAttemptCounter()
{
	return EEPROMData.ReprogrammingAttemptCounter;
}

void ConfigSettings_SetConfigFingerPrint(uint8_t * buffer)
{
	memcpy(&EEPROMData.ConfigurationFingerPrint,buffer,sizeof(FingerPrint_t));
	writeEEPROM();
}

void ConfigSettings_GetConfigFingerPrint(uint8_t *buffer)
{
	memcpy(buffer, &EEPROMData.ConfigurationFingerPrint, sizeof(FingerPrint_t));
}

/* Private Function implementations */

/**
 * Read the structure of the EEPROM at the location.
 *
 * Private function, stores the data in private variable
 *
 * Return: isEEPROMValid
 */
bool readEEPROM()
{
	bool isEEPROMValid = false;
	int address = FlashAccess_GetEmulatedEEPROMStartAddress();

	readOnlyVersionAndSize();

	if(EEPROMData.EEPromSize != 0xFFFF && EEPROMData.EEPromSize < MAX_EEPROM_SIZE)
	{
		memcpy(&EEPROMData,(void *)address,EEPROMData.EEPromSize);
		isEEPROMValid = true;
	}
	return isEEPROMValid;
}

/**
 * Write the private struct for the EEPROM into
 * the non-volatile memeory address.
 */
void writeEEPROM()
{
	int address = FlashAccess_GetEmulatedEEPROMStartAddress();
	int ret = FlashAccess_WriteEmulatedEEPROM(address, sizeof(EEPROMData_t), (uint8_t*)&EEPROMData);
    DEV_ASSERT(STATUS_SUCCESS == ret);
}

void setDefaults()
{
	byte_T msgPartNumber[] = {"4240729C1"};
	byte_T msgSerailNumber[] = {"123456789a"};


	EEPROMData.EEPromVersion = 0;
	EEPROMData.EEPromSize = 0;
	memset(EEPROMData.solenoidMap, 0, SOLENOID_MAP_SIZE);
	memset(EEPROMData.uds_nmTiming, 0, TIMING_SIZE);
	EEPROMData.Security_FalseAccessAttempt = false;
	EEPROMData.Security_ExtraSeedValueForRand = 0;
	EEPROMData.SessionControl = DefaultSession;
	// set Finger print to 0xFF per A0010023099 section 5.2.17
	memset(&EEPROMData.FingerPrint, 0xFF,sizeof(LogicalBlockStatus_t)*NUMBER_OF_LOGICAL_BLOCKS);
	EEPROMData.FingerPrint[0].statusInformation = 0;
	EEPROMData.FingerPrint[1].statusInformation = 0;
	EEPROMData.ReprogrammingAttemptCounter = 0;
	EEPROMData.HistoricalInterrogationRecord = 0;
	EEPROMData.VINOdometerCounter =0;
	EEPROMData.VINOdometerCounterLimit =0xFA;
	EEPROMData.ConfigurationWriteCounter =0;
	EEPROMData.AdjustBlockSizeandSTminParameter =0;
	EEPROMData.CompatibilityList =0;
	EEPROMData.ActiveDiagnosticInformation =0;
	EEPROMData.ECUConfiguration =0;
	EEPROMData.DiagnosticSpecificationInformation =0;
	memcpy(EEPROMData.ECUSerialNumber,msgSerailNumber, 10);
	memcpy(EEPROMData.NavistarPartNumber,msgPartNumber, 9);

	memset(EEPROMData.VINCurrent,0x41, VIN_SIZE);
	memset(EEPROMData.VINOriginal,0x41, VIN_SIZE);
}

void setDefaultsParameters()
{
	memset(EEPROMData.solenoidMap, 0, SOLENOID_MAP_SIZE);
	memset(EEPROMData.uds_nmTiming, 0, TIMING_SIZE);
}

void readOnlyVersionAndSize()
{
	int address = FlashAccess_GetEmulatedEEPROMStartAddress();
	memcpy(&EEPROMData,(void *)address,VERSION_AND_SIZE_SIZE);
}


