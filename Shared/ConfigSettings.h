/*
 * ConfigSettings.h
 *
 *  Created on: Jul 26, 2019
 *      Author: jcrannell-ash
 */

#ifndef CONFIGSETTINGS_H__
#define CONFIGSETTINGS_H__

#include <stdbool.h>
#include <stdint.h>
#include "ECP_UDS.h"

#define SOLENOID_MAP_SIZE 20
#define DISCRETE_MAP_SIZE 18
#define HEIGHT_MAP_SIZE		4
#define TIMING_SIZE 10
#define FINGERPRINT_SIZE 20
#define SERIAL_NUMBER_SIZE 10

#define VERSION_AND_SIZE_SIZE 3
/* In production update this version number so if in the future you
 * need to rearrange the system, you know what EEPROM storage they have */
#define EEPROM_VERSION 2

#define NUMBER_OF_LOGICAL_BLOCKS 2

#define MAX_REPROGRAM_ATTEMPT 0xFFFF
#define VIN_SIZE	17

typedef enum
{
	isSoftwareValid = 0x01,
	isSoftwareMismatch = 0x02,
	isHardwareMismatch = 0x04,
	isMemeoryErased = 0x08,
}statusInformationBits_t;

typedef enum
{
	RestartReason_None = 0,
	RestartReason_ClearReason = 0,
	RestartReason_SessionControl_DefaultSession,
	RestartReason_ECUReset_HardReset,
} RestartReason_t;

typedef enum
{
	LogicalBlk_SetSoftwareValid,
	LogicalBlk_SetSoftwareInvalid,
	LogicalBlk_SetSoftwareMismatch,
	LogicalBlk_SetSoftwareNoMismatch,
	LogicalBlk_SetHardwareMismatch,
	LogicalBlk_SetHardwareNoMismatch,
	LogicalBlk_SetMemeoryErased,
	LogicalBlk_SetMemeoryProgrammed,
}StatusInformationCommand_t;

typedef struct __attribute__ ((packed))
{
	uint8_t SupplierIdentification[2];
	uint8_t Year;
	uint8_t Month;
	uint8_t Day;
	uint32_t DiagnosticToolSerialNumber;
}FingerPrint_t;

typedef struct __attribute__ ((packed))
{
	uint8_t year;
	uint8_t week;
	uint8_t patch;
}HardwareVersion_t;

typedef struct __attribute__ ((packed))
{
	uint8_t statusInformation; //statusInformationBits_t
	FingerPrint_t fingerPrint;
} LogicalBlockStatus_t;

int ConfigSettings_init();
bool ConfigSettings_GetFalseAccessAttempt();
void ConfigSettings_SetFalseAccessAttempt(bool input);
int ConfigSettings_GetExtraSeedValueForRand();
void ConfigSettings_SetExtraSeedValueForRand(int value);

void ConfigSettings_GetSerialNumber(uint8_t* ECUSN);
void ConfigSettings_SetSerialNumber(uint8_t* ECUSN);

void ConfigSettings_GetNavistarELAMPartNumber(uint8_t* ECUSN);
void ConfigSettings_SetNavistarELAMPartNumber(uint8_t* ECUSN);


void ConfigSettings_GetSolenoidMap(uint8_t* solenoidMap);
void ConfigSettings_SetSolenoidMap(uint8_t* solenoidMap);
void ConfigSettings_GetDiscreteMap(uint8_t* solenoidMap);
void ConfigSettings_SetDiscreteMap(uint8_t* solenoidMap);
DiagnosticSessionTypes ConfigSettings_GetSessionControl();
void ConfigSettings_SetSessionControl(DiagnosticSessionTypes value);
uint8_t ConfigSettings_StatusInformation(uint32_t logicalBlk);

int ConfigSettings_SetFingerPrint(uint8_t logicalBlock, uint8_t * fingerPrint);
void ConfigSettings_GetFingerPrints(uint8_t * fingerPrintsOut);

void ConfigSettings_SetHardwareVersion(HardwareVersion_t *hardwareVersion);
void ConfigSettings_GetHardwareVersion(HardwareVersion_t *hardwareVersionOut);

void ConfigSettings_SetStatusInformation(uint32_t logicalBlk, StatusInformationCommand_t command);

void ConfigSettings_SetReasonForRestart(RestartReason_t reason);
RestartReason_t ConfigSettings_GetReasonForRestart();

bool ConfigSettings_IncrementReprogrammingAttemptCounter();
uint16_t ConfigSettings_GetReprogrammingAttemptCounter();

void ConfigSettings_SetConfigFingerPrint(uint8_t * buffer);
void ConfigSettings_GetConfigFingerPrint(uint8_t * buffer);

void	ConfigSettings_GetVINCurrent(uint8_t *);
void	ConfigSettings_GetVINOriginal(uint8_t *);
uint8_t ConfigSettings_GetVINOdometerCounterLimit(void);
uint8_t ConfigSettings_GetVINOdometerCounter(void);
void ConfigSettings_SetVINOdometerCounterLimit(uint8_t *);
void ConfigSettings_SetVINOdometerCounter(uint8_t *);
void ConfigSettings_SetVINOriginal(uint8_t *);
void ConfigSettings_SetVINCurrent(uint8_t *);
void setDefaults();
void setDefaultsParameters();

void ConfigSettings_SetHeightMap(float* heightMap);
void ConfigSettings_GetHeightMap(float* heightMap);


void ConfigSettings_SetSpeed(uint8_t highSpeed, uint8_t lowSpeed);
void ConfigSettings_GetSpeed(uint8_t highSpeed, uint8_t lowSpeed);

uint8_t	backdoor;

#endif /* CONFIGSETTINGS_H__ */
