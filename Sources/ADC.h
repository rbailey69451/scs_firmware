/*
 * ADC.h
 *
 *  Created on: Feb 18, 2019
 *      Author: mbourquin
 */

/*--Includes--*/
#include "S32K144.h"
#include <stdbool.h>
#ifndef SOURCES_ADC_H_
#define SOURCES_ADC_H_

/* define the adc Value structure (names are self explanatory) */
struct adcValues
{
	uint32_t BATT_VALUE0;
	uint32_t BATT_VALUE1;
	uint32_t CURRENT_VALUE0;
	uint32_t CURRENT_VALUE1;
	uint32_t INPUT1_ADC0;
	uint32_t INPUT1_ADC1;
	uint32_t INPUT2_ADC0;
	uint32_t INPUT2_ADC1;
	uint32_t INPUT3_ADC0;
	uint32_t INPUT3_ADC1;
	uint32_t INPUT4_ADC0;
	uint32_t INPUT4_ADC1;
	uint32_t INPUT5_ADC0;
	uint32_t INPUT5_ADC1;
	uint32_t INPUT6_ADC0;
	uint32_t INPUT6_ADC1;
};

/* define pin name enums  */
enum pinName
{
	BATT_VALUE0,
	BATT_VALUE1,
	CURRENT_VALUE0,
	CURRENT_VALUE1,
	INPUT1_ADC0,
	INPUT1_ADC1,
	INPUT2_ADC0,
	INPUT2_ADC1,
	INPUT3_ADC0,
	INPUT3_ADC1,
	INPUT4_ADC0,
	INPUT4_ADC1,
	INPUT5_ADC0,
	INPUT5_ADC1,
	INPUT6_ADC0,
	INPUT6_ADC1
};


/* struct define for a channel */
struct channel
{
	struct channel * next;    //next channel in the list
	//struct channel * prev;
	uint16_t selIndex;        //the CPU channel index
	enum pinName name;        //name of the channel (enumerated)
};

struct channel * currentADC0_channel; //current ADC0 channel currently waiting for read
struct channel * currentADC1_channel; //current ADC1 channel currently waiting for read
struct adcValues analogValues;
bool init_adc;

/* define all the channels on the adc's (8 total for each ADC)  */
/* ADC0 defines											   		*/
struct channel channel1;
struct channel channel2;
struct channel channel3;
struct channel channel4;
struct channel channel5;
struct channel channel6;
struct channel channel7;
struct channel channel8;

/* ADC1 defines													*/
struct channel channel1_1;
struct channel channel2_1;
struct channel channel3_1;
struct channel channel4_1;
struct channel channel5_1;
struct channel channel6_1;
struct channel channel7_1;
struct channel channel8_1;

//adc_compare_config_t * const config;

void ADC_init(void);
void ADC_config_init(void);

/*!
 * @brief Starts an ADC channel conversion process on the input channels index
 */
void convertAdcChan(uint16_t,uint16_t);
/*!
 * @brief checks if either ADC is currently converting an analog value
 */
bool check_is_adc_running(void);
/*!
 * @brief reads the current adc value into the correct channel variable (uses the channel struct)
 */
void read_adc_chx(void);
/*!
 * @brief defines the RTOS task for the ADC
 * checks if adc not currently converting, reads the current adc register and starts another conversion process
 */
void runADC_convert(void * parameters);

#endif /* SOURCES_ADC_H_ */
