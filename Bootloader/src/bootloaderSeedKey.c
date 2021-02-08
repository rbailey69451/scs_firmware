/*
 * bootloaderSeedKey.c
 *
 *  Created on: Sep 5, 2019
 *      Author: jcrannell-ash
 */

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

/* Private function declarations */
static int getKey(uint64_t seed, uint32_t kA, uint32_t kC, uint32_t KeyK);
static SecurityAccessResponse_t securityAccess_StateMachine(securityAccessCommands_t command, uint32_t givenKey);
static bool isKeyCorrect(uint32_t suppliedKey);
static uint64_t generateSeed();
static void securityAccess_initalizeTimer();
static void BootloaderSecurity_SecurityFailCallBack( TimerHandle_t xTimer );

/* Private Variables */
static securityAccessStates_t currentState = ECU_POWER_UP;
static uint64_t currentSeed = 0xFFFFFFFFFFFFFFFF;
TimerHandle_t BL_SecurityTimer = NULL;

/* Public functions */
void BootloaderSeedKey_Init()
{
	/*Get the devices Unique ID.*/
	SIM_MemMapPtr temp;
	temp = (void *)SIM_BASE;

	/* Set the Random number seed */
	srand((xTaskGetTickCount() + ConfigSettings_GetExtraSeedValueForRand()) ^ temp->UIDH ^ temp->UIDL ^ temp->UIDMH ^ temp->UIDML );

	/* For future randomness add the first rand() to the EEPROM */
	ConfigSettings_SetExtraSeedValueForRand(rand());

	BL_SecurityTimer = xTimerCreate( "BootLdr_SecFailTimer",          /* A text name, purely to help debugging. */
								pdMS_TO_TICKS(10000),     							/* The timer period (ms). */
								false,                        /* This is an auto-reload timer? */
								(void*) 0,             	/* The ID is used, as the LED number so set it to that. */
								BootloaderSecurity_SecurityFailCallBack		/* The callback function. */
							  );
	configASSERT( BL_SecurityTimer );

	//Now that the timer is configured, lets start it if we need to.
	securityAccess_StateMachine(SA_INIT, 0);
}

/* API call to return a Seed
 *
 * Function: flashloader_GetSeed
 * Input: 	none
 * Return: 	2 byte random number
 * Notes: a seed of zero indicates programming is unlocked
 */
uint64_t BootloaderSeedKey_RequestSeed( SecurityAccessResponse_t* outputResponse)
{

	*outputResponse = securityAccess_StateMachine(SA_REQUEST_SEED, 0);
	return currentSeed;
}

/* API call to validate key
*
 * Function: flashloader_CheckKey
 * Input: 	key to be validated
 * Return: 	0 if valid, 1 if invalid
 * Notes:
 */
SecurityAccessResponse_t BootloaderSeedKey_SendKey(uint32_t givenKey)
{
	return securityAccess_StateMachine(SA_SEND_KEY, givenKey);
}

/* API call to see if flashloader is locked
*
 * Function: flashloader_isLocked
 * Input: 	none
 * Return: 	true if locked, false if unlocked
 * Notes:
 */
bool BootloaderSeedKey_isLocked()
{
	if (!securityAccess_isLocked(SA_LEVEL_ENGINEERING_DEVELOPMENT))
	{
		return false;
	}

	if (securityAccess_StateMachine(SA_IS_LOCKED, 0) == SA_ACCESS_ALLOWED)
	{
		return false;
	}
	return true;
}

/* Gives the ability for outside entities to request
 * the securityAccess code return to Locked state.
 * DPRS 1386 & 1385
 */
void BootloaderSeedKey_ResetSecurity()
{
	securityAccess_StateMachine(SA_EXIT_SECURITY, 0);
}

static void securityAccess_initalizeTimer()
{
	xTimerStart( BL_SecurityTimer, 0 );
}

static int getKey(uint64_t seed, uint32_t kA, uint32_t kC, uint32_t KeyK)
{
	/* the 8 bytes of seed data is actually two seeds SeedX
	 * and SeedY. Split the Seed into two uint32_t values
	 */
	uint32_t SeedX = (seed>>32)&0xFFFFFFFF;
	uint32_t SeedY = (seed>>0)&0xFFFFFFFF;

	// Standard Algorithm of the standard security SW-module
	uint32_t KeyX=((kA * SeedX) + kC);
	uint32_t KeyY=((kA * SeedY) + kC);
	uint32_t KeyResult = KeyX ^ KeyY ^ KeyK;
	return KeyResult;
}

/* Private Functions */

static SecurityAccessResponse_t securityAccess_StateMachine(securityAccessCommands_t command, uint32_t givenKey)
{
	securityAccessStates_t nextState = currentState;
	SecurityAccessResponse_t response = SA_NO_RESPONSE;

	//DPRS 1371 -- has it been 10 seconds since we transitioned to this state?
	if(SA_SECURITY_TIMEOUT == command && currentState == LOCKED_TIMER_ACTIVE)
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
			//Generate the seed and transisiton states
			generateSeed();
			nextState = LOCKED_SEED_GENERATED;
			response = SA_SEED_GENERATED;

		}

		break;
	case LOCKED_SEED_GENERATED:
		//DPRS 1744
		if(command == SA_SEND_KEY) // && security access level is same
		{
			//DPRS 1744
			if(isKeyCorrect(givenKey))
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
		if(command == SA_REQUEST_SEED) // && Same Security Level
		{
			//Return the same Seed Value
			response = SA_SEED_GENERATED;
		}
		break;
	case UNLOCKED:
		//DPRS 1386 & 1385
		if(command == SA_EXIT_SECURITY)
		{
			nextState = LOCKED_TIMER_INACTIVE;
		}
		//DPRS 1387
		if(command == SA_REQUEST_SEED)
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
		if(command == SA_IS_LOCKED)
		{
			response = SA_ACCESS_ALLOWED;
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


uint32_t BootloaderSeedKey_GetKeyForChild(uint8_t *currentSeed, WhatAmI_states child)
{
	uint64_t seed = 0;

	seed = (((uint64_t)currentSeed[0]) << 56) | seed;
	seed = (((uint64_t)currentSeed[1]) << 48) | seed;
	seed = (((uint64_t)currentSeed[2]) << 40) | seed;
	seed = (((uint64_t)currentSeed[3]) << 32) | seed;
	seed = (((uint64_t)currentSeed[4]) << 24) | seed;
	seed = (((uint64_t)currentSeed[5]) << 16) | seed;
	seed = (((uint64_t)currentSeed[6]) << 8)  | seed;
	seed = (((uint64_t)currentSeed[7]) << 0)  | seed;


	if(child == child1)
	{
		return getKey(seed, 0x4E3AC2AB, 0x8EA65AFD, 0x32C149E5);
	}
	else
	{
		return getKey(seed, 0x431865FF, 0x1F46F8DE, 0x4C776A21);
	}
}


static bool isKeyCorrect(uint32_t suppliedKey)
{
	/* These values are provided by Diamler  -- SECURITY CONCERN CONFIDENTIAL */

	uint32_t calculatedKey;

	switch(WhoAmI)
	{
	case main_ecp:  calculatedKey = getKey(currentSeed, 1023297894, 10918, 0x873A52B6); break;
	case child1: calculatedKey = getKey(currentSeed, 0x4E3AC2AB, 0x8EA65AFD, 0x32C149E5); break;
	case child2: calculatedKey = getKey(currentSeed, 0x431865FF, 0x1F46F8DE, 0x4C776A21); break;
	default: calculatedKey =0; break;
	}
	if(suppliedKey == calculatedKey)
	{
		return true;
	}

	// DEBUG
#ifdef DEBUG
	if (suppliedKey == 0x1988) {
		return true;
	}
#endif

	return false;
}

static uint64_t generateSeed()
{
	uint64_t seed = ((uint64_t)rand()<<48) + ((uint64_t)rand()<<32) + ((uint64_t)rand()<<16) + (uint64_t)rand();
	/* The generated seed is not allowed to be either 0 or 0xFFFF.
	 * I decided to call the function recursively until the
	 * function generated an allowed value.
	 * I  don't feel comfortable doing this, but see no other
	 * easy way forward.
	 */
	if(seed == 0 || seed == 0xFFFFFFFFFFFFFFFF)
	{
		seed = generateSeed();
	}
	currentSeed = seed;
	return seed;
}

static void BootloaderSecurity_SecurityFailCallBack( TimerHandle_t xTimer )
{
	securityAccess_StateMachine(SA_SECURITY_TIMEOUT, 0);
}


