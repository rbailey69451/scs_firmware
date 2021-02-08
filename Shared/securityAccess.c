/*
 * securityAccess.c
 *
 *  Created on: Jul 25, 2019
 *      Author: jcrannell-ash
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "FreeRTOS.h"
#include "task.h"

#include "securityAccess.h"

#include "ConfigSettings.h"

/* Private Structures/Enums */
typedef enum
{
	ECU_POWER_UP,
	LOCKED_TIMER_ACTIVE,
	LOCKED_TIMER_INACTIVE,
	LOCKED_SEED_GENERATED,
	UNLOCKED,
}securityAccessStates_t;

typedef enum
{
	SA_INIT,
	SA_REQUEST_SEED,
	SA_SEND_KEY,
	SA_IS_LOCKED,
	SA_EXIT_SECURITY,
	SA_SECURITY_TIMEOUT,
}securityAccessCommands_t;

typedef struct
{
	bool isSupported;

	bool isAccess_EngineeringDevelopment;
	bool isAccess_ManufacturingProduction;
	bool isAccess_Service;
	bool isAccess_Other;

	uint16_t Key_a;
	uint16_t Key_b;
	uint16_t Key_c;
	int formula;
}AccessType_Data_t;

AccessType_Data_t AccessTypes[SA_NUMBER_OF_ACCESS_TYPES];

/* Private function declarations */
int getKeyForumula1_DPRS2173(uint16_t seed, uint16_t a, uint16_t b, uint16_t c);
int getKeyForumula2_DPRS2174(uint16_t seed, uint16_t a, uint16_t b, uint16_t c);
int getKeyForumula3_DPRS2175(uint16_t seed, uint16_t a, uint16_t b, uint16_t c);
SecurityAccessResponse_t securityAccess_StateMachine(securityAccessCommands_t command, SecurityAccessTypes_t accessType, SecurityLevel_t securityLevel, uint16_t givenKey);
bool isKeyCorrect(SecurityAccessTypes_t accessType, uint16_t suppliedKey);
uint16_t generateSeed(SecurityAccessTypes_t accessType);
bool isFeaturedAllowed(SecurityAccessTypes_t accessType, SecurityLevel_t securityLevel);
static void Security_SecurityFailCallBack( TimerHandle_t xTimer );

/* Private Variables */
securityAccessStates_t currentState = ECU_POWER_UP;
uint16_t currentSeed = 0xFFFF;
SecurityAccessTypes_t seedGeneratedForWhichAccessType = SA_NUMBER_OF_ACCESS_TYPES;
TimerHandle_t SecurityTimer = NULL;

/* Public functions */
void securityAccess_Init()
{
	/*Get the devices Unique ID.*/
	SIM_MemMapPtr temp;
	temp = (void *)SIM_BASE;

	/* Set the Random number seed */
	srand((xTaskGetTickCount() + ConfigSettings_GetExtraSeedValueForRand()) ^ temp->UIDH ^ temp->UIDL ^ temp->UIDMH ^ temp->UIDML );

	/* For future randomness add the first rand() to the EEPROM */
	ConfigSettings_SetExtraSeedValueForRand(rand());

	/*SA_PROTECTED_ENGINEERING_ACCESS*/
	AccessTypes[SA_PROTECTED_ENGINEERING_ACCESS].isSupported=true;
	AccessTypes[SA_PROTECTED_ENGINEERING_ACCESS].isAccess_EngineeringDevelopment=true;
	AccessTypes[SA_PROTECTED_ENGINEERING_ACCESS].isAccess_ManufacturingProduction=true;
	AccessTypes[SA_PROTECTED_ENGINEERING_ACCESS].isAccess_Service=true;
	AccessTypes[SA_PROTECTED_ENGINEERING_ACCESS].isAccess_Other=false;
	AccessTypes[SA_PROTECTED_ENGINEERING_ACCESS].Key_a=0xA806;
	AccessTypes[SA_PROTECTED_ENGINEERING_ACCESS].Key_b=0;
	AccessTypes[SA_PROTECTED_ENGINEERING_ACCESS].Key_c=0x91DB;
	AccessTypes[SA_PROTECTED_ENGINEERING_ACCESS].formula=1;

	AccessTypes[SA_ANTI_THEFT_ECU_INITALIZATION].isSupported=false;
	AccessTypes[SA_ANTI_THEFT_ECU_INITALIZATION].isAccess_EngineeringDevelopment=true;
	AccessTypes[SA_ANTI_THEFT_ECU_INITALIZATION].isAccess_ManufacturingProduction=true;
	AccessTypes[SA_ANTI_THEFT_ECU_INITALIZATION].isAccess_Service=true;
	AccessTypes[SA_ANTI_THEFT_ECU_INITALIZATION].isAccess_Other=false;
	AccessTypes[SA_ANTI_THEFT_ECU_INITALIZATION].Key_a=0;
	AccessTypes[SA_ANTI_THEFT_ECU_INITALIZATION].Key_b=0;
	AccessTypes[SA_ANTI_THEFT_ECU_INITALIZATION].Key_c=0;
	AccessTypes[SA_ANTI_THEFT_ECU_INITALIZATION].formula=1;

	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9].isSupported=false;
	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9].isAccess_EngineeringDevelopment=true;
	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9].isAccess_ManufacturingProduction=true;
	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9].isAccess_Service=true;
	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9].isAccess_Other=false;
	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9].Key_a=0x3b96;
	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9].Key_b=0xcc81;
	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9].Key_c=0xf791;
	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9].formula=1;

	AccessTypes[SA_SPECIAL_VEHICLE_ASSEMBLY_PLANT_FUNCTIONS].isSupported=false;
	AccessTypes[SA_SPECIAL_VEHICLE_ASSEMBLY_PLANT_FUNCTIONS].isAccess_EngineeringDevelopment=true;
	AccessTypes[SA_SPECIAL_VEHICLE_ASSEMBLY_PLANT_FUNCTIONS].isAccess_ManufacturingProduction=true;
	AccessTypes[SA_SPECIAL_VEHICLE_ASSEMBLY_PLANT_FUNCTIONS].isAccess_Service=false;
	AccessTypes[SA_SPECIAL_VEHICLE_ASSEMBLY_PLANT_FUNCTIONS].isAccess_Other=false;
	AccessTypes[SA_SPECIAL_VEHICLE_ASSEMBLY_PLANT_FUNCTIONS].Key_a=0;
	AccessTypes[SA_SPECIAL_VEHICLE_ASSEMBLY_PLANT_FUNCTIONS].Key_b=0;
	AccessTypes[SA_SPECIAL_VEHICLE_ASSEMBLY_PLANT_FUNCTIONS].Key_c=0;
	AccessTypes[SA_SPECIAL_VEHICLE_ASSEMBLY_PLANT_FUNCTIONS].formula=1;

	AccessTypes[SA_SPECIAL_FUNCTIONS].isSupported=false;
	AccessTypes[SA_SPECIAL_FUNCTIONS].isAccess_EngineeringDevelopment=true;
	AccessTypes[SA_SPECIAL_FUNCTIONS].isAccess_ManufacturingProduction=true;
	AccessTypes[SA_SPECIAL_FUNCTIONS].isAccess_Service=true;
	AccessTypes[SA_SPECIAL_FUNCTIONS].isAccess_Other=false;
	AccessTypes[SA_SPECIAL_FUNCTIONS].Key_a=0;
	AccessTypes[SA_SPECIAL_FUNCTIONS].Key_b=0;
	AccessTypes[SA_SPECIAL_FUNCTIONS].Key_c=0;
	AccessTypes[SA_SPECIAL_FUNCTIONS].formula=1;

	AccessTypes[SA_ONLINE_SEED_AND_KEY_PROCESS].isSupported=false;
	AccessTypes[SA_ONLINE_SEED_AND_KEY_PROCESS].isAccess_EngineeringDevelopment=true;
	AccessTypes[SA_ONLINE_SEED_AND_KEY_PROCESS].isAccess_ManufacturingProduction=true;
	AccessTypes[SA_ONLINE_SEED_AND_KEY_PROCESS].isAccess_Service=true;
	AccessTypes[SA_ONLINE_SEED_AND_KEY_PROCESS].isAccess_Other=true;
	AccessTypes[SA_ONLINE_SEED_AND_KEY_PROCESS].Key_a=0;
	AccessTypes[SA_ONLINE_SEED_AND_KEY_PROCESS].Key_b=0;
	AccessTypes[SA_ONLINE_SEED_AND_KEY_PROCESS].Key_c=0;
	AccessTypes[SA_ONLINE_SEED_AND_KEY_PROCESS].formula=1;

	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING].isSupported=false;
	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING].isAccess_EngineeringDevelopment=true;
	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING].isAccess_ManufacturingProduction=true;
	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING].isAccess_Service=true;
	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING].isAccess_Other=false;
	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING].Key_a=0x3B81;
	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING].Key_b=0x6F2E;
	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING].Key_c=0x81A4;
	AccessTypes[SA_ECU_FLASH_MEMORY_REPROGRAMMING].formula=1;

	AccessTypes[SA_SPECIAL_FUNCTIONS].isSupported=false;
	AccessTypes[SA_SPECIAL_FUNCTIONS].isAccess_EngineeringDevelopment=true;
	AccessTypes[SA_SPECIAL_FUNCTIONS].isAccess_ManufacturingProduction=true;
	AccessTypes[SA_SPECIAL_FUNCTIONS].isAccess_Service=true;
	AccessTypes[SA_SPECIAL_FUNCTIONS].isAccess_Other=false;
	AccessTypes[SA_SPECIAL_FUNCTIONS].Key_a=0;
	AccessTypes[SA_SPECIAL_FUNCTIONS].Key_b=0;
	AccessTypes[SA_SPECIAL_FUNCTIONS].Key_c=0;
	AccessTypes[SA_SPECIAL_FUNCTIONS].formula=1;

	AccessTypes[SA_END_OF_LIFE_ACTIVATION_OF_PYROTECHNIC_DEVICES].isSupported=false;
	AccessTypes[SA_END_OF_LIFE_ACTIVATION_OF_PYROTECHNIC_DEVICES].isAccess_EngineeringDevelopment=false;
	AccessTypes[SA_END_OF_LIFE_ACTIVATION_OF_PYROTECHNIC_DEVICES].isAccess_ManufacturingProduction=false;
	AccessTypes[SA_END_OF_LIFE_ACTIVATION_OF_PYROTECHNIC_DEVICES].isAccess_Service=false;
	AccessTypes[SA_END_OF_LIFE_ACTIVATION_OF_PYROTECHNIC_DEVICES].isAccess_Other=true;
	AccessTypes[SA_END_OF_LIFE_ACTIVATION_OF_PYROTECHNIC_DEVICES].Key_a=0;
	AccessTypes[SA_END_OF_LIFE_ACTIVATION_OF_PYROTECHNIC_DEVICES].Key_b=0;
	AccessTypes[SA_END_OF_LIFE_ACTIVATION_OF_PYROTECHNIC_DEVICES].Key_c=0;
	AccessTypes[SA_END_OF_LIFE_ACTIVATION_OF_PYROTECHNIC_DEVICES].formula=1;

	AccessTypes[SA_SUPPLIER_SPECIFIC_FUNCTIONS].isSupported=false;
	AccessTypes[SA_SUPPLIER_SPECIFIC_FUNCTIONS].isAccess_EngineeringDevelopment=false;
	AccessTypes[SA_SUPPLIER_SPECIFIC_FUNCTIONS].isAccess_ManufacturingProduction=false;
	AccessTypes[SA_SUPPLIER_SPECIFIC_FUNCTIONS].isAccess_Service=false;
	AccessTypes[SA_SUPPLIER_SPECIFIC_FUNCTIONS].isAccess_Other=true;
	AccessTypes[SA_SUPPLIER_SPECIFIC_FUNCTIONS].Key_a=0;
	AccessTypes[SA_SUPPLIER_SPECIFIC_FUNCTIONS].Key_b=0;
	AccessTypes[SA_SUPPLIER_SPECIFIC_FUNCTIONS].Key_c=0;
	AccessTypes[SA_SUPPLIER_SPECIFIC_FUNCTIONS].formula=1;

	SecurityTimer = xTimerCreate( "SecFailTimer",          /* A text name, purely to help debugging. */
									pdMS_TO_TICKS(10000),     							/* The timer period (ms). */
									false,                        /* This is an auto-reload timer? */
									(void*) 0,             	/* The ID is used, as the LED number so set it to that. */
									Security_SecurityFailCallBack		/* The callback function. */
								  );
		configASSERT(SecurityTimer );

	//Now that the timer is configured, lets start it if we need to.
	securityAccess_StateMachine(SA_INIT, SA_NOT_APPLICABLE,SA_LEVEL_NOT_APPLICABLE,0);
}

/* API call to return a Seed
 *
 * Function: flashloader_GetSeed
 * Input: 	none
 * Return: 	2 byte random number
 * Notes: a seed of zero indicates programming is unlocked
 */
uint16_t securityAccess_RequestSeed(SecurityAccessTypes_t accessType, SecurityAccessResponse_t* outputResponse)
{

	*outputResponse = securityAccess_StateMachine(SA_REQUEST_SEED,accessType,SA_LEVEL_NOT_APPLICABLE, 0);
	return currentSeed;
}

/* API call to validate key
*
 * Function: flashloader_CheckKey
 * Input: 	key to be validated
 * Return: 	0 if valid, 1 if invalid
 * Notes:
 */
SecurityAccessResponse_t securityAccess_SendKey(SecurityAccessTypes_t accessType, uint16_t givenKey)
{
	return securityAccess_StateMachine(SA_SEND_KEY, accessType, SA_LEVEL_NOT_APPLICABLE, givenKey);
}

/* API call to see if flashloader is locked
*
 * Function: flashloader_isLocked
 * Input: 	none
 * Return: 	true if locked, false if unlocked
 * Notes:
 */
bool securityAccess_isLocked(SecurityLevel_t securityLevel)
{
	if (backdoor==1)
	{
		return false;
	}
	else
	{
		if (securityAccess_StateMachine(SA_IS_LOCKED, SA_NOT_APPLICABLE, securityLevel, 0) == SA_ACCESS_ALLOWED)
		{
			return false;
		}
		return true;
	}
}

static void securityAccess_initalizeTimer()
{
	xTimerStart(SecurityTimer, 0 );
}

/* Gives the ability for outside entities to request
 * the securityAccess code return to Locked state.
 *
 * DPRS 1386 & 1385
 */
void securityAccess_ResetSecurity()
{
	securityAccess_StateMachine(SA_EXIT_SECURITY, SA_NOT_APPLICABLE, SA_LEVEL_NOT_APPLICABLE, 0);
}

int getKeyForumula1_DPRS2173(uint16_t seed, uint16_t a, uint16_t b, uint16_t c)
{
//	uint16_t key;
//	key = ((a*seed)+c)%(0x10000);
//	return key;

    uint16_t KeyResult = 0;
    KeyResult = (seed << 8) | (seed >> (sizeof(seed)*8 - 8));  // Left Barrel shift seed by 8 bits
    KeyResult = ~KeyResult;                               // Complement the value
    KeyResult = KeyResult * 0x05;                         // Multiply by 5
    KeyResult = KeyResult & 0xa5a5;                       // AND with 0xa5a5
    KeyResult = KeyResult & 0xFFFF;                       // 16 LSB bits
    return KeyResult;

}


int getKeyForumula2_DPRS2174(uint16_t seed, uint16_t a, uint16_t b, uint16_t c)
{
	uint16_t key;
	key = ((a*seed*seed)+(b*seed)+c)%(0x10000);
	return key;
}

int getKeyForumula3_DPRS2175(uint16_t seed, uint16_t a, uint16_t b, uint16_t c)
{
	uint16_t key;
	key = (((seed<<a)+c)>>b)%(0x10000);
	return key;
}

/* Private Functions */

SecurityAccessResponse_t securityAccess_StateMachine(securityAccessCommands_t command, SecurityAccessTypes_t accessType, SecurityLevel_t securityLevel, uint16_t givenKey)
{
	securityAccessStates_t nextState = currentState;
	SecurityAccessResponse_t response = SA_NO_RESPONSE;

	//DPRS 1371 -- has it been 10 seconds since we transitioned to this state?
	if(SA_SECURITY_TIMEOUT == command  && currentState == LOCKED_TIMER_ACTIVE)
	{
		ConfigSettings_SetFalseAccessAttempt(false);
		currentState = LOCKED_TIMER_INACTIVE;
		nextState = currentState;
	}

	switch(currentState)
	{
	case ECU_POWER_UP:
		if(ConfigSettings_GetFalseAccessAttempt())
		{
			//DPRS 1358
			securityAccess_initalizeTimer();
			nextState = LOCKED_TIMER_ACTIVE;
		}
		else
		{
			//DPRS 1357
			nextState = LOCKED_TIMER_INACTIVE;
		}
		break;
	case LOCKED_TIMER_ACTIVE:
		//DPRS 1762
		if(command == SA_IS_LOCKED)
		{
			//Return Security Access Denied
			response = SA_DENIED;
		}
		//DPRS 1369
		if(command == SA_REQUEST_SEED)
		{
			securityAccess_initalizeTimer();
			//Return Required Time Delay Not Expired
			response = SA_TIME_DELAY_NOT_EXPIRED;
		}
		//DPRS 1370
		if(command == SA_SEND_KEY)
		{
			securityAccess_initalizeTimer();
			//Return Request Sequence Error
			response = SA_REQUEST_SEQUENCE_ERROR;
		}

		break;
	case LOCKED_TIMER_INACTIVE:
		//DPRS 1360
		if(command == SA_SEND_KEY)
		{
			//Return Request Sequence Error
			response = SA_REQUEST_SEQUENCE_ERROR;
		}

		//DPRS 1361
		if(command == SA_IS_LOCKED)
		{
			//Return "Security Access Denied"
			response = SA_DENIED;
		}

		//DPRS 1362
		if(command == SA_REQUEST_SEED)
		{
			if( AccessTypes[accessType].isSupported )
			{
				//Generate the seed and transisiton states
				generateSeed(accessType);
				nextState = LOCKED_SEED_GENERATED;
				response = SA_SEED_GENERATED;
			}
			else
			{
				response = SA_DENIED;
			}
		}

		break;
	case LOCKED_SEED_GENERATED:
		//DPRS 1744
		if(command == SA_SEND_KEY) // && security access level is same
		{
			//DPRS 1929
			if(seedGeneratedForWhichAccessType != accessType)
			{
				//Return Request Sequence Error
				response = SA_REQUEST_SEQUENCE_ERROR;
			}
			//DPRS 1744
			else if(isKeyCorrect(accessType, givenKey))
			{
				//Return Positive Response
				response = SA_POSITIVE_RESPONSE;
				nextState = UNLOCKED;
			}
			//DPRS 1380
			else
			{
				//negative response message "Invalid Key"
				response = SA_INVALID_KEY;
				ConfigSettings_SetFalseAccessAttempt(true);
				nextState = LOCKED_TIMER_ACTIVE;
			}
		}
		//DPRS 1377
		if(command == SA_IS_LOCKED)
		{
			//return Security Access Denied
			response = SA_DENIED;
		}

		//DPRS 1378
		if(command == SA_REQUEST_SEED && seedGeneratedForWhichAccessType == accessType) // && Same Security Level
		{
			//Return the same Seed Value
			response = SA_SEED_GENERATED;
		}

		//DPRS 1382
		if(command == SA_REQUEST_SEED && seedGeneratedForWhichAccessType != accessType) // && Different Security Level
		{
			//Return Request Sequence Error
			response = SA_REQUEST_SEQUENCE_ERROR;
		}
		break;
	case UNLOCKED:
		//DPRS 1385 & DPRS 1386
		if(command == SA_EXIT_SECURITY)
		{
			nextState = LOCKED_TIMER_INACTIVE;
		}
		//DPRS 1387
		if(command == SA_REQUEST_SEED && seedGeneratedForWhichAccessType == accessType) // && SAME Access Level
		{
			//Positive Response with a seed value of all Zero
			currentSeed = 0;
			response = SA_SEED_GENERATED;
		}
		//DPRS 1389
		if(command == SA_SEND_KEY)
		{
			//Return Request Sequence Error
			response = SA_REQUEST_SEQUENCE_ERROR;
		}
		//DPRS 1390
		if(command == SA_IS_LOCKED && isFeaturedAllowed(seedGeneratedForWhichAccessType, securityLevel)) // && Feature is for us
		{
			response = SA_ACCESS_ALLOWED;
		}
		//DPRS 1391
		if(command == SA_IS_LOCKED && !isFeaturedAllowed(seedGeneratedForWhichAccessType, securityLevel)) // && different security access level
		{
			//return negative response message --> Security Access Denied
			response = SA_DENIED;
		}

		//DPRS 1393
		if(command == SA_REQUEST_SEED && seedGeneratedForWhichAccessType != accessType) // && Different ACCESS LEVEL
		{
			//Generate the seed and transisiton states
			response = SA_SEED_GENERATED;
			nextState = LOCKED_SEED_GENERATED;
		}

		break;
	default:
		break;
	}

	//DPRS 1367 -- If we are transitioning to
	//LOCKED_TIMER_ACTIVE we need to initialize
	//the 10 second timer
	if(nextState == LOCKED_TIMER_ACTIVE &&
	   currentState != LOCKED_TIMER_ACTIVE)
	{
		securityAccess_initalizeTimer();
	}

	currentState = nextState;
	return response;
}

bool isKeyCorrect(SecurityAccessTypes_t accessType, uint16_t suppliedKey)
{
	int formula = AccessTypes[accessType].formula;

	uint16_t calculatedKey = 0;
	if(formula == 1)
	{
		calculatedKey = getKeyForumula1_DPRS2173(currentSeed, AccessTypes[accessType].Key_a, AccessTypes[accessType].Key_b, AccessTypes[accessType].Key_c);
	}
	else if (formula ==2)
	{
		calculatedKey = getKeyForumula2_DPRS2174(currentSeed, AccessTypes[accessType].Key_a, AccessTypes[accessType].Key_b, AccessTypes[accessType].Key_c);
	}
	else
	{
		calculatedKey = getKeyForumula3_DPRS2175(currentSeed, AccessTypes[accessType].Key_a, AccessTypes[accessType].Key_b, AccessTypes[accessType].Key_c);
	}

#ifdef DEBUG
	// debug back door
	if (suppliedKey == 0x1988) {
		calculatedKey = suppliedKey;
	}
#endif

	if(suppliedKey == calculatedKey)
	{
		return true;
	}
	return false;
}

uint16_t generateSeed(SecurityAccessTypes_t accessType)
{
	uint16_t seed = rand()%(0x10000);
	/* The generated seed is not allowed to be either 0 or 0xFFFF.
	 * I decided to call the function recursively until the
	 * function generated an allowed value.
	 * I  don't feel comfortable doing this, but see no other
	 * easy way forward.
	 */
	if(seed == 0 || seed == 0xFFFF)
	{
		seed = generateSeed(accessType);
	}
	currentSeed = seed;
	seedGeneratedForWhichAccessType = accessType;
	return seed;
}

bool isFeaturedAllowed(SecurityAccessTypes_t accessType, SecurityLevel_t securityLevel)
{
	if(securityLevel == SA_LEVEL_ENGINEERING_DEVELOPMENT)
		return AccessTypes[accessType].isAccess_EngineeringDevelopment;
	if(securityLevel == SA_LEVEL_MANUFACTURING_PRODUCTION)
		return AccessTypes[accessType].isAccess_ManufacturingProduction;
	if(securityLevel == SA_LEVEL_SERVICE)
		return AccessTypes[accessType].isAccess_Service;
	if(securityLevel == SA_LEVEL_OTHER)
		return AccessTypes[accessType].isAccess_Other;
	return false;
}

static void Security_SecurityFailCallBack( TimerHandle_t xTimer )
{
	securityAccess_StateMachine(SA_SECURITY_TIMEOUT, SA_NOT_APPLICABLE,SA_LEVEL_NOT_APPLICABLE,0);
}

uint16_t Security_GetKeyForChild(uint8_t *seedArray, SecurityAccessTypes_t accessType)
{
	int formula = AccessTypes[accessType].formula;


	uint16_t seed = (((uint16_t)seedArray[0]) << 8);
	seed = (((uint16_t)seedArray[1]) << 0)  | seed;

	uint16_t calculatedKey = 0;
	if(formula == 1)
	{
		calculatedKey = getKeyForumula1_DPRS2173(seed, AccessTypes[accessType].Key_a, AccessTypes[accessType].Key_b, AccessTypes[accessType].Key_c);
	}
	else if (formula ==2)
	{
		calculatedKey = getKeyForumula2_DPRS2174(seed, AccessTypes[accessType].Key_a, AccessTypes[accessType].Key_b, AccessTypes[accessType].Key_c);
	}
	else
	{
		calculatedKey = getKeyForumula3_DPRS2175(seed, AccessTypes[accessType].Key_a, AccessTypes[accessType].Key_b, AccessTypes[accessType].Key_c);
	}

	return calculatedKey;
}
