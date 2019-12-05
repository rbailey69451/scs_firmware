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


#include "task.h"

#define DEADBAND	10
uint8_t currentTruckSpeed =0;
uint32_t desiredHeight = 0;

void stateControl(void *parameters)
{
	for( ;; )
	{


		//get the current height from ADC
		uint32_t heightADC = analogValues.INPUT3_ADC0;

		//to high
		if(heightADC > (desiredHeight+DEADBAND))
		{
			//bleed
		}
		//to low
		else if (heightADC < (desiredHeight-DEADBAND))
		{
			//fill
		}
		//we are at desired height?


		//if in normal mode
		//desired set point (hi/low/overie hi/override low) chosen in CAN? (message parsing?)
		//filtered hieght handled in height.c

		//if desired height > set point + hysteriss
			///open bleed valve

	//else if desired height < set point + hysteriss
			//open the fill valve
	//w


		//else run in calibrate mode?

		vTaskDelay(1);


	}

}
