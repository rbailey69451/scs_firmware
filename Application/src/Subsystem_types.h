/*
 * Trial License - for use to evaluate programs for possible purchase as
 * an end-user only.
 *
 * File: Subsystem_types.h
 *
 * Code generated for Simulink model 'Subsystem'.
 *
 * Model version                  : 1.9
 * Simulink Coder version         : 9.2 (R2019b) 18-Jul-2019
 * C/C++ source code generated on : Tue Feb  4 05:22:35 2020
 *
 * Target selection: ert.tlc
 * Embedded hardware selection: ARM Compatible->ARM 7
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#ifndef RTW_HEADER_Subsystem_types_h_
#define RTW_HEADER_Subsystem_types_h_
#include "rtwtypes.h"
#include "zero_crossing_types.h"
#ifndef typedef_e_dsp_private_SlidingWindowAv_T
#define typedef_e_dsp_private_SlidingWindowAv_T

typedef struct {
  int32_T isInitialized;
  boolean_T isSetupComplete;
  real32_T pCumSum;
  real32_T pCumSumRev[49];
  real32_T pCumRevIndex;
} e_dsp_private_SlidingWindowAv_T;

#endif                               /*typedef_e_dsp_private_SlidingWindowAv_T*/

#ifndef typedef_c_cell_wrap_Subsystem_T
#define typedef_c_cell_wrap_Subsystem_T

typedef struct {
  uint32_T f1[8];
} c_cell_wrap_Subsystem_T;

#endif                                 /*typedef_c_cell_wrap_Subsystem_T*/

#ifndef typedef_dsp_simulink_MovingAverage_Su_T
#define typedef_dsp_simulink_MovingAverage_Su_T

typedef struct {
  boolean_T matlabCodegenIsDeleted;
  int32_T isInitialized;
  boolean_T isSetupComplete;
  boolean_T TunablePropsChanged;
  c_cell_wrap_Subsystem_T inputVarSize;
  e_dsp_private_SlidingWindowAv_T *pStatistic;
  int32_T NumChannels;
} dsp_simulink_MovingAverage_Su_T;

#endif                               /*typedef_dsp_simulink_MovingAverage_Su_T*/

/* Forward declaration for rtModel */
typedef struct tag_RTM_Subsystem_T RT_MODEL_Subsystem_T;

#endif                                 /* RTW_HEADER_Subsystem_types_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
