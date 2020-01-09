/*
 * utilities.c
 *
 *  Created on: Sep 9, 2019
 *      Author: rbailey
 */


/*--Includes--*/
#include "ADC.h"
#include "utilities.h"
#include "string.h"
#include "FreeRTOS.h"
#include "flexcan_driver.h"
#include "CAN2.h"
#include "ECP_MASTER_DEFS.h"
#include "canCom2.h"
#include "pins_driver.h"
#include "ConfigSettings.h"

extern struct discreteInputStates inputStates;

/*--Code--*/
ActiveDiagnosticStatusOfECU_states	utillities_Get_StatusOfECU_states ()
{
#ifdef FLASHLOADER
	return inBootMode;
#else
	return inApplicationMode;
#endif
}

WhatAmI_states	utillities_GetEcpBankId ()
{
	WhatAmI_states	whoami;
	/*
	whoami = DontKnow;
	if (inputStates.input_6==LOW)
	{
		whoami = child2;
	}
	else if (inputStates.input_6==HIGH)
	{
		whoami = child1;
	}
	else if (inputStates.input_6==FLOAT)
	{
		whoami = main_ecp;
	}
 */

	whoami = main_ecp;

	return whoami;
}
