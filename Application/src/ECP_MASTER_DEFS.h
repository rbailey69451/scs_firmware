/*
 * ECP_MASTER_DEFS.h
 *
 *  Created on: Jan 3, 2019
 *      Author: dskinner
 */

#ifndef SOURCES_ECP_MASTER_DEFS_H_
#define SOURCES_ECP_MASTER_DEFS_H_

/*----Defines------------*/
#define CAL_VARIENTS		32 /*Number of different functions the ECP is to control*/

/*----APP Status---------*/

typedef enum AppStatus
{
	APP_OK 		= 0x00U,
	APP_ERROR 	= 0x01U,
	APP_ADC_FAIL = 0x02U,
	APP_BAD_INPUT = 0x03U,
	APP_GPIO_FAIL = 0x04U,
	APP_VALVE_ELECT_FAIL = 0x05U
}AppStatusTypeDef;

#endif /* SOURCES_ECP_MASTER_DEFS_H_ */
