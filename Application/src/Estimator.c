/*
 * File: Estimator.c
 *
 * Code generated for Simulink model 'Estimator'.
 *
 * Model version                  : 1.47
 * Simulink Coder version         : 9.3 (R2020a) 18-Nov-2019
 * C/C++ source code generated on : Wed Aug 19 09:56:40 2020
 *
 * Target selection: ert.tlc
 * Embedded hardware selection: ARM Compatible->ARM 7
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#include "Estimator.h"
#include "Estimator_private.h"

/* Block states (default storage) */
DW_Estimator_T Estimator_DW;

/* External inputs (root inport signals with default storage) */
ExtU_Estimator_T Estimator_U;

/* External outputs (root outports fed by signals with default storage) */
ExtY_Estimator_T Estimator_Y;

/* Real-time model */
RT_MODEL_Estimator_T Estimator_M_;
RT_MODEL_Estimator_T *const Estimator_M = &Estimator_M_;
static void rate_scheduler(void);

/*
 *   This function updates active task flag for each subrate.
 * The function is called at model base rate, hence the
 * generated code self-manages all its subrates.
 */
static void rate_scheduler(void)
{
  /* Compute which subrates run during the next base time step.  Subrates
   * are an integer multiple of the base rate counter.  Therefore, the subtask
   * counter is reset when it reaches its limit (zero means run).
   */
  (Estimator_M->Timing.TaskCounters.TID[1])++;
  if ((Estimator_M->Timing.TaskCounters.TID[1]) > 1) {/* Sample time: [0.02s, 0.0s] */
    Estimator_M->Timing.TaskCounters.TID[1] = 0;
  }

  (Estimator_M->Timing.TaskCounters.TID[2])++;
  if ((Estimator_M->Timing.TaskCounters.TID[2]) > 4) {/* Sample time: [0.05s, 0.0s] */
    Estimator_M->Timing.TaskCounters.TID[2] = 0;
  }
}

/* Model step function */
void Estimator_step(void)
{
  real32_T tmp;
  real32_T tmp_0;
  real32_T tmp_1;
  real32_T rtb_Delay1;
  real32_T rtb_Delay1_idx_0;
  real32_T rtb_Delay1_idx_1;
  if (Estimator_M->Timing.TaskCounters.TID[2] == 0) {
    /* Outputs for Atomic SubSystem: '<Root>/Estimator' */
    /* Sum: '<S1>/Add3' incorporates:
     *  Inport: '<Root>/estimated pressure in'
     *  Inport: '<Root>/measured pressure in'
     */
    rtb_Delay1 = Estimator_U.measuredpressurein[0] -
      Estimator_U.estimatedpressurein[0];

    /* Sum: '<S1>/Add' incorporates:
     *  Delay: '<S1>/Delay'
     *  Gain: '<S1>/Gain1'
     */
    Estimator_Y.estimatedpressureerror[0] += 0.5F * rtb_Delay1;

    /* Sum: '<S1>/Add3' incorporates:
     *  Gain: '<S1>/Gain'
     *  Inport: '<Root>/estimated pressure in'
     *  Inport: '<Root>/measured pressure in'
     */
    rtb_Delay1_idx_0 = 3.0F * rtb_Delay1;
    rtb_Delay1 = Estimator_U.measuredpressurein[1] -
      Estimator_U.estimatedpressurein[1];

    /* Sum: '<S1>/Add' incorporates:
     *  Delay: '<S1>/Delay'
     *  Gain: '<S1>/Gain1'
     */
    Estimator_Y.estimatedpressureerror[1] += 0.5F * rtb_Delay1;

    /* Sum: '<S1>/Add3' incorporates:
     *  Gain: '<S1>/Gain'
     *  Inport: '<Root>/estimated pressure in'
     *  Inport: '<Root>/measured pressure in'
     */
    rtb_Delay1_idx_1 = 3.0F * rtb_Delay1;
    rtb_Delay1 = Estimator_U.measuredpressurein[2] -
      Estimator_U.estimatedpressurein[2];

    /* Sum: '<S1>/Add' incorporates:
     *  Delay: '<S1>/Delay'
     *  Gain: '<S1>/Gain1'
     */
    Estimator_Y.estimatedpressureerror[2] += 0.5F * rtb_Delay1;

    /* Gain: '<S1>/Gain' */
    rtb_Delay1 *= 3.0F;

    /* Sum: '<S1>/Add4' incorporates:
     *  Delay: '<S1>/Delay1'
     *  Inport: '<Root>/valve 1 is open//closed (signal 1)'
     *  Inport: '<Root>/valve 1 is open//closed (signal 2)'
     *  Inport: '<Root>/valve 1 is open//closed (signal 3)'
     *  Product: '<S1>/Divide'
     */
    tmp = Estimator_DW.Delay1_DSTATE[0];
    tmp_0 = Estimator_DW.Delay1_DSTATE[1];
    tmp_1 = Estimator_DW.Delay1_DSTATE[2];
    Estimator_DW.Delay1_DSTATE[0] = (real32_T)
      Estimator_U.valve1isopenclosedsignal1 * rtb_Delay1_idx_0 + tmp;
    Estimator_DW.Delay1_DSTATE[1] = (real32_T)
      Estimator_U.valve1isopenclosedsignal2 * rtb_Delay1_idx_1 + tmp_0;
    Estimator_DW.Delay1_DSTATE[2] = (real32_T)
      Estimator_U.valve1isopenclosedsignal3 * rtb_Delay1 + tmp_1;

    /* End of Outputs for SubSystem: '<Root>/Estimator' */

    /* Outport: '<Root>/gain out1' incorporates:
     *  Delay: '<S1>/Delay1'
     */
    Estimator_Y.gainout1[0] = Estimator_DW.Delay1_DSTATE[0];
    Estimator_Y.gainout1[1] = Estimator_DW.Delay1_DSTATE[1];
    Estimator_Y.gainout1[2] = Estimator_DW.Delay1_DSTATE[2];
  }

  rate_scheduler();
}

/* Model initialize function */
void Estimator_initialize(void)
{
  /* SystemInitialize for Atomic SubSystem: '<Root>/Estimator' */
  /* InitializeConditions for Delay: '<S1>/Delay1' */
  Estimator_DW.Delay1_DSTATE[0] = 50.0F;
  Estimator_DW.Delay1_DSTATE[1] = 50.0F;
  Estimator_DW.Delay1_DSTATE[2] = 50.0F;

  /* End of SystemInitialize for SubSystem: '<Root>/Estimator' */
}

/* Model terminate function */
void Estimator_terminate(void)
{
  /* (no terminate code required) */
}

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
