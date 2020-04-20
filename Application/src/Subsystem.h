/*
 * File: Subsystem.h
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
  boolean_T Logic_j;                   /* '<S24>/Logic' */
  boolean_T Logic_b;                   /* '<S23>/Logic' */
  boolean_T Logic_p;                   /* '<S22>/Logic' */
  boolean_T Logic_f;                   /* '<S14>/Logic' */
  boolean_T Logic_i;                   /* '<S13>/Logic' */
  boolean_T Logic_h;                   /* '<S12>/Logic' */
  boolean_T Logic_n;                   /* '<S11>/Logic' */
} B_Subsystem_T;

/* Block states (default storage) for system '<Root>' */
typedef struct {
  dsp_simulink_MovingAverage_Su_T obj; /* '<S2>/Moving Average' */
  g_dsp_private_SlidingWindowAv_T gobj_1;/* '<S2>/Moving Average' */
  g_dsp_private_SlidingWindowAv_T gobj_2;/* '<S2>/Moving Average' */
  real32_T UD_DSTATE;                  /* '<S21>/UD' */
  real32_T UD_DSTATE_g;                /* '<S10>/UD' */
  boolean_T UnitDelay3_DSTATE;         /* '<S3>/Unit Delay3' */
  boolean_T UnitDelay1_DSTATE;         /* '<S3>/Unit Delay1' */
  boolean_T UnitDelay5_DSTATE;         /* '<S3>/Unit Delay5' */
  boolean_T UnitDelay2_DSTATE;         /* '<S3>/Unit Delay2' */
  boolean_T UnitDelay3_DSTATE_j;       /* '<S2>/Unit Delay3' */
  boolean_T UnitDelay1_DSTATE_g;       /* '<S2>/Unit Delay1' */
  boolean_T UnitDelay5_DSTATE_j;       /* '<S2>/Unit Delay5' */
  boolean_T UnitDelay2_DSTATE_a;       /* '<S2>/Unit Delay2' */
  boolean_T TmpLatchAtDFlipFlopInport1_Pr_c;/* synthesized block */
  boolean_T TmpLatchAtDFlipFlopInport1_Pr_a;/* synthesized block */
  boolean_T TmpLatchAtDFlipFlopInport1_P_mh;/* synthesized block */
  boolean_T TmpLatchAtDFlipFlopInport1_P_a4;/* synthesized block */
  boolean_T objisempty;                /* '<S2>/Moving Average' */
  boolean_T DFlipFlop_MODE;            /* '<S20>/D Flip-Flop' */
  boolean_T DFlipFlop_MODE_n;          /* '<S19>/D Flip-Flop' */
  boolean_T DFlipFlop_MODE_f;          /* '<S18>/D Flip-Flop' */
  boolean_T DFlipFlop_MODE_m;          /* '<S17>/D Flip-Flop' */
  boolean_T DFlipFlop_MODE_a;          /* '<S9>/D Flip-Flop' */
  boolean_T DFlipFlop_MODE_i;          /* '<S8>/D Flip-Flop' */
  boolean_T DFlipFlop_MODE_mo;         /* '<S7>/D Flip-Flop' */
  boolean_T DFlipFlop_MODE_nq;         /* '<S6>/D Flip-Flop' */
} DW_Subsystem_T;

/* Zero-crossing (trigger) state */
typedef struct {
  ZCSigState DFlipFlop_Trig_ZCE;       /* '<S20>/D Flip-Flop' */
  ZCSigState DFlipFlop_Trig_ZCE_k;     /* '<S19>/D Flip-Flop' */
  ZCSigState DFlipFlop_Trig_ZCE_o;     /* '<S18>/D Flip-Flop' */
  ZCSigState DFlipFlop_Trig_ZCE_g;     /* '<S17>/D Flip-Flop' */
  ZCSigState DFlipFlop_Trig_ZCE_kj;    /* '<S9>/D Flip-Flop' */
  ZCSigState DFlipFlop_Trig_ZCE_e;     /* '<S8>/D Flip-Flop' */
  ZCSigState DFlipFlop_Trig_ZCE_h;     /* '<S7>/D Flip-Flop' */
  ZCSigState DFlipFlop_Trig_ZCE_l;     /* '<S6>/D Flip-Flop' */
} PrevZCX_Subsystem_T;

/* External inputs (root inport signals with default storage) */
typedef struct {
  real32_T pressure1command;           /* '<Root>/pressure1 command' */
  real32_T pressure1;                  /* '<Root>/pressure1' */
  real32_T pressure2command;           /* '<Root>/pressure2 command' */
  real32_T pressure2;                  /* '<Root>/pressure2' */
} ExtU_Subsystem_T;

/* External outputs (root outports fed by signals with default storage) */
typedef struct {
  boolean_T liftaxel1valve1opencmd;    /* '<Root>/liftaxel1 valve 1 open cmd' */
  boolean_T liftaxel1valve1isopenclosed;
                                /* '<Root>/liftaxel1 valve 1 is open//closed' */
  boolean_T liftaxel1valve1closecmd;  /* '<Root>/liftaxel1 valve 1 close cmd' */
  boolean_T liftaxel1valve2opencmd;    /* '<Root>/liftaxel1 valve 2 open cmd' */
  boolean_T liftaxel1valve2isopenclosed;
                                /* '<Root>/liftaxel1 valve 2 is open//closed' */
  boolean_T liftaxel1valve2closecmd;  /* '<Root>/liftaxel1 valve 2 close cmd' */
  boolean_T liftaxel2valve1opencmd;    /* '<Root>/liftaxel2 valve 1 open cmd' */
  boolean_T liftaxel2valve1isopenclosed;
                                /* '<Root>/liftaxel2 valve 1 is open//closed' */
  boolean_T liftaxel2valve1closecmd;  /* '<Root>/liftaxel2 valve 1 close cmd' */
  boolean_T liftaxel2valve2opencmd;    /* '<Root>/liftaxel2 valve 2 open cmd' */
  boolean_T liftaxel2valve2isopenclosed;
                                /* '<Root>/liftaxel2 valve 2 is open//closed' */
  boolean_T liftaxel2valve2closecmd;  /* '<Root>/liftaxel2 valve 2 close cmd' */
  real32_T filteredliftaxel1;          /* '<Root>/filteredliftaxel1' */
  real32_T filteredliftaxel2;          /* '<Root>/filteredliftaxel2' */
} ExtY_Subsystem_T;

/* Real-time Model Data Structure */
struct tag_RTM_Subsystem_T {
  const char_T * volatile errorStatus;
};

/* Block signals (default storage) */
extern B_Subsystem_T Subsystem_B;

/* Block states (default storage) */
extern DW_Subsystem_T Subsystem_DW;

/* Zero-crossing (trigger) state */
extern PrevZCX_Subsystem_T Subsystem_PrevZCX;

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
 * hilite_system('elacm/Subsystem')    - opens subsystem elacm/Subsystem
 * hilite_system('elacm/Subsystem/Kp') - opens and selects block Kp
 *
 * Here is the system hierarchy for this model
 *
 * '<Root>' : 'elacm'
 * '<S1>'   : 'elacm/Subsystem'
 * '<S2>'   : 'elacm/Subsystem/liftaxel1'
 * '<S3>'   : 'elacm/Subsystem/liftaxel2'
 * '<S4>'   : 'elacm/Subsystem/liftaxel1/Compare To Constant'
 * '<S5>'   : 'elacm/Subsystem/liftaxel1/Compare To Constant1'
 * '<S6>'   : 'elacm/Subsystem/liftaxel1/D Flip-Flop'
 * '<S7>'   : 'elacm/Subsystem/liftaxel1/D Flip-Flop1'
 * '<S8>'   : 'elacm/Subsystem/liftaxel1/D Flip-Flop2'
 * '<S9>'   : 'elacm/Subsystem/liftaxel1/D Flip-Flop3'
 * '<S10>'  : 'elacm/Subsystem/liftaxel1/Discrete Derivative'
 * '<S11>'  : 'elacm/Subsystem/liftaxel1/D Flip-Flop/D Flip-Flop'
 * '<S12>'  : 'elacm/Subsystem/liftaxel1/D Flip-Flop1/D Flip-Flop'
 * '<S13>'  : 'elacm/Subsystem/liftaxel1/D Flip-Flop2/D Flip-Flop'
 * '<S14>'  : 'elacm/Subsystem/liftaxel1/D Flip-Flop3/D Flip-Flop'
 * '<S15>'  : 'elacm/Subsystem/liftaxel2/Compare To Constant'
 * '<S16>'  : 'elacm/Subsystem/liftaxel2/Compare To Constant1'
 * '<S17>'  : 'elacm/Subsystem/liftaxel2/D Flip-Flop'
 * '<S18>'  : 'elacm/Subsystem/liftaxel2/D Flip-Flop1'
 * '<S19>'  : 'elacm/Subsystem/liftaxel2/D Flip-Flop2'
 * '<S20>'  : 'elacm/Subsystem/liftaxel2/D Flip-Flop3'
 * '<S21>'  : 'elacm/Subsystem/liftaxel2/Discrete Derivative'
 * '<S22>'  : 'elacm/Subsystem/liftaxel2/D Flip-Flop/D Flip-Flop'
 * '<S23>'  : 'elacm/Subsystem/liftaxel2/D Flip-Flop1/D Flip-Flop'
 * '<S24>'  : 'elacm/Subsystem/liftaxel2/D Flip-Flop2/D Flip-Flop'
 * '<S25>'  : 'elacm/Subsystem/liftaxel2/D Flip-Flop3/D Flip-Flop'
 */
#endif                                 /* RTW_HEADER_Subsystem_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
