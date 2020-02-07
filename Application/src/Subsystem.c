/*
 * Trial License - for use to evaluate programs for possible purchase as
 * an end-user only.
 *
 * File: Subsystem.c
 *
 * Code generated for Simulink model 'Subsystem'.
 *
 * Model version                  : 1.3
 * Simulink Coder version         : 9.2 (R2019b) 18-Jul-2019
 * C/C++ source code generated on : Wed Feb  5 13:21:59 2020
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

/* Model step function */
void Subsystem_step(void)
{
  real32_T rtb_TSamp;
  real32_T rtb_Add;
  boolean_T rtb_Compare;
  boolean_T rtb_LogicalOperator2;
  real32_T rtb_TSamp_e;

  /* Outputs for Atomic SubSystem: '<Root>/Subsystem' */
  /* S-Function (sdspbiquad): '<S2>/Filter' incorporates:
   *  Inport: '<Root>/wing1 position'
   */
  Subsystem_DW.Filter_TEMP_STATES[0] = (0.112120897F * Subsystem_U.wing1position
    - -1.45284545F * Subsystem_DW.Filter_FILT_STATES[0]) - 0.638106406F *
    Subsystem_DW.Filter_FILT_STATES[1];
  Subsystem_DW.Filter_TEMP_STATES[1] = (((-0.347667575F *
    Subsystem_DW.Filter_FILT_STATES[0] + Subsystem_DW.Filter_TEMP_STATES[0]) +
    Subsystem_DW.Filter_FILT_STATES[1]) * 0.20379667F - -0.59240669F *
    Subsystem_DW.Filter_FILT_STATES[2]) - 0.0F *
    Subsystem_DW.Filter_FILT_STATES[3];

  /* Outport: '<Root>/wing1posfilterdata' incorporates:
   *  S-Function (sdspbiquad): '<S2>/Filter'
   */
  Subsystem_Y.wing1posfilterdata = (Subsystem_DW.Filter_TEMP_STATES[1] +
    Subsystem_DW.Filter_FILT_STATES[2]) + 0.0F *
    Subsystem_DW.Filter_FILT_STATES[3];

  /* SampleTimeMath: '<S10>/TSamp' incorporates:
   *  Outport: '<Root>/wing1posfilterdata'
   *
   * About '<S10>/TSamp':
   *  y = u * K where K = 1 / ( w * Ts )
   */
  rtb_TSamp = Subsystem_Y.wing1posfilterdata * 100.0F;

  /* Sum: '<S2>/Add' incorporates:
   *  Gain: '<S2>/Gain'
   *  Inport: '<Root>/wing1 position command'
   *  Outport: '<Root>/wing1posfilterdata'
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
  rtb_Add = (Subsystem_U.wing1positioncommand - Subsystem_Y.wing1posfilterdata)
    - (rtb_TSamp - Subsystem_DW.UD_DSTATE) * 0.025F;

  /* RelationalOperator: '<S4>/Compare' incorporates:
   *  Constant: '<S4>/Constant'
   */
  rtb_Compare = (rtb_Add > 0.5F);

  /* Logic: '<S2>/Logical Operator2' */
  rtb_LogicalOperator2 = !rtb_Compare;

  /* Outputs for Enabled and Triggered SubSystem: '<S7>/D Flip-Flop' incorporates:
   *  EnablePort: '<S12>/C'
   *  TriggerPort: '<S12>/Trigger'
   */
  /* UnitDelay: '<S2>/Unit Delay3' */
  if (Subsystem_DW.UnitDelay3_DSTATE) {
    Subsystem_DW.DFlipFlop_MODE_mo = true;
    if (rtb_LogicalOperator2 && (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_h !=
         POS_ZCSIG)) {
      /* Outport: '<Root>/wing1valve 1 close cmd' incorporates:
       *  Inport: '<S12>/D'
       *  Memory generated from: '<S7>/D Flip-Flop'
       */
      Subsystem_Y.wing1valve1closecmd = Subsystem_Y.wing1valve1isopenclosed;

      /* Logic: '<S12>/Logic' incorporates:
       *  Outport: '<Root>/wing1valve 1 close cmd'
       */
      Subsystem_B.Logic_h0 = !Subsystem_Y.wing1valve1closecmd;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_h = rtb_LogicalOperator2;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_mo) {
      /* Disable for Outport: '<Root>/wing1valve 1 close cmd' incorporates:
       *  Outport: '<S12>/Q'
       */
      Subsystem_Y.wing1valve1closecmd = false;

      /* Disable for Outport: '<S12>/!Q' */
      Subsystem_B.Logic_h0 = true;
      Subsystem_DW.DFlipFlop_MODE_mo = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_h = rtb_LogicalOperator2;
  }

  /* End of UnitDelay: '<S2>/Unit Delay3' */
  /* End of Outputs for SubSystem: '<S7>/D Flip-Flop' */

  /* Outport: '<Root>/wing1 valve 1 open cmd' incorporates:
   *  Logic: '<S2>/Logical Operator1'
   *  UnitDelay: '<S2>/Unit Delay1'
   */
  Subsystem_Y.wing1valve1opencmd = (rtb_Compare &&
    Subsystem_DW.UnitDelay1_DSTATE);

  /* Outputs for Enabled and Triggered SubSystem: '<S6>/D Flip-Flop' incorporates:
   *  EnablePort: '<S11>/C'
   *  TriggerPort: '<S11>/Trigger'
   */
  if (rtb_Compare) {
    Subsystem_DW.DFlipFlop_MODE_n = true;
    if (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_l5 != POS_ZCSIG) {
      /* Outport: '<Root>/wing1 valve 1 is open//closed' incorporates:
       *  Inport: '<S11>/D'
       *  Memory generated from: '<S6>/D Flip-Flop'
       */
      Subsystem_Y.wing1valve1isopenclosed =
        Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_m;

      /* Logic: '<S11>/Logic' incorporates:
       *  Outport: '<Root>/wing1 valve 1 is open//closed'
       */
      Subsystem_B.Logic_n = !Subsystem_Y.wing1valve1isopenclosed;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_l5 = 1U;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_n) {
      /* Disable for Outport: '<Root>/wing1 valve 1 is open//closed' incorporates:
       *  Outport: '<S11>/Q'
       */
      Subsystem_Y.wing1valve1isopenclosed = false;

      /* Disable for Outport: '<S11>/!Q' */
      Subsystem_B.Logic_n = true;
      Subsystem_DW.DFlipFlop_MODE_n = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_l5 = 0U;
  }

  /* End of Outputs for SubSystem: '<S6>/D Flip-Flop' */

  /* RelationalOperator: '<S5>/Compare' incorporates:
   *  Constant: '<S5>/Constant'
   */
  rtb_Compare = (rtb_Add < -0.5F);

  /* Logic: '<S2>/Logical Operator4' */
  rtb_LogicalOperator2 = !rtb_Compare;

  /* Outputs for Enabled and Triggered SubSystem: '<S9>/D Flip-Flop' incorporates:
   *  EnablePort: '<S14>/C'
   *  TriggerPort: '<S14>/Trigger'
   */
  /* UnitDelay: '<S2>/Unit Delay5' */
  if (Subsystem_DW.UnitDelay5_DSTATE) {
    Subsystem_DW.DFlipFlop_MODE_a = true;
    if (rtb_LogicalOperator2 && (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_k !=
         POS_ZCSIG)) {
      /* Outport: '<Root>/wing1 valve 2 close cmd' incorporates:
       *  Inport: '<S14>/D'
       *  Memory generated from: '<S9>/D Flip-Flop'
       */
      Subsystem_Y.wing1valve2closecmd = Subsystem_Y.wing1valve2isopenclosed;

      /* Logic: '<S14>/Logic' incorporates:
       *  Outport: '<Root>/wing1 valve 2 close cmd'
       */
      Subsystem_B.Logic_f = !Subsystem_Y.wing1valve2closecmd;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_k = rtb_LogicalOperator2;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_a) {
      /* Disable for Outport: '<Root>/wing1 valve 2 close cmd' incorporates:
       *  Outport: '<S14>/Q'
       */
      Subsystem_Y.wing1valve2closecmd = false;

      /* Disable for Outport: '<S14>/!Q' */
      Subsystem_B.Logic_f = true;
      Subsystem_DW.DFlipFlop_MODE_a = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_k = rtb_LogicalOperator2;
  }

  /* End of UnitDelay: '<S2>/Unit Delay5' */
  /* End of Outputs for SubSystem: '<S9>/D Flip-Flop' */

  /* UnitDelay: '<S2>/Unit Delay2' incorporates:
   *  UnitDelay: '<S2>/Unit Delay1'
   */
  Subsystem_DW.UnitDelay1_DSTATE = Subsystem_DW.UnitDelay2_DSTATE;

  /* Outport: '<Root>/wing1 valve 2 open cmd' incorporates:
   *  Logic: '<S2>/Logical Operator3'
   *  UnitDelay: '<S2>/Unit Delay1'
   */
  Subsystem_Y.wing1valve2opencmd = (rtb_Compare &&
    Subsystem_DW.UnitDelay1_DSTATE);

  /* Outputs for Enabled and Triggered SubSystem: '<S8>/D Flip-Flop' incorporates:
   *  EnablePort: '<S13>/C'
   *  TriggerPort: '<S13>/Trigger'
   */
  if (rtb_Compare) {
    Subsystem_DW.DFlipFlop_MODE_i = true;
    if (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_e != POS_ZCSIG) {
      /* Outport: '<Root>/wing1 valve 2 is open//closed' incorporates:
       *  Inport: '<S13>/D'
       *  Memory generated from: '<S8>/D Flip-Flop'
       */
      Subsystem_Y.wing1valve2isopenclosed =
        Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_a;

      /* Logic: '<S13>/Logic' incorporates:
       *  Outport: '<Root>/wing1 valve 2 is open//closed'
       */
      Subsystem_B.Logic_i = !Subsystem_Y.wing1valve2isopenclosed;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_e = 1U;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_i) {
      /* Disable for Outport: '<Root>/wing1 valve 2 is open//closed' incorporates:
       *  Outport: '<S13>/Q'
       */
      Subsystem_Y.wing1valve2isopenclosed = false;

      /* Disable for Outport: '<S13>/!Q' */
      Subsystem_B.Logic_i = true;
      Subsystem_DW.DFlipFlop_MODE_i = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_e = 0U;
  }

  /* End of Outputs for SubSystem: '<S8>/D Flip-Flop' */

  /* S-Function (sdspbiquad): '<S3>/Filter' incorporates:
   *  Inport: '<Root>/wing2 position'
   */
  Subsystem_DW.Filter_TEMP_STATES_l[0] = (0.112120897F *
    Subsystem_U.wing2position - -1.45284545F *
    Subsystem_DW.Filter_FILT_STATES_p[0]) - 0.638106406F *
    Subsystem_DW.Filter_FILT_STATES_p[1];
  Subsystem_DW.Filter_TEMP_STATES_l[1] = (((-0.347667575F *
    Subsystem_DW.Filter_FILT_STATES_p[0] + Subsystem_DW.Filter_TEMP_STATES_l[0])
    + Subsystem_DW.Filter_FILT_STATES_p[1]) * 0.20379667F - -0.59240669F *
    Subsystem_DW.Filter_FILT_STATES_p[2]) - 0.0F *
    Subsystem_DW.Filter_FILT_STATES_p[3];

  /* Outport: '<Root>/wing2posfilterdata' incorporates:
   *  S-Function (sdspbiquad): '<S3>/Filter'
   */
  Subsystem_Y.wing2posfilterdata = (Subsystem_DW.Filter_TEMP_STATES_l[1] +
    Subsystem_DW.Filter_FILT_STATES_p[2]) + 0.0F *
    Subsystem_DW.Filter_FILT_STATES_p[3];

  /* SampleTimeMath: '<S21>/TSamp' incorporates:
   *  Outport: '<Root>/wing2posfilterdata'
   *
   * About '<S21>/TSamp':
   *  y = u * K where K = 1 / ( w * Ts )
   */
  rtb_TSamp_e = Subsystem_Y.wing2posfilterdata * 100.0F;

  /* Sum: '<S3>/Add' incorporates:
   *  Gain: '<S3>/Gain'
   *  Inport: '<Root>/wing2 position command'
   *  Outport: '<Root>/wing2posfilterdata'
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
  rtb_Add = (Subsystem_U.wing2positioncommand - Subsystem_Y.wing2posfilterdata)
    - (rtb_TSamp_e - Subsystem_DW.UD_DSTATE_l) * 0.025F;

  /* RelationalOperator: '<S15>/Compare' incorporates:
   *  Constant: '<S15>/Constant'
   */
  rtb_Compare = (rtb_Add > 0.5F);

  /* Logic: '<S3>/Logical Operator2' */
  rtb_LogicalOperator2 = !rtb_Compare;

  /* Outputs for Enabled and Triggered SubSystem: '<S18>/D Flip-Flop' incorporates:
   *  EnablePort: '<S23>/C'
   *  TriggerPort: '<S23>/Trigger'
   */
  /* UnitDelay: '<S3>/Unit Delay3' */
  if (Subsystem_DW.UnitDelay3_DSTATE_m) {
    Subsystem_DW.DFlipFlop_MODE_m = true;
    if (rtb_LogicalOperator2 && (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_j !=
         POS_ZCSIG)) {
      /* Outport: '<Root>/wing2 valve 1 close cmd' incorporates:
       *  Inport: '<S23>/D'
       *  Memory generated from: '<S18>/D Flip-Flop'
       */
      Subsystem_Y.wing2valve1closecmd = Subsystem_Y.wing2valve1isopenclosed;

      /* Logic: '<S23>/Logic' incorporates:
       *  Outport: '<Root>/wing2 valve 1 close cmd'
       */
      Subsystem_B.Logic_h = !Subsystem_Y.wing2valve1closecmd;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_j = rtb_LogicalOperator2;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_m) {
      /* Disable for Outport: '<Root>/wing2 valve 1 close cmd' incorporates:
       *  Outport: '<S23>/Q'
       */
      Subsystem_Y.wing2valve1closecmd = false;

      /* Disable for Outport: '<S23>/!Q' */
      Subsystem_B.Logic_h = true;
      Subsystem_DW.DFlipFlop_MODE_m = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_j = rtb_LogicalOperator2;
  }

  /* End of UnitDelay: '<S3>/Unit Delay3' */
  /* End of Outputs for SubSystem: '<S18>/D Flip-Flop' */

  /* UnitDelay: '<S3>/Unit Delay1' incorporates:
   *  UnitDelay: '<S2>/Unit Delay1'
   */
  Subsystem_DW.UnitDelay1_DSTATE = Subsystem_DW.UnitDelay1_DSTATE_i;

  /* Outport: '<Root>/wing2 valve 1 open cmd' incorporates:
   *  Logic: '<S3>/Logical Operator1'
   *  UnitDelay: '<S2>/Unit Delay1'
   */
  Subsystem_Y.wing2valve1opencmd = (rtb_Compare &&
    Subsystem_DW.UnitDelay1_DSTATE);

  /* Outputs for Enabled and Triggered SubSystem: '<S17>/D Flip-Flop' incorporates:
   *  EnablePort: '<S22>/C'
   *  TriggerPort: '<S22>/Trigger'
   */
  if (rtb_Compare) {
    Subsystem_DW.DFlipFlop_MODE_f = true;
    if (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_l != POS_ZCSIG) {
      /* Outport: '<Root>/wing2 valve 1 is open//closed' incorporates:
       *  Inport: '<S22>/D'
       *  Memory generated from: '<S17>/D Flip-Flop'
       */
      Subsystem_Y.wing2valve1isopenclosed =
        Subsystem_DW.TmpLatchAtDFlipFlopInport1_P_n2;

      /* Logic: '<S22>/Logic' incorporates:
       *  Outport: '<Root>/wing2 valve 1 is open//closed'
       */
      Subsystem_B.Logic_hb = !Subsystem_Y.wing2valve1isopenclosed;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_l = 1U;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_f) {
      /* Disable for Outport: '<Root>/wing2 valve 1 is open//closed' incorporates:
       *  Outport: '<S22>/Q'
       */
      Subsystem_Y.wing2valve1isopenclosed = false;

      /* Disable for Outport: '<S22>/!Q' */
      Subsystem_B.Logic_hb = true;
      Subsystem_DW.DFlipFlop_MODE_f = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_l = 0U;
  }

  /* End of Outputs for SubSystem: '<S17>/D Flip-Flop' */

  /* RelationalOperator: '<S16>/Compare' incorporates:
   *  Constant: '<S16>/Constant'
   */
  rtb_Compare = (rtb_Add < -0.5F);

  /* Logic: '<S3>/Logical Operator4' */
  rtb_LogicalOperator2 = !rtb_Compare;

  /* Outputs for Enabled and Triggered SubSystem: '<S20>/D Flip-Flop' incorporates:
   *  EnablePort: '<S25>/C'
   *  TriggerPort: '<S25>/Trigger'
   */
  /* UnitDelay: '<S3>/Unit Delay5' */
  if (Subsystem_DW.UnitDelay5_DSTATE_l) {
    Subsystem_DW.DFlipFlop_MODE = true;
    if (rtb_LogicalOperator2 && (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE !=
         POS_ZCSIG)) {
      /* Outport: '<Root>/wing2 valve 2 close cmd' incorporates:
       *  Inport: '<S25>/D'
       *  Memory generated from: '<S20>/D Flip-Flop'
       */
      Subsystem_Y.wing2valve2closecmd = Subsystem_Y.wing2valve2isopenclosed;

      /* Logic: '<S25>/Logic' incorporates:
       *  Outport: '<Root>/wing2 valve 2 close cmd'
       */
      Subsystem_B.Logic = !Subsystem_Y.wing2valve2closecmd;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE = rtb_LogicalOperator2;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE) {
      /* Disable for Outport: '<Root>/wing2 valve 2 close cmd' incorporates:
       *  Outport: '<S25>/Q'
       */
      Subsystem_Y.wing2valve2closecmd = false;

      /* Disable for Outport: '<S25>/!Q' */
      Subsystem_B.Logic = true;
      Subsystem_DW.DFlipFlop_MODE = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE = rtb_LogicalOperator2;
  }

  /* End of UnitDelay: '<S3>/Unit Delay5' */
  /* End of Outputs for SubSystem: '<S20>/D Flip-Flop' */

  /* UnitDelay: '<S3>/Unit Delay2' incorporates:
   *  UnitDelay: '<S2>/Unit Delay1'
   */
  Subsystem_DW.UnitDelay1_DSTATE = Subsystem_DW.UnitDelay2_DSTATE_e;

  /* Outport: '<Root>/wing2 valve 2 open cmd' incorporates:
   *  Logic: '<S3>/Logical Operator3'
   *  UnitDelay: '<S2>/Unit Delay1'
   */
  Subsystem_Y.wing2valve2opencmd = (rtb_Compare &&
    Subsystem_DW.UnitDelay1_DSTATE);

  /* Outputs for Enabled and Triggered SubSystem: '<S19>/D Flip-Flop' incorporates:
   *  EnablePort: '<S24>/C'
   *  TriggerPort: '<S24>/Trigger'
   */
  if (rtb_Compare) {
    Subsystem_DW.DFlipFlop_MODE_g = true;
    if (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_n != POS_ZCSIG) {
      /* Outport: '<Root>/wing2 valve 2 is open//closed' incorporates:
       *  Inport: '<S24>/D'
       *  Memory generated from: '<S19>/D Flip-Flop'
       */
      Subsystem_Y.wing2valve2isopenclosed =
        Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_o;

      /* Logic: '<S24>/Logic' incorporates:
       *  Outport: '<Root>/wing2 valve 2 is open//closed'
       */
      Subsystem_B.Logic_d = !Subsystem_Y.wing2valve2isopenclosed;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_n = 1U;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_g) {
      /* Disable for Outport: '<Root>/wing2 valve 2 is open//closed' incorporates:
       *  Outport: '<S24>/Q'
       */
      Subsystem_Y.wing2valve2isopenclosed = false;

      /* Disable for Outport: '<S24>/!Q' */
      Subsystem_B.Logic_d = true;
      Subsystem_DW.DFlipFlop_MODE_g = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_n = 0U;
  }

  /* End of Outputs for SubSystem: '<S19>/D Flip-Flop' */

  /* Update for UnitDelay: '<S10>/UD'
   *
   * Block description for '<S10>/UD':
   *
   *  Store in Global RAM
   */
  Subsystem_DW.UD_DSTATE = rtb_TSamp;

  /* Update for UnitDelay: '<S2>/Unit Delay3' */
  Subsystem_DW.UnitDelay3_DSTATE = Subsystem_B.Logic_h0;

  /* Update for UnitDelay: '<S2>/Unit Delay1' */
  Subsystem_DW.UnitDelay1_DSTATE = Subsystem_B.Logic_n;

  /* Update for Memory generated from: '<S6>/D Flip-Flop' */
  Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_m = Subsystem_B.Logic_n;

  /* Update for UnitDelay: '<S2>/Unit Delay5' */
  Subsystem_DW.UnitDelay5_DSTATE = Subsystem_B.Logic_f;

  /* Update for UnitDelay: '<S2>/Unit Delay2' */
  Subsystem_DW.UnitDelay2_DSTATE = Subsystem_B.Logic_i;

  /* Update for Memory generated from: '<S8>/D Flip-Flop' */
  Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_a = Subsystem_B.Logic_i;

  /* Update for S-Function (sdspbiquad): '<S2>/Filter' */
  Subsystem_DW.Filter_FILT_STATES[1] = Subsystem_DW.Filter_FILT_STATES[0];
  Subsystem_DW.Filter_FILT_STATES[0] = Subsystem_DW.Filter_TEMP_STATES[0];

  /* Update for S-Function (sdspbiquad): '<S3>/Filter' */
  Subsystem_DW.Filter_FILT_STATES_p[1] = Subsystem_DW.Filter_FILT_STATES_p[0];
  Subsystem_DW.Filter_FILT_STATES_p[0] = Subsystem_DW.Filter_TEMP_STATES_l[0];

  /* Update for S-Function (sdspbiquad): '<S2>/Filter' */
  Subsystem_DW.Filter_FILT_STATES[3] = Subsystem_DW.Filter_FILT_STATES[2];
  Subsystem_DW.Filter_FILT_STATES[2] = Subsystem_DW.Filter_TEMP_STATES[1];

  /* Update for S-Function (sdspbiquad): '<S3>/Filter' */
  Subsystem_DW.Filter_FILT_STATES_p[3] = Subsystem_DW.Filter_FILT_STATES_p[2];
  Subsystem_DW.Filter_FILT_STATES_p[2] = Subsystem_DW.Filter_TEMP_STATES_l[1];

  /* Update for UnitDelay: '<S21>/UD'
   *
   * Block description for '<S21>/UD':
   *
   *  Store in Global RAM
   */
  Subsystem_DW.UD_DSTATE_l = rtb_TSamp_e;

  /* Update for UnitDelay: '<S3>/Unit Delay3' */
  Subsystem_DW.UnitDelay3_DSTATE_m = Subsystem_B.Logic_h;

  /* Update for UnitDelay: '<S3>/Unit Delay1' */
  Subsystem_DW.UnitDelay1_DSTATE_i = Subsystem_B.Logic_hb;

  /* Update for Memory generated from: '<S17>/D Flip-Flop' */
  Subsystem_DW.TmpLatchAtDFlipFlopInport1_P_n2 = Subsystem_B.Logic_hb;

  /* Update for UnitDelay: '<S3>/Unit Delay5' */
  Subsystem_DW.UnitDelay5_DSTATE_l = Subsystem_B.Logic;

  /* Update for UnitDelay: '<S3>/Unit Delay2' */
  Subsystem_DW.UnitDelay2_DSTATE_e = Subsystem_B.Logic_d;

  /* Update for Memory generated from: '<S19>/D Flip-Flop' */
  Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_o = Subsystem_B.Logic_d;

  /* End of Outputs for SubSystem: '<Root>/Subsystem' */
}

/* Model initialize function */
void Subsystem_initialize(void)
{
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_l5 = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_h = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_e = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_k = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_l = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_j = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_n = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE = POS_ZCSIG;

  /* SystemInitialize for Atomic SubSystem: '<Root>/Subsystem' */
  /* SystemInitialize for Enabled and Triggered SubSystem: '<S7>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S12>/!Q' */
  Subsystem_B.Logic_h0 = true;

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

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S18>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S23>/!Q' */
  Subsystem_B.Logic_h = true;

  /* End of SystemInitialize for SubSystem: '<S18>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S17>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S22>/!Q' */
  Subsystem_B.Logic_hb = true;

  /* End of SystemInitialize for SubSystem: '<S17>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S20>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S25>/!Q' */
  Subsystem_B.Logic = true;

  /* End of SystemInitialize for SubSystem: '<S20>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S19>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S24>/!Q' */
  Subsystem_B.Logic_d = true;

  /* End of SystemInitialize for SubSystem: '<S19>/D Flip-Flop' */
  /* End of SystemInitialize for SubSystem: '<Root>/Subsystem' */
}

/* Model terminate function */
void Subsystem_terminate(void)
{
  /* (no terminate code required) */
}

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
