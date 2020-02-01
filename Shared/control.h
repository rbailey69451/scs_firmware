/*
 * control.h
 *
 *  Created on: Nov 20, 2019
 *      Author: ldanzer
 */

#ifndef SHARED_CONTROL_H_
#define SHARED_CONTROL_H_

#include <stdint.h>
#include <stdbool.h>

#include "FreeRTOS.h"

/*Set Speeds*/
#define SUSP_HIGH_SPEED 50					/*kph - Speed when transision to high suspension setting*/
#define SUSP_LOW_SPEED 55						/*kph - Speed when transition to low suspension setting*/

uint8_t currentTruckSpeed;
bool isHighSetting;

uint8_t* getTm(void);

float highHeight1, lowHeight1, highHeight2, lowHeight2;

void stateControl(void *parameters);

void setDesiredHeight(float frontHeight, float rearHeight);
void openDumpValve(void);
void closeDumpValve(void);

/*System States*/
typedef enum {
	SUSP_HIGH = 0x00U,
	SUSP_LOW = 0x01U,
	SUSP_RAISING = 0x02U,
	SUSP_LOWERING = 0x03U,
	SUSP_MAINTAIN = 0x04U,
	SUSP_ERROR = 0x05U
} Sys_StateTypeDef;

typedef enum {
	AXLE_1 = 0x00,
	AXLE_2 = 0x01
}axle_ConTypeDef;


Sys_StateTypeDef currentCommand;

Sys_StateTypeDef getAxle1State(void);
Sys_StateTypeDef getAxle2State(void);
float Wing1CurrentAngle(void);
float Wing2CurrentAngle(void);




#endif /* SHARED_CONTROL_H_ */
