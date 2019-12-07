/*
 * control.c
 *
 *  Created on: Nov 20, 2019
 *      Author: ldanzer
 */


#include "control.h"
#include "SEGGER_SYSVIEW.h"

//will need swapped for height at some point
#include "ADC.h"

Sys_StateTypeDef currentCommand = SUSP_MAINTAIN;
Sys_StateTypeDef frontAxleState = SUSP_MAINTAIN;

#include "task.h"
#include "valves.h"

QueueHandle_t xQueue1;

#define DEADBAND	10
uint8_t currentTruckSpeed =0;
uint32_t desiredHeight = 2000;


void openBleedValve(void);
void closeBleedValve(void);
void openFillValve(void);
void closeFillValve(void);


void stateControl(void *parameters)
{

	xQueue1 = ( QueueHandle_t) parameters;

	for( ;; )
	{

		//get the current height from ADC
		uint32_t heightADC = analogValues.INPUT3_ADC0;


		switch(frontAxleState)
		{
		case SUSP_RAISING:
			if(heightADC > desiredHeight)
			{
				//Turn off valve
				closeFillValve();
				frontAxleState = SUSP_MAINTAIN;
			}
			break;
		case SUSP_LOWERING:
			if(heightADC < desiredHeight)
			{
				//turn off valve
				closeBleedValve();
				frontAxleState = SUSP_MAINTAIN;
			}
			break;
		case SUSP_MAINTAIN:
			//to high
			if(heightADC > (desiredHeight+DEADBAND))
			{
				//bleed
				openBleedValve();
				frontAxleState = SUSP_LOWERING;
			}
			//to low
			else if (heightADC < (desiredHeight-DEADBAND))
			{
				//fill
				openFillValve();
				frontAxleState = SUSP_RAISING;
			}
			break;
		default:
			break;

		}




		//else run in calibrate mode?

		vTaskDelay(10);


	}

}

void openBleedValve()
{
	valveStartParam valveMessage;
	valveMessage.Valve = 1; //need to define this to match the base
	valveMessage.ValveDir = VALVE_OPEN;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	UBaseType_t sent = xQueueSend( xQueue1, &valveMessage, 0 );	// valve states are different so send the command to valves.c

}

void closeBleedValve()
{
	valveStartParam valveMessage;
	valveMessage.Valve = 1; //need to define this to match the base
	valveMessage.ValveDir = VALVE_CLOSED;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	UBaseType_t sent = xQueueSend( xQueue1, &valveMessage, 0 );	// valve states are different so send the command to valves.c

}

void openFillValve()
{
	valveStartParam valveMessage;
	valveMessage.Valve = 2; //need to define this to match the base
	valveMessage.ValveDir = VALVE_OPEN;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	UBaseType_t sent = xQueueSend( xQueue1, &valveMessage, 0 );	// valve states are different so send the command to valves.c

}
void closeFillValve()
{
	valveStartParam valveMessage;
	valveMessage.Valve = 2; //need to define this to match the base
	valveMessage.ValveDir = VALVE_CLOSED;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	UBaseType_t sent = xQueueSend( xQueue1, &valveMessage, 0 );	// valve states are different so send the command to valves.c

}
