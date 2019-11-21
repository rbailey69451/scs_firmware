/*
 * securityAccess.h
 *
 *  Created on: Jul 25, 2019
 *      Author: jcrannell-ash
 */

#ifndef SRC_SECURITYACCESS_H_
#define SRC_SECURITYACCESS_H_

#include <stdbool.h>

#define SECURITY_KEY_A 0x3B81
#define SECURITY_KEY_B 0x6F2E
#define SECURITY_KEY_C 0x81A4

typedef enum
{
	SA_NOT_APPLICABLE,
	SA_PROTECTED_ENGINEERING_ACCESS,
	SA_ANTI_THEFT_ECU_INITALIZATION,
	SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9,
	SA_SPECIAL_VEHICLE_ASSEMBLY_PLANT_FUNCTIONS,
	SA_SPECIAL_FUNCTIONS,
	SA_ONLINE_SEED_AND_KEY_PROCESS,
	SA_ECU_FLASH_MEMORY_REPROGRAMMING,
	SA_END_OF_LIFE_ACTIVATION_OF_PYROTECHNIC_DEVICES,
	SA_SUPPLIER_SPECIFIC_FUNCTIONS,
	SA_NUMBER_OF_ACCESS_TYPES
}SecurityAccessTypes_t;

typedef enum
{
	SA_LEVEL_NOT_APPLICABLE,
	SA_LEVEL_ENGINEERING_DEVELOPMENT,
	SA_LEVEL_MANUFACTURING_PRODUCTION,
	SA_LEVEL_SERVICE,
	SA_LEVEL_OTHER,
}SecurityLevel_t;

typedef enum
{
	SA_NO_RESPONSE,
	SA_DENIED,
	SA_TIME_DELAY_NOT_EXPIRED,
	SA_REQUEST_SEQUENCE_ERROR,
	SA_SEED_GENERATED,
	SA_POSITIVE_RESPONSE,
	SA_INVALID_KEY,
	SA_ACCESS_ALLOWED,
	SA_INCORRECT_MSG_LENGTH,
}SecurityAccessResponse_t;

void securityAccess_Init();
uint16_t securityAccess_RequestSeed(SecurityAccessTypes_t accessType, SecurityAccessResponse_t* outputResponse);
SecurityAccessResponse_t securityAccess_SendKey(SecurityAccessTypes_t accessType, uint16_t givenKey);
bool securityAccess_isLocked(SecurityLevel_t SecurityLevelRequired);
void securityAccess_ResetSecurity();
uint16_t Security_GetKeyForChild(uint8_t *seed, SecurityAccessTypes_t accessType);

#endif /* SRC_SECURITYACCESS_H_ */
