/*
 * pwm_input.h
 *
 *  Created on: Jan 22, 2020
 *      Author: ldanzer
 */

#ifndef SRC_PWM_INPUT_H_
#define SRC_PWM_INPUT_H_

#include <stdint.h>
#include <stdbool.h>

void FTM1_init(void);

float getInput3DutyCycle(void);
float getInput4DutyCycle(void);



#endif /* SRC_PWM_INPUT_H_ */
