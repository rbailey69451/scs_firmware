/*
 * File: Subsystem.c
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
static void Subsystem_SystemCore_release(dsp_simulink_MovingAverage_Su_T *obj)
{
  g_dsp_private_SlidingWindowAv_T *obj_0;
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

/* Model step function */
void Subsystem_step(void)
{
  real32_T cumRevIndex;
  real32_T csum;
  real32_T csumrev[3];
  real32_T z;
  boolean_T rtb_Compare_p;
  boolean_T rtb_LogicalOperator2_b;
  int32_T z_tmp;

  /* Outputs for Atomic SubSystem: '<S1>/liftaxel1' */
  /* MATLABSystem: '<S2>/Moving Average' incorporates:
   *  Inport: '<Root>/pressure1'
   */
  if (Subsystem_DW.obj.TunablePropsChanged) {
    Subsystem_DW.obj.TunablePropsChanged = false;
  }

  if (Subsystem_DW.obj.pStatistic->isInitialized != 1) {
    Subsystem_DW.obj.pStatistic->isSetupComplete = false;
    Subsystem_DW.obj.pStatistic->isInitialized = 1;
    Subsystem_DW.obj.pStatistic->pCumSum = 0.0F;
    Subsystem_DW.obj.pStatistic->pCumRevIndex = 1.0F;
    Subsystem_DW.obj.pStatistic->isSetupComplete = true;
    Subsystem_DW.obj.pStatistic->pCumSum = 0.0F;
    Subsystem_DW.obj.pStatistic->pCumSumRev[0] = 0.0F;
    Subsystem_DW.obj.pStatistic->pCumSumRev[0] = 0.0F;
    Subsystem_DW.obj.pStatistic->pCumSumRev[1] = 0.0F;
    Subsystem_DW.obj.pStatistic->pCumSumRev[1] = 0.0F;
    Subsystem_DW.obj.pStatistic->pCumSumRev[2] = 0.0F;
    Subsystem_DW.obj.pStatistic->pCumSumRev[2] = 0.0F;
    Subsystem_DW.obj.pStatistic->pCumRevIndex = 1.0F;
  }

  cumRevIndex = Subsystem_DW.obj.pStatistic->pCumRevIndex;
  csum = Subsystem_DW.obj.pStatistic->pCumSum;
  csumrev[0] = Subsystem_DW.obj.pStatistic->pCumSumRev[0];
  csumrev[1] = Subsystem_DW.obj.pStatistic->pCumSumRev[1];
  csumrev[2] = Subsystem_DW.obj.pStatistic->pCumSumRev[2];
  csum += Subsystem_U.pressure1;
  z_tmp = (int32_T)cumRevIndex - 1;
  z = csumrev[z_tmp] + csum;
  csumrev[z_tmp] = Subsystem_U.pressure1;
  if (cumRevIndex != 3.0F) {
    cumRevIndex++;
  } else {
    cumRevIndex = 1.0F;
    csum = 0.0F;
    csumrev[1] += csumrev[2];
    csumrev[0] += csumrev[1];
  }

  Subsystem_DW.obj.pStatistic->pCumSum = csum;
  Subsystem_DW.obj.pStatistic->pCumSumRev[0] = csumrev[0];
  Subsystem_DW.obj.pStatistic->pCumSumRev[1] = csumrev[1];
  Subsystem_DW.obj.pStatistic->pCumSumRev[2] = csumrev[2];
  Subsystem_DW.obj.pStatistic->pCumRevIndex = cumRevIndex;

  /* SampleTimeMath: '<S10>/TSamp' incorporates:
   *  MATLABSystem: '<S2>/Moving Average'
   *
   * About '<S10>/TSamp':
   *  y = u * K where K = 1 / ( w * Ts )
   */
  csum = z / 4.0F * 200.0F;

  /* Sum: '<S2>/Add' incorporates:
   *  Gain: '<S2>/Gain'
   *  Inport: '<Root>/pressure1'
   *  Inport: '<Root>/pressure1 command'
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
  cumRevIndex = (Subsystem_U.pressure1command - Subsystem_U.pressure1) - (csum -
    Subsystem_DW.UD_DSTATE_g) * 0.0F;

  /* RelationalOperator: '<S4>/Compare' incorporates:
   *  Constant: '<S4>/Constant'
   */
  rtb_Compare_p = (cumRevIndex > 0.5F);

  /* Logic: '<S2>/Logical Operator2' */
  rtb_LogicalOperator2_b = !rtb_Compare_p;

  /* Outputs for Enabled and Triggered SubSystem: '<S7>/D Flip-Flop' incorporates:
   *  EnablePort: '<S12>/C'
   *  TriggerPort: '<S12>/Trigger'
   */
  /* UnitDelay: '<S2>/Unit Delay3' */
  if (Subsystem_DW.UnitDelay3_DSTATE_j) {
    Subsystem_DW.DFlipFlop_MODE_mo = true;
    if (rtb_LogicalOperator2_b && (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_h !=
         POS_ZCSIG)) {
      /* Outport: '<Root>/liftaxel1 valve 1 close cmd' incorporates:
       *  Inport: '<S12>/D'
       *  Memory generated from: '<S7>/D Flip-Flop'
       */
      Subsystem_Y.liftaxel1valve1closecmd =
        Subsystem_Y.liftaxel1valve1isopenclosed;

      /* Logic: '<S12>/Logic' incorporates:
       *  Outport: '<Root>/liftaxel1 valve 1 close cmd'
       */
      Subsystem_B.Logic_h = !Subsystem_Y.liftaxel1valve1closecmd;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_h = rtb_LogicalOperator2_b;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_mo) {
      /* Disable for Outport: '<Root>/liftaxel1 valve 1 close cmd' incorporates:
       *  Outport: '<S12>/Q'
       */
      Subsystem_Y.liftaxel1valve1closecmd = false;

      /* Disable for Outport: '<S12>/!Q' */
      Subsystem_B.Logic_h = true;
      Subsystem_DW.DFlipFlop_MODE_mo = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_h = rtb_LogicalOperator2_b;
  }

  /* End of UnitDelay: '<S2>/Unit Delay3' */
  /* End of Outputs for SubSystem: '<S7>/D Flip-Flop' */

  /* Outport: '<Root>/liftaxel1 valve 1 open cmd' incorporates:
   *  Logic: '<S2>/Logical Operator1'
   *  UnitDelay: '<S2>/Unit Delay1'
   */
  Subsystem_Y.liftaxel1valve1opencmd = (rtb_Compare_p &&
    Subsystem_DW.UnitDelay1_DSTATE_g);

  /* Outputs for Enabled and Triggered SubSystem: '<S6>/D Flip-Flop' incorporates:
   *  EnablePort: '<S11>/C'
   *  TriggerPort: '<S11>/Trigger'
   */
  if (rtb_Compare_p) {
    Subsystem_DW.DFlipFlop_MODE_nq = true;
    if (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_l != POS_ZCSIG) {
      /* Outport: '<Root>/liftaxel1 valve 1 is open//closed' incorporates:
       *  Inport: '<S11>/D'
       *  Memory generated from: '<S6>/D Flip-Flop'
       */
      Subsystem_Y.liftaxel1valve1isopenclosed =
        Subsystem_DW.TmpLatchAtDFlipFlopInport1_P_mh;

      /* Logic: '<S11>/Logic' incorporates:
       *  Outport: '<Root>/liftaxel1 valve 1 is open//closed'
       */
      Subsystem_B.Logic_n = !Subsystem_Y.liftaxel1valve1isopenclosed;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_l = 1U;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_nq) {
      /* Disable for Outport: '<Root>/liftaxel1 valve 1 is open//closed' incorporates:
       *  Outport: '<S11>/Q'
       */
      Subsystem_Y.liftaxel1valve1isopenclosed = false;

      /* Disable for Outport: '<S11>/!Q' */
      Subsystem_B.Logic_n = true;
      Subsystem_DW.DFlipFlop_MODE_nq = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_l = 0U;
  }

  /* End of Outputs for SubSystem: '<S6>/D Flip-Flop' */

  /* RelationalOperator: '<S5>/Compare' incorporates:
   *  Constant: '<S5>/Constant'
   */
  rtb_Compare_p = (cumRevIndex < -0.5F);

  /* Logic: '<S2>/Logical Operator4' */
  rtb_LogicalOperator2_b = !rtb_Compare_p;

  /* Outputs for Enabled and Triggered SubSystem: '<S9>/D Flip-Flop' incorporates:
   *  EnablePort: '<S14>/C'
   *  TriggerPort: '<S14>/Trigger'
   */
  /* UnitDelay: '<S2>/Unit Delay5' */
  if (Subsystem_DW.UnitDelay5_DSTATE_j) {
    Subsystem_DW.DFlipFlop_MODE_a = true;
    if (rtb_LogicalOperator2_b && (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_kj !=
         POS_ZCSIG)) {
      /* Outport: '<Root>/liftaxel1 valve 2 close cmd' incorporates:
       *  Inport: '<S14>/D'
       *  Memory generated from: '<S9>/D Flip-Flop'
       */
      Subsystem_Y.liftaxel1valve2closecmd =
        Subsystem_Y.liftaxel1valve2isopenclosed;

      /* Logic: '<S14>/Logic' incorporates:
       *  Outport: '<Root>/liftaxel1 valve 2 close cmd'
       */
      Subsystem_B.Logic_f = !Subsystem_Y.liftaxel1valve2closecmd;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_kj = rtb_LogicalOperator2_b;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_a) {
      /* Disable for Outport: '<Root>/liftaxel1 valve 2 close cmd' incorporates:
       *  Outport: '<S14>/Q'
       */
      Subsystem_Y.liftaxel1valve2closecmd = false;

      /* Disable for Outport: '<S14>/!Q' */
      Subsystem_B.Logic_f = true;
      Subsystem_DW.DFlipFlop_MODE_a = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_kj = rtb_LogicalOperator2_b;
  }

  /* End of UnitDelay: '<S2>/Unit Delay5' */
  /* End of Outputs for SubSystem: '<S9>/D Flip-Flop' */

  /* Outport: '<Root>/liftaxel1 valve 2 open cmd' incorporates:
   *  Logic: '<S2>/Logical Operator3'
   *  UnitDelay: '<S2>/Unit Delay2'
   */
  Subsystem_Y.liftaxel1valve2opencmd = (rtb_Compare_p &&
    Subsystem_DW.UnitDelay2_DSTATE_a);

  /* Outputs for Enabled and Triggered SubSystem: '<S8>/D Flip-Flop' incorporates:
   *  EnablePort: '<S13>/C'
   *  TriggerPort: '<S13>/Trigger'
   */
  if (rtb_Compare_p) {
    Subsystem_DW.DFlipFlop_MODE_i = true;
    if (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_e != POS_ZCSIG) {
      /* Outport: '<Root>/liftaxel1 valve 2 is open//closed' incorporates:
       *  Inport: '<S13>/D'
       *  Memory generated from: '<S8>/D Flip-Flop'
       */
      Subsystem_Y.liftaxel1valve2isopenclosed =
        Subsystem_DW.TmpLatchAtDFlipFlopInport1_P_a4;

      /* Logic: '<S13>/Logic' incorporates:
       *  Outport: '<Root>/liftaxel1 valve 2 is open//closed'
       */
      Subsystem_B.Logic_i = !Subsystem_Y.liftaxel1valve2isopenclosed;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_e = 1U;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_i) {
      /* Disable for Outport: '<Root>/liftaxel1 valve 2 is open//closed' incorporates:
       *  Outport: '<S13>/Q'
       */
      Subsystem_Y.liftaxel1valve2isopenclosed = false;

      /* Disable for Outport: '<S13>/!Q' */
      Subsystem_B.Logic_i = true;
      Subsystem_DW.DFlipFlop_MODE_i = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_e = 0U;
  }

  /* End of Outputs for SubSystem: '<S8>/D Flip-Flop' */

  /* Update for UnitDelay: '<S10>/UD'
   *
   * Block description for '<S10>/UD':
   *
   *  Store in Global RAM
   */
  Subsystem_DW.UD_DSTATE_g = csum;

  /* Update for UnitDelay: '<S2>/Unit Delay3' */
  Subsystem_DW.UnitDelay3_DSTATE_j = Subsystem_B.Logic_h;

  /* Update for UnitDelay: '<S2>/Unit Delay1' */
  Subsystem_DW.UnitDelay1_DSTATE_g = Subsystem_B.Logic_n;

  /* Update for Memory generated from: '<S6>/D Flip-Flop' */
  Subsystem_DW.TmpLatchAtDFlipFlopInport1_P_mh = Subsystem_B.Logic_n;

  /* Update for UnitDelay: '<S2>/Unit Delay5' */
  Subsystem_DW.UnitDelay5_DSTATE_j = Subsystem_B.Logic_f;

  /* Update for UnitDelay: '<S2>/Unit Delay2' */
  Subsystem_DW.UnitDelay2_DSTATE_a = Subsystem_B.Logic_i;

  /* Update for Memory generated from: '<S8>/D Flip-Flop' */
  Subsystem_DW.TmpLatchAtDFlipFlopInport1_P_a4 = Subsystem_B.Logic_i;

  /* End of Outputs for SubSystem: '<S1>/liftaxel1' */

  /* Outputs for Atomic SubSystem: '<S1>/liftaxel2' */
  /* SampleTimeMath: '<S21>/TSamp' incorporates:
   *  Inport: '<Root>/pressure2'
   *
   * About '<S21>/TSamp':
   *  y = u * K where K = 1 / ( w * Ts )
   */
  csum = Subsystem_U.pressure2 * 200.0F;

  /* Sum: '<S3>/Add' incorporates:
   *  Gain: '<S3>/Gain'
   *  Inport: '<Root>/pressure2'
   *  Inport: '<Root>/pressure2 command'
   *  Sum: '<S21>/Diff'
   *  UnitDelay: '<S21>/UD'
   *
   * Block description for '<S21>/Diff':
   *
   *  Add in CPU
   *
   * Block description for '<S21>/UD':
   *
   *  Store in Global RAM
   */
  cumRevIndex = (Subsystem_U.pressure2command - Subsystem_U.pressure2) - (csum -
    Subsystem_DW.UD_DSTATE) * 0.5F;

  /* RelationalOperator: '<S15>/Compare' incorporates:
   *  Constant: '<S15>/Constant'
   */
  rtb_Compare_p = (cumRevIndex > 0.25F);

  /* Logic: '<S3>/Logical Operator2' */
  rtb_LogicalOperator2_b = !rtb_Compare_p;

  /* Outputs for Enabled and Triggered SubSystem: '<S18>/D Flip-Flop' incorporates:
   *  EnablePort: '<S23>/C'
   *  TriggerPort: '<S23>/Trigger'
   */
  /* UnitDelay: '<S3>/Unit Delay3' */
  if (Subsystem_DW.UnitDelay3_DSTATE) {
    Subsystem_DW.DFlipFlop_MODE_f = true;
    if (rtb_LogicalOperator2_b && (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_o !=
         POS_ZCSIG)) {
      /* Outport: '<Root>/liftaxel2 valve 1 close cmd' incorporates:
       *  Inport: '<S23>/D'
       *  Memory generated from: '<S18>/D Flip-Flop'
       */
      Subsystem_Y.liftaxel2valve1closecmd =
        Subsystem_Y.liftaxel2valve1isopenclosed;

      /* Logic: '<S23>/Logic' incorporates:
       *  Outport: '<Root>/liftaxel2 valve 1 close cmd'
       */
      Subsystem_B.Logic_b = !Subsystem_Y.liftaxel2valve1closecmd;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_o = rtb_LogicalOperator2_b;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_f) {
      /* Disable for Outport: '<Root>/liftaxel2 valve 1 close cmd' incorporates:
       *  Outport: '<S23>/Q'
       */
      Subsystem_Y.liftaxel2valve1closecmd = false;

      /* Disable for Outport: '<S23>/!Q' */
      Subsystem_B.Logic_b = true;
      Subsystem_DW.DFlipFlop_MODE_f = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_o = rtb_LogicalOperator2_b;
  }

  /* End of UnitDelay: '<S3>/Unit Delay3' */
  /* End of Outputs for SubSystem: '<S18>/D Flip-Flop' */

  /* Outport: '<Root>/liftaxel2 valve 1 open cmd' incorporates:
   *  Logic: '<S3>/Logical Operator1'
   *  UnitDelay: '<S3>/Unit Delay1'
   */
  Subsystem_Y.liftaxel2valve1opencmd = (rtb_Compare_p &&
    Subsystem_DW.UnitDelay1_DSTATE);

  /* Outputs for Enabled and Triggered SubSystem: '<S17>/D Flip-Flop' incorporates:
   *  EnablePort: '<S22>/C'
   *  TriggerPort: '<S22>/Trigger'
   */
  if (rtb_Compare_p) {
    Subsystem_DW.DFlipFlop_MODE_m = true;
    if (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_g != POS_ZCSIG) {
      /* Outport: '<Root>/liftaxel2 valve 1 is open//closed' incorporates:
       *  Inport: '<S22>/D'
       *  Memory generated from: '<S17>/D Flip-Flop'
       */
      Subsystem_Y.liftaxel2valve1isopenclosed =
        Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_c;

      /* Logic: '<S22>/Logic' incorporates:
       *  Outport: '<Root>/liftaxel2 valve 1 is open//closed'
       */
      Subsystem_B.Logic_p = !Subsystem_Y.liftaxel2valve1isopenclosed;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_g = 1U;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_m) {
      /* Disable for Outport: '<Root>/liftaxel2 valve 1 is open//closed' incorporates:
       *  Outport: '<S22>/Q'
       */
      Subsystem_Y.liftaxel2valve1isopenclosed = false;

      /* Disable for Outport: '<S22>/!Q' */
      Subsystem_B.Logic_p = true;
      Subsystem_DW.DFlipFlop_MODE_m = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_g = 0U;
  }

  /* End of Outputs for SubSystem: '<S17>/D Flip-Flop' */

  /* RelationalOperator: '<S16>/Compare' incorporates:
   *  Constant: '<S16>/Constant'
   */
  rtb_Compare_p = (cumRevIndex < -0.25F);

  /* Logic: '<S3>/Logical Operator4' */
  rtb_LogicalOperator2_b = !rtb_Compare_p;

  /* Outputs for Enabled and Triggered SubSystem: '<S20>/D Flip-Flop' incorporates:
   *  EnablePort: '<S25>/C'
   *  TriggerPort: '<S25>/Trigger'
   */
  /* UnitDelay: '<S3>/Unit Delay5' */
  if (Subsystem_DW.UnitDelay5_DSTATE) {
    Subsystem_DW.DFlipFlop_MODE = true;
    if (rtb_LogicalOperator2_b && (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE !=
         POS_ZCSIG)) {
      /* Outport: '<Root>/liftaxel2 valve 2 close cmd' incorporates:
       *  Inport: '<S25>/D'
       *  Memory generated from: '<S20>/D Flip-Flop'
       */
      Subsystem_Y.liftaxel2valve2closecmd =
        Subsystem_Y.liftaxel2valve2isopenclosed;

      /* Logic: '<S25>/Logic' incorporates:
       *  Outport: '<Root>/liftaxel2 valve 2 close cmd'
       */
      Subsystem_B.Logic = !Subsystem_Y.liftaxel2valve2closecmd;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE = rtb_LogicalOperator2_b;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE) {
      /* Disable for Outport: '<Root>/liftaxel2 valve 2 close cmd' incorporates:
       *  Outport: '<S25>/Q'
       */
      Subsystem_Y.liftaxel2valve2closecmd = false;

      /* Disable for Outport: '<S25>/!Q' */
      Subsystem_B.Logic = true;
      Subsystem_DW.DFlipFlop_MODE = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE = rtb_LogicalOperator2_b;
  }

  /* End of UnitDelay: '<S3>/Unit Delay5' */
  /* End of Outputs for SubSystem: '<S20>/D Flip-Flop' */

  /* Outport: '<Root>/liftaxel2 valve 2 open cmd' incorporates:
   *  Logic: '<S3>/Logical Operator3'
   *  UnitDelay: '<S3>/Unit Delay2'
   */
  Subsystem_Y.liftaxel2valve2opencmd = (rtb_Compare_p &&
    Subsystem_DW.UnitDelay2_DSTATE);

  /* Outputs for Enabled and Triggered SubSystem: '<S19>/D Flip-Flop' incorporates:
   *  EnablePort: '<S24>/C'
   *  TriggerPort: '<S24>/Trigger'
   */
  if (rtb_Compare_p) {
    Subsystem_DW.DFlipFlop_MODE_n = true;
    if (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_k != POS_ZCSIG) {
      /* Outport: '<Root>/liftaxel2 valve 2 is open//closed' incorporates:
       *  Inport: '<S24>/D'
       *  Memory generated from: '<S19>/D Flip-Flop'
       */
      Subsystem_Y.liftaxel2valve2isopenclosed =
        Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_a;

      /* Logic: '<S24>/Logic' incorporates:
       *  Outport: '<Root>/liftaxel2 valve 2 is open//closed'
       */
      Subsystem_B.Logic_j = !Subsystem_Y.liftaxel2valve2isopenclosed;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_k = 1U;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_n) {
      /* Disable for Outport: '<Root>/liftaxel2 valve 2 is open//closed' incorporates:
       *  Outport: '<S24>/Q'
       */
      Subsystem_Y.liftaxel2valve2isopenclosed = false;

      /* Disable for Outport: '<S24>/!Q' */
      Subsystem_B.Logic_j = true;
      Subsystem_DW.DFlipFlop_MODE_n = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_k = 0U;
  }

  /* End of Outputs for SubSystem: '<S19>/D Flip-Flop' */

  /* Update for UnitDelay: '<S21>/UD'
   *
   * Block description for '<S21>/UD':
   *
   *  Store in Global RAM
   */
  Subsystem_DW.UD_DSTATE = csum;

  /* Update for UnitDelay: '<S3>/Unit Delay3' */
  Subsystem_DW.UnitDelay3_DSTATE = Subsystem_B.Logic_b;

  /* Update for UnitDelay: '<S3>/Unit Delay1' */
  Subsystem_DW.UnitDelay1_DSTATE = Subsystem_B.Logic_p;

  /* Update for Memory generated from: '<S17>/D Flip-Flop' */
  Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_c = Subsystem_B.Logic_p;

  /* Update for UnitDelay: '<S3>/Unit Delay5' */
  Subsystem_DW.UnitDelay5_DSTATE = Subsystem_B.Logic;

  /* Update for UnitDelay: '<S3>/Unit Delay2' */
  Subsystem_DW.UnitDelay2_DSTATE = Subsystem_B.Logic_j;

  /* Update for Memory generated from: '<S19>/D Flip-Flop' */
  Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_a = Subsystem_B.Logic_j;

  /* End of Outputs for SubSystem: '<S1>/liftaxel2' */

  /* Outport: '<Root>/filteredliftaxel1' incorporates:
   *  Inport: '<Root>/pressure1'
   */
  Subsystem_Y.filteredliftaxel1 = Subsystem_U.pressure1;

  /* Outport: '<Root>/filteredliftaxel2' incorporates:
   *  Inport: '<Root>/pressure2'
   */
  Subsystem_Y.filteredliftaxel2 = Subsystem_U.pressure2;
}

/* Model initialize function */
void Subsystem_initialize(void)
{
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_l = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_h = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_e = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_kj = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_g = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_o = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_k = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE = POS_ZCSIG;

  /* SystemInitialize for Atomic SubSystem: '<S1>/liftaxel1' */
  /* SystemInitialize for Enabled and Triggered SubSystem: '<S7>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S12>/!Q' */
  Subsystem_B.Logic_h = true;

  /* End of SystemInitialize for SubSystem: '<S7>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S6>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S11>/!Q' */
  Subsystem_B.Logic_n = true;

  /* End of SystemInitialize for SubSystem: '<S6>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S9>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S14>/!Q' */
  Subsystem_B.Logic_f = true;

  /* End of SystemInitialize for SubSystem: '<S9>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S8>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S13>/!Q' */
  Subsystem_B.Logic_i = true;

  /* End of SystemInitialize for SubSystem: '<S8>/D Flip-Flop' */

  /* Start for MATLABSystem: '<S2>/Moving Average' */
  Subsystem_DW.obj.matlabCodegenIsDeleted = false;
  Subsystem_DW.objisempty = true;
  Subsystem_DW.obj.isInitialized = 1;
  Subsystem_DW.obj.NumChannels = 1;
  Subsystem_DW.gobj_2.isInitialized = 0;
  Subsystem_DW.obj.pStatistic = &Subsystem_DW.gobj_2;
  Subsystem_DW.obj.isSetupComplete = true;
  Subsystem_DW.obj.TunablePropsChanged = false;

  /* InitializeConditions for MATLABSystem: '<S2>/Moving Average' */
  if (Subsystem_DW.obj.pStatistic->isInitialized == 1) {
    Subsystem_DW.obj.pStatistic->pCumSum = 0.0F;
    Subsystem_DW.obj.pStatistic->pCumSumRev[0] = 0.0F;
    Subsystem_DW.obj.pStatistic->pCumSumRev[1] = 0.0F;
    Subsystem_DW.obj.pStatistic->pCumSumRev[2] = 0.0F;
    Subsystem_DW.obj.pStatistic->pCumRevIndex = 1.0F;
  }

  /* End of InitializeConditions for MATLABSystem: '<S2>/Moving Average' */
  /* End of SystemInitialize for SubSystem: '<S1>/liftaxel1' */

  /* SystemInitialize for Atomic SubSystem: '<S1>/liftaxel2' */
  /* SystemInitialize for Enabled and Triggered SubSystem: '<S18>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S23>/!Q' */
  Subsystem_B.Logic_b = true;

  /* End of SystemInitialize for SubSystem: '<S18>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S17>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S22>/!Q' */
  Subsystem_B.Logic_p = true;

  /* End of SystemInitialize for SubSystem: '<S17>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S20>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S25>/!Q' */
  Subsystem_B.Logic = true;

  /* End of SystemInitialize for SubSystem: '<S20>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S19>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S24>/!Q' */
  Subsystem_B.Logic_j = true;

  /* End of SystemInitialize for SubSystem: '<S19>/D Flip-Flop' */
  /* End of SystemInitialize for SubSystem: '<S1>/liftaxel2' */
}

/* Model terminate function */
void Subsystem_terminate(void)
{
  /* Terminate for Atomic SubSystem: '<S1>/liftaxel1' */
  /* Terminate for MATLABSystem: '<S2>/Moving Average' */
  matlabCodegenHandle_matlabCodeg(&Subsystem_DW.obj);

  /* End of Terminate for SubSystem: '<S1>/liftaxel1' */
}

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
