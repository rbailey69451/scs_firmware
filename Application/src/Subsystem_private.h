/*
 * Trial License - for use to evaluate programs for possible purchase as
 * an end-user only.
 *
 * File: Subsystem_private.h
 *
 * Code generated for Simulink model 'Subsystem'.
 *
 * Model version                  : 1.7
 * Simulink Coder version         : 9.2 (R2019b) 18-Jul-2019
 * C/C++ source code generated on : Fri Jan 31 15:24:06 2020
 *
 * Target selection: ert.tlc
 * Embedded hardware selection: ARM Compatible->ARM 7
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#ifndef RTW_HEADER_Subsystem_private_h_
#define RTW_HEADER_Subsystem_private_h_
#include "rtwtypes.h"
#include "zero_crossing_types.h"
#include "Subsystem.h"

extern void Subsystem_MovingAverage1_Init(DW_MovingAverage1_Subsystem_T *localDW);
extern void Subsystem_MovingAverage1_Start(DW_MovingAverage1_Subsystem_T
  *localDW);
extern void Subsystem_MovingAverage1(real32_T rtu_0,
  B_MovingAverage1_Subsystem_T *localB, DW_MovingAverage1_Subsystem_T *localDW);
extern void Subsystem_wing1_Init(B_wing1_Subsystem_T *localB);
extern void Subsystem_wing1(real32_T rtu_wing1positioncommand, real32_T
  rtu_wing1position, boolean_T *rty_wing1valve1opencmd, boolean_T
  *rty_wing1valve1isopenclosed, boolean_T *rty_wing1valve1closecmd, boolean_T
  *rty_wing1valve2opencmd, boolean_T *rty_wing1valve2isopenclosed, boolean_T
  *rty_wing1valve2closecmd, B_wing1_Subsystem_T *localB, DW_wing1_Subsystem_T
  *localDW, ZCE_wing1_Subsystem_T *localZCE);
extern void Subsystem_MovingAverage1_Term(DW_MovingAverage1_Subsystem_T *localDW);

#endif                                 /* RTW_HEADER_Subsystem_private_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
