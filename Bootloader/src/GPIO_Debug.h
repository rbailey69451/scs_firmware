/*
 * GPIO_Debug.h
 *
 *  Created on: Aug 12, 2019
 *      Author: jott
 */

/* header file for GPIO Debug Control */
#ifndef SRC_GPIO_DEBUG_H_
#define SRC_GPIO_DEBUG_H_

#include "pin_mux.h"


/* DEBUG GPIOS are pins 33-36
 * Pin 33 GPIO - PORTB 1
 * Pin 34 GPIO - PORTB 0
 * Pin 35 GPIO - PORTC 9
 * Pin 36 GPIO - PORTC 8
 *
 * NOTE: Configuration in pin_mux.c, initialized in PINS_DRV_Init()
 */

#define GPIO_PIN33_SET 		PINS_DRV_SetPins(PTB, 1<<1);
#define GPIO_PIN33_CLEAR 	PINS_DRV_ClearPins(PTB, 1<<1);
#define GPIO_PIN34_SET 		PINS_DRV_SetPins(PTB, 1<<0);
#define GPIO_PIN34_CLEAR 	PINS_DRV_ClearPins(PTB, 1<<0);
#define GPIO_PIN35_SET 		PINS_DRV_SetPins(PTC, 1<<9);
#define GPIO_PIN35_CLEAR 	PINS_DRV_ClearPins(PTC, 1<<9);
#define GPIO_PIN36_SET 		PINS_DRV_SetPins(PTC, 1<<8);
#define GPIO_PIN36_CLEAR 	PINS_DRV_ClearPins(PTC, 1<<8);


/* Best practice is to use macros in the code and then define them here
 * This prevents searching through code to find where DEBUG GPIO pins are used
 * Macros can be disabled/re-enabled by defining them as empty or as needed
 */


#define GPIO_DEBUG_FLASH_ERASE_ALL_START		GPIO_PIN33_SET
#define GPIO_DEBUG_FLASH_ERASE_ALL_END			GPIO_PIN33_CLEAR
#define GPIO_DEBUG_FLASH_ERASE_SECTOR_START		GPIO_PIN33_CLEAR
#define GPIO_DEBUG_FLASH_ERASE_SECTOR_END		GPIO_PIN33_SET

#define GPIO_DEBUG_FLASH_PROG_ALL_START			GPIO_PIN33_SET
#define GPIO_DEBUG_FLASH_PROG_ALL_END			GPIO_PIN33_CLEAR
#define GPIO_DEBUG_FLASH_PROG_PHASE_START		GPIO_PIN33_CLEAR
#define GPIO_DEBUG_FLASH_PROG_PHASE_END			GPIO_PIN33_SET

#define GPIO_DEBUG_CRC_CHECK_APP_START			GPIO_PIN34_SET
#define GPIO_DEBUG_CRC_CHECK_APP_END 			GPIO_PIN34_CLEAR



#endif /* SRC_GPIO_DEBUG_H_ */
