/*
 * control.c
 *
 *  Created on: Nov 20, 2019
 *      Author: ldanzer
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
#include "Subsystem.h"
#include "rtwtypes.h"
#include "zero_crossing_types.h"


QueueHandle_t xQueue1;

#define DEADBAND	0.5
uint8_t currentTruckSpeed =0;
float desiredRearHeight = 66.5;
float desiredFrontHeight = 47;
volatile float frontHeight;
volatile float rearHeight;


void openBleedValve(axle_ConTypeDef axle);
void closeBleedValve(axle_ConTypeDef axle);
void openFillValve(axle_ConTypeDef axle);
void closeFillValve(axle_ConTypeDef axle);



void stateControl(void *parameters)
{

	xQueue1 = ( QueueHandle_t) parameters;
	//closeDumpValve();

	/* Initialize model */
	Subsystem_initialize();


	for( ;; )
	{

		//get the current height from ADC
		frontHeight = getHeight1();
		rearHeight =  getHeight2();
		//frontHeight = getAverageHeight1();
		//rearHeight =  getAverageHeight2();
/*
 External inputs (root inport signals with default storage)
typedef struct {
  real32_T wing1positioncommand;       /* '<Root>/wing1 position command'
  real32_T wing1position;              /* '<Root>/wing1 position'
  real32_T wing2positioncommand;       /* '<Root>/wing2 position command'
  real32_T wing2position;              /* '<Root>/wing2 position'
} ExtU_Subsystem_T;

 /* External inputs (root inport signals with default storage)
extern ExtU_Subsystem_T Subsystem_U;
*/

		Subsystem_U.wing1position = frontHeight;
		Subsystem_U.wing1positioncommand = desiredFrontHeight;

		Subsystem_U.wing2position = rearHeight;
		Subsystem_U.wing2positioncommand = desiredRearHeight;

		Subsystem_step();

/*
		/* External outputs (root outports fed by signals with default storage)
		extern ExtY_Subsystem_T Subsystem_Y;

/* External outputs (root outports fed by signals with default storage)
typedef struct {
  boolean_T wing1valve1opencmd;        /* '<Root>/wing1 valve 1 open cmd'
  boolean_T wing1valve1isopenclosed;/* '<Root>/wing1 valve 1 is open//closed'
  boolean_T wing1valve1closecmd;       /* '<Root>/wing1valve 1 close cmd'
  boolean_T wing1valve2opencmd;        /* '<Root>/wing1 valve 2 open cmd'
  boolean_T wing1valve2isopenclosed;/* '<Root>/wing1 valve 2 is open//closed'
  boolean_T wing1valve2closecmd;       /* '<Root>/wing1 valve 2 close cmd'
  boolean_T wing2valve1opencmd;        /* '<Root>/wing2 valve 1 open cmd'
  boolean_T wing2valve1isopenclosed;/* '<Root>/wing2 valve 1 is open//closed'
  boolean_T wing2valve1closecmd;       /* '<Root>/wing2 valve 1 close cmd'
  boolean_T wing2valve2opencmd;        /* '<Root>/wing2 valve 2 open cmd'
  boolean_T wing2valve2isopenclosed;/* '<Root>/wing2 valve 2 is open//closed'
  boolean_T wing2valve2closecmd;       /* '<Root>/wing2 valve 2 close cmd'
} ExtY_Subsystem_T;

*/

//		if (Subsystem_Y.wing1valve1opencmd == true) openFillValve(FRONT_AXLE);
//		if (Subsystem_Y.wing1valve1closecmd == true) closeFillValve(FRONT_AXLE);

//		if (Subsystem_Y.wing1valve2opencmd == true) openBleedValve(FRONT_AXLE);
//		if (Subsystem_Y.wing1valve2closecmd == true) closeBleedValve(FRONT_AXLE);

		if (Subsystem_Y.wing2valve1opencmd == true) openFillValve(REAR_AXLE);
		if (Subsystem_Y.wing2valve1closecmd == true) closeFillValve(REAR_AXLE);

		if (Subsystem_Y.wing2valve2opencmd == true) openBleedValve(REAR_AXLE);
		if (Subsystem_Y.wing2valve2closecmd == true) closeBleedValve(REAR_AXLE);

/*
		switch(frontAxleState)
		{
		case SUSP_RAISING:
			if(frontHeight > desiredFrontHeight + DEADBAND)
			{
				//Turn off valve
				closeFillValve(FRONT_AXLE);
				frontAxleState = SUSP_MAINTAIN;
			}
			break;
		case SUSP_LOWERING:
			if(frontHeight < desiredFrontHeight + DEADBAND)
			{
				//turn off valve
				closeBleedValve(FRONT_AXLE);
				frontAxleState = SUSP_MAINTAIN;
			}
			break;
		case SUSP_MAINTAIN:
			//to high
			if(frontHeight > (desiredFrontHeight+DEADBAND))
			{
				//bleed
				openBleedValve(FRONT_AXLE);
				frontAxleState = SUSP_LOWERING;
			}
			//to low
			else if (frontHeight < (desiredFrontHeight-DEADBAND))
			{
				//fill
				openFillValve(FRONT_AXLE);
				frontAxleState = SUSP_RAISING;
			}
			break;
		default:
			break;

		}
		//The rear axle height sensor is inverted large value is lower ride
		switch(rearAxleState)
		{
		case SUSP_RAISING:
			if(rearHeight > desiredRearHeight)
			{
				//Turn off valve
				closeFillValve(REAR_AXLE);
				rearAxleState = SUSP_MAINTAIN;
			}
			break;
		case SUSP_LOWERING:
			if(rearHeight < desiredRearHeight)
			{
				//turn off valve
				closeBleedValve(REAR_AXLE);
				rearAxleState = SUSP_MAINTAIN;
			}
			break;
		case SUSP_MAINTAIN:
			//to high
			if(rearHeight > (desiredRearHeight+DEADBAND))
			{
				//bleed
				openBleedValve(REAR_AXLE);
				rearAxleState = SUSP_LOWERING;
			}
			//to low
			else if (rearHeight < (desiredRearHeight-DEADBAND))
			{
				//fill
				openFillValve(REAR_AXLE);
				rearAxleState = SUSP_RAISING;
			}
			break;
		default:
			break;

		}

*/



		//else run in calibrate mode?

		vTaskDelay(10);


	}

}

void openBleedValve(axle_ConTypeDef axle)
{
	valveStartParam valveMessage;
	if (axle == FRONT_AXLE)
	{
		valveMessage.Valve = VALVE5; //this matchs the base
	}
	else
	{
		valveMessage.Valve = VALVE6; //this matchs the base
	}
	valveMessage.ValveDir = VALVE_CLOSED;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	UBaseType_t sent = xQueueSend( xQueue1, &valveMessage, 0 );	// valve states are different so send the command to valves.c

}

void closeBleedValve(axle_ConTypeDef axle)
{
	valveStartParam valveMessage;
	if (axle == FRONT_AXLE)
	{
		valveMessage.Valve = VALVE5; //this matchs the base
	}
	else
	{
		valveMessage.Valve = VALVE6; //this matchs the base
	}
	valveMessage.ValveDir = VALVE_OPEN;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	UBaseType_t sent = xQueueSend( xQueue1, &valveMessage, 0 );	// valve states are different so send the command to valves.c

}

void openFillValve(axle_ConTypeDef axle)
{
	valveStartParam valveMessage;
	if (axle == FRONT_AXLE)
	{
		valveMessage.Valve = VALVE1; //this matchs the base
	}
	else
	{
		valveMessage.Valve = VALVE2; //this matchs the base
	}
	valveMessage.ValveDir = VALVE_OPEN;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	UBaseType_t sent = xQueueSend( xQueue1, &valveMessage, 0 );	// valve states are different so send the command to valves.c

}
void closeFillValve(axle_ConTypeDef axle)
{
	valveStartParam valveMessage;
	if (axle == FRONT_AXLE)
	{
		valveMessage.Valve = VALVE1; //this matchs the base
	}
	else
	{
		valveMessage.Valve = VALVE2; //this matchs the base
	}
	valveMessage.ValveDir = VALVE_CLOSED;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	UBaseType_t sent = xQueueSend( xQueue1, &valveMessage, 0 );	// valve states are different so send the command to valves.c

}
void closeDumpValve(void)
{
	valveStartParam valveMessage;

	valveMessage.Valve = VALVE3; //this matchs the base


	valveMessage.ValveDir = VALVE_CLOSED;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	UBaseType_t sent = xQueueSend( xQueue1, &valveMessage, 0 );	// valve states are different so send the command to valves.c

}
void openDumpValve(void)
{
	valveStartParam valveMessage;

	valveMessage.Valve = VALVE3; //this matchs the base

	valveMessage.ValveDir = VALVE_OPEN;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	UBaseType_t sent = xQueueSend( xQueue1, &valveMessage, 0 );	// valve states are different so send the command to valves.c

}


void setDesiredHeight(float frontHeight, float rearHeight)
{
	desiredRearHeight = rearHeight;
	desiredFrontHeight = frontHeight;
}
Sys_StateTypeDef getFrontAxleState(void)
{ return frontAxleState;}
Sys_StateTypeDef getRearAxleState(void)
{ return rearAxleState;}

float rightWingCurrentAngle(void)
{
	return getAverageHeight2();
}
float leftWingCurrentAngle(void)
{

	return getAverageHeight1();
}


