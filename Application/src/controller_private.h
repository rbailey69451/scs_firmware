/*
 * File: controller_private.h
 *
 * Code generated for Simulink model 'controller'.
 *
 * Model version                  : 1.47
 * Simulink Coder version         : 9.3 (R2020a) 18-Nov-2019
 * C/C++ source code generated on : Tue Aug 25 15:02:08 2020
 *
 * Target selection: ert.tlc
 * Embedded hardware selection: ARM Compatible->ARM 7
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#ifndef RTW_HEADER_controller_private_h_
#define RTW_HEADER_controller_private_h_
#include "rtwtypes.h"
#include "controller.h"

extern void cont_SwitchCaseActionSubsystem1(real32_T rtu_wing1positioncommand,
  real32_T rtu_wing1position, boolean_T *rty_wing1valve1opencmd, boolean_T
  *rty_wing1valve1isopenclosed, boolean_T *rty_wing1valve1closecmd, boolean_T
  *rty_wing1valve2opencmd, boolean_T *rty_wing1valve2isopenclosed, boolean_T
  *rty_wing1valve2closecmd, DW_SwitchCaseActionSubsystem1_T *localDW);

#endif                                 /* RTW_HEADER_controller_private_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
