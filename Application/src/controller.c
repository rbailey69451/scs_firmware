/*
 * File: controller.c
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

#include "controller.h"
#include "controller_private.h"

/* Block states (default storage) */
DW_controller_T controller_DW;

/* External inputs (root inport signals with default storage) */
ExtU_controller_T controller_U;

/* External outputs (root outports fed by signals with default storage) */
ExtY_controller_T controller_Y;

/* Real-time model */
RT_MODEL_controller_T controller_M_;
RT_MODEL_controller_T *const controller_M = &controller_M_;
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
  (controller_M->Timing.TaskCounters.TID[1])++;
  if ((controller_M->Timing.TaskCounters.TID[1]) > 4) {/* Sample time: [0.05s, 0.0s] */
    controller_M->Timing.TaskCounters.TID[1] = 0;
  }
}

/*
 * Output and update for action system:
 *    '<S1>/Switch Case Action Subsystem1'
 *    '<S1>/Switch Case Action Subsystem2'
 */
void cont_SwitchCaseActionSubsystem1(real32_T rtu_wing1positioncommand, real32_T
  rtu_wing1position, boolean_T *rty_wing1valve1opencmd, boolean_T
  *rty_wing1valve1isopenclosed, boolean_T *rty_wing1valve1closecmd, boolean_T
  *rty_wing1valve2opencmd, boolean_T *rty_wing1valve2isopenclosed, boolean_T
  *rty_wing1valve2closecmd, DW_SwitchCaseActionSubsystem1_T *localDW)
{
  int32_T rowIdx;
  real32_T rtb_Add_c;
  boolean_T rtb_LogicalOperator11_n;
  boolean_T rtb_Memory_i;
  boolean_T rtb_UnitDelay3_a;
  real32_T rtb_IndexVector1_f;

  /* Sum: '<S5>/Add' */
  rtb_Add_c = rtu_wing1positioncommand - rtu_wing1position;

  /* RelationalOperator: '<S5>/Relational Operator1' incorporates:
   *  Constant: '<S5>/Constant3'
   */
  rtb_LogicalOperator11_n = (rtb_Add_c > 2.0F);

  /* RelationalOperator: '<S5>/Relational Operator2' incorporates:
   *  Constant: '<S5>/Constant4'
   */
  rtb_Memory_i = (rtb_Add_c > 0.1F);

  /* Logic: '<S5>/Logical Operator' */
  rtb_UnitDelay3_a = (rtb_LogicalOperator11_n && rtb_Memory_i);

  /* Logic: '<S5>/Logical Operator11' */
  rtb_LogicalOperator11_n = ((!rtb_LogicalOperator11_n) && (!rtb_Memory_i));

  /* CombinatorialLogic: '<S12>/Logic' incorporates:
   *  Memory: '<S12>/Memory'
   */
  rowIdx = (int32_T)(((((uint32_T)rtb_UnitDelay3_a << 1) +
                       rtb_LogicalOperator11_n) << 1) +
                     localDW->Memory_PreviousInput);

  /* MultiPortSwitch: '<S5>/Index Vector1' incorporates:
   *  CombinatorialLogic: '<S12>/Logic'
   *  Constant: '<S5>/Constant3'
   *  Constant: '<S5>/Constant4'
   */
  if (!controller_ConstP.pooled8[(uint32_T)rowIdx]) {
    rtb_IndexVector1_f = 2.0F;
  } else {
    rtb_IndexVector1_f = 0.1F;
  }

  /* End of MultiPortSwitch: '<S5>/Index Vector1' */

  /* MultiPortSwitch: '<S5>/Index Vector' incorporates:
   *  Constant: '<S11>/Constant'
   *  Constant: '<S5>/Constant'
   *  RelationalOperator: '<S11>/Compare'
   */
  if (rtu_wing1positioncommand <= 6.0F) {
    rtb_Add_c = -6.0F;
  }

  /* End of MultiPortSwitch: '<S5>/Index Vector' */

  /* RelationalOperator: '<S5>/Relational Operator3' incorporates:
   *  Gain: '<S5>/Gain'
   */
  *rty_wing1valve2isopenclosed = (rtb_Add_c < -rtb_IndexVector1_f);

  /* Logic: '<S5>/Logical Operator3' incorporates:
   *  Logic: '<S5>/Logical Operator8'
   *  UnitDelay: '<S5>/Unit Delay2'
   */
  *rty_wing1valve2opencmd = ((*rty_wing1valve2isopenclosed) &&
    (!localDW->UnitDelay2_DSTATE));

  /* Logic: '<S5>/Logical Operator4' */
  rtb_LogicalOperator11_n = !*rty_wing1valve2isopenclosed;

  /* Logic: '<S5>/Logical Operator9' incorporates:
   *  Logic: '<S5>/Logical Operator10'
   *  UnitDelay: '<S5>/Unit Delay5'
   */
  *rty_wing1valve2closecmd = (rtb_LogicalOperator11_n &&
    (!localDW->UnitDelay5_DSTATE));

  /* RelationalOperator: '<S5>/Relational Operator' */
  *rty_wing1valve1isopenclosed = (rtb_Add_c > rtb_IndexVector1_f);

  /* Logic: '<S5>/Logical Operator1' incorporates:
   *  Logic: '<S5>/Logical Operator6'
   *  UnitDelay: '<S5>/Unit Delay1'
   */
  *rty_wing1valve1opencmd = ((*rty_wing1valve1isopenclosed) &&
    (!localDW->UnitDelay1_DSTATE));

  /* Logic: '<S5>/Logical Operator2' */
  rtb_Memory_i = !*rty_wing1valve1isopenclosed;

  /* Logic: '<S5>/Logical Operator5' incorporates:
   *  Logic: '<S5>/Logical Operator7'
   *  UnitDelay: '<S5>/Unit Delay3'
   */
  *rty_wing1valve1closecmd = (rtb_Memory_i && (!localDW->UnitDelay3_DSTATE));

  /* Update for Memory: '<S12>/Memory' incorporates:
   *  CombinatorialLogic: '<S12>/Logic'
   */
  localDW->Memory_PreviousInput = controller_ConstP.pooled8[(uint32_T)rowIdx];

  /* Update for UnitDelay: '<S5>/Unit Delay2' */
  localDW->UnitDelay2_DSTATE = *rty_wing1valve2isopenclosed;

  /* Update for UnitDelay: '<S5>/Unit Delay5' */
  localDW->UnitDelay5_DSTATE = rtb_LogicalOperator11_n;

  /* Update for UnitDelay: '<S5>/Unit Delay1' */
  localDW->UnitDelay1_DSTATE = *rty_wing1valve1isopenclosed;

  /* Update for UnitDelay: '<S5>/Unit Delay3' */
  localDW->UnitDelay3_DSTATE = rtb_Memory_i;
}

/* Model step function */
void controller_step(void)
{
  real32_T rtb_Add_b;
  boolean_T rtb_LogicalOperator11;
  boolean_T rtb_Memory;
  boolean_T rtb_UnitDelay3;
  boolean_T rtb_LogicalOperator2;
  real32_T tmp;
  real32_T tmp_0;

  /* Outputs for Atomic SubSystem: '<Root>/controller' */
  /* Sum: '<S3>/Add' incorporates:
   *  DiscreteIntegrator: '<S3>/Discrete-Time Integrator'
   *  UnitDelay: '<S3>/Unit Delay1'
   */
  controller_Y.estimatedpressure1[0] =
    controller_DW.DiscreteTimeIntegrator_DSTATE[0] +
    controller_DW.UnitDelay1_DSTATE[0];
  controller_Y.estimatedpressure1[1] =
    controller_DW.DiscreteTimeIntegrator_DSTATE[1] +
    controller_DW.UnitDelay1_DSTATE[1];
  controller_Y.estimatedpressure1[2] =
    controller_DW.DiscreteTimeIntegrator_DSTATE[2] +
    controller_DW.UnitDelay1_DSTATE[2];

  /* SwitchCase: '<S1>/Switch Case' incorporates:
   *  Inport: '<Root>/pressure2 command'
   *  Inport: '<Root>/pressure3 command'
   *  Outport: '<Root>/liftaxel2 valve 1 close cmd'
   *  Outport: '<Root>/liftaxel2 valve 1 is open//closed'
   *  Outport: '<Root>/liftaxel2 valve 1 open cmd'
   *  Outport: '<Root>/liftaxel2 valve 2 close cmd'
   *  Outport: '<Root>/liftaxel2 valve 2 is open//closed'
   *  Outport: '<Root>/liftaxel2 valve 2 open cmd'
   *  Outport: '<Root>/liftaxel3 valve 1 close cmd'
   *  Outport: '<Root>/liftaxel3 valve 1 is open//closed'
   *  Outport: '<Root>/liftaxel3 valve 1 open cmd'
   *  Outport: '<Root>/liftaxel3 valve 2 close cmd'
   *  Outport: '<Root>/liftaxel3 valve 2 is open//closed'
   *  Outport: '<Root>/liftaxel3 valve 2 open cmd'
   *  UnitDelay: '<S2>/Output'
   */
  switch (controller_DW.Output_DSTATE) {
   case 0:
    /* Outputs for IfAction SubSystem: '<S1>/Switch Case Action Subsystem' incorporates:
     *  ActionPort: '<S4>/Action Port'
     */
    /* Sum: '<S4>/Add' incorporates:
     *  Inport: '<Root>/pressure1 command'
     */
    rtb_Add_b = controller_U.pressure1command - controller_Y.estimatedpressure1
      [0];

    /* RelationalOperator: '<S4>/Relational Operator1' incorporates:
     *  Constant: '<S4>/Constant3'
     */
    rtb_LogicalOperator11 = (rtb_Add_b > 2.0F);

    /* RelationalOperator: '<S4>/Relational Operator2' incorporates:
     *  Constant: '<S4>/Constant4'
     */
    rtb_Memory = (rtb_Add_b > 2.0F);

    /* Logic: '<S4>/Logical Operator' */
    rtb_UnitDelay3 = (rtb_LogicalOperator11 && rtb_Memory);

    /* Logic: '<S4>/Logical Operator11' */
    rtb_LogicalOperator11 = ((!rtb_LogicalOperator11) && (!rtb_Memory));

    /* MultiPortSwitch: '<S4>/Index Vector' incorporates:
     *  Constant: '<S4>/Constant'
     *  Constant: '<S9>/Constant'
     *  Inport: '<Root>/pressure1 command'
     *  RelationalOperator: '<S9>/Compare'
     */
    if (controller_U.pressure1command <= 6.0F) {
      rtb_Add_b = -6.0F;
    }

    /* End of MultiPortSwitch: '<S4>/Index Vector' */

    /* Outport: '<Root>/liftaxel1 valve 2 is open//closed' incorporates:
     *  Constant: '<S4>/Constant3'
     *  Gain: '<S4>/Gain'
     *  MultiPortSwitch: '<S4>/Index Vector1'
     *  RelationalOperator: '<S4>/Relational Operator3'
     */
    controller_Y.liftaxel1valve2isopenclosed = (rtb_Add_b < -2.0F);

    /* Outport: '<Root>/liftaxel1 valve 2 open cmd' incorporates:
     *  Logic: '<S4>/Logical Operator3'
     *  Logic: '<S4>/Logical Operator8'
     *  Outport: '<Root>/liftaxel1 valve 2 is open//closed'
     *  UnitDelay: '<S4>/Unit Delay2'
     */
    controller_Y.liftaxel1valve2opencmd =
      (controller_Y.liftaxel1valve2isopenclosed &&
       (!controller_DW.UnitDelay2_DSTATE));

    /* Logic: '<S4>/Logical Operator4' incorporates:
     *  Outport: '<Root>/liftaxel1 valve 2 is open//closed'
     */
    rtb_Memory = !controller_Y.liftaxel1valve2isopenclosed;

    /* Outport: '<Root>/liftaxel1 valve 2 close cmd' incorporates:
     *  Logic: '<S4>/Logical Operator10'
     *  Logic: '<S4>/Logical Operator9'
     *  UnitDelay: '<S4>/Unit Delay5'
     */
    controller_Y.liftaxel1valve2closecmd = (rtb_Memory &&
      (!controller_DW.UnitDelay5_DSTATE));

    /* Outport: '<Root>/liftaxel1 valve 1 is open//closed' incorporates:
     *  Constant: '<S4>/Constant3'
     *  MultiPortSwitch: '<S4>/Index Vector1'
     *  RelationalOperator: '<S4>/Relational Operator'
     */
    controller_Y.liftaxel1valve1isopenclosed = (rtb_Add_b > 2.0F);

    /* Outport: '<Root>/liftaxel1 valve 1 open cmd' incorporates:
     *  Logic: '<S4>/Logical Operator1'
     *  Logic: '<S4>/Logical Operator6'
     *  Outport: '<Root>/liftaxel1 valve 1 is open//closed'
     *  UnitDelay: '<S4>/Unit Delay1'
     */
    controller_Y.liftaxel1valve1opencmd =
      (controller_Y.liftaxel1valve1isopenclosed &&
       (!controller_DW.UnitDelay1_DSTATE_g));

    /* Logic: '<S4>/Logical Operator2' incorporates:
     *  Outport: '<Root>/liftaxel1 valve 1 is open//closed'
     */
    rtb_LogicalOperator2 = !controller_Y.liftaxel1valve1isopenclosed;

    /* Outport: '<Root>/liftaxel1 valve 1 close cmd' incorporates:
     *  Logic: '<S4>/Logical Operator5'
     *  Logic: '<S4>/Logical Operator7'
     *  UnitDelay: '<S4>/Unit Delay3'
     */
    controller_Y.liftaxel1valve1closecmd = (rtb_LogicalOperator2 &&
      (!controller_DW.UnitDelay3_DSTATE));

    /* Update for Memory: '<S10>/Memory' incorporates:
     *  CombinatorialLogic: '<S10>/Logic'
     */
    controller_DW.Memory_PreviousInput = controller_ConstP.pooled8[((((uint32_T)
      rtb_UnitDelay3 << 1) + rtb_LogicalOperator11) << 1) +
      controller_DW.Memory_PreviousInput];

    /* Update for UnitDelay: '<S4>/Unit Delay2' incorporates:
     *  Outport: '<Root>/liftaxel1 valve 2 is open//closed'
     */
    controller_DW.UnitDelay2_DSTATE = controller_Y.liftaxel1valve2isopenclosed;

    /* Update for UnitDelay: '<S4>/Unit Delay5' */
    controller_DW.UnitDelay5_DSTATE = rtb_Memory;

    /* Update for UnitDelay: '<S4>/Unit Delay1' incorporates:
     *  Outport: '<Root>/liftaxel1 valve 1 is open//closed'
     */
    controller_DW.UnitDelay1_DSTATE_g = controller_Y.liftaxel1valve1isopenclosed;

    /* Update for UnitDelay: '<S4>/Unit Delay3' */
    controller_DW.UnitDelay3_DSTATE = rtb_LogicalOperator2;

    /* End of Outputs for SubSystem: '<S1>/Switch Case Action Subsystem' */
    break;

   case 1:
    /* Outputs for IfAction SubSystem: '<S1>/Switch Case Action Subsystem1' incorporates:
     *  ActionPort: '<S5>/Action Port'
     */
    cont_SwitchCaseActionSubsystem1(controller_U.pressure2command,
      controller_Y.estimatedpressure1[1], &controller_Y.liftaxel2valve1opencmd,
      &controller_Y.liftaxel2valve1isopenclosed,
      &controller_Y.liftaxel2valve1closecmd,
      &controller_Y.liftaxel2valve2opencmd,
      &controller_Y.liftaxel2valve2isopenclosed,
      &controller_Y.liftaxel2valve2closecmd,
      &controller_DW.SwitchCaseActionSubsystem1);

    /* End of Outputs for SubSystem: '<S1>/Switch Case Action Subsystem1' */
    break;

   case 2:
    /* Outputs for IfAction SubSystem: '<S1>/Switch Case Action Subsystem2' incorporates:
     *  ActionPort: '<S6>/Action Port'
     */
    cont_SwitchCaseActionSubsystem1(controller_U.pressure3command,
      controller_Y.estimatedpressure1[2], &controller_Y.liftaxel3valve1opencmd,
      &controller_Y.liftaxel3valve1isopenclosed,
      &controller_Y.liftaxel3valve1closecmd,
      &controller_Y.liftaxel3valve2opencmd,
      &controller_Y.liftaxel3valve2isopenclosed,
      &controller_Y.liftaxel3valve2closecmd,
      &controller_DW.SwitchCaseActionSubsystem2);

    /* End of Outputs for SubSystem: '<S1>/Switch Case Action Subsystem2' */
    break;
  }

  /* End of SwitchCase: '<S1>/Switch Case' */

  /* UnitDelay: '<S3>/Unit Delay' incorporates:
   *  UnitDelay: '<S3>/Unit Delay1'
   */
  controller_DW.UnitDelay1_DSTATE[0] = controller_DW.UnitDelay_DSTATE[0];
  controller_DW.UnitDelay1_DSTATE[1] = controller_DW.UnitDelay_DSTATE[1];
  controller_DW.UnitDelay1_DSTATE[2] = controller_DW.UnitDelay_DSTATE[2];

  /* Sum: '<S7>/FixPt Sum1' incorporates:
   *  Constant: '<S7>/FixPt Constant'
   *  UnitDelay: '<S2>/Output'
   */
  controller_DW.Output_DSTATE++;

  /* Switch: '<S8>/FixPt Switch' incorporates:
   *  Constant: '<S8>/Constant'
   *  UnitDelay: '<S2>/Output'
   */
  if (controller_DW.Output_DSTATE > 2) {
    controller_DW.Output_DSTATE = 0U;
  }

  /* End of Switch: '<S8>/FixPt Switch' */

  /* Update for DiscreteIntegrator: '<S3>/Discrete-Time Integrator' incorporates:
   *  Outport: '<Root>/liftaxel1 valve 1 is open//closed'
   *  Outport: '<Root>/liftaxel2 valve 1 is open//closed'
   *  Outport: '<Root>/liftaxel3 valve 1 is open//closed'
   *  Product: '<S3>/Divide'
   *  UnitDelay: '<S3>/Unit Delay1'
   */
  rtb_Add_b = controller_DW.DiscreteTimeIntegrator_DSTATE[0];
  tmp = controller_DW.DiscreteTimeIntegrator_DSTATE[1];
  tmp_0 = controller_DW.DiscreteTimeIntegrator_DSTATE[2];
  controller_DW.DiscreteTimeIntegrator_DSTATE[0] = (real32_T)
    controller_Y.liftaxel1valve1isopenclosed * controller_DW.UnitDelay1_DSTATE[0]
    * 0.01F + rtb_Add_b;
  controller_DW.DiscreteTimeIntegrator_DSTATE[1] = (real32_T)
    controller_Y.liftaxel2valve1isopenclosed * controller_DW.UnitDelay1_DSTATE[1]
    * 0.01F + tmp;
  controller_DW.DiscreteTimeIntegrator_DSTATE[2] = (real32_T)
    controller_Y.liftaxel3valve1isopenclosed * controller_DW.UnitDelay1_DSTATE[2]
    * 0.01F + tmp_0;

  /* Update for UnitDelay: '<S3>/Unit Delay1' incorporates:
   *  Inport: '<Root>/estimator error'
   */
  controller_DW.UnitDelay1_DSTATE[0] = controller_U.estimatorerror[0];

  /* Update for UnitDelay: '<S3>/Unit Delay' incorporates:
   *  Inport: '<Root>/estimator gain1'
   */
  controller_DW.UnitDelay_DSTATE[0] = controller_U.estimatorgain1[0];

  /* Update for UnitDelay: '<S3>/Unit Delay1' incorporates:
   *  Inport: '<Root>/estimator error'
   */
  controller_DW.UnitDelay1_DSTATE[1] = controller_U.estimatorerror[1];

  /* Update for UnitDelay: '<S3>/Unit Delay' incorporates:
   *  Inport: '<Root>/estimator gain1'
   */
  controller_DW.UnitDelay_DSTATE[1] = controller_U.estimatorgain1[1];

  /* Update for UnitDelay: '<S3>/Unit Delay1' incorporates:
   *  Inport: '<Root>/estimator error'
   */
  controller_DW.UnitDelay1_DSTATE[2] = controller_U.estimatorerror[2];

  /* Update for UnitDelay: '<S3>/Unit Delay' incorporates:
   *  Inport: '<Root>/estimator gain1'
   */
  controller_DW.UnitDelay_DSTATE[2] = controller_U.estimatorgain1[2];

  /* End of Outputs for SubSystem: '<Root>/controller' */

  /* Outport: '<Root>/filteredliftaxel1' */
  controller_Y.filteredliftaxel1 = controller_Y.estimatedpressure1[0];

  /* Outport: '<Root>/filteredliftaxel2' */
  controller_Y.filteredliftaxel2 = controller_Y.estimatedpressure1[1];

  /* Outport: '<Root>/filteredliftaxel3' */
  controller_Y.filteredliftaxel3 = controller_Y.estimatedpressure1[2];
  rate_scheduler();
}

/* Model initialize function */
void controller_initialize(void)
{
  /* (no initialization code required) */
}

/* Model terminate function */
void controller_terminate(void)
{
  /* (no terminate code required) */
}

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
