/*--Includes--*/

#include "ADC.h"
#include "SEGGER_SYSVIEW.h"

#include "FreeRTOS.h"

#include "task.h"

#include "pdb_driver.h"

#define LOW_THREASHOLD 1500
#define HIGH_THREASHOLD 3500
#define ERROR_DIF		500

struct discreteInputStates inputStates;

pdb_timer_config_t PDB_setup_config =
{
		.loadValueMode =			PDB_LOAD_VAL_IMMEDIATELY,	/*!< Select the load mode. @internal gui name="Load mode" id="LoadMode" */
		.seqErrIntEnable = 			false,						/*!< Enable PDB Sequence Error Interrupt. @internal gui name="Sequence error interrupt" id="SequenceErrorInterrupt" */
		.clkPreDiv =				PDB_CLK_PREDIV_BY_1,		/*!< Select the prescaler divider. @internal gui name="Divider" id="Divider" */
		.clkPreMultFactor =			PDB_CLK_PREDIV_BY_1,		/*!< Select multiplication factor for prescaler. @internal gui name="Multiplier" id="Multiplier" */
		.triggerInput =				PDB_SOFTWARE_TRIGGER,		/*!< Select the trigger input source. @internal gui name="Trigger" id="Trigger" */
		.continuousModeEnable =		false,						/*!< Enable the continuous mode. @internal gui name="Continuous mode" id="ContinuousMode" */
		.dmaEnable = 				false,						/*!< Enable the dma for timer. @internal gui name="DMA" id="DMA" */
		.intEnable =				false,						/*!< Enable the interrupt for timer. @internal gui name="Interrupt" id="Interrupt" */
		.instanceBackToBackEnable =	true,						/*!< Enable the back to back mode with all of the PDB units as a ring. @internal gui name="Instance Back-To-Back mode" id="InstanceBackToBackMode"*/
};


/*--CODE--*/


/*
 * Function: ADC_init
 * Input: 	none
 * Return: 	void
 * Notes: 	Setup and initialize the 2 ADC's on the CPU, initialize all the required structures
 */
void ADC_init(void)
{
	init_adc = true;

	//initialize/reset the internal adc values
	analogValues.BATT_VALUE0 = 0;
	analogValues.BATT_VALUE1 = 0;
	analogValues.CURRENT_VALUE0 = 0;
	analogValues.CURRENT_VALUE1 = 0;
	analogValues.INPUT1_ADC0 = 0;
	analogValues.INPUT1_ADC1 = 0;
	analogValues.INPUT2_ADC0 = 0;
	analogValues.INPUT2_ADC1 = 0;
	analogValues.INPUT3_ADC0 = 0;
	analogValues.INPUT3_ADC1 = 0;
	analogValues.INPUT4_ADC0 = 0;
	analogValues.INPUT4_ADC1 = 0;
	analogValues.INPUT5_ADC0 = 0;
	analogValues.INPUT5_ADC1 = 0;
	analogValues.INPUT6_ADC0 = 0;
	analogValues.INPUT6_ADC1 = 0;

	//Initialize the Discrete input states
	inputStates.input_1 = ADC_SNA;
	inputStates.input_2 = ADC_SNA;
	inputStates.input_3 = ADC_SNA;
	inputStates.input_4 = ADC_SNA;
	inputStates.input_5 = ADC_SNA;
	inputStates.input_6 = ADC_SNA;
	for(uint32_t i = 0; i < NUM_INPUTS_CHIP; i++)
	{
		inputCurrentState[i].inputState = ADC_SNA;
		inputCurrentState[i].inputStyle = INPUT_ACTIVE_HIGH;
		inputCurrentState[i].inputStatus = IO_SNA;

	}
	inputCurrentState[INPUT6].inputStyle = INPUT_DEVICE_SELECT;

	ADC_config_init();
	PDB_config_init();


	//This is required to ensure the Board knows what its pin states (thus ID) are at boot.
	convertAdcChan();

	bool isrunning = check_is_adc_running();
	uint32_t timeout = 0;
	while(isrunning && (timeout < 0xeffffff) )
	{
		isrunning = check_is_adc_running();
		 timeout++;
	}

		//read the current adc registers into the channel structure
		read_adc_chx();


}


/*
 * Function: ADC_config_init
 * Input: 	none
 * Return: 	void
 * Notes: 	Configures the ADC CPU registers for initialization and setup
 */
void ADC_config_init()
{
	/* Initialize ADC0                                              */
	PCC->PCCn[PCC_ADC0_INDEX] &=~ PCC_PCCn_CGC_MASK;  /* Disable clock to change PCS */
  	PCC->PCCn[PCC_ADC0_INDEX] |= PCC_PCCn_PCS(1);     /* PCS=1: Select SOSCDIV2 */
  	PCC->PCCn[PCC_ADC0_INDEX] |= PCC_PCCn_CGC_MASK;   /* Enable bus clock in ADC */
	
  	ADC0->SC1[0] =0x00001F;         /* ADCH=1F: Module is disabled for conversions*/
  	                                /* AIEN=0: Interrupts are disabled */
  	ADC0->CFG1 = 0x000000004;       /* ADICLK=0: Input clk=ALTCLK1=SOSCDIV2 */
  	                                /* ADIV=0: Prescaler=1 */
  	                                /* MODE=1: 12-bit conversion */
  	ADC0->CFG2 = 0x00000000C;       /* SMPLTS=12(default): sample time is 13 ADC clks */
  	ADC0->SC2 = 0x00000040;         /* ADTRG=0: SW trigger */
  	                                /* ACFE,ACFGT,ACREN=0: Compare func disabled */
  	                                /* DMAEN=0: DMA disabled */
  	                                /* REFSEL=0: Voltage reference pins= VREFH, VREEFL */
  	ADC0->SC3 = 0x00000010;         /* [7]CAL=1: start calibration sequence */
    	                            /* ADCO=0: One conversion performed */
                                    /* AVGE,AVGS=0: HW average function disabled */
	/*                                                                   */
	
	/* Initialize ADC1                                                   */
	PCC->PCCn[PCC_ADC1_INDEX] &=~ PCC_PCCn_CGC_MASK;  /* Disable clock to change PCS */
  	PCC->PCCn[PCC_ADC1_INDEX] |= PCC_PCCn_PCS(1);     /* PCS=1: Select SOSCDIV2 */
  	PCC->PCCn[PCC_ADC1_INDEX] |= PCC_PCCn_CGC_MASK;   /* Enable bus clock in ADC */
	
  	ADC1->SC1[0] =0x00001F;         /* ADCH=1F: Module is disabled for conversions*/
  	                                /* AIEN=0: Interrupts are disabled */
  	ADC1->CFG1 = 0x000000004;       /* ADICLK=0: Input clk=ALTCLK1=SOSCDIV2 */
  	                                /* ADIV=0: Prescaler=1 */
  	                                /* MODE=1: 12-bit conversion */
  	ADC1->CFG2 = 0x00000000C;       /* SMPLTS=12(default): sample time is 13 ADC clks */
  	ADC1->SC2 = 0x00000040;         /* ADTRG=0: SW trigger */
  	                                /* ACFE,ACFGT,ACREN=0: Compare func disabled */
  	                                /* DMAEN=0: DMA disabled */
  	                                /* REFSEL=0: Voltage reference pins= VREFH, VREEFL */
  	ADC1->SC3 = 0x00000010;         /* [7]CAL=1: start calibration sequence */
    	                            /* ADCO=0: One conversion performed */
                                    /* AVGE,AVGS=0: HW average function disabled */
	/*                                                                   */

  	/*setup all the channels for ADC0 to convert all ADC channels at once*/

  	ADC0->SC1[1] = ADC_SC1_ADCH(2);
  	ADC0->SC1[2] = ADC_SC1_ADCH(6);
  	ADC0->SC1[3] = ADC_SC1_ADCH(7);
  	ADC0->SC1[4] = ADC_SC1_ADCH(12);
  	ADC0->SC1[5] = ADC_SC1_ADCH(13);
  	ADC0->SC1[6] = ADC_SC1_ADCH(14);
  	ADC0->SC1[7] = ADC_SC1_ADCH(15);
  	//SC1[0] is left to  last it will kick off the conversion process
  	ADC0->SC1[0] = ADC_SC1_ADCH(3);

  	/**************************************************************/
  	/*setup all the channels for ADC1 to convert all ADC at once*/

  	ADC1->SC1[1] = ADC_SC1_ADCH(5);
  	ADC1->SC1[2] = ADC_SC1_ADCH(0);
  	ADC1->SC1[3] = ADC_SC1_ADCH(1);
  	ADC1->SC1[4] = ADC_SC1_ADCH(2);
  	ADC1->SC1[5] = ADC_SC1_ADCH(3);
  	ADC1->SC1[6] = ADC_SC1_ADCH(6);
  	ADC1->SC1[7] = ADC_SC1_ADCH(7);
  	//SC1[0] is left to  last it will kick off the conversion process
  	ADC1->SC1[0] = ADC_SC1_ADCH(4);
  	/**************************************************************/
}

/*
 * Function: PDB_config_init
 * Input: 	none
 * Return: 	void
 * Notes: 	Configures the PDB registers to roll through all ADC channels
 */
void PDB_config_init()
{
	//setup the PDB's
	PDB_DRV_Init(0, &PDB_setup_config);
	PDB_DRV_Init(1, &PDB_setup_config);
	//enable the PDB's
	PDB0->SC |=PDB_SC_PDBEN_MASK;
	PDB1->SC |=PDB_SC_PDBEN_MASK;

	//setup the PDB channels
	PDB0->CH[0].C1 |= PDB_C1_BB(0xfe) | PDB_C1_TOS(0x00) | PDB_C1_EN(0xFF);
	PDB0->SC |= PDB_SC_LDOK_MASK;

	PDB1->CH[0].C1 |= PDB_C1_BB(0xfe) | PDB_C1_TOS(0x00) | PDB_C1_EN(0xFF);
	PDB1->SC |= PDB_SC_LDOK_MASK;

}



/*
 * Function: convertADCChan
 * Input: 	ADC0 currentChannelIndex, ADC1 currentChannelIndex
 * Return: 	void
 * Notes: 	Initiates a conversion process on the input channel indices (both CPU ADC's)
 */
void convertAdcChan()
{

	PDB0->SC |= PDB_SC_SWTRIG_MASK;
	PDB1->SC |= PDB_SC_SWTRIG_MASK;
}

/*
 * Function: runADC_convert
 * Input: 	RTOS function parameters (none)
 * Return: 	void
 * Notes: 	repeating ADC RTOS task that both reads the current ADC channels 
 *			and starts new ADC conversion processes
 */
void runADC_convert(void *parameters )
{
	for( ;; )
	{

		if(xSemaphoreTake(xAdcMutex, pdMS_TO_TICKS(5)))
		{
				bool isrunning = check_is_adc_running();
				//check if the ADC's are currently running (conversion is progress)
				if(!isrunning)
				{
					//read the current adc registers into the channel structure
					read_adc_chx();


					convertAdcChan();
				}
				//check if ADC is not converting should only happen on first run
				else if (!((ADC0->SC2 & ADC_SC2_ADACT_MASK) | (ADC1->SC2 & ADC_SC2_ADACT_MASK)))
				{
					convertAdcChan();
				}
				xSemaphoreGive(xAdcMutex);
		}
		vTaskDelay(1);
	}
}

/*
 * Function: check_is_adc_running
 * Input: 	none
 * Return: 	boolean (isConverting/isRunning)
 * Notes: 	check if the either ADC is currently converting an analog value
 */
bool check_is_adc_running(void)
{

	//returns running if either ADC is current running || == 0
	return !((ADC0->SC1[7] & ADC_SC1_COCO_MASK) || (ADC1->SC1[7] & ADC_SC1_COCO_MASK));
}

bool is_adc_done(void)
{
	return (0!=(ADC1->SC1[7] & ADC_SC1_COCO_MASK));
}



/*
 * Function: read_adc_chx
 * Input: 	none
 * Return: 	void
 * Notes: 	Reads the ADC register values into the correct place in the ADC channel structure
 */
void read_adc_chx(void)
{

	//get the current channels Name save the read data in the corresponding variable

	analogValues.BATT_VALUE0 = (uint32_t)((5000*(ADC0->R[0]))/0xFFF);
	analogValues.BATT_VALUE1 = (uint32_t)((5000*(ADC1->R[0]))/0xFFF);

	analogValues.CURRENT_VALUE0 = (uint32_t)((5000*(ADC0->R[1]))/0xFFF);
	analogValues.CURRENT_VALUE1 = (uint32_t)((5000*(ADC1->R[1]))/0xFFF);

	analogValues.INPUT1_ADC0 = (uint32_t)((5000*(ADC0->R[2]))/0xFFF);
	analogValues.INPUT1_ADC1 = (uint32_t)((5000*(ADC1->R[2]))/0xFFF);
	inputStates.input_1 = adcToDiscrete(analogValues.INPUT1_ADC0,analogValues.INPUT1_ADC1, INPUT1);
	analogValues_elacm.INPUT1_ADC0 = (uint8_t)((ADC0->R[2]) >> 4);

	analogValues.INPUT2_ADC0 = (uint32_t)((5000*(ADC0->R[3]))/0xFFF);
	analogValues.INPUT2_ADC1 = (uint32_t)((5000*(ADC1->R[3]))/0xFFF);
	inputStates.input_2 = adcToDiscrete(analogValues.INPUT2_ADC0,analogValues.INPUT2_ADC1, INPUT2);
	analogValues_elacm.INPUT2_ADC0 = (uint8_t)((ADC0->R[3]) >> 4);

	analogValues.INPUT3_ADC0 = (uint32_t)((5000*(ADC0->R[4]))/0xFFF);
	analogValues.INPUT3_ADC1 = (uint32_t)((5000*(ADC1->R[4]))/0xFFF);
	inputStates.input_3 = adcToDiscrete(analogValues.INPUT3_ADC0,analogValues.INPUT3_ADC1, INPUT3);
	analogValues_elacm.INPUT3_ADC0 = (uint8_t)((ADC0->R[4]) >> 4);

	analogValues.INPUT4_ADC0 = (uint32_t)((5000*(ADC0->R[5]))/0xFFF);
	analogValues.INPUT4_ADC1 = (uint32_t)((5000*(ADC1->R[5]))/0xFFF);
	inputStates.input_4 = adcToDiscrete(analogValues.INPUT4_ADC0,analogValues.INPUT4_ADC1, INPUT4);
	analogValues_elacm.INPUT4_ADC0 = (uint8_t)((ADC0->R[5]) >> 4);

	analogValues.INPUT5_ADC0 = (uint32_t)((5000*(ADC0->R[6]))/0xFFF);
	analogValues.INPUT5_ADC1 = (uint32_t)((5000*(ADC1->R[6]))/0xFFF);
	inputStates.input_5 = adcToDiscrete(analogValues.INPUT5_ADC0,analogValues.INPUT5_ADC1, INPUT5);
	analogValues_elacm.INPUT5_ADC0 = (uint8_t)((ADC0->R[6]) >> 4);

	analogValues.INPUT6_ADC0 = (uint32_t)((5000*(ADC0->R[7]))/0xFFF);
	analogValues.INPUT6_ADC1 = (uint32_t)((5000*(ADC1->R[7]))/0xFFF);
	inputStates.input_6 = adcToDiscrete(analogValues.INPUT6_ADC0,analogValues.INPUT6_ADC1, INPUT6);
	analogValues_elacm.INPUT6_ADC0 = (uint8_t)((ADC0->R[7]) >> 4);

}

/*sets the GPIO pin state based on ADC values*/
enum inputStateValue adcToDiscrete(uint32_t adc0, uint32_t adc1, IO_IdTypeDef input)
{
	InputStateTypeDef tempInputState;
	uint32_t adcAverage =0;
	adcAverage = (adc0+adc1)/2;
	int32_t adcDif = (adc0-adc1);
	uint32_t difAbs = adcDif * ((adcDif>0)-(adcDif>0));
	//check that the values are close to each other if not throw an error
	if(ERROR_DIF <= difAbs)
	{
		tempInputState = ERROR;
		inputCurrentState[input].inputStatus =IO_ERR;
	}

	//compute low/high/float and populate State and Status

	if(LOW_THREASHOLD >= adcAverage )
	{
		tempInputState = LOW;
		if (inputCurrentState[input].inputStyle == INPUT_ACTIVE_HIGH)
		{
			inputCurrentState[input].inputStatus = IO_OFF;
		}
		else
		{
			inputCurrentState[input].inputStatus = IO_ON;
		}
	}
	else if (HIGH_THREASHOLD <= adcAverage)
	{
		tempInputState = HIGH;
		if (inputCurrentState[input].inputStyle == INPUT_ACTIVE_HIGH)
		{
			inputCurrentState[input].inputStatus = IO_ON;
		}
		else
		{
			inputCurrentState[input].inputStatus = IO_OFF;
		}
	}
	else
	{
		tempInputState = FLOAT;
		inputCurrentState[input].inputStatus = IO_OFF;
	}

	inputCurrentState[input].inputState = tempInputState;


	return tempInputState;

}

twoBitIODefines getInputStatus(IO_IdTypeDef input)
{
	if(input>INPUT6)
	{
		return IO_ERR;
	}
	return inputCurrentState[input].inputStatus;


}

