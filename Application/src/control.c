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
#include "CAN1.h"


QueueHandle_t xQueue1;
bool isHighSetting = true;

#define DEADBAND	0.5
uint8_t currentTruckSpeed =0;
float desiredHeight2 = 36.00;
float desiredHeight1 = 44.25;
//volatile float Height1;
//volatile float Height2;
uint8_t tm[8];

void openBleedValve(axle_ConTypeDef axle);
void closeBleedValve(axle_ConTypeDef axle);
void openFillValve(axle_ConTypeDef axle);
void closeFillValve(axle_ConTypeDef axle);

extern float highHeight1, lowHeight1, highHeight2, lowHeight2;

uint8_t* getTm(void)
{
	tm[0]= (uint8_t)(Subsystem_U.wing1position*2);
	tm[1] = (uint8_t)(desiredHeight1*2);
	tm[2] = (uint8_t)(Subsystem_Y.filteredwing1*2);

	tm[3] = (uint8_t)(Subsystem_U.wing2position*2);
	tm[4] = (uint8_t)(desiredHeight2*2);
	tm[5] = (uint8_t)(Subsystem_Y.filteredwing2*2);

	tm[6] = Subsystem_Y.wing1valve1isopenclosed + Subsystem_Y.wing1valve1opencmd*2 + Subsystem_Y.wing1valve1closecmd*4;
	tm[6] = tm[6] + Subsystem_Y.wing1valve2isopenclosed*16 + Subsystem_Y.wing1valve2opencmd*32 + Subsystem_Y.wing1valve2closecmd*64;
	tm[7]= Subsystem_Y.wing2valve1isopenclosed+ Subsystem_Y.wing2valve1opencmd*2 + Subsystem_Y.wing2valve1closecmd*4;
	tm[7]= tm[7] + Subsystem_Y.wing2valve2isopenclosed*16 + Subsystem_Y.wing2valve2opencmd*32 + Subsystem_Y.wing2valve2closecmd*64;

	return tm;


}
void stateControl(void *parameters)
{
	boolean_T wing1valve1closecmdLast = false;
	boolean_T wing1valve2closecmdLast = false;
	boolean_T wing2valve1closecmdLast = false;
	boolean_T wing2valve2closecmdLast = false;

	boolean_T wing1valve1opencmdLast = false;
	boolean_T wing1valve2opencmdLast = false;
	boolean_T wing2valve1opencmdLast = false;
	boolean_T wing2valve2opencmdLast = false;



	xQueue1 = ( QueueHandle_t) parameters;
	//closeDumpValve();

	/* Initialize model */
	Subsystem_initialize();

	closeDumpValve();
	closeFillValve(AXLE_1);
	closeBleedValve(AXLE_1);
	closeFillValve(AXLE_2);
	closeBleedValve(AXLE_2);



	for( ;; )
	{

		//get the current height from ADC
		//Height1 = getHeight1();
		//Height2 =  getHeight2();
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

		Subsystem_U.wing1position = getHeight1();
		if ((Subsystem_U.wing1position > (highHeight1 + 10.0)) || (Subsystem_U.wing1position < (lowHeight1 -10.0)))
				Subsystem_U.wing1position = Subsystem_Y.filteredwing1;

		Subsystem_U.wing1positioncommand = desiredHeight1;

		Subsystem_U.wing2position = getHeight2();
		if ((Subsystem_U.wing2position > (highHeight2 + 10.0)) || (Subsystem_U.wing2position < (lowHeight2 -10.0)))
				Subsystem_U.wing2position = Subsystem_Y.filteredwing2;

		Subsystem_U.wing2positioncommand = desiredHeight2;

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
		if(Subsystem_U.wing1position == 0.0  || Subsystem_U.wing2position == 0.0)
		{
			closeDumpValve();
			closeFillValve(AXLE_1);
			closeBleedValve(AXLE_1);
			closeFillValve(AXLE_2);
			closeBleedValve(AXLE_2);
		} else
		{


			//This is for "filling" to INCREASE  the sensor value
			if (Subsystem_Y.wing1valve1opencmd == true && wing1valve1opencmdLast == false)
			{
				openFillValve(AXLE_1);
				closeBleedValve(AXLE_1);
			}

			if (Subsystem_Y.wing1valve1closecmd == true && wing1valve1closecmdLast == false)
			{
				closeFillValve(AXLE_1);
			}

			if (Subsystem_Y.wing1valve2opencmd == true && wing1valve2opencmdLast == false)
			{
				openBleedValve(AXLE_1);
				closeFillValve(AXLE_1);
			}
			if (Subsystem_Y.wing1valve2closecmd == true && wing1valve2closecmdLast == false)
			{
				closeBleedValve(AXLE_1);
			}

			//This is for "Filling" to INCREASE the sensor value
			if (Subsystem_Y.wing2valve1opencmd == true && wing2valve1opencmdLast ==false)
			{
				openFillValve(AXLE_2);
				closeBleedValve(AXLE_2);
			}
			if (Subsystem_Y.wing2valve1closecmd == true && wing2valve1closecmdLast ==false)
			{
				closeFillValve(AXLE_2);
			}
			if (Subsystem_Y.wing2valve2opencmd == true && wing2valve2opencmdLast == false)
			{
				openBleedValve(AXLE_2);
				closeFillValve(AXLE_2);
			}
			if (Subsystem_Y.wing2valve2closecmd == true && wing2valve2closecmdLast == false)
			{
				closeBleedValve(AXLE_2);
			}

			wing1valve1closecmdLast=Subsystem_Y.wing1valve1closecmd;
			wing1valve2closecmdLast=Subsystem_Y.wing1valve2closecmd;
			wing2valve1closecmdLast=Subsystem_Y.wing2valve1closecmd;
			wing2valve2closecmdLast=Subsystem_Y.wing2valve2closecmd;

			wing1valve1opencmdLast = Subsystem_Y.wing1valve1opencmd;
			wing1valve2opencmdLast = Subsystem_Y.wing1valve2opencmd;
			wing2valve1opencmdLast = Subsystem_Y.wing2valve1opencmd;
			wing2valve2opencmdLast = Subsystem_Y.wing2valve2opencmd;
		}

/*
		switch(frontAxleState)
		{
		case SUSP_RAISING:
			if(frontHeight > desiredFrontHeight + DEADBAND)
			{
				//Turn off valve
				closeFillValve(AXLE_1);
				frontAxleState = SUSP_MAINTAIN;
			}
			break;
		case SUSP_LOWERING:
			if(frontHeight < desiredFrontHeight + DEADBAND)
			{
				//turn off valve
				closeBleedValve(AXLE_1);
				frontAxleState = SUSP_MAINTAIN;
			}
			break;
		case SUSP_MAINTAIN:
			//to high
			if(frontHeight > (desiredFrontHeight+DEADBAND))
			{
				//bleed
				openBleedValve(AXLE_1);
				frontAxleState = SUSP_LOWERING;
			}
			//to low
			else if (frontHeight < (desiredFrontHeight-DEADBAND))
			{
				//fill
				openFillValve(AXLE_1);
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
				closeFillValve(AXLE_2);
				rearAxleState = SUSP_MAINTAIN;
			}
			break;
		case SUSP_LOWERING:
			if(rearHeight < desiredRearHeight)
			{
				//turn off valve
				closeBleedValve(AXLE_2);
				rearAxleState = SUSP_MAINTAIN;
			}
			break;
		case SUSP_MAINTAIN:
			//to high
			if(rearHeight > (desiredRearHeight+DEADBAND))
			{
				//bleed
				openBleedValve(AXLE_2);
				rearAxleState = SUSP_LOWERING;
			}
			//to low
			else if (rearHeight < (desiredRearHeight-DEADBAND))
			{
				//fill
				openFillValve(AXLE_2);
				rearAxleState = SUSP_RAISING;
			}
			break;
		default:
			break;

		}

*/



		//else run in calibrate mode?

		vTaskDelay(100);


	}

}

void openBleedValve(axle_ConTypeDef axle)
{
	valveStartParam valveMessage;
	if (axle == AXLE_1)
	{
		valveMessage.Valve = VALVE6; //this matchs the base
	}
	else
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
			valveMessage.Valve = VALVE6; //this matchs the base
		}
		else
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
	if (axle == AXLE_1)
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


void setDesiredHeight(float Height1, float Height2)
{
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


