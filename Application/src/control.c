/*
 * control.c
 *
 *  Created on: May 3, 2025
 *      Author: R. Bailey
 */


#include "../../Shared/control.h"

#include "SEGGER_SYSVIEW.h"

//will need swapped for height at some point
#include "height.h"

Sys_StateTypeDef currentCommand = SUSP_MAINTAIN;
Sys_StateTypeDef frontAxleState = SUSP_MAINTAIN;
Sys_StateTypeDef rearAxleState = SUSP_MAINTAIN;

#include "task.h"
#include "valves.h"
#include "controller.h"
#include "Estimator.h"
#include "rtwtypes.h"
#include "zero_crossing_types.h"
#include "ADC.h"
#include "CAN1.h"
#include "ConfigSettings.h"

QueueHandle_t xQueue1;
bool isHighSetting = true;

#define DEADBAND	0.5
uint8_t currentTruckSpeed =0;
float desiredHeight3 = 0.00;
float desiredHeight2 = 0.00;
float desiredHeight1 = 0.0;
//volatile float Height1;
//volatile float Height2;
uint8_t tm[8];

uint8_t 	LiftAxel1Valve2OpenCounter,LiftAxel2Valve2OpenCounter,LiftAxel3Valve2OpenCounter;

void openBleedValve(axle_ConTypeDef axle);
void closeBleedValve(axle_ConTypeDef axle);
void openFillValve(axle_ConTypeDef axle);
void closeFillValve(axle_ConTypeDef axle);

extern struct discreteInputStates inputStates;

uint8_t* getTm(void)
{
	tm[0]= (uint8_t)(getHeight1()*2);
	tm[1] = (uint8_t)(desiredHeight1*2);
//	tm[2] = (uint8_t)(Subsystem_Y.filteredwing1*2);

	tm[3] = (uint8_t)(getHeight2()*2);
	tm[4] = (uint8_t)(desiredHeight2*2);
//	tm[5] = (uint8_t)(Subsystem_Y.filteredwing2*2);

//	tm[6] = Subsystem_Y.wing1valve1isopenclosed + Subsystem_Y.wing1valve1opencmd*2 + Subsystem_Y.wing1valve1closecmd*4;
//	tm[6] = tm[6] + Subsystem_Y.wing1valve2isopenclosed*16 + Subsystem_Y.wing1valve2opencmd*32 + Subsystem_Y.wing1valve2closecmd*64;
//	tm[7]= Subsystem_Y.wing2valve1isopenclosed+ Subsystem_Y.wing2valve1opencmd*2 + Subsystem_Y.wing2valve1closecmd*4;
//	tm[7]= tm[7] + Subsystem_Y.wing2valve2isopenclosed*16 + Subsystem_Y.wing2valve2opencmd*32 + Subsystem_Y.wing2valve2closecmd*64;

	return tm;


}

uint8_t* getTm_elacm(void)
{
	tm[0]=(uint8_t) ((255.0/145.038)*controller_U.pressure1command);
	tm[1] = (uint8_t) ((255.0/145.038)*Estimator_U.estimatedpressurein[0]);
	tm[2] = (uint8_t) ((255.0/145.038)*Estimator_U.measuredpressurein[0]);

	tm[3]=(uint8_t) ((255.0/145.038)*controller_U.pressure2command);
	tm[4] = (uint8_t) ((255.0/145.038)*Estimator_U.estimatedpressurein[1]);
	tm[5] = (uint8_t) ((255.0/145.038)*Estimator_U.measuredpressurein[1]);

//	tm[6] = Subsystem_Y.wing1valve1isopenclosed + Subsystem_Y.wing1valve1opencmd*2 + Subsystem_Y.wing1valve1closecmd*4;
//	tm[6] = tm[6] + Subsystem_Y.wing1valve2isopenclosed*16 + Subsystem_Y.wing1valve2opencmd*32 + Subsystem_Y.wing1valve2closecmd*64;
//	tm[7]= Subsystem_Y.wing2valve1isopenclosed+ Subsystem_Y.wing2valve1opencmd*2 + Subsystem_Y.wing2valve1closecmd*4;
//	tm[7]= tm[7] + Subsystem_Y.wing2valve2isopenclosed*16 + Subsystem_Y.wing2valve2opencmd*32 + Subsystem_Y.wing2valve2closecmd*64;

	return tm;


}


void stateControl(void *parameters)
{
	boolean_T wing1valve1closecmdLast = false;
	boolean_T wing1valve2closecmdLast = false;
	boolean_T wing2valve1closecmdLast = false;
	boolean_T wing2valve2closecmdLast = false;
	boolean_T wing3valve1closecmdLast = false;
	boolean_T wing3valve2closecmdLast = false;

	boolean_T wing1valve1opencmdLast = false;
	boolean_T wing1valve2opencmdLast = false;
	boolean_T wing2valve1opencmdLast = false;
	boolean_T wing2valve2opencmdLast = false;
	boolean_T wing3valve1opencmdLast = false;
	boolean_T wing3valve2opencmdLast = false;


	xQueue1 = ( QueueHandle_t) parameters;
	//closeDumpValve();

	Estimator_initialize();
	/* Initialize model */
	controller_initialize();

//	closeDumpValve();
//	closeFillValve(AXLE_1);
//	closeBleedValve(AXLE_1);
//	closeFillValve(AXLE_2);
//	closeBleedValve(AXLE_2);
//	closeFillValve(AXLE_3);
//	closeBleedValve(AXLE_3);

	LiftAxel1Valve2OpenCounter=0;
	LiftAxel2Valve2OpenCounter=0;
	LiftAxel3Valve2OpenCounter=0;


	for( ;; )
	{

		/* External inputs (root inport signals with default storage)
		typedef struct {
		  real32_T pressure1command;           /* '<Root>/pressure1 command'
		  real32_T pressure2command;           /* '<Root>/pressure2 command'
		  real32_T pressure3command;           /* '<Root>/pressure3 command'
		  real32_T estimatorgain1[3];          /* '<Root>/estimator gain1'
		  real32_T estimatorerror[3];          /* '<Root>/estimator error'
		} ExtU_controller_T;
		extern ExtU_controller_T controller_U;
		*/


//
// added code for pareto taken from can 1 for elam
//
		Estimator_U.valve1isopenclosedsignal1 = controller_Y.liftaxel1valve1isopenclosed;
		Estimator_U.valve1isopenclosedsignal2 = controller_Y.liftaxel2valve1isopenclosed;
		Estimator_U.valve1isopenclosedsignal3 = controller_Y.liftaxel3valve1isopenclosed;

		Estimator_U.measuredpressurein[0] =  ((float)analogValues.INPUT1_ADC0);
		Estimator_U.measuredpressurein[1] =  ((float)analogValues.INPUT2_ADC0);
		Estimator_U.measuredpressurein[2] =  0.0;

		Estimator_U.estimatedpressurein[0] =  controller_Y.estimatedpressure1[0];
		Estimator_U.estimatedpressurein[1] =  controller_Y.estimatedpressure1[1];
		Estimator_U.estimatedpressurein[2] =  controller_Y.estimatedpressure1[2];



//		PressureMeasurementMessageCounter = 0;
//		PressureMeasurementMessageFault=0;
//		PressureStatusMessageNotReceivedcleardtc();

		Estimator_step();
//
// existing code
//
		controller_U.estimatorgain1[0] =  Estimator_Y.gainout1[0];
		controller_U.estimatorgain1[1] =  Estimator_Y.gainout1[1];
		controller_U.estimatorgain1[2] =  Estimator_Y.gainout1[2];

		controller_U.estimatorerror[0] =  Estimator_Y.estimatedpressureerror[0];
		controller_U.estimatorerror[1] =  Estimator_Y.estimatedpressureerror[1];
		controller_U.estimatorerror[2] =  Estimator_Y.estimatedpressureerror[2];

		if (inputStates.input_3 == LOW)
		{
			controller_U.pressure1command = (float)(20*4096/200);
			controller_U.pressure2command = (float)(20*4096/200);
			controller_U.pressure3command = (float)(20*4096/200);
		} else {
			controller_U.pressure1command = (float)(70*4096/200);
			controller_U.pressure2command = (float)(70*4096/200);
			controller_U.pressure3command = (float)(70*4096/200);
		}

//		controller_U.pressure1command = LiftAxel1PressureCmd;
//		controller_U.pressure2command = LiftAxel2PressureCmd;
//		controller_U.pressure3command = LiftAxel3PressureCmd;

		controller_step();


		if (backdoor==0)
		{
			if ((controller_Y.liftaxel1valve2isopenclosed) && (LiftAxel1Valve2OpenCounter < 200))
			{
				LiftAxel1Valve2OpenCounter++;
			} else
			{
				LiftAxel1Valve2OpenCounter=0;
			}

			if ((controller_Y.liftaxel2valve2isopenclosed) && (LiftAxel2Valve2OpenCounter < 200))
			{
				LiftAxel2Valve2OpenCounter++;
			} else
			{
				LiftAxel2Valve2OpenCounter=0;
			}

			if ((controller_Y.liftaxel3valve2isopenclosed) && (LiftAxel3Valve2OpenCounter < 200))
			{
				LiftAxel3Valve2OpenCounter++;
			} else
			{
				LiftAxel3Valve2OpenCounter=0;
			}

		}


		if (LiftAxel1Cmd == TakeNoAction || LiftAxel1Cmd ==Reserved ||
				LiftAxel1PressureCmd == Error || LiftAxel1PressureCmd == NotAvailable ||
				PressureMeasurementMessageFault == 1)
		{
			if ( wing1valve1closecmdLast == false) closeFillValve(AXLE_1);
			controller_Y.liftaxel1valve1closecmd = true;

			if ( wing1valve2closecmdLast == false) closeBleedValve(AXLE_1);
			controller_Y.liftaxel1valve2closecmd = true;

		} else {
			//This is for "filling" to INCREASE  the sensor value
			if (controller_Y.liftaxel1valve1opencmd == true && wing1valve1opencmdLast == false)
			{
				openFillValve(AXLE_1);
				closeBleedValve(AXLE_1);
			}

			if (controller_Y.liftaxel1valve1closecmd == true && wing1valve1closecmdLast == false)
			{
				closeFillValve(AXLE_1);
			}

			if ((controller_Y.liftaxel1valve2opencmd == true && wing1valve2opencmdLast == false) ||
					LiftAxel1Valve2OpenCounter == 200)
			{
				openBleedValve(AXLE_1);
				closeFillValve(AXLE_1);
			}
			if (controller_Y.liftaxel1valve2closecmd == true && wing1valve2closecmdLast == false)
			{
				closeBleedValve(AXLE_1);
			}

		}

		if (LiftAxel2Cmd == TakeNoAction || LiftAxel2Cmd ==Reserved ||
				LiftAxel2PressureCmd == Error || LiftAxel2PressureCmd == NotAvailable||
				PressureMeasurementMessageFault == 1)
		{
			if ( wing2valve1closecmdLast == false) closeFillValve(AXLE_2);
			controller_Y.liftaxel2valve1closecmd = true;

			if ( wing2valve2closecmdLast == false) closeBleedValve(AXLE_2);
			controller_Y.liftaxel2valve2closecmd = true;

		} else {
			//This is for "Filling" to INCREASE the sensor value
			if (controller_Y.liftaxel2valve1opencmd == true && wing2valve1opencmdLast ==false)
			{
				openFillValve(AXLE_2);
				closeBleedValve(AXLE_2);
			}
			if (controller_Y.liftaxel2valve1closecmd == true && wing2valve1closecmdLast ==false)
			{
				closeFillValve(AXLE_2);
			}
			if ((controller_Y.liftaxel2valve2opencmd == true && wing2valve2opencmdLast == false) ||
					LiftAxel2Valve2OpenCounter == 200)
			{
				openBleedValve(AXLE_2);
				closeFillValve(AXLE_2);
			}
			if (controller_Y.liftaxel2valve2closecmd == true && wing2valve2closecmdLast == false)
			{
				closeBleedValve(AXLE_2);
			}
		}


		if (LiftAxel3Cmd == TakeNoAction || LiftAxel3Cmd ==Reserved ||
				LiftAxel3PressureCmd == Error || LiftAxel3PressureCmd == NotAvailable||
				PressureMeasurementMessageFault == 1)
		{
			if ( wing3valve1closecmdLast == false) closeFillValve(AXLE_3);
			controller_Y.liftaxel3valve1closecmd = true;

			if ( wing3valve2closecmdLast == false) closeBleedValve(AXLE_3);
			controller_Y.liftaxel3valve2closecmd = true;

		} else {
			//This is for "Filling" to INCREASE the sensor value
			if (controller_Y.liftaxel3valve1opencmd == true && wing3valve1opencmdLast ==false)
			{
				openFillValve(AXLE_3);
				closeBleedValve(AXLE_3);
			}
			if (controller_Y.liftaxel3valve1closecmd == true && wing3valve1closecmdLast ==false)
			{
				closeFillValve(AXLE_3);
			}
			if ((controller_Y.liftaxel3valve2opencmd == true && wing3valve2opencmdLast == false) ||
					LiftAxel3Valve2OpenCounter == 200)
			{
				openBleedValve(AXLE_3);
				closeFillValve(AXLE_3);
			}
			if (controller_Y.liftaxel3valve2closecmd == true && wing3valve2closecmdLast == false)
			{
				closeBleedValve(AXLE_3);
			}
		}


		wing1valve1closecmdLast=controller_Y.liftaxel1valve1closecmd;
		wing1valve2closecmdLast=controller_Y.liftaxel1valve2closecmd;
		wing2valve1closecmdLast=controller_Y.liftaxel2valve1closecmd;
		wing2valve2closecmdLast=controller_Y.liftaxel2valve2closecmd;
		wing3valve1closecmdLast=controller_Y.liftaxel3valve1closecmd;
		wing3valve2closecmdLast=controller_Y.liftaxel3valve2closecmd;

		wing1valve1opencmdLast = controller_Y.liftaxel1valve1opencmd;
		wing1valve2opencmdLast = controller_Y.liftaxel1valve2opencmd;
		wing2valve1opencmdLast = controller_Y.liftaxel2valve1opencmd;
		wing2valve2opencmdLast = controller_Y.liftaxel2valve2opencmd;
		wing3valve1opencmdLast = controller_Y.liftaxel3valve1opencmd;
		wing3valve2opencmdLast = controller_Y.liftaxel3valve2opencmd;
		vTaskDelay(5);

	}

}

void openBleedValve(axle_ConTypeDef axle)
{
	valveStartParam valveMessage;
	if (axle == AXLE_1)
	{
		valveMessage.Valve = VALVE1; //this matchs the base
	}
	if (axle == AXLE_2)
	{
		valveMessage.Valve = VALVE3; //this matchs the base
	}
	if (axle == AXLE_3)
	{
		valveMessage.Valve = VALVE5; //this matchs the base
	}
	valveMessage.ValveDir = VALVE_CLOSED;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	UBaseType_t sent = xQueueSend( xQueue1, &valveMessage, 0 );	// valve states are different so send the command to valves.c

}

void closeBleedValve(axle_ConTypeDef axle)
{
	valveStartParam valveMessage;
	if (axle == AXLE_1)
		{
			valveMessage.Valve = VALVE1; //this matchs the base
		}
	if (axle == AXLE_2)
		{
			valveMessage.Valve = VALVE3; //this matchs the base
		}
	if (axle == AXLE_3)
		{
			valveMessage.Valve = VALVE5; //this matchs the base
		}
	valveMessage.ValveDir = VALVE_OPEN;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	UBaseType_t sent = xQueueSend( xQueue1, &valveMessage, 0 );	// valve states are different so send the command to valves.c

}

void openFillValve(axle_ConTypeDef axle)
{
	valveStartParam valveMessage;
	if (axle == AXLE_1)
		{
			valveMessage.Valve = VALVE2; //this matchs the base
		}
	if (axle == AXLE_2)
		{
			valveMessage.Valve = VALVE4; //this matchs the base
		}
	if (axle == AXLE_3)
		{
			valveMessage.Valve = VALVE6; //this matchs the base
		}
	valveMessage.ValveDir = VALVE_OPEN;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	UBaseType_t sent = xQueueSend( xQueue1, &valveMessage, 0 );	// valve states are different so send the command to valves.c

}
void closeFillValve(axle_ConTypeDef axle)
{
	valveStartParam valveMessage;
	if (axle == AXLE_1)
		{
			valveMessage.Valve = VALVE2; //this matchs the base
		}

	if (axle == AXLE_2)
		{
			valveMessage.Valve = VALVE4; //this matchs the base
		}
	if (axle == AXLE_3)
		{
			valveMessage.Valve = VALVE6; //this matchs the base
		}
	valveMessage.ValveDir = VALVE_CLOSED;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	UBaseType_t sent = xQueueSend( xQueue1, &valveMessage, 0 );	// valve states are different so send the command to valves.c

}
void closeDumpValve(void)
{
	valveStartParam valveMessage;

	valveMessage.Valve = VALVE6; //this matchs the base


	valveMessage.ValveDir = VALVE_CLOSED;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	UBaseType_t sent = xQueueSend( xQueue1, &valveMessage, 0 );	// valve states are different so send the command to valves.c

}
void openDumpValve(void)
{
	valveStartParam valveMessage;

	valveMessage.Valve = VALVE6; //this matchs the base

	valveMessage.ValveDir = VALVE_OPEN;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	UBaseType_t sent = xQueueSend( xQueue1, &valveMessage, 0 );	// valve states are different so send the command to valves.c

}


void setDesiredHeight(float Height1, float Height2, float Height3)
{
	desiredHeight3 = Height3;
	desiredHeight2 = Height2;
	desiredHeight1 = Height1;
}
Sys_StateTypeDef getAxle1State(void)
{ return frontAxleState;}
Sys_StateTypeDef getAxle2State(void)
{ return rearAxleState;}

float Wing2CurrentAngle(void)
{
	return getHeight2();
}
float Wing1CurrentAngle(void)
{

	return getHeight1();
}


