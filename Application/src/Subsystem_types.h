/*
 * File: Subsystem_types.h
 *
 * Code generated for Simulink model 'Subsystem'.
 *
 * Model version                  : 1.12
 * Simulink Coder version         : 9.3 (R2020a) 18-Nov-2019
 * C/C++ source code generated on : Mon Apr 20 13:28:10 2020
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

/* Model Code Variants */
#ifndef struct_tag_gvdADi1majFPW6mPqJrimD
#define struct_tag_gvdADi1majFPW6mPqJrimD

struct tag_gvdADi1majFPW6mPqJrimD
{
  int32_T isInitialized;
  boolean_T isSetupComplete;
  real32_T pCumSum;
  real32_T pCumSumRev[3];
  real32_T pCumRevIndex;
};

#endif                                 /*struct_tag_gvdADi1majFPW6mPqJrimD*/

#ifndef typedef_g_dsp_private_SlidingWindowAv_T
#define typedef_g_dsp_private_SlidingWindowAv_T

typedef struct tag_gvdADi1majFPW6mPqJrimD g_dsp_private_SlidingWindowAv_T;

#endif                               /*typedef_g_dsp_private_SlidingWindowAv_T*/

#ifndef struct_tag_PMfBDzoakfdM9QAdfx2o6D
#define struct_tag_PMfBDzoakfdM9QAdfx2o6D

struct tag_PMfBDzoakfdM9QAdfx2o6D
{
  uint32_T f1[8];
};

#endif                                 /*struct_tag_PMfBDzoakfdM9QAdfx2o6D*/

#ifndef typedef_cell_wrap_Subsystem_T
#define typedef_cell_wrap_Subsystem_T

typedef struct tag_PMfBDzoakfdM9QAdfx2o6D cell_wrap_Subsystem_T;

#endif                                 /*typedef_cell_wrap_Subsystem_T*/

#ifndef struct_tag_xlKoT5tgmJPIDj7wb8OPtC
#define struct_tag_xlKoT5tgmJPIDj7wb8OPtC

struct tag_xlKoT5tgmJPIDj7wb8OPtC
{
  boolean_T matlabCodegenIsDeleted;
  int32_T isInitialized;
  boolean_T isSetupComplete;
  boolean_T TunablePropsChanged;
  cell_wrap_Subsystem_T inputVarSize;
  g_dsp_private_SlidingWindowAv_T *pStatistic;
  int32_T NumChannels;
};

#endif                                 /*struct_tag_xlKoT5tgmJPIDj7wb8OPtC*/

#ifndef typedef_dsp_simulink_MovingAverage_Su_T
#define typedef_dsp_simulink_MovingAverage_Su_T

typedef struct tag_xlKoT5tgmJPIDj7wb8OPtC dsp_simulink_MovingAverage_Su_T;

#endif                               /*typedef_dsp_simulink_MovingAverage_Su_T*/

/* Forward declaration for rtModel */
typedef struct tag_RTM_Subsystem_T RT_MODEL_Subsystem_T;

#endif                                 /* RTW_HEADER_Subsystem_types_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
