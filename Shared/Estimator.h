/*
 * File: Estimator.h
 *
 * Code generated for Simulink model 'Estimator'.
 *
 * Model version                  : 1.54
 * Simulink Coder version         : 9.3 (R2020a) 18-Nov-2019
 * C/C++ source code generated on : Fri Oct 30 10:23:19 2020
 *
 * Target selection: ert.tlc
 * Embedded hardware selection: ARM Compatible->ARM 7
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#ifndef RTW_HEADER_Estimator_h_
#define RTW_HEADER_Estimator_h_
#ifndef Estimator_COMMON_INCLUDES_
# define Estimator_COMMON_INCLUDES_
#include "rtwtypes.h"
#endif                                 /* Estimator_COMMON_INCLUDES_ */

#include "Estimator_types.h"

/* Macros for accessing real-time model data structure */
#ifndef rtmGetErrorStatus
# define rtmGetErrorStatus(rtm)        ((rtm)->errorStatus)
#endif

#ifndef rtmSetErrorStatus
# define rtmSetErrorStatus(rtm, val)   ((rtm)->errorStatus = (val))
#endif

/* Block states (default storage) for system '<Root>' */
typedef struct {
  real32_T Delay1_DSTATE[3];           /* '<S1>/Delay1' */
} DW_Estimator_T;

/* External inputs (root inport signals with default storage) */
typedef struct {
  boolean_T valve1isopenclosedsignal1;
                               /* '<Root>/valve 1 is open//closed (signal 1)' */
  boolean_T valve1isopenclosedsignal2;
                               /* '<Root>/valve 1 is open//closed (signal 2)' */
  boolean_T valve1isopenclosedsignal3;
                               /* '<Root>/valve 1 is open//closed (signal 3)' */
  real32_T estimatedpressurein[3];     /* '<Root>/estimated pressure in' */
  real32_T measuredpressurein[3];      /* '<Root>/measured pressure in' */
} ExtU_Estimator_T;

/* External outputs (root outports fed by signals with default storage) */
typedef struct {
  real32_T gainout1[3];                /* '<Root>/gain out1' */
  real32_T estimatedpressureerror[3];  /* '<Root>/estimated pressure error' */
} ExtY_Estimator_T;

/* Real-time Model Data Structure */
struct tag_RTM_Estimator_T {
  const char_T * volatile errorStatus;

  /*
   * Timing:
   * The following substructure contains information regarding
   * the timing information for the model.
   */
  struct {
    struct {
      uint8_T TID[2];
    } TaskCounters;
  } Timing;
};

/* Block states (default storage) */
extern DW_Estimator_T Estimator_DW;

/* External inputs (root inport signals with default storage) */
extern ExtU_Estimator_T Estimator_U;

/* External outputs (root outports fed by signals with default storage) */
extern ExtY_Estimator_T Estimator_Y;

/* Model entry point functions */
extern void Estimator_initialize(void);
extern void Estimator_step(void);
extern void Estimator_terminate(void);

/* Real-time Model object */
extern RT_MODEL_Estimator_T *const Estimator_M;

/*-
 * These blocks were eliminated from the model due to optimizations:
 *
 * Block '<S1>/Scope' : Unused code path elimination
 * Block '<S1>/Scope1' : Unused code path elimination
 * Block '<S1>/Scope2' : Unused code path elimination
 * Block '<S1>/Scope3' : Unused code path elimination
 */

/*-
 * The generated code includes comments that allow you to trace directly
 * back to the appropriate location in the model.  The basic format
 * is <system>/block_name, where system is the system number (uniquely
 * assigned by Simulink) and block_name is the name of the block.
 *
 * Note that this particular code originates from a subsystem build,
 * and has its own system numbers different from the parent model.
 * Refer to the system hierarchy for this subsystem below, and use the
 * MATLAB hilite_system command to trace the generated code back
 * to the parent model.  For example,
 *
 * hilite_system('elacm3/Estimator')    - opens subsystem elacm3/Estimator
 * hilite_system('elacm3/Estimator/Kp') - opens and selects block Kp
 *
 * Here is the system hierarchy for this model
 *
 * '<Root>' : 'elacm3'
 * '<S1>'   : 'elacm3/Estimator'
 */
#endif                                 /* RTW_HEADER_Estimator_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
