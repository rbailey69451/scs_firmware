/*
 * ADC.h
 *
 *  Created on: Feb 18, 2019
 *      Author: mbourquin
 */

/*--Includes--*/
#include "S32K144.h"
#include <stdbool.h>
#include "FreeRTOS.h"
#include "semphr.h"
#ifndef SOURCES_ADC_H_
#define SOURCES_ADC_H_

/* define the adc Value structure (names are self explanatory) */
#define     NUM_INPUTS_CHIP			6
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

struct adcValues_elacm
{
	uint8_t INPUT1_ADC0;
	uint8_t INPUT2_ADC0;
	uint8_t INPUT3_ADC0;
	uint8_t INPUT4_ADC0;
	uint8_t INPUT5_ADC0;
	uint8_t INPUT6_ADC0;
};

struct adcValues_elacm analogValues_elacm;

typedef enum inputStateValue
{
	LOW,
	HIGH,
	FLOAT,
	ERROR,
	ADC_SNA = 0xff
}InputStateTypeDef;

struct discreteInputStates
{
	enum inputStateValue input_1;
	enum inputStateValue input_2;
	enum inputStateValue input_3;
	enum inputStateValue input_4;
	enum inputStateValue input_5;
	enum inputStateValue input_6;
};

typedef enum IO_Id
{
	INPUT1 = 0x00u,
	INPUT2 = 0x01u,
	INPUT3 = 0x02u,
	INPUT4 = 0x03u,
	INPUT5 = 0x04u,
	INPUT6 = 0x05u,

}IO_IdTypeDef;

typedef enum inputStyle
{
	INPUT_ACTIVE_HIGH =		0x00u,
	INPUT_ACTIVE_LOW =		0x01u,
	INPUT_DEVICE_SELECT =	0x02u
}inputStyleTypeDef;

/*Value defines for Digtial inputs*/
typedef enum inputStatus
{
	IO_OFF =			0x00,
	IO_ON =				0x01,
	IO_ERR = 			0x02,
	IO_SNA = 			0x03
}twoBitIODefines;

typedef struct
{
	//IO_IdTypeDef input;
	InputStateTypeDef 	inputState;
	inputStyleTypeDef 	inputStyle;
	twoBitIODefines		inputStatus;

}inputDef;


inputDef inputCurrentState[NUM_INPUTS_CHIP];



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


struct adcValues analogValues;
//struct discreteInputStates inputStates;
bool init_adc;

extern SemaphoreHandle_t xAdcMutex;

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
void PDB_config_init(void);






/*!
 * @brief Starts an ADC channel conversion process on the input channels index
 */
void convertAdcChan();
/*!
 * @brief checks if either ADC is currently converting an analog value
 */
bool check_is_adc_running(void);

bool is_adc_done(void);


/*!
 * @brief reads the current adc value into the correct channel variable (uses the channel struct)
 */
void read_adc_chx(void);
/*!
 * @brief defines the RTOS task for the ADC
 * checks if adc not currently converting, reads the current adc register and starts another conversion process
 */
void runADC_convert(void * parameters);

/*returns the GPIO pin state based on ADC values*/
enum inputStateValue adcToDiscrete(uint32_t adc0, uint32_t adc1, IO_IdTypeDef input);
twoBitIODefines getInputStatus(IO_IdTypeDef input);

#endif /* SOURCES_ADC_H_ */
