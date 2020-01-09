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

	for( ;; )
	{

		//get the current height from ADC
		//frontHeight = getHeight1();
		//rearHeight =  getHeight2();
		frontHeight = getAverageHeight1();
		rearHeight =  getAverageHeight2();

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




		//else run in calibrate mode?

		vTaskDelay(100);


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


