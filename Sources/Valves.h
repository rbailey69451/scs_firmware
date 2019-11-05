/*
 * Valves.h
 *
 *  Created on: Jan 2, 2019
 *      Author: dskinner
 */

#ifndef SOURCES_VALVES_H_
#define SOURCES_VALVES_H_

/*--Includes--*/
#include <ECP_MASTER_DEFS.h>
#include "S32K144.h"
#include <stdbool.h>
#include "CANMapping.h"


/*--Deifinitions--*/
#define		VALVE_HIT_TIME				50		/*Time in sysTicks to hit solenoids. At this time sysTick = 1ms*/
#define		VALVE_CHECK_TIME			10		/*Time in sysTicks to check if a solenoid exists. At this time sysTick = 1ms*/

#define		ALLOWABLE_VALVE_LEAKAGE		10		/*Allowable current when all valve stations are deselcted during electronics check. mA units*/

#define 	TOT_NUM_SOLINOIDS			6
#define		ADC_TOLERANCE               20
#define     NUM_SOLINOIDS_CHIP			6


/*--Type Definitions--*/

/* defines a GPIO Pin */
typedef struct
{
	GPIO_Type * pinPointer;
	//this is the left left amount for the pin channel (pin 1 is left shifted by 1)
	uint32_t selChannel; 
} pinDef;

pinDef valveIndexPinDefs[6]; //six total valves on an ecp

typedef enum ValveId{
	VALVE_NONE = 0x00U,
	VALVE1 = 0x01U,
	VALVE2 = 0x02U,
	VALVE3 = 0x03U,
	VALVE4 = 0x04U,
	VALVE5 = 0x05U,
	VALVE6 = 0x06U
}ValveIdTypeDef;

typedef enum ValveState{
	VALVE_OPEN = 0x00U,
	VALVE_CLOSED = 0x01U,
	VALVE_ERR =  0x02U,
	VALVE_UNKNOWN = 0x03U       /*Valve is in an unknown state, must read from ADC to detect*/
}ValveStateTypeDef;

/* defines transition state of a solenoid valve */
typedef enum
{
	VALVE_IDLE = 0x0, //static, not transitioning
	VALVE_OPENING = 0x1, //valve is currently opening
	VALVE_CLOSING = 0x2 //valve is currently closing
} transitionState;

/*defines a valve and its current state of operation */
typedef struct
{
	uint32_t valveIndex;
	bool isActive; //is the valve in use on this chip, set in initialize
	ValveStateTypeDef valveState; //last static State of the valve
	transitionState valveTransitionState; //current transition state of the valve
	controlTypeNames controlName;
} valveDef;

/* defines whether a valve is currently in transition and its index */
typedef struct
{
	int valveIndex; //transitioning Valve Index
	bool isTransitioning; //is a valve current transitioning
} isValveTransitioning;

/* 
** Defines parameter struct for Valve operation message 
** Note: this is only to be used for testing
*/
typedef struct
{
	ValveIdTypeDef Valve; 
	ValveStateTypeDef ValveDir;
} valveStartParam;

/* global data defines */
pinDef bridgeDirA; //PWM port A (clockwise motion)
pinDef bridgeDirB; //PWM port B (counter-clockwise motion)
valveDef valveCurrentStates[TOT_NUM_SOLINOIDS]; //array of solenoid defines (stores current state)
isValveTransitioning valveTransitionCheck; //check for a current valve transition

/*--Public Prototypes--*/
AppStatusTypeDef valveHit(ValveIdTypeDef Valve, ValveStateTypeDef ValveDir);
void valveTransition(void * parameters); //rtos task to open or close a valve
void checkForValveStateChange(void * parameters);
AppStatusTypeDef valveInit(void);
AppStatusTypeDef valveCurrentCheck(uint32_t* valveCurrent);
AppStatusTypeDef battVoltageCheck(uint32_t* returnBattVolt);
AppStatusTypeDef valveDirectionSet(ValveStateTypeDef ValveDir);
AppStatusTypeDef valveHit(ValveIdTypeDef Valve, ValveStateTypeDef ValveDir);
AppStatusTypeDef valveElectroCheck(void);


#endif /* SOURCES_VALVES_H_ */
