/*
 * File: controller.h
 *
 * Code generated for Simulink model 'controller'.
 *
 * Model version                  : 1.56
 * Simulink Coder version         : 9.3 (R2020a) 18-Nov-2019
 * C/C++ source code generated on : Tue Jun  1 17:29:31 2021
 *
 * Target selection: ert.tlc
 * Embedded hardware selection: ARM Compatible->ARM 7
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#ifndef RTW_HEADER_controller_h_
#define RTW_HEADER_controller_h_
#ifndef controller_COMMON_INCLUDES_
# define controller_COMMON_INCLUDES_
#include "rtwtypes.h"
#endif                                 /* controller_COMMON_INCLUDES_ */

#include "controller_types.h"

/* Macros for accessing real-time model data structure */
#ifndef rtmGetErrorStatus
# define rtmGetErrorStatus(rtm)        ((rtm)->errorStatus)
#endif

#ifndef rtmSetErrorStatus
# define rtmSetErrorStatus(rtm, val)   ((rtm)->errorStatus = (val))
#endif

/* Block states (default storage) for system '<Root>' */
typedef struct {
  real32_T DiscreteTimeIntegrator_DSTATE[3];/* '<S3>/Discrete-Time Integrator' */
  real32_T UnitDelay1_DSTATE[3];       /* '<S3>/Unit Delay1' */
  real32_T UnitDelay_DSTATE[3];        /* '<S3>/Unit Delay' */
  uint8_T Output_DSTATE;               /* '<S2>/Output' */
  boolean_T UnitDelay1_DSTATE_g;       /* '<S6>/Unit Delay1' */
  boolean_T UnitDelay3_DSTATE;         /* '<S6>/Unit Delay3' */
  boolean_T UnitDelay2_DSTATE;         /* '<S6>/Unit Delay2' */
  boolean_T UnitDelay5_DSTATE;         /* '<S6>/Unit Delay5' */
  boolean_T UnitDelay1_DSTATE_d;       /* '<S5>/Unit Delay1' */
  boolean_T UnitDelay3_DSTATE_h;       /* '<S5>/Unit Delay3' */
  boolean_T UnitDelay2_DSTATE_i;       /* '<S5>/Unit Delay2' */
  boolean_T UnitDelay5_DSTATE_d;       /* '<S5>/Unit Delay5' */
  boolean_T UnitDelay1_DSTATE_gn;      /* '<S4>/Unit Delay1' */
  boolean_T UnitDelay3_DSTATE_p;       /* '<S4>/Unit Delay3' */
  boolean_T UnitDelay2_DSTATE_a;       /* '<S4>/Unit Delay2' */
  boolean_T UnitDelay5_DSTATE_e;       /* '<S4>/Unit Delay5' */
} DW_controller_T;

/* Invariant block signals (default storage) */
typedef struct {
  const real32_T Gain;                 /* '<S6>/Gain' */
  const real32_T Gain_o;               /* '<S5>/Gain' */
  const real32_T Gain_m;               /* '<S4>/Gain' */
} ConstB_controller_T;

/* External inputs (root inport signals with default storage) */
typedef struct {
  real32_T pressure1command;           /* '<Root>/pressure1 command' */
  real32_T pressure2command;           /* '<Root>/pressure2 command' */
  real32_T pressure3command;           /* '<Root>/pressure3 command' */
  real32_T estimatorgain1[3];          /* '<Root>/estimator gain1' */
  real32_T estimatorerror[3];          /* '<Root>/estimator error' */
} ExtU_controller_T;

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
  boolean_T liftaxel3valve1opencmd;    /* '<Root>/liftaxel3 valve 1 open cmd' */
  boolean_T liftaxel3valve1isopenclosed;
                                /* '<Root>/liftaxel3 valve 1 is open//closed' */
  boolean_T liftaxel3valve1closecmd;  /* '<Root>/liftaxel3 valve 1 close cmd' */
  boolean_T liftaxel3valve2opencmd;    /* '<Root>/liftaxel3 valve 2 open cmd' */
  boolean_T liftaxel3valve2isopenclosed;
                                /* '<Root>/liftaxel3 valve 2 is open//closed' */
  boolean_T liftaxel3valve2closecmd;  /* '<Root>/liftaxel3 valve 2 close cmd' */
  real32_T filteredliftaxel3;          /* '<Root>/filteredliftaxel3' */
  real32_T estimatedpressure1[3];      /* '<Root>/estimated pressure1' */
} ExtY_controller_T;

/* Real-time Model Data Structure */
struct tag_RTM_controller_T {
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
extern DW_controller_T controller_DW;

/* External inputs (root inport signals with default storage) */
extern ExtU_controller_T controller_U;

/* External outputs (root outports fed by signals with default storage) */
extern ExtY_controller_T controller_Y;
extern const ConstB_controller_T controller_ConstB;/* constant block i/o */

/* Model entry point functions */
extern void controller_initialize(void);
extern void controller_step(void);
extern void controller_terminate(void);

/* Real-time Model object */
extern RT_MODEL_controller_T *const controller_M;

/*-
 * These blocks were eliminated from the model due to optimizations:
 *
 * Block '<S2>/Data Type Propagation' : Unused code path elimination
 * Block '<S7>/FixPt Data Type Duplicate' : Unused code path elimination
 * Block '<S8>/FixPt Data Type Duplicate1' : Unused code path elimination
 * Block '<S1>/Scope' : Unused code path elimination
 * Block '<S4>/Display1' : Unused code path elimination
 * Block '<S4>/Display3' : Unused code path elimination
 * Block '<S4>/Display4' : Unused code path elimination
 * Block '<S4>/Scope' : Unused code path elimination
 * Block '<S4>/Scope3' : Unused code path elimination
 * Block '<S4>/Scope6' : Unused code path elimination
 * Block '<S5>/Abs' : Unused code path elimination
 * Block '<S5>/Display1' : Unused code path elimination
 * Block '<S5>/Scope' : Unused code path elimination
 * Block '<S5>/Scope3' : Unused code path elimination
 * Block '<S5>/Scope6' : Unused code path elimination
 * Block '<S6>/Display1' : Unused code path elimination
 * Block '<S6>/Scope' : Unused code path elimination
 * Block '<S6>/Scope3' : Unused code path elimination
 * Block '<S6>/Scope6' : Unused code path elimination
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
 * hilite_system('elacm4/controller')    - opens subsystem elacm4/controller
 * hilite_system('elacm4/controller/Kp') - opens and selects block Kp
 *
 * Here is the system hierarchy for this model
 *
 * '<Root>' : 'elacm4'
 * '<S1>'   : 'elacm4/controller'
 * '<S2>'   : 'elacm4/controller/Counter Limited'
 * '<S3>'   : 'elacm4/controller/Subsystem'
 * '<S4>'   : 'elacm4/controller/Switch Case Action Subsystem'
 * '<S5>'   : 'elacm4/controller/Switch Case Action Subsystem1'
 * '<S6>'   : 'elacm4/controller/Switch Case Action Subsystem2'
 * '<S7>'   : 'elacm4/controller/Counter Limited/Increment Real World'
 * '<S8>'   : 'elacm4/controller/Counter Limited/Wrap To Zero'
 * '<S9>'   : 'elacm4/controller/Switch Case Action Subsystem/Compare To Constant2'
 * '<S10>'  : 'elacm4/controller/Switch Case Action Subsystem1/Compare To Constant2'
 * '<S11>'  : 'elacm4/controller/Switch Case Action Subsystem2/Compare To Constant2'
 */
#endif                                 /* RTW_HEADER_controller_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
