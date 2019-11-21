/*
 * S32K144_Functions.c
 *
 *  Created on: Aug 7, 2019
 *      Author: jcrannell-ash
 */

#include <stdio.h>
#include "S32K144.h"
#include "S32K144_features.h"

/*FUNCTION**********************************************************************
 *
 * Function Name : SystemSoftwareReset
 * Description   : This function is used to initiate a system reset
 *
 * Implements    : SystemSoftwareReset_Activity
 *END**************************************************************************/
void S32K144_SystemSoftwareReset(void)
{
    uint32_t regValue;
    /* Read Application Interrupt and Reset Control Register */
    regValue = S32_SCB->AIRCR;
    /* Clear register key */
    regValue &= ~( S32_SCB_AIRCR_VECTKEY_MASK);
    /* Configure System reset request bit and Register Key */
    regValue |= S32_SCB_AIRCR_VECTKEY(FEATURE_SCB_VECTKEY);
    regValue |= S32_SCB_AIRCR_SYSRESETREQ(0x1u);
    /* Write computed register value */
    S32_SCB->AIRCR = regValue;
}


