/*
 * Valves.c
 *
 * Edited by R. Bailey
 * 3/21/19
 *
 *Edit:  Last edit, Michael B
 *
 *
 *
 *TODO notes :
 *
 *    Notes: This file includes code used to control the solenoid valves installed to the ECP base.
 *
 *		TODO: Valve Setup (partially done)
 *		TODO: Valve Electronics Check (needs checking)
 *		TODO: More Testing On this entire module
 *		TODO: PWM Set Clock Modulation
 *
 */


#include "Valves.h"
#include "ECP_MASTER_DEFS.h"
#include "pwm_pal1.h"
#include "ftm_hw_access.h"
#include "ADC.h"
#include "FreeRTOS.h"

/*--Variables--*/
	AppStatusTypeDef AppStatus = APP_OK;
	/* RTOS task for checking if solenoid valve has completed transition (NULL by default) */
	TaskHandle_t xValveCheckTask = NULL; 

/*--Prototypes--*/

void clearPWMDirections(void);
AppStatusTypeDef startValveTransition(ValveIdTypeDef Valve, ValveStateTypeDef ValveDir);
void turnOnPWM(void);
void turnOffPWM(void);
void selectGPIOValve(uint32_t valveIndex);
void clearValvePins(void);
void endValveTransition(bool isEarlyEnd);
void clearValvesPWM(void);


/* Code */

/*
 * Function: valveInit
 * Input: 	none
 * Return: 	AppStatus - did funciton succeed?
 * Notes: 	Performs check on each solenoid
 */
AppStatusTypeDef valveInit(void)
{
	//initialize the board pin defs
	valveIndexPinDefs[0].pinPointer = PTA;
	valveIndexPinDefs[0].selChannel = 11;
	valveIndexPinDefs[1].pinPointer = PTB;
	valveIndexPinDefs[1].selChannel = 4;
	valveIndexPinDefs[2].pinPointer = PTC;
	valveIndexPinDefs[2].selChannel = 3;
	valveIndexPinDefs[3].pinPointer = PTD;
	valveIndexPinDefs[3].selChannel = 7;
	valveIndexPinDefs[4].pinPointer = PTE;
	valveIndexPinDefs[4].selChannel = 10;
	valveIndexPinDefs[5].pinPointer = PTA;
	valveIndexPinDefs[5].selChannel = 1;
	/*
	** intitialize/map all the valve states,
	** set up the valves from the VEPSING table
	*/
	for(uint32_t i = 0; i < TOT_NUM_SOLINOIDS; i++)
	{
		//for each in the VEPSING table check if this valve exists in the ECP
			valveCurrentStates[i].valveState = VALVE_UNKNOWN;
			valveCurrentStates[i].valveTransitionState = VALVE_IDLE;
			valveCurrentStates[i].controlName = solenoidMap[i];
	}

	//Initialize the Pin Defs
	bridgeDirA.pinPointer = PTB;
	bridgeDirA.selChannel = 5;
	bridgeDirB.pinPointer = PTC;
	bridgeDirB.selChannel = 2;

	/*
	** TODO
	** Figure out what to do at startup with the valves
	** Loop through each solenoid and attempt to close? When a transition is detected then 
	** set the state as closed
	*/

	AppStatusTypeDef AppStatus = APP_OK;
	//Do an electrical check on the current status
	AppStatus = valveElectroCheck();

	return AppStatus;
}

/*
 * Function: battVoltageCheck
 * Input: 	uint32_t pointer
 * Return: 	uint32_t of batteery voltage, represented in mV
 * 			App Status
 * Notes: 	Pulls battery voltage value from ADCs
 * 			Compares 2 ADC values for safety/sanity check.
 */
AppStatusTypeDef battVoltageCheck(uint32_t* returnBattVolt)
{
	uint32_t battVolt1, battVolt2, battVoltDiff;
	AppStatusTypeDef AppStatus = APP_OK;

	*returnBattVolt = 0;

	battVolt1 = analogValues.BATT_VALUE0;
	battVolt2 = analogValues.BATT_VALUE1;

	battVoltDiff = battVolt1 - battVolt2;
	//if difference is negative make positive (absolute)
	if(battVoltDiff < 0)
	{
		battVoltDiff = battVoltDiff * (-1);
	}
	
	if(battVoltDiff < ADC_TOLERANCE)
	{
		//current is an average between ADC1 and 2 measurements
		*returnBattVolt = (battVolt1 + battVolt2)/2;
	}
	else
	{
		AppStatus = APP_ADC_FAIL;
	}
	 
	return AppStatus;
}

/*
 * Function: valveCurrentCheck
 * Input: 	uint32_t pointer
 * Return: 	uint32_t of valve current, represented in mA
 * 			App Status
 * Notes: 	Pulls valve current value from ADCs
 * 			Compares 2 ADC values for safety/sanity check.
 */
AppStatusTypeDef valveCurrentCheck(uint32_t* returnCurrent)
{
	uint32_t valveCurrent1, valveCurrent2;
	int32_t	valveCurrentDif;
	AppStatusTypeDef AppStatus = APP_OK;

	*returnCurrent = 0;

	valveCurrent1 = analogValues.CURRENT_VALUE0;
	valveCurrent2 = analogValues.CURRENT_VALUE1;

	valveCurrentDif = valveCurrent1 - valveCurrent2;
	//if difference is negative make positive (absolute)
	if(valveCurrentDif < 0)
	{
		valveCurrentDif = valveCurrentDif * (-1);
	}
	
	if(valveCurrentDif < ADC_TOLERANCE)
	{
		//current is an average between ADC1 and 2 measurements
		*returnCurrent = (valveCurrent1 + valveCurrent2)/2;
	}
	else
	{
		AppStatus = APP_ADC_FAIL;
	}
	 

	return AppStatus;
}


/*
 * Function: valveDirectionSet
 * Input: 	ValveStateTypeDef valve direction - open or closed
 * Return: 	AppStatus
 * Notes: 	Sets the two H-bridge pins to the correct direction
 */
AppStatusTypeDef valveDirectionSet(ValveStateTypeDef ValveDir)
{
	AppStatusTypeDef AppStatus = APP_OK;
	clearPWMDirections();

	if(VALVE_OPEN == ValveDir)
	{
		//set pwm clockwise
		PINS_DRV_SetPins(bridgeDirB.pinPointer, 1 << bridgeDirB.selChannel);
	}
	else if(VALVE_CLOSED == ValveDir)
	{
		//set pwm counter clockwise
		PINS_DRV_SetPins(bridgeDirA.pinPointer, 1 << bridgeDirA.selChannel);
	}
	else
	{
		AppStatus = APP_BAD_INPUT;
	}

	return AppStatus;
}


/*
 * Function: pins clearPWMDirections
 * Input: 	none
 * Return: 	none
 * Notes: 	clear the pwm direction
 */
void clearPWMDirections()
{
	PINS_DRV_ClearPins(bridgeDirA.pinPointer, 1 << bridgeDirA.selChannel);
	PINS_DRV_ClearPins(bridgeDirB.pinPointer, 1 << bridgeDirB.selChannel);
}

/*
 * Function: valveTransition
 * Input: 	valve Index
 * Return: 	none
 * Notes: 	main Valve Transition Function (checks circuit, sets direction and starts
 *          valve transition phase) This is an RTOS task for setting a valve
 *			See valveStartParam in Valves.h for parameter passing structure
 */
void valveTransition(void * parameters)
{
	for ( ;; )
	{
		if(!valveTransitionCheck.isTransitioning) //make sure a valve is not currently transitioning
		{
			QueueHandle_t xQueue1;
		
    		/* The queue handle is passed into this task as the task parameter. Cast the
    		void * parameter back to a queue handle. */
		
    		xQueue1 = ( QueueHandle_t) parameters;

			valveStartParam valveMessage;
			//recieve the next valve message
			BaseType_t recieved = xQueueReceive( xQueue1, &valveMessage, 0 );
			if(recieved == pdPASS)
			{
				ValveStateTypeDef ValveDir = valveMessage.ValveDir;
				ValveIdTypeDef Valve = valveMessage.Valve;
				AppStatus = valveElectroCheck();
				if(APP_OK == AppStatus)
				{
					AppStatus = valveDirectionSet(ValveDir);
				}
				if(APP_OK == AppStatus)
				{
					AppStatus = startValveTransition(Valve, ValveDir);
				}
				if(APP_OK == AppStatus)
				{
					/* 
					** delay the rest of this function till later
					** if the time has passed before a detected transition end,
					** then this will end the transition early 
					*/
					vTaskDelay(VALVE_HIT_TIME);
				}

			//Todo: add error condition handling for if any of the above fails.
			}	
		}
		else
		{
			//TODO: Add error condtion code for if we try and turn more than one valve on at a time.

		}

		//after Delay
		//if valve is still transitioning, then end the transition early
		bool isTransitioning = valveTransitionCheck.isTransitioning;
		if(valveTransitionCheck.isTransitioning) 
		{
			endValveTransition(false);
		}
	}
}

/*
 * Function: setPWMModulation
 * Input: 	uint32_t modulation
 * Return: 	none
 * Notes: 	TODO : sets the PWM modulation value based off the current battery voltage
 */
void setPWMModulation(uint32_t modulation)
{

}

/*
 * Function: startValveTransition
 * Input: 	valve Index
 * Return: 	none
 * Notes: 	starts a valve transition
 */
AppStatusTypeDef startValveTransition(ValveIdTypeDef Valve, ValveStateTypeDef ValveDir)
{
	AppStatusTypeDef AppStatus = APP_ERROR;
	if(Valve != 0) //make sure we are given a valid valve index
	{
		AppStatus = APP_OK;
		uint32_t valveIndex = (uint32_t)Valve - 1;

		selectGPIOValve(valveIndex); //select the valve to transition


		//TODO set the PWM clock modulation based off the Battery Voltage
		uint32_t modulation = 0;
		setPWMModulation(modulation); //this is currently a blank function
		turnOnPWM();

		//set the transition flags
		valveTransitionCheck.valveIndex = valveIndex;
		valveTransitionCheck.isTransitioning = true;
		//update the current state of the transitioning solenoid

		if(ValveDir == VALVE_OPEN)
		{
			valveCurrentStates[valveIndex].valveTransitionState = VALVE_OPENING;
		}
		else if(ValveDir == VALVE_CLOSED)
		{
			valveCurrentStates[valveIndex].valveTransitionState = VALVE_CLOSING;
		}
	}
	return AppStatus;
}

/*
 * Function: turnOnPWM
 * Input: 	void
 * Return: 	none
 * Notes: 	Turns on the PWM
 */
void turnOnPWM(void)
{
	//get the PWM channel ID
	uint8_t channelId = pwm_pal1Configs.pwmChannels[0].channel;
	//turn the pwm output on.
	FTM_DRV_EnablePwmChannelOutputs(FTM0,channelId);
}

/*
 * Function: clearValvesPWM
 * Input: 	void
 * Return: 	none
 * Notes: 	clears all the valve select pins (set low) and turns off the PWM
 */
void clearValvesPWM(void)
{
	clearValvePins();
	turnOffPWM();
}

/*
 * Function: turnOffPWM
 * Input: 	void
 * Return: 	none
 * Notes: 	Turns off the PWM
 */
void turnOffPWM(void)
{
	//get the PWM channel ID
	uint8_t channelId = pwm_pal1Configs.pwmChannels[0].channel;
	//turn the pwm output off
	FTM_DRV_DisablePwmChannelOutputs(FTM0,channelId);
}

/*
 * Function: selectGPIOValve
 * Input: 	valveIndex uint32_t
 * Return: 	none
 * Notes: 	selects a valve for switching
 */
void selectGPIOValve(uint32_t valveIndex)
{
	//first turn off (deselect) all the valves
	clearValvePins();
	
	//then select (turn on the input valve)valveIndexPinDefs[valveCurrentStates[i].valveIndex].selChannel
	uint32_t channelSel = valveIndexPinDefs[valveIndex].selChannel;
	GPIO_Type * pinPointer = valveIndexPinDefs[valveIndex].pinPointer;
	PINS_DRV_SetPins(pinPointer, 1 << channelSel);
}

/*
 * Function: clearValvePins
 * Input: 	void
 * Return: 	none
 * Notes: 	clears the valve GPIO pins (sets all to low)
 */
void clearValvePins(void)
{
	uint32_t channelSel = 0;
	GPIO_Type * pinPointer = NULL;
	for(int i = 0; i < NUM_SOLINOIDS_CHIP; i++)
	{
		//if(valveCurrentStates[i].isActive)
		//{
			channelSel = valveIndexPinDefs[i].selChannel;
			pinPointer = valveIndexPinDefs[i].pinPointer;

			PINS_DRV_ClearPins(pinPointer, 1 << channelSel);
		//}
	}
}

/*
 * Function: EndValveTransition
 * Input: 	void
 * Return: 	none
 * Notes: 	sets the flags for valve transition off and turns off PWM
 */
void endValveTransition(bool isEarlyEnd)
{

	//Turn PWN off
	turnOffPWM();

	valveTransitionCheck.isTransitioning = false;
	uint32_t valveIndex = valveTransitionCheck.valveIndex;
	//update the current state of the transitioned solenoid
	if(isEarlyEnd)
	{
		//since the transition stage ended early valve is now in an unknown state Or maybe we should use Error state?
		valveCurrentStates[valveIndex].valveState = VALVE_UNKNOWN;
	}
	else
	{
		if(valveCurrentStates[valveIndex].valveTransitionState == VALVE_OPENING)
		{
			valveCurrentStates[valveIndex].valveState = VALVE_OPEN;
		}
		else if(valveCurrentStates[valveIndex].valveTransitionState == VALVE_CLOSING)
		{
			valveCurrentStates[valveIndex].valveState = VALVE_CLOSED;
		}
	}
	
	valveCurrentStates[valveIndex].valveTransitionState = VALVE_IDLE;


}

/* RTOS task that constantly checks to see if a valve that is in transition
** has finished transition, remove the task when complete
*/
/*
 * Function: checkForValveStateChange
 * Input: 	RTOS parameters (none)
 * Return: 	none
 * Notes: 	checks valve current to check for valve transition completion
 */
void checkForValveStateChange(void * parameters)
{
	for( ;; )
	{
		//check if a valve is currently transitioning, if so, do check
		if(valveTransitionCheck.isTransitioning)
		{
			int valveTransitionIndex = valveTransitionCheck.valveIndex;
			bool isTransitioning = valveTransitionCheck.isTransitioning;
	
			uint32_t valveCurrent = 0;
			valveCurrentCheck(&valveCurrent);
	
			//this needs to be changed
			uint32_t currentTransitionLimit = 6000;
	
			//valve currently in transition and valve current indicates valve is in position
			if(valveCurrent > currentTransitionLimit) 
			{
				//end transition
				endValveTransition(false);
			}
		}	
	}
}

/*
 * Function: valveElectroCheck
 * Input: 	none
 * Return: 	AppStatus - check if there were any electrical failures and bad inputs..
 * Notes: 	Performs check on valve control electronics
 */
AppStatusTypeDef valveElectroCheck(void)
{
	AppStatusTypeDef AppStatus = APP_OK;
	uint32_t valveCurrent = 0;

	if(APP_OK == AppStatus)
	{
		/*Set PWM for low - no intended motion*/
		turnOffPWM();
		AppStatus = valveCurrentCheck(&valveCurrent);
	}
	if(APP_OK == AppStatus)
	{
		if(ALLOWABLE_VALVE_LEAKAGE < valveCurrent)
		{
			AppStatus = APP_VALVE_ELECT_FAIL;
		}
	}
	AppStatus = APP_OK;
	return AppStatus;
}
