/*
 * Trial License - for use to evaluate programs for possible purchase as
 * an end-user only.
 *
 * File: Subsystem.c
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

#include "Subsystem.h"
#include "Subsystem_private.h"

/* Block signals (default storage) */
B_Subsystem_T Subsystem_B;

/* Block states (default storage) */
DW_Subsystem_T Subsystem_DW;

/* Previous zero-crossings (trigger) states */
PrevZCX_Subsystem_T Subsystem_PrevZCX;

/* External inputs (root inport signals with default storage) */
ExtU_Subsystem_T Subsystem_U;

/* External outputs (root outports fed by signals with default storage) */
ExtY_Subsystem_T Subsystem_Y;

/* Real-time model */
RT_MODEL_Subsystem_T Subsystem_M_;
RT_MODEL_Subsystem_T *const Subsystem_M = &Subsystem_M_;

/* Forward declaration for local functions */
static void Subsystem_SystemCore_release(dsp_simulink_MovingAverage_Su_T *obj);
static void Subsystem_SystemCore_delete(dsp_simulink_MovingAverage_Su_T *obj);
static void matlabCodegenHandle_matlabCodeg(dsp_simulink_MovingAverage_Su_T *obj);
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
  (Subsystem_M->Timing.TaskCounters.TID[1])++;
  if ((Subsystem_M->Timing.TaskCounters.TID[1]) > 2) {/* Sample time: [0.3s, 0.0s] */
    Subsystem_M->Timing.TaskCounters.TID[1] = 0;
  }
}

static void Subsystem_SystemCore_release(dsp_simulink_MovingAverage_Su_T *obj)
{
  e_dsp_private_SlidingWindowAv_T *obj_0;
  if ((obj->isInitialized == 1) && obj->isSetupComplete) {
    obj_0 = obj->pStatistic;
    if (obj_0->isInitialized == 1) {
      obj_0->isInitialized = 2;
    }

    obj->NumChannels = -1;
  }
}

static void Subsystem_SystemCore_delete(dsp_simulink_MovingAverage_Su_T *obj)
{
  Subsystem_SystemCore_release(obj);
}

static void matlabCodegenHandle_matlabCodeg(dsp_simulink_MovingAverage_Su_T *obj)
{
  if (!obj->matlabCodegenIsDeleted) {
    obj->matlabCodegenIsDeleted = true;
    Subsystem_SystemCore_delete(obj);
  }
}

/*
 * System initialize for atomic system:
 *    synthesized block
 *    synthesized block
 */
void Subsystem_MovingAverage1_Init(DW_MovingAverage1_Subsystem_T *localDW)
{
  /* InitializeConditions for MATLABSystem: '<S1>/Moving Average1' */
  if (localDW->obj.pStatistic->isInitialized == 1) {
    localDW->obj.pStatistic->pCumSum = 0.0F;
    memset(&localDW->obj.pStatistic->pCumSumRev[0], 0, 49U * sizeof(real32_T));
    localDW->obj.pStatistic->pCumRevIndex = 1.0F;
  }

  /* End of InitializeConditions for MATLABSystem: '<S1>/Moving Average1' */
}

/*
 * Start for atomic system:
 *    synthesized block
 *    synthesized block
 */
void Subsystem_MovingAverage1_Start(DW_MovingAverage1_Subsystem_T *localDW)
{
  /* Start for MATLABSystem: '<S1>/Moving Average1' */
  localDW->obj.matlabCodegenIsDeleted = false;
  localDW->objisempty = true;
  localDW->obj.isInitialized = 1;
  localDW->obj.NumChannels = 1;
  localDW->gobj_0.isInitialized = 0;
  localDW->obj.pStatistic = &localDW->gobj_0;
  localDW->obj.isSetupComplete = true;
  localDW->obj.TunablePropsChanged = false;
}

/*
 * Output and update for atomic system:
 *    synthesized block
 *    synthesized block
 */
void Subsystem_MovingAverage1(real32_T rtu_0, B_MovingAverage1_Subsystem_T
  *localB, DW_MovingAverage1_Subsystem_T *localDW)
{
  real32_T cumRevIndex;
  real32_T csum;
  real32_T csumrev[49];
  real32_T z;
  int32_T z_tmp;

  /* MATLABSystem: '<S1>/Moving Average1' */
  if (localDW->obj.TunablePropsChanged) {
    localDW->obj.TunablePropsChanged = false;
  }

  if (localDW->obj.pStatistic->isInitialized != 1) {
    localDW->obj.pStatistic->isSetupComplete = false;
    localDW->obj.pStatistic->isInitialized = 1;
    localDW->obj.pStatistic->pCumSum = 0.0F;
    localDW->obj.pStatistic->pCumRevIndex = 1.0F;
    localDW->obj.pStatistic->isSetupComplete = true;
    localDW->obj.pStatistic->pCumSum = 0.0F;
    memset(&localDW->obj.pStatistic->pCumSumRev[0], 0, 49U * sizeof(real32_T));
    localDW->obj.pStatistic->pCumRevIndex = 1.0F;
  }

  cumRevIndex = localDW->obj.pStatistic->pCumRevIndex;
  csum = localDW->obj.pStatistic->pCumSum;
  for (z_tmp = 0; z_tmp < 49; z_tmp++) {
    csumrev[z_tmp] = localDW->obj.pStatistic->pCumSumRev[z_tmp];
  }

  csum += rtu_0;
  z_tmp = (int32_T)cumRevIndex - 1;
  z = csumrev[z_tmp] + csum;
  csumrev[z_tmp] = rtu_0;
  if (cumRevIndex != 49.0F) {
    cumRevIndex++;
  } else {
    cumRevIndex = 1.0F;
    csum = 0.0F;
    for (z_tmp = 47; z_tmp >= 0; z_tmp--) {
      csumrev[z_tmp] += csumrev[z_tmp + 1];
    }
  }

  localDW->obj.pStatistic->pCumSum = csum;
  memcpy(&localDW->obj.pStatistic->pCumSumRev[0], &csumrev[0], 49U * sizeof
         (real32_T));
  localDW->obj.pStatistic->pCumRevIndex = cumRevIndex;
  localB->MovingAverage1 = z / 50.0F;

  /* End of MATLABSystem: '<S1>/Moving Average1' */
}

/*
 * Termination for atomic system:
 *    synthesized block
 *    synthesized block
 */
void Subsystem_MovingAverage1_Term(DW_MovingAverage1_Subsystem_T *localDW)
{
  /* Terminate for MATLABSystem: '<S1>/Moving Average1' */
  matlabCodegenHandle_matlabCodeg(&localDW->obj);
}

/*
 * System initialize for atomic system:
 *    '<S1>/wing1'
 *    '<S1>/wing2'
 */
void Subsystem_wing1_Init(B_wing1_Subsystem_T *localB)
{
  /* SystemInitialize for Enabled and Triggered SubSystem: '<S7>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S12>/!Q' */
  localB->Logic_h = true;

  /* End of SystemInitialize for SubSystem: '<S7>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S6>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S11>/!Q' */
  localB->Logic_n = true;

  /* End of SystemInitialize for SubSystem: '<S6>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S9>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S14>/!Q' */
  localB->Logic = true;

  /* End of SystemInitialize for SubSystem: '<S9>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S8>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S13>/!Q' */
  localB->Logic_i = true;

  /* End of SystemInitialize for SubSystem: '<S8>/D Flip-Flop' */
}

/*
 * Output and update for atomic system:
 *    '<S1>/wing1'
 *    '<S1>/wing2'
 */
void Subsystem_wing1(real32_T rtu_wing1positioncommand, real32_T
                     rtu_wing1position, boolean_T *rty_wing1valve1opencmd,
                     boolean_T *rty_wing1valve1isopenclosed, boolean_T
                     *rty_wing1valve1closecmd, boolean_T *rty_wing1valve2opencmd,
                     boolean_T *rty_wing1valve2isopenclosed, boolean_T
                     *rty_wing1valve2closecmd, B_wing1_Subsystem_T *localB,
                     DW_wing1_Subsystem_T *localDW, ZCE_wing1_Subsystem_T
                     *localZCE)
{
  real32_T rtb_TSamp;
  real32_T rtb_Add;
  boolean_T rtb_Compare;
  boolean_T rtb_LogicalOperator2;
  boolean_T rtb_LogicalOperator4;

  /* SampleTimeMath: '<S10>/TSamp'
   *
   * About '<S10>/TSamp':
   *  y = u * K where K = 1 / ( w * Ts )
   */
  rtb_TSamp = rtu_wing1position * 3.33333325F;

  /* Sum: '<S2>/Add' incorporates:
   *  Gain: '<S2>/Gain'
   *  Sum: '<S10>/Diff'
   *  UnitDelay: '<S10>/UD'
   *
   * Block description for '<S10>/Diff':
   *
   *  Add in CPU
   *
   * Block description for '<S10>/UD':
   *
   *  Store in Global RAM
   */
  rtb_Add = (rtu_wing1positioncommand - rtu_wing1position) - (rtb_TSamp -
    localDW->UD_DSTATE) * 0.5F;

  /* RelationalOperator: '<S4>/Compare' incorporates:
   *  Constant: '<S4>/Constant'
   */
  rtb_Compare = (rtb_Add > 0.25F);

  /* Logic: '<S2>/Logical Operator2' */
  rtb_LogicalOperator2 = !rtb_Compare;

  /* Outputs for Enabled and Triggered SubSystem: '<S7>/D Flip-Flop' incorporates:
   *  EnablePort: '<S12>/C'
   *  TriggerPort: '<S12>/Trigger'
   */
  /* UnitDelay: '<S2>/Unit Delay3' incorporates:
   *  Inport: '<S12>/D'
   *  Memory generated from: '<S7>/D Flip-Flop'
   */
  if (localDW->UnitDelay3_DSTATE) {
    localDW->DFlipFlop_MODE_m = true;
    if (rtb_LogicalOperator2 && (localZCE->DFlipFlop_Trig_ZCE_h != POS_ZCSIG)) {
      *rty_wing1valve1closecmd = localDW->TmpLatchAtDFlipFlopInport1_Prev;

      /* Logic: '<S12>/Logic' incorporates:
       *  Inport: '<S12>/D'
       *  Memory generated from: '<S7>/D Flip-Flop'
       */
      localB->Logic_h = !*rty_wing1valve1closecmd;
    }

    localZCE->DFlipFlop_Trig_ZCE_h = rtb_LogicalOperator2;
  } else {
    if (localDW->DFlipFlop_MODE_m) {
      /* Disable for Outport: '<S12>/Q' */
      *rty_wing1valve1closecmd = false;

      /* Disable for Outport: '<S12>/!Q' */
      localB->Logic_h = true;
      localDW->DFlipFlop_MODE_m = false;
    }

    localZCE->DFlipFlop_Trig_ZCE_h = rtb_LogicalOperator2;
  }

  /* End of UnitDelay: '<S2>/Unit Delay3' */
  /* End of Outputs for SubSystem: '<S7>/D Flip-Flop' */

  /* Outputs for Enabled and Triggered SubSystem: '<S6>/D Flip-Flop' incorporates:
   *  EnablePort: '<S11>/C'
   *  TriggerPort: '<S11>/Trigger'
   */
  /* UnitDelay: '<S2>/Unit Delay2' incorporates:
   *  Inport: '<S11>/D'
   *  Memory generated from: '<S6>/D Flip-Flop'
   *  UnitDelay: '<S2>/Unit Delay1'
   */
  if (localDW->UnitDelay2_DSTATE) {
    localDW->DFlipFlop_MODE_n = true;
    if (localDW->UnitDelay1_DSTATE && (localZCE->DFlipFlop_Trig_ZCE_l !=
         POS_ZCSIG)) {
      *rty_wing1valve1isopenclosed = localDW->TmpLatchAtDFlipFlopInport1_Pr_m;

      /* Logic: '<S11>/Logic' incorporates:
       *  Inport: '<S11>/D'
       *  Memory generated from: '<S6>/D Flip-Flop'
       */
      localB->Logic_n = !*rty_wing1valve1isopenclosed;
    }

    localZCE->DFlipFlop_Trig_ZCE_l = localDW->UnitDelay1_DSTATE;
  } else {
    if (localDW->DFlipFlop_MODE_n) {
      /* Disable for Outport: '<S11>/Q' */
      *rty_wing1valve1isopenclosed = false;

      /* Disable for Outport: '<S11>/!Q' */
      localB->Logic_n = true;
      localDW->DFlipFlop_MODE_n = false;
    }

    localZCE->DFlipFlop_Trig_ZCE_l = localDW->UnitDelay1_DSTATE;
  }

  /* End of UnitDelay: '<S2>/Unit Delay2' */
  /* End of Outputs for SubSystem: '<S6>/D Flip-Flop' */

  /* Logic: '<S2>/Logical Operator1' */
  *rty_wing1valve1opencmd = (rtb_Compare && localB->Logic_n);

  /* RelationalOperator: '<S5>/Compare' incorporates:
   *  Constant: '<S5>/Constant'
   */
  rtb_LogicalOperator2 = (rtb_Add < -0.25F);

  /* Logic: '<S2>/Logical Operator4' */
  rtb_LogicalOperator4 = !rtb_LogicalOperator2;

  /* Outputs for Enabled and Triggered SubSystem: '<S9>/D Flip-Flop' incorporates:
   *  EnablePort: '<S14>/C'
   *  TriggerPort: '<S14>/Trigger'
   */
  /* UnitDelay: '<S2>/Unit Delay5' incorporates:
   *  Inport: '<S14>/D'
   *  Memory generated from: '<S9>/D Flip-Flop'
   */
  if (localDW->UnitDelay5_DSTATE) {
    localDW->DFlipFlop_MODE = true;
    if (rtb_LogicalOperator4 && (localZCE->DFlipFlop_Trig_ZCE != POS_ZCSIG)) {
      *rty_wing1valve2closecmd = localDW->TmpLatchAtDFlipFlopInport1_Pr_n;

      /* Logic: '<S14>/Logic' incorporates:
       *  Inport: '<S14>/D'
       *  Memory generated from: '<S9>/D Flip-Flop'
       */
      localB->Logic = !*rty_wing1valve2closecmd;
    }

    localZCE->DFlipFlop_Trig_ZCE = rtb_LogicalOperator4;
  } else {
    if (localDW->DFlipFlop_MODE) {
      /* Disable for Outport: '<S14>/Q' */
      *rty_wing1valve2closecmd = false;

      /* Disable for Outport: '<S14>/!Q' */
      localB->Logic = true;
      localDW->DFlipFlop_MODE = false;
    }

    localZCE->DFlipFlop_Trig_ZCE = rtb_LogicalOperator4;
  }

  /* End of UnitDelay: '<S2>/Unit Delay5' */
  /* End of Outputs for SubSystem: '<S9>/D Flip-Flop' */

  /* Outputs for Enabled and Triggered SubSystem: '<S8>/D Flip-Flop' incorporates:
   *  EnablePort: '<S13>/C'
   *  TriggerPort: '<S13>/Trigger'
   */
  /* UnitDelay: '<S2>/Unit Delay6' incorporates:
   *  Inport: '<S13>/D'
   *  Memory generated from: '<S8>/D Flip-Flop'
   *  UnitDelay: '<S2>/Unit Delay4'
   */
  if (localDW->UnitDelay6_DSTATE) {
    localDW->DFlipFlop_MODE_i = true;
    if (localDW->UnitDelay4_DSTATE && (localZCE->DFlipFlop_Trig_ZCE_e !=
         POS_ZCSIG)) {
      *rty_wing1valve2isopenclosed = localDW->TmpLatchAtDFlipFlopInport1_Pr_a;

      /* Logic: '<S13>/Logic' incorporates:
       *  Inport: '<S13>/D'
       *  Memory generated from: '<S8>/D Flip-Flop'
       */
      localB->Logic_i = !*rty_wing1valve2isopenclosed;
    }

    localZCE->DFlipFlop_Trig_ZCE_e = localDW->UnitDelay4_DSTATE;
  } else {
    if (localDW->DFlipFlop_MODE_i) {
      /* Disable for Outport: '<S13>/Q' */
      *rty_wing1valve2isopenclosed = false;

      /* Disable for Outport: '<S13>/!Q' */
      localB->Logic_i = true;
      localDW->DFlipFlop_MODE_i = false;
    }

    localZCE->DFlipFlop_Trig_ZCE_e = localDW->UnitDelay4_DSTATE;
  }

  /* End of UnitDelay: '<S2>/Unit Delay6' */
  /* End of Outputs for SubSystem: '<S8>/D Flip-Flop' */

  /* Logic: '<S2>/Logical Operator3' */
  *rty_wing1valve2opencmd = (rtb_LogicalOperator2 && localB->Logic_i);

  /* Update for UnitDelay: '<S10>/UD'
   *
   * Block description for '<S10>/UD':
   *
   *  Store in Global RAM
   */
  localDW->UD_DSTATE = rtb_TSamp;

  /* Update for Memory generated from: '<S7>/D Flip-Flop' */
  localDW->TmpLatchAtDFlipFlopInport1_Prev = *rty_wing1valve1isopenclosed;

  /* Update for UnitDelay: '<S2>/Unit Delay3' */
  localDW->UnitDelay3_DSTATE = localB->Logic_h;

  /* Update for Memory generated from: '<S6>/D Flip-Flop' */
  localDW->TmpLatchAtDFlipFlopInport1_Pr_m = localB->Logic_n;

  /* Update for UnitDelay: '<S2>/Unit Delay2' */
  localDW->UnitDelay2_DSTATE = rtb_Compare;

  /* Update for UnitDelay: '<S2>/Unit Delay1' */
  localDW->UnitDelay1_DSTATE = rtb_Compare;

  /* Update for Memory generated from: '<S9>/D Flip-Flop' */
  localDW->TmpLatchAtDFlipFlopInport1_Pr_n = *rty_wing1valve2isopenclosed;

  /* Update for UnitDelay: '<S2>/Unit Delay5' */
  localDW->UnitDelay5_DSTATE = localB->Logic;

  /* Update for Memory generated from: '<S8>/D Flip-Flop' */
  localDW->TmpLatchAtDFlipFlopInport1_Pr_a = localB->Logic_i;

  /* Update for UnitDelay: '<S2>/Unit Delay6' */
  localDW->UnitDelay6_DSTATE = rtb_LogicalOperator2;

  /* Update for UnitDelay: '<S2>/Unit Delay4' */
  localDW->UnitDelay4_DSTATE = rtb_LogicalOperator2;
}

/* Model step function */
void Subsystem_step(void)
{
  boolean_T rtb_valve2opencmd;
  boolean_T rtb_valve1opencmd;

  /* Inport: '<Root>/wing1 position' */
  Subsystem_MovingAverage1(Subsystem_U.wing1position, &Subsystem_B.MovingAverage,
    &Subsystem_DW.MovingAverage);
  if (Subsystem_M->Timing.TaskCounters.TID[1] == 0) {
    /* Outputs for Atomic SubSystem: '<S1>/wing1' */
    /* Inport: '<Root>/wing1 position command' */
    Subsystem_wing1(Subsystem_U.wing1positioncommand,
                    Subsystem_B.MovingAverage.MovingAverage1, &rtb_valve2opencmd,
                    &Subsystem_B.D_l, &Subsystem_B.D_n, &rtb_valve1opencmd,
                    &Subsystem_B.D_ih, &Subsystem_B.D_i, &Subsystem_B.wing1,
                    &Subsystem_DW.wing1, &Subsystem_PrevZCX.wing1);

    /* End of Outputs for SubSystem: '<S1>/wing1' */

    /* Outport: '<Root>/wing1 valve 1 open cmd' */
    Subsystem_Y.wing1valve1opencmd = rtb_valve2opencmd;

    /* Outport: '<Root>/wing1 valve 1 is open//closed' */
    Subsystem_Y.wing1valve1isopenclosed = Subsystem_B.D_l;

    /* Outport: '<Root>/wing1valve 1 close cmd' */
    Subsystem_Y.wing1valve1closecmd = Subsystem_B.D_n;

    /* Outport: '<Root>/wing1 valve 2 open cmd' */
    Subsystem_Y.wing1valve2opencmd = rtb_valve1opencmd;

    /* Outport: '<Root>/wing1 valve 2 is open//closed' */
    Subsystem_Y.wing1valve2isopenclosed = Subsystem_B.D_ih;

    /* Outport: '<Root>/wing1 valve 2 close cmd' */
    Subsystem_Y.wing1valve2closecmd = Subsystem_B.D_i;
  }

  /* Inport: '<Root>/wing2 position' */
  Subsystem_MovingAverage1(Subsystem_U.wing2position,
    &Subsystem_B.MovingAverage1, &Subsystem_DW.MovingAverage1);
  if (Subsystem_M->Timing.TaskCounters.TID[1] == 0) {
    /* Outputs for Atomic SubSystem: '<S1>/wing2' */
    /* Inport: '<Root>/wing2 position command' */
    Subsystem_wing1(Subsystem_U.wing2positioncommand,
                    Subsystem_B.MovingAverage1.MovingAverage1,
                    &rtb_valve1opencmd, &Subsystem_B.D_c3, &Subsystem_B.D_c,
                    &rtb_valve2opencmd, &Subsystem_B.D_m, &Subsystem_B.D,
                    &Subsystem_B.wing2, &Subsystem_DW.wing2,
                    &Subsystem_PrevZCX.wing2);

    /* End of Outputs for SubSystem: '<S1>/wing2' */

    /* Outport: '<Root>/wing2 valve 1 open cmd' */
    Subsystem_Y.wing2valve1opencmd = rtb_valve1opencmd;

    /* Outport: '<Root>/wing2 valve 1 is open//closed' */
    Subsystem_Y.wing2valve1isopenclosed = Subsystem_B.D_c3;

    /* Outport: '<Root>/wing2 valve 1 close cmd' */
    Subsystem_Y.wing2valve1closecmd = Subsystem_B.D_c;

    /* Outport: '<Root>/wing2 valve 2 open cmd' */
    Subsystem_Y.wing2valve2opencmd = rtb_valve2opencmd;

    /* Outport: '<Root>/wing2 valve 2 is open//closed' */
    Subsystem_Y.wing2valve2isopenclosed = Subsystem_B.D_m;

    /* Outport: '<Root>/wing2 valve 2 close cmd' */
    Subsystem_Y.wing2valve2closecmd = Subsystem_B.D;
  }

  rate_scheduler();
}

/* Model initialize function */
void Subsystem_initialize(void)
{
  /* Start for Inport: '<Root>/wing1 position' */
  Subsystem_MovingAverage1_Start(&Subsystem_DW.MovingAverage);

  /* Start for Inport: '<Root>/wing2 position' */
  Subsystem_MovingAverage1_Start(&Subsystem_DW.MovingAverage1);
  Subsystem_PrevZCX.wing2.DFlipFlop_Trig_ZCE_l = POS_ZCSIG;
  Subsystem_PrevZCX.wing2.DFlipFlop_Trig_ZCE_h = POS_ZCSIG;
  Subsystem_PrevZCX.wing2.DFlipFlop_Trig_ZCE_e = POS_ZCSIG;
  Subsystem_PrevZCX.wing2.DFlipFlop_Trig_ZCE = POS_ZCSIG;
  Subsystem_PrevZCX.wing1.DFlipFlop_Trig_ZCE_l = POS_ZCSIG;
  Subsystem_PrevZCX.wing1.DFlipFlop_Trig_ZCE_h = POS_ZCSIG;
  Subsystem_PrevZCX.wing1.DFlipFlop_Trig_ZCE_e = POS_ZCSIG;
  Subsystem_PrevZCX.wing1.DFlipFlop_Trig_ZCE = POS_ZCSIG;

  /* SystemInitialize for Atomic SubSystem: '<S1>/wing1' */
  Subsystem_wing1_Init(&Subsystem_B.wing1);

  /* End of SystemInitialize for SubSystem: '<S1>/wing1' */

  /* SystemInitialize for Atomic SubSystem: '<S1>/wing2' */
  Subsystem_wing1_Init(&Subsystem_B.wing2);

  /* End of SystemInitialize for SubSystem: '<S1>/wing2' */
  Subsystem_MovingAverage1_Init(&Subsystem_DW.MovingAverage);
  Subsystem_MovingAverage1_Init(&Subsystem_DW.MovingAverage1);
}

/* Model terminate function */
void Subsystem_terminate(void)
{
  Subsystem_MovingAverage1_Term(&Subsystem_DW.MovingAverage);
  Subsystem_MovingAverage1_Term(&Subsystem_DW.MovingAverage1);
}

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
