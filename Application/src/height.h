/*
 * height.h
 *
 *  Created on: Nov 20, 2019
 *      Author: ldanzer
 */

#ifndef SRC_HEIGHT_H_
#define SRC_HEIGHT_H_

#include <stdint.h>
#include <stdbool.h>

#include "FreeRTOS.h"

#define SAMPLE_PERIOD			10  //This is the period in mS that we take an average
#define AVERAGES_TO_TAKE		10	//This is the number of averages we take before pushing the value into the filter
									//SAMPLE_PERIOD * AVERAGES_TO_TAKE is the period for the filter

#define ADC_MAX_VALUE			5000	//This is used to calculate the PWM duty cycle from the ADC.
#define HEIGHT_FILTER_GAIN 		0.50 	/* B Gain for 1-pole IIR Filter */

#define ERROR_DIF				50

void heightFilter(void *parameters);
float getHeight1(void);
float getHeight2(void);
float getAverageHeight1(void);
float getAverageHeight2(void);

#endif /* SRC_HEIGHT_H_ */


