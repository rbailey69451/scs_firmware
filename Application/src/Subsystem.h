/*
 * Trial License - for use to evaluate programs for possible purchase as
 * an end-user only.
 *
 * File: Subsystem.h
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

#ifndef RTW_HEADER_Subsystem_h_
#define RTW_HEADER_Subsystem_h_
#ifndef Subsystem_COMMON_INCLUDES_
# define Subsystem_COMMON_INCLUDES_
#include "rtwtypes.h"
#include "zero_crossing_types.h"
#endif                                 /* Subsystem_COMMON_INCLUDES_ */

#include "Subsystem_types.h"

/* Macros for accessing real-time model data structure */
#ifndef rtmGetErrorStatus
# define rtmGetErrorStatus(rtm)        ((rtm)->errorStatus)
#endif

#ifndef rtmSetErrorStatus
# define rtmSetErrorStatus(rtm, val)   ((rtm)->errorStatus = (val))
#endif

/* Block signals (default storage) */
typedef struct {
  boolean_T Logic;                     /* '<S25>/Logic' */
  boolean_T Logic_i;                   /* '<S24>/Logic' */
  boolean_T Logic_f;                   /* '<S23>/Logic' */
  boolean_T Logic_b;                   /* '<S22>/Logic' */
  boolean_T Logic_fs;                  /* '<S14>/Logic' */
  boolean_T Logic_io;                  /* '<S13>/Logic' */
  boolean_T Logic_h;                   /* '<S12>/Logic' */
  boolean_T Logic_n;                   /* '<S11>/Logic' */
} B_Subsystem_T;

/* Block states (default storage) for system '<Root>' */
typedef struct {
  real32_T Filter_FILT_STATES[4];      /* '<S2>/Filter' */
  real32_T UD_DSTATE;                  /* '<S10>/UD' */
  real32_T Filter_FILT_STATES_k[4];    /* '<S3>/Filter' */
  real32_T UD_DSTATE_a;                /* '<S21>/UD' */
  real32_T Filter_TEMP_STATES[2];      /* '<S2>/Filter' */
  real32_T Filter_TEMP_STATES_e[2];    /* '<S3>/Filter' */
  boolean_T UnitDelay3_DSTATE;         /* '<S2>/Unit Delay3' */
  boolean_T UnitDelay1_DSTATE;         /* '<S2>/Unit Delay1' */
  boolean_T UnitDelay_DSTATE;          /* '<S2>/Unit Delay' */
  boolean_T UnitDelay5_DSTATE;         /* '<S2>/Unit Delay5' */
  boolean_T UnitDelay4_DSTATE;         /* '<S2>/Unit Delay4' */
  boolean_T UnitDelay2_DSTATE;         /* '<S2>/Unit Delay2' */
  boolean_T UnitDelay3_DSTATE_f;       /* '<S3>/Unit Delay3' */
  boolean_T UnitDelay1_DSTATE_a;       /* '<S3>/Unit Delay1' */
  boolean_T UnitDelay_DSTATE_f;        /* '<S3>/Unit Delay' */
  boolean_T UnitDelay5_DSTATE_d;       /* '<S3>/Unit Delay5' */
  boolean_T UnitDelay4_DSTATE_n;       /* '<S3>/Unit Delay4' */
  boolean_T UnitDelay2_DSTATE_d;       /* '<S3>/Unit Delay2' */
  boolean_T TmpLatchAtDFlipFlopInport1_Pr_m;/* synthesized block */
  boolean_T TmpLatchAtDFlipFlopInport1_Pr_a;/* synthesized block */
  boolean_T TmpLatchAtDFlipFlopInport1_Pr_b;/* synthesized block */
  boolean_T TmpLatchAtDFlipFlopInport1_Pr_k;/* synthesized block */
  boolean_T DFlipFlop_MODE;            /* '<S20>/D Flip-Flop' */
  boolean_T DFlipFlop_MODE_g;          /* '<S19>/D Flip-Flop' */
  boolean_T DFlipFlop_MODE_o;          /* '<S18>/D Flip-Flop' */
  boolean_T DFlipFlop_MODE_b;          /* '<S17>/D Flip-Flop' */
  boolean_T DFlipFlop_MODE_a;          /* '<S9>/D Flip-Flop' */
  boolean_T DFlipFlop_MODE_i;          /* '<S8>/D Flip-Flop' */
  boolean_T DFlipFlop_MODE_m;          /* '<S7>/D Flip-Flop' */
  boolean_T DFlipFlop_MODE_n;          /* '<S6>/D Flip-Flop' */
} DW_Subsystem_T;

/* Zero-crossing (trigger) state */
typedef struct {
  ZCSigState DFlipFlop_Trig_ZCE;       /* '<S20>/D Flip-Flop' */
  ZCSigState DFlipFlop_Trig_ZCE_d;     /* '<S19>/D Flip-Flop' */
  ZCSigState DFlipFlop_Trig_ZCE_i;     /* '<S18>/D Flip-Flop' */
  ZCSigState DFlipFlop_Trig_ZCE_p;     /* '<S17>/D Flip-Flop' */
  ZCSigState DFlipFlop_Trig_ZCE_k;     /* '<S9>/D Flip-Flop' */
  ZCSigState DFlipFlop_Trig_ZCE_e;     /* '<S8>/D Flip-Flop' */
  ZCSigState DFlipFlop_Trig_ZCE_h;     /* '<S7>/D Flip-Flop' */
  ZCSigState DFlipFlop_Trig_ZCE_l;     /* '<S6>/D Flip-Flop' */
} PrevZCX_Subsystem_T;

/* External inputs (root inport signals with default storage) */
typedef struct {
  real32_T wing1positioncommand;       /* '<Root>/wing1 position command' */
  real32_T wing1position;              /* '<Root>/wing1 position' */
  real32_T wing2positioncommand;       /* '<Root>/wing2 position command' */
  real32_T wing2position;              /* '<Root>/wing2 position' */
} ExtU_Subsystem_T;

/* External outputs (root outports fed by signals with default storage) */
typedef struct {
  boolean_T wing1valve1opencmd;        /* '<Root>/wing1 valve 1 open cmd' */
  boolean_T wing1valve1isopenclosed;/* '<Root>/wing1 valve 1 is open//closed' */
  boolean_T wing1valve1closecmd;       /* '<Root>/wing1valve 1 close cmd' */
  boolean_T wing1valve2opencmd;        /* '<Root>/wing1 valve 2 open cmd' */
  boolean_T wing1valve2isopenclosed;/* '<Root>/wing1 valve 2 is open//closed' */
  boolean_T wing1valve2closecmd;       /* '<Root>/wing1 valve 2 close cmd' */
  boolean_T wing2valve1opencmd;        /* '<Root>/wing2 valve 1 open cmd' */
  boolean_T wing2valve1isopenclosed;/* '<Root>/wing2 valve 1 is open//closed' */
  boolean_T wing2valve1closecmd;       /* '<Root>/wing2 valve 1 close cmd' */
  boolean_T wing2valve2opencmd;        /* '<Root>/wing2 valve 2 open cmd' */
  boolean_T wing2valve2isopenclosed;/* '<Root>/wing2 valve 2 is open//closed' */
  boolean_T wing2valve2closecmd;       /* '<Root>/wing2 valve 2 close cmd' */
} ExtY_Subsystem_T;

/* Real-time Model Data Structure */
struct tag_RTM_Subsystem_T {
  const char_T * volatile errorStatus;
};

/* Block signals (default storage) */
extern B_Subsystem_T Subsystem_B;

/* Block states (default storage) */
extern DW_Subsystem_T Subsystem_DW;

/* External inputs (root inport signals with default storage) */
extern ExtU_Subsystem_T Subsystem_U;

/* External outputs (root outports fed by signals with default storage) */
extern ExtY_Subsystem_T Subsystem_Y;

/* Model entry point functions */
extern void Subsystem_initialize(void);
extern void Subsystem_step(void);
extern void Subsystem_terminate(void);

/* Real-time Model object */
extern RT_MODEL_Subsystem_T *const Subsystem_M;

/*-
 * These blocks were eliminated from the model due to optimizations:
 *
 * Block '<S10>/Data Type Duplicate' : Unused code path elimination
 * Block '<S2>/Scope' : Unused code path elimination
 * Block '<S2>/Scope1' : Unused code path elimination
 * Block '<S2>/Scope2' : Unused code path elimination
 * Block '<S2>/Scope3' : Unused code path elimination
 * Block '<S2>/Scope4' : Unused code path elimination
 * Block '<S2>/Scope5' : Unused code path elimination
 * Block '<S2>/Scope6' : Unused code path elimination
 * Block '<S21>/Data Type Duplicate' : Unused code path elimination
 * Block '<S3>/Scope' : Unused code path elimination
 * Block '<S3>/Scope1' : Unused code path elimination
 * Block '<S3>/Scope2' : Unused code path elimination
 * Block '<S3>/Scope3' : Unused code path elimination
 * Block '<S3>/Scope4' : Unused code path elimination
 * Block '<S3>/Scope5' : Unused code path elimination
 * Block '<S3>/Scope6' : Unused code path elimination
 * Block '<S2>/Zero-Order Hold' : Eliminated since input and output rates are identical
 * Block '<S3>/Zero-Order Hold' : Eliminated since input and output rates are identical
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
 * hilite_system('wings/Subsystem')    - opens subsystem wings/Subsystem
 * hilite_system('wings/Subsystem/Kp') - opens and selects block Kp
 *
 * Here is the system hierarchy for this model
 *
 * '<Root>' : 'wings'
 * '<S1>'   : 'wings/Subsystem'
 * '<S2>'   : 'wings/Subsystem/wing1'
 * '<S3>'   : 'wings/Subsystem/wing2'
 * '<S4>'   : 'wings/Subsystem/wing1/Compare To Constant'
 * '<S5>'   : 'wings/Subsystem/wing1/Compare To Constant1'
 * '<S6>'   : 'wings/Subsystem/wing1/D Flip-Flop'
 * '<S7>'   : 'wings/Subsystem/wing1/D Flip-Flop1'
 * '<S8>'   : 'wings/Subsystem/wing1/D Flip-Flop2'
 * '<S9>'   : 'wings/Subsystem/wing1/D Flip-Flop3'
 * '<S10>'  : 'wings/Subsystem/wing1/Discrete Derivative'
 * '<S11>'  : 'wings/Subsystem/wing1/D Flip-Flop/D Flip-Flop'
 * '<S12>'  : 'wings/Subsystem/wing1/D Flip-Flop1/D Flip-Flop'
 * '<S13>'  : 'wings/Subsystem/wing1/D Flip-Flop2/D Flip-Flop'
 * '<S14>'  : 'wings/Subsystem/wing1/D Flip-Flop3/D Flip-Flop'
 * '<S15>'  : 'wings/Subsystem/wing2/Compare To Constant'
 * '<S16>'  : 'wings/Subsystem/wing2/Compare To Constant1'
 * '<S17>'  : 'wings/Subsystem/wing2/D Flip-Flop'
 * '<S18>'  : 'wings/Subsystem/wing2/D Flip-Flop1'
 * '<S19>'  : 'wings/Subsystem/wing2/D Flip-Flop2'
 * '<S20>'  : 'wings/Subsystem/wing2/D Flip-Flop3'
 * '<S21>'  : 'wings/Subsystem/wing2/Discrete Derivative'
 * '<S22>'  : 'wings/Subsystem/wing2/D Flip-Flop/D Flip-Flop'
 * '<S23>'  : 'wings/Subsystem/wing2/D Flip-Flop1/D Flip-Flop'
 * '<S24>'  : 'wings/Subsystem/wing2/D Flip-Flop2/D Flip-Flop'
 * '<S25>'  : 'wings/Subsystem/wing2/D Flip-Flop3/D Flip-Flop'
 */
#endif                                 /* RTW_HEADER_Subsystem_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
