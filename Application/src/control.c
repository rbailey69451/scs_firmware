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
#include "ADC.h"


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
	tm[0]=(uint8_t) ((255.0/150.0)*desiredHeight1);
	tm[1] = (uint8_t) (255.0/150.0)*desiredHeight2;
	tm[2] = analogValues_elacm.INPUT3_ADC0;

	tm[3] = analogValues_elacm.INPUT4_ADC0;
	tm[4] = analogValues_elacm.INPUT5_ADC0;
	tm[5] = analogValues_elacm.INPUT6_ADC0;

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
  real32_T pressure1command;            '<Root>/pressure1 command'
  real32_T pressure1;                   '<Root>/pressure1'
  real32_T pressure2command;            '<Root>/pressure2 command'
  real32_T pressure2;                   '<Root>/pressure2'
} ExtU_Subsystem_T;
*/

 /* External inputs (root inport signals with default storage)
extern ExtU_Subsystem_T Subsystem_U;
*/

		Subsystem_U.pressure1 =  (150.0/255.0)*((float)analogValues_elacm.INPUT3_ADC0);
		Subsystem_U.pressure1command = desiredHeight1;

		Subsystem_U.pressure2 =  (150.0/255.0)*((float)analogValues_elacm.INPUT3_ADC0);
		Subsystem_U.pressure2command = desiredHeight2;

		Subsystem_step();



		//This is for "filling" to INCREASE  the sensor value
		if (Subsystem_Y.liftaxel1valve1opencmd == true && wing1valve1opencmdLast == false)
		{
			openFillValve(AXLE_1);
			closeBleedValve(AXLE_1);
		}

		if (Subsystem_Y.liftaxel1valve1closecmd == true && wing1valve1closecmdLast == false)
		{
			closeFillValve(AXLE_1);
		}

		if (Subsystem_Y.liftaxel1valve2opencmd == true && wing1valve2opencmdLast == false)
		{
			openBleedValve(AXLE_1);
			closeFillValve(AXLE_1);
		}
		if (Subsystem_Y.liftaxel1valve2closecmd == true && wing1valve2closecmdLast == false)
		{
			closeBleedValve(AXLE_1);
		}

		//This is for "Filling" to INCREASE the sensor value
		if (Subsystem_Y.liftaxel2valve1opencmd == true && wing2valve1opencmdLast ==false)
		{
//			openFillValve(AXLE_2);
//			closeBleedValve(AXLE_2);
		}
		if (Subsystem_Y.liftaxel2valve1closecmd == true && wing2valve1closecmdLast ==false)
		{
//			closeFillValve(AXLE_2);
		}
		if (Subsystem_Y.liftaxel2valve2opencmd == true && wing2valve2opencmdLast == false)
		{
//			openBleedValve(AXLE_2);
//			closeFillValve(AXLE_2);
		}
		if (Subsystem_Y.liftaxel2valve2closecmd == true && wing2valve2closecmdLast == false)
		{
//			closeBleedValve(AXLE_2);
		}

		wing1valve1closecmdLast=Subsystem_Y.liftaxel1valve1closecmd;
		wing1valve2closecmdLast=Subsystem_Y.liftaxel1valve2closecmd;
		wing2valve1closecmdLast=Subsystem_Y.liftaxel2valve1closecmd;
		wing2valve2closecmdLast=Subsystem_Y.liftaxel2valve2closecmd;

		wing1valve1opencmdLast = Subsystem_Y.liftaxel1valve1opencmd;
		wing1valve2opencmdLast = Subsystem_Y.liftaxel1valve2opencmd;
		wing2valve1opencmdLast = Subsystem_Y.liftaxel2valve1opencmd;
		wing2valve2opencmdLast = Subsystem_Y.liftaxel2valve2opencmd;

		vTaskDelay(10);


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
			valveMessage.Valve = VALVE2; //this matchs the base
		}
		else
		{
			valveMessage.Valve = VALVE1; //this matchs the base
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
		else
		{
			valveMessage.Valve = VALVE1; //this matchs the base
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


