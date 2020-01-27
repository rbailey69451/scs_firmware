/*
 *
 * height.c
 *
 *  Created on: Nov 20, 2019
 *      Author: ldanzer
 */


#include "ADC.h"
#include "height.h"
#include "pwm_input.h"

float sensorToDutyCycle(uint32_t adc0, uint32_t adc1);
volatile float filteredHeight1 = 0;
volatile float filteredHeight2 = 0;
volatile float	input3Duty = 0;
volatile float	input4Duty = 0;
float height1Average = 0;
float height2Average = 0;

void heightFilter(void *parameters)
{


	uint8_t number_of_averages = 0;
	float height1Accumulator = 0;
	float height2Accumulator =0;

	for( ;; )
	{


		//get and sum the current height sensor data,
		//sensor 1
		//height1Accumulator += sensorToDutyCycle(analogValues.INPUT3_ADC0,analogValues.INPUT3_ADC1);
		//height1Accumulator += getInput3DutyCycle();
		//filteredHeight1 = getInput3DutyCycle();
		//sensor 2
		//height2Accumulator += sensorToDutyCycle(analogValues.INPUT4_ADC0,analogValues.INPUT4_ADC1);
		//height2Accumulator += getInput4DutyCycle();
		//filteredHeight2 = getInput4DutyCycle();

		//increment count

		number_of_averages++;
/*
		//if we have taken enough sums, push that into the filter
		if(AVERAGES_TO_TAKE <= number_of_averages)
		{
			height1Average = height1Accumulator/number_of_averages;
			height2Average = height2Accumulator/number_of_averages;
			//set the averaging values back to start points
			number_of_averages = 0;
			height1Accumulator = 0;
			height2Accumulator = 0;

			//these filters are direct rips from the old code
			filteredHeight1 += (HEIGHT_FILTER_GAIN * (height1Average - filteredHeight1));
			filteredHeight2 += (HEIGHT_FILTER_GAIN * (height2Average - filteredHeight2));



		}

*/


		//run the loop every 10ms this will let us average a few samples before feeding it into the filter
		vTaskDelay(10);

	}

}

//this function takes in 2 ADC values and returns what the PWM's duty cycle is
float sensorToDutyCycle(uint32_t adc0, uint32_t adc1)
{
	float adcAverage = ((float)adc0+(float)adc1)/2;

	int32_t adcDif = (adc0-adc1);
	uint32_t difAbs = adcDif * ((adcDif>0)-(adcDif>0));
	//check that the values are close to each other if not throw an error
	if(ERROR_DIF <= difAbs)
	{

		//TODO: add some error handling if the ADC's go crazy?
	}

	return (adcAverage *100)/ ADC_MAX_VALUE;

}

float getHeight1(void)
{
	return getInput3DutyCycle();
	//	return filteredHeight1;
}

float getHeight2(void)
{

	return getInput4DutyCycle();
	//	return filteredHeight2;
}

float getAverageHeight1(void)
{
	return height1Average;

}

float getAverageHeight2(void)
{
	return height2Average;
}
