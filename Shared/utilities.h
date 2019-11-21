/*
 * utilities.h
 *
 *  Created on: Sep 10, 2019
 *      Author: rbailey
 */

#ifndef SHARED_UTILITIES_H_
#define SHARED_UTILITIES_H_

/*--Includes--*/
#include <ECP_MASTER_DEFS.h>
#include "canCom1.h"
#include	"ADC.h"

typedef enum
{
	main_ecp,
	child1,
	child2,
	DontKnow,
} WhatAmI_states;


WhatAmI_states	WhoAmI;
WhatAmI_states	utillities_GetEcpBankId (void);


typedef enum
{
	inApplicationMode,
	inBootMode,
} ActiveDiagnosticStatusOfECU_states;

ActiveDiagnosticStatusOfECU_states	utillities_Get_StatusOfECU_states (void);

#endif /* SHARED_UTILITIES_H_ */
