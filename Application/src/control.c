/*
 * control.c
 *
 *  Created on: Nov 20, 2019
 *      Author: ldanzer
 */


#include "control.h"
#include "SEGGER_SYSVIEW.h"



#include "task.h"

uint8_t currentTruckSpeed =0;

void stateControl(void *parameters)
{
	for( ;; )
	{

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
