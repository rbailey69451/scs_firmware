/*
 * Trial License - for use to evaluate programs for possible purchase as
 * an end-user only.
 *
 * File: Subsystem.c
 *
 * Code generated for Simulink model 'Subsystem'.
 *
 * Model version                  : 1.2
 * Simulink Coder version         : 9.2 (R2019b) 18-Jul-2019
 * C/C++ source code generated on : Tue Jan 28 07:28:53 2020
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
  boolean_T rtb_LogicalOperator4;
  boolean_T rtb_LogicalOperator2_d;
  boolean_T rtb_LogicalOperator4_o;
  real32_T Filter;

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
  Filter = (Subsystem_DW.Filter_TEMP_STATES[1] +
            Subsystem_DW.Filter_FILT_STATES[2]) + 0.0F *
    Subsystem_DW.Filter_FILT_STATES[3];

  /* SampleTimeMath: '<S10>/TSamp'
   *
   * About '<S10>/TSamp':
   *  y = u * K where K = 1 / ( w * Ts )
   */
  rtb_TSamp = Filter * 100.0F;

  /* Sum: '<S2>/Add' incorporates:
   *  Gain: '<S2>/Gain'
   *  Inport: '<Root>/wing1 position command'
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
  rtb_Add = (Subsystem_U.wing1positioncommand - Filter) - (rtb_TSamp -
    Subsystem_DW.UD_DSTATE) * 0.025F;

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
    Subsystem_DW.DFlipFlop_MODE_m = true;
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
      Subsystem_B.Logic_h = !Subsystem_Y.wing1valve1closecmd;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_h = rtb_LogicalOperator2;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_m) {
      /* Disable for Outport: '<Root>/wing1valve 1 close cmd' incorporates:
       *  Outport: '<S12>/Q'
       */
      Subsystem_Y.wing1valve1closecmd = false;

      /* Disable for Outport: '<S12>/!Q' */
      Subsystem_B.Logic_h = true;
      Subsystem_DW.DFlipFlop_MODE_m = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_h = rtb_LogicalOperator2;
  }

  /* End of UnitDelay: '<S2>/Unit Delay3' */
  /* End of Outputs for SubSystem: '<S7>/D Flip-Flop' */

  /* Outputs for Enabled and Triggered SubSystem: '<S6>/D Flip-Flop' incorporates:
   *  EnablePort: '<S11>/C'
   *  TriggerPort: '<S11>/Trigger'
   */
  /* UnitDelay: '<S2>/Unit Delay1' incorporates:
   *  UnitDelay: '<S2>/Unit Delay'
   */
  if (Subsystem_DW.UnitDelay1_DSTATE) {
    Subsystem_DW.DFlipFlop_MODE_n = true;
    if (Subsystem_DW.UnitDelay_DSTATE && (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_l
         != POS_ZCSIG)) {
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

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_l = Subsystem_DW.UnitDelay_DSTATE;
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

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_l = Subsystem_DW.UnitDelay_DSTATE;
  }

  /* End of UnitDelay: '<S2>/Unit Delay1' */
  /* End of Outputs for SubSystem: '<S6>/D Flip-Flop' */

  /* RelationalOperator: '<S5>/Compare' incorporates:
   *  Constant: '<S5>/Constant'
   */
  rtb_LogicalOperator2 = (rtb_Add < -0.5F);

  /* Logic: '<S2>/Logical Operator4' */
  rtb_LogicalOperator4 = !rtb_LogicalOperator2;

  /* Outputs for Enabled and Triggered SubSystem: '<S9>/D Flip-Flop' incorporates:
   *  EnablePort: '<S14>/C'
   *  TriggerPort: '<S14>/Trigger'
   */
  /* UnitDelay: '<S2>/Unit Delay5' */
  if (Subsystem_DW.UnitDelay5_DSTATE) {
    Subsystem_DW.DFlipFlop_MODE_a = true;
    if (rtb_LogicalOperator4 && (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_k !=
         POS_ZCSIG)) {
      /* Outport: '<Root>/wing1 valve 2 close cmd' incorporates:
       *  Inport: '<S14>/D'
       *  Memory generated from: '<S9>/D Flip-Flop'
       */
      Subsystem_Y.wing1valve2closecmd = Subsystem_Y.wing1valve2isopenclosed;

      /* Logic: '<S14>/Logic' incorporates:
       *  Outport: '<Root>/wing1 valve 2 close cmd'
       */
      Subsystem_B.Logic_fs = !Subsystem_Y.wing1valve2closecmd;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_k = rtb_LogicalOperator4;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_a) {
      /* Disable for Outport: '<Root>/wing1 valve 2 close cmd' incorporates:
       *  Outport: '<S14>/Q'
       */
      Subsystem_Y.wing1valve2closecmd = false;

      /* Disable for Outport: '<S14>/!Q' */
      Subsystem_B.Logic_fs = true;
      Subsystem_DW.DFlipFlop_MODE_a = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_k = rtb_LogicalOperator4;
  }

  /* End of UnitDelay: '<S2>/Unit Delay5' */
  /* End of Outputs for SubSystem: '<S9>/D Flip-Flop' */

  /* Outputs for Enabled and Triggered SubSystem: '<S8>/D Flip-Flop' incorporates:
   *  EnablePort: '<S13>/C'
   *  TriggerPort: '<S13>/Trigger'
   */
  /* UnitDelay: '<S2>/Unit Delay4' incorporates:
   *  UnitDelay: '<S2>/Unit Delay2'
   */
  if (Subsystem_DW.UnitDelay4_DSTATE) {
    Subsystem_DW.DFlipFlop_MODE_i = true;
    if (Subsystem_DW.UnitDelay2_DSTATE &&
        (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_e != POS_ZCSIG)) {
      /* Outport: '<Root>/wing1 valve 2 is open//closed' incorporates:
       *  Inport: '<S13>/D'
       *  Memory generated from: '<S8>/D Flip-Flop'
       */
      Subsystem_Y.wing1valve2isopenclosed =
        Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_a;

      /* Logic: '<S13>/Logic' incorporates:
       *  Outport: '<Root>/wing1 valve 2 is open//closed'
       */
      Subsystem_B.Logic_io = !Subsystem_Y.wing1valve2isopenclosed;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_e = Subsystem_DW.UnitDelay2_DSTATE;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_i) {
      /* Disable for Outport: '<Root>/wing1 valve 2 is open//closed' incorporates:
       *  Outport: '<S13>/Q'
       */
      Subsystem_Y.wing1valve2isopenclosed = false;

      /* Disable for Outport: '<S13>/!Q' */
      Subsystem_B.Logic_io = true;
      Subsystem_DW.DFlipFlop_MODE_i = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_e = Subsystem_DW.UnitDelay2_DSTATE;
  }

  /* End of UnitDelay: '<S2>/Unit Delay4' */
  /* End of Outputs for SubSystem: '<S8>/D Flip-Flop' */

  /* S-Function (sdspbiquad): '<S3>/Filter' incorporates:
   *  Inport: '<Root>/wing2 position'
   */
  Subsystem_DW.Filter_TEMP_STATES_e[0] = (0.112120897F *
    Subsystem_U.wing2position - -1.45284545F *
    Subsystem_DW.Filter_FILT_STATES_k[0]) - 0.638106406F *
    Subsystem_DW.Filter_FILT_STATES_k[1];
  Subsystem_DW.Filter_TEMP_STATES_e[1] = (((-0.347667575F *
    Subsystem_DW.Filter_FILT_STATES_k[0] + Subsystem_DW.Filter_TEMP_STATES_e[0])
    + Subsystem_DW.Filter_FILT_STATES_k[1]) * 0.20379667F - -0.59240669F *
    Subsystem_DW.Filter_FILT_STATES_k[2]) - 0.0F *
    Subsystem_DW.Filter_FILT_STATES_k[3];
  rtb_Add = (Subsystem_DW.Filter_TEMP_STATES_e[1] +
             Subsystem_DW.Filter_FILT_STATES_k[2]) + 0.0F *
    Subsystem_DW.Filter_FILT_STATES_k[3];

  /* SampleTimeMath: '<S21>/TSamp'
   *
   * About '<S21>/TSamp':
   *  y = u * K where K = 1 / ( w * Ts )
   */
  Filter = rtb_Add * 100.0F;

  /* Sum: '<S3>/Add' incorporates:
   *  Gain: '<S3>/Gain'
   *  Inport: '<Root>/wing2 position command'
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
  rtb_Add = (Subsystem_U.wing2positioncommand - rtb_Add) - (Filter -
    Subsystem_DW.UD_DSTATE_a) * 0.025F;

  /* RelationalOperator: '<S15>/Compare' incorporates:
   *  Constant: '<S15>/Constant'
   */
  rtb_LogicalOperator4 = (rtb_Add > 0.5F);

  /* Logic: '<S3>/Logical Operator2' */
  rtb_LogicalOperator2_d = !rtb_LogicalOperator4;

  /* Outputs for Enabled and Triggered SubSystem: '<S18>/D Flip-Flop' incorporates:
   *  EnablePort: '<S23>/C'
   *  TriggerPort: '<S23>/Trigger'
   */
  /* UnitDelay: '<S3>/Unit Delay3' */
  if (Subsystem_DW.UnitDelay3_DSTATE_f) {
    Subsystem_DW.DFlipFlop_MODE_o = true;
    if (rtb_LogicalOperator2_d && (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_i !=
         POS_ZCSIG)) {
      /* Outport: '<Root>/wing2 valve 1 close cmd' incorporates:
       *  Inport: '<S23>/D'
       *  Memory generated from: '<S18>/D Flip-Flop'
       */
      Subsystem_Y.wing2valve1closecmd = Subsystem_Y.wing2valve1isopenclosed;

      /* Logic: '<S23>/Logic' incorporates:
       *  Outport: '<Root>/wing2 valve 1 close cmd'
       */
      Subsystem_B.Logic_f = !Subsystem_Y.wing2valve1closecmd;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_i = rtb_LogicalOperator2_d;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_o) {
      /* Disable for Outport: '<Root>/wing2 valve 1 close cmd' incorporates:
       *  Outport: '<S23>/Q'
       */
      Subsystem_Y.wing2valve1closecmd = false;

      /* Disable for Outport: '<S23>/!Q' */
      Subsystem_B.Logic_f = true;
      Subsystem_DW.DFlipFlop_MODE_o = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_i = rtb_LogicalOperator2_d;
  }

  /* End of UnitDelay: '<S3>/Unit Delay3' */
  /* End of Outputs for SubSystem: '<S18>/D Flip-Flop' */

  /* Outputs for Enabled and Triggered SubSystem: '<S17>/D Flip-Flop' incorporates:
   *  EnablePort: '<S22>/C'
   *  TriggerPort: '<S22>/Trigger'
   */
  /* UnitDelay: '<S3>/Unit Delay1' incorporates:
   *  UnitDelay: '<S3>/Unit Delay'
   */
  if (Subsystem_DW.UnitDelay1_DSTATE_a) {
    Subsystem_DW.DFlipFlop_MODE_b = true;
    if (Subsystem_DW.UnitDelay_DSTATE_f &&
        (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_p != POS_ZCSIG)) {
      /* Outport: '<Root>/wing2 valve 1 is open//closed' incorporates:
       *  Inport: '<S22>/D'
       *  Memory generated from: '<S17>/D Flip-Flop'
       */
      Subsystem_Y.wing2valve1isopenclosed =
        Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_b;

      /* Logic: '<S22>/Logic' incorporates:
       *  Outport: '<Root>/wing2 valve 1 is open//closed'
       */
      Subsystem_B.Logic_b = !Subsystem_Y.wing2valve1isopenclosed;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_p = Subsystem_DW.UnitDelay_DSTATE_f;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_b) {
      /* Disable for Outport: '<Root>/wing2 valve 1 is open//closed' incorporates:
       *  Outport: '<S22>/Q'
       */
      Subsystem_Y.wing2valve1isopenclosed = false;

      /* Disable for Outport: '<S22>/!Q' */
      Subsystem_B.Logic_b = true;
      Subsystem_DW.DFlipFlop_MODE_b = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_p = Subsystem_DW.UnitDelay_DSTATE_f;
  }

  /* End of UnitDelay: '<S3>/Unit Delay1' */
  /* End of Outputs for SubSystem: '<S17>/D Flip-Flop' */

  /* RelationalOperator: '<S16>/Compare' incorporates:
   *  Constant: '<S16>/Constant'
   */
  rtb_LogicalOperator2_d = (rtb_Add < -0.5F);

  /* Logic: '<S3>/Logical Operator4' */
  rtb_LogicalOperator4_o = !rtb_LogicalOperator2_d;

  /* Outputs for Enabled and Triggered SubSystem: '<S20>/D Flip-Flop' incorporates:
   *  EnablePort: '<S25>/C'
   *  TriggerPort: '<S25>/Trigger'
   */
  /* UnitDelay: '<S3>/Unit Delay5' */
  if (Subsystem_DW.UnitDelay5_DSTATE_d) {
    Subsystem_DW.DFlipFlop_MODE = true;
    if (rtb_LogicalOperator4_o && (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE !=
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

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE = rtb_LogicalOperator4_o;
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

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE = rtb_LogicalOperator4_o;
  }

  /* End of UnitDelay: '<S3>/Unit Delay5' */
  /* End of Outputs for SubSystem: '<S20>/D Flip-Flop' */

  /* Outputs for Enabled and Triggered SubSystem: '<S19>/D Flip-Flop' incorporates:
   *  EnablePort: '<S24>/C'
   *  TriggerPort: '<S24>/Trigger'
   */
  /* UnitDelay: '<S3>/Unit Delay4' incorporates:
   *  UnitDelay: '<S3>/Unit Delay2'
   */
  if (Subsystem_DW.UnitDelay4_DSTATE_n) {
    Subsystem_DW.DFlipFlop_MODE_g = true;
    if (Subsystem_DW.UnitDelay2_DSTATE_d &&
        (Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_d != POS_ZCSIG)) {
      /* Outport: '<Root>/wing2 valve 2 is open//closed' incorporates:
       *  Inport: '<S24>/D'
       *  Memory generated from: '<S19>/D Flip-Flop'
       */
      Subsystem_Y.wing2valve2isopenclosed =
        Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_k;

      /* Logic: '<S24>/Logic' incorporates:
       *  Outport: '<Root>/wing2 valve 2 is open//closed'
       */
      Subsystem_B.Logic_i = !Subsystem_Y.wing2valve2isopenclosed;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_d = Subsystem_DW.UnitDelay2_DSTATE_d;
  } else {
    if (Subsystem_DW.DFlipFlop_MODE_g) {
      /* Disable for Outport: '<Root>/wing2 valve 2 is open//closed' incorporates:
       *  Outport: '<S24>/Q'
       */
      Subsystem_Y.wing2valve2isopenclosed = false;

      /* Disable for Outport: '<S24>/!Q' */
      Subsystem_B.Logic_i = true;
      Subsystem_DW.DFlipFlop_MODE_g = false;
    }

    Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_d = Subsystem_DW.UnitDelay2_DSTATE_d;
  }

  /* End of UnitDelay: '<S3>/Unit Delay4' */
  /* End of Outputs for SubSystem: '<S19>/D Flip-Flop' */

  /* Update for UnitDelay: '<S10>/UD'
   *
   * Block description for '<S10>/UD':
   *
   *  Store in Global RAM
   */
  Subsystem_DW.UD_DSTATE = rtb_TSamp;

  /* Update for UnitDelay: '<S2>/Unit Delay3' */
  Subsystem_DW.UnitDelay3_DSTATE = Subsystem_B.Logic_h;

  /* Update for Memory generated from: '<S6>/D Flip-Flop' */
  Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_m = Subsystem_B.Logic_n;

  /* Update for UnitDelay: '<S2>/Unit Delay1' */
  Subsystem_DW.UnitDelay1_DSTATE = rtb_Compare;

  /* Update for UnitDelay: '<S2>/Unit Delay' */
  Subsystem_DW.UnitDelay_DSTATE = rtb_Compare;

  /* Update for UnitDelay: '<S2>/Unit Delay5' */
  Subsystem_DW.UnitDelay5_DSTATE = Subsystem_B.Logic_fs;

  /* Update for Memory generated from: '<S8>/D Flip-Flop' */
  Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_a = Subsystem_B.Logic_io;

  /* Update for UnitDelay: '<S2>/Unit Delay4' */
  Subsystem_DW.UnitDelay4_DSTATE = rtb_LogicalOperator2;

  /* Update for UnitDelay: '<S2>/Unit Delay2' */
  Subsystem_DW.UnitDelay2_DSTATE = rtb_LogicalOperator2;

  /* Update for S-Function (sdspbiquad): '<S2>/Filter' */
  Subsystem_DW.Filter_FILT_STATES[1] = Subsystem_DW.Filter_FILT_STATES[0];
  Subsystem_DW.Filter_FILT_STATES[0] = Subsystem_DW.Filter_TEMP_STATES[0];

  /* Update for S-Function (sdspbiquad): '<S3>/Filter' */
  Subsystem_DW.Filter_FILT_STATES_k[1] = Subsystem_DW.Filter_FILT_STATES_k[0];
  Subsystem_DW.Filter_FILT_STATES_k[0] = Subsystem_DW.Filter_TEMP_STATES_e[0];

  /* Update for S-Function (sdspbiquad): '<S2>/Filter' */
  Subsystem_DW.Filter_FILT_STATES[3] = Subsystem_DW.Filter_FILT_STATES[2];
  Subsystem_DW.Filter_FILT_STATES[2] = Subsystem_DW.Filter_TEMP_STATES[1];

  /* Update for S-Function (sdspbiquad): '<S3>/Filter' */
  Subsystem_DW.Filter_FILT_STATES_k[3] = Subsystem_DW.Filter_FILT_STATES_k[2];
  Subsystem_DW.Filter_FILT_STATES_k[2] = Subsystem_DW.Filter_TEMP_STATES_e[1];

  /* Update for UnitDelay: '<S21>/UD'
   *
   * Block description for '<S21>/UD':
   *
   *  Store in Global RAM
   */
  Subsystem_DW.UD_DSTATE_a = Filter;

  /* Update for UnitDelay: '<S3>/Unit Delay3' */
  Subsystem_DW.UnitDelay3_DSTATE_f = Subsystem_B.Logic_f;

  /* Update for Memory generated from: '<S17>/D Flip-Flop' */
  Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_b = Subsystem_B.Logic_b;

  /* Update for UnitDelay: '<S3>/Unit Delay1' */
  Subsystem_DW.UnitDelay1_DSTATE_a = rtb_LogicalOperator4;

  /* Update for UnitDelay: '<S3>/Unit Delay' */
  Subsystem_DW.UnitDelay_DSTATE_f = rtb_LogicalOperator4;

  /* Update for UnitDelay: '<S3>/Unit Delay5' */
  Subsystem_DW.UnitDelay5_DSTATE_d = Subsystem_B.Logic;

  /* Update for Memory generated from: '<S19>/D Flip-Flop' */
  Subsystem_DW.TmpLatchAtDFlipFlopInport1_Pr_k = Subsystem_B.Logic_i;

  /* Update for UnitDelay: '<S3>/Unit Delay4' */
  Subsystem_DW.UnitDelay4_DSTATE_n = rtb_LogicalOperator2_d;

  /* Update for UnitDelay: '<S3>/Unit Delay2' */
  Subsystem_DW.UnitDelay2_DSTATE_d = rtb_LogicalOperator2_d;

  /* Outport: '<Root>/wing1 valve 1 open cmd' incorporates:
   *  Logic: '<S2>/Logical Operator1'
   */
  Subsystem_Y.wing1valve1opencmd = (rtb_Compare && Subsystem_B.Logic_n);

  /* Outport: '<Root>/wing1 valve 2 open cmd' incorporates:
   *  Logic: '<S2>/Logical Operator3'
   */
  Subsystem_Y.wing1valve2opencmd = (rtb_LogicalOperator2 && Subsystem_B.Logic_io);

  /* Outport: '<Root>/wing2 valve 1 open cmd' incorporates:
   *  Logic: '<S3>/Logical Operator1'
   */
  Subsystem_Y.wing2valve1opencmd = (rtb_LogicalOperator4 && Subsystem_B.Logic_b);

  /* Outport: '<Root>/wing2 valve 2 open cmd' incorporates:
   *  Logic: '<S3>/Logical Operator3'
   */
  Subsystem_Y.wing2valve2opencmd = (rtb_LogicalOperator2_d &&
    Subsystem_B.Logic_i);

  /* End of Outputs for SubSystem: '<Root>/Subsystem' */
}

/* Model initialize function */
void Subsystem_initialize(void)
{
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_l = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_h = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_e = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_k = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_p = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_i = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE_d = POS_ZCSIG;
  Subsystem_PrevZCX.DFlipFlop_Trig_ZCE = POS_ZCSIG;

  /* SystemInitialize for Atomic SubSystem: '<Root>/Subsystem' */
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
  Subsystem_B.Logic_fs = true;

  /* End of SystemInitialize for SubSystem: '<S9>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S8>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S13>/!Q' */
  Subsystem_B.Logic_io = true;

  /* End of SystemInitialize for SubSystem: '<S8>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S18>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S23>/!Q' */
  Subsystem_B.Logic_f = true;

  /* End of SystemInitialize for SubSystem: '<S18>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S17>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S22>/!Q' */
  Subsystem_B.Logic_b = true;

  /* End of SystemInitialize for SubSystem: '<S17>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S20>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S25>/!Q' */
  Subsystem_B.Logic = true;

  /* End of SystemInitialize for SubSystem: '<S20>/D Flip-Flop' */

  /* SystemInitialize for Enabled and Triggered SubSystem: '<S19>/D Flip-Flop' */
  /* SystemInitialize for Outport: '<S24>/!Q' */
  Subsystem_B.Logic_i = true;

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
