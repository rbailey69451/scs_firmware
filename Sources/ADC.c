/*--Includes--*/

#include "ADC.h"
#include "FreeRTOS.h"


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

	//initialize the channel structure on ADC0
	struct channel * chanptr1 = &channel1;
	channel1.selIndex = 3;
	channel1.name = BATT_VALUE0;
	struct channel * chanptr2 = &channel2;
	channel2.selIndex = 2;
	channel2.name = CURRENT_VALUE0;
	struct channel * chanptr3 = &channel3;
	channel3.selIndex = 6;
	channel3.name = INPUT1_ADC0;
	struct channel * chanptr4 = &channel4;
	channel4.selIndex = 7;
	channel4.name = INPUT2_ADC0;
	struct channel * chanptr5 = &channel5;
	channel5.selIndex = 12;
	channel5.name = INPUT3_ADC0;
	struct channel * chanptr6 = &channel6;
	channel6.selIndex = 13;
	channel6.name = INPUT4_ADC0;
	struct channel * chanptr7 = &channel7;
	channel7.selIndex = 14;
	channel7.name = INPUT5_ADC0;
	struct channel * chanptr8 = &channel8;
	channel8.selIndex = 15;
	channel8.name = INPUT6_ADC0;

	currentADC0_channel = chanptr1;

	chanptr1->next = chanptr2;
	chanptr2->next = chanptr3;
	chanptr3->next = chanptr4;
	chanptr4->next = chanptr5;
	chanptr5->next = chanptr6;
	chanptr6->next = chanptr7;
	chanptr7->next = chanptr8;
	chanptr8->next = chanptr1;

	//initialize the channel structure on ADC1
	channel1_1.selIndex = 4;
	channel1_1.name = BATT_VALUE1;
	chanptr1 = &channel1_1;
	channel2_1.selIndex = 5;
	channel2_1.name = CURRENT_VALUE1;
	chanptr2 = &channel2_1;
	channel3_1.selIndex = 0;
	channel3_1.name = INPUT1_ADC1;
	chanptr3 = &channel3_1;
	channel4_1.selIndex = 1;
	channel4_1.name = INPUT2_ADC1;
	chanptr4 = &channel4_1;
	channel5_1.selIndex = 2;
	channel5_1.name = INPUT3_ADC1;
	chanptr5 = &channel5_1;
	channel6_1.selIndex = 3;
	channel6_1.name = INPUT4_ADC1;
	chanptr6 = &channel6_1;
	channel7_1.selIndex = 6;
	channel7_1.name = INPUT5_ADC1;
	chanptr7 = &channel7_1;
	channel8_1.selIndex = 7;
	channel8_1.name = INPUT6_ADC1;
	chanptr8 = &channel8_1;

	currentADC1_channel = chanptr1;

	chanptr1->next = chanptr2;
	chanptr2->next = chanptr3;
	chanptr3->next = chanptr4;
	chanptr4->next = chanptr5;
	chanptr5->next = chanptr6;
	chanptr6->next = chanptr7;
	chanptr7->next = chanptr8;
	chanptr8->next = chanptr1;

	ADC_config_init();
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
  	ADC0->SC2 = 0x00000000;         /* ADTRG=0: SW trigger */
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
  	ADC1->SC2 = 0x00000000;         /* ADTRG=0: SW trigger */
  	                                /* ACFE,ACFGT,ACREN=0: Compare func disabled */
  	                                /* DMAEN=0: DMA disabled */
  	                                /* REFSEL=0: Voltage reference pins= VREFH, VREEFL */
  	ADC1->SC3 = 0x00000010;         /* [7]CAL=1: start calibration sequence */
    	                            /* ADCO=0: One conversion performed */
                                    /* AVGE,AVGS=0: HW average function disabled */
	/*                                                                   */
}

/*
 * Function: convertADCChan
 * Input: 	ADC0 currentChannelIndex, ADC1 currentChannelIndex
 * Return: 	void
 * Notes: 	Initiates a conversion process on the input channel indices (both CPU ADC's)
 */
void convertAdcChan(uint16_t adc0Chan, uint16_t adc1Chan)
{
	//start conversion on the 2 ADC's
  	/* For SW trigger mode, SC1[0] is used */
  	ADC0->SC1[0]&=~ADC_SC1_ADCH_MASK;	      /* Clear prior ADCH bits */
  	ADC0->SC1[0] = ADC_SC1_ADCH(adc0Chan);   /* Initiate Conversion*/

  	ADC1->SC1[0]&=~ADC_SC1_ADCH_MASK;	      /* Clear prior ADCH bits */
  	ADC1->SC1[0] = ADC_SC1_ADCH(adc1Chan);   /* Initiate Conversion*/
}

/*
 * Function: runADC_convert
 * Input: 	RTOS function parameters (none)
 * Return: 	void
 * Notes: 	repeating ADC RTOS task that both reads the current ADC channels 
 *			and starts new ADC conversion processes
 */
void runADC_convert(void *parameters)
{
	for( ;; )
	{
		//check that the current channel pointers both exist
		if(currentADC0_channel != NULL && currentADC1_channel != NULL)
		{
			//make sure the adc's have been initialized
			if(!init_adc)
			{
				bool isrunning = check_is_adc_running();
				//check if the ADC's are currently running (conversion is progress)
				if(!isrunning)
				{
					//read the current adc registers into the channel structure
					read_adc_chx();
					//start converting from both adc's to the current channel
					uint16_t selIndexADC0 = currentADC0_channel->selIndex;
					uint16_t selIndexADC1 = currentADC1_channel->selIndex;
					convertAdcChan(selIndexADC0, selIndexADC1);
				}
			}

			//first run, check that the configuration bits have been cleared and is initialization phase
			else if(ADC0->SC3 == 0 && ADC1->SC3 == 0 && init_adc)
			{
				init_adc = false; //first run is over, set the init bit and start the first conversion
				convertAdcChan(currentADC0_channel->selIndex, currentADC1_channel->selIndex);
			}
		}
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
	uint8_t adc0Complete = ((ADC0->SC1[0] & ADC_SC1_COCO_MASK)>>ADC_SC1_COCO_SHIFT);
	uint8_t adc1Complete = ((ADC1->SC1[0] & ADC_SC1_COCO_MASK)>>ADC_SC1_COCO_SHIFT);
	//returns running if either ADC is current running || == 0
	return (adc0Complete == 0 || adc1Complete == 0);
}


/*
 * Function: read_adc_chx
 * Input: 	none
 * Return: 	void
 * Notes: 	Reads the ADC register values into the correct place in the ADC channel structure
 */
void read_adc_chx(void)
{
	if(currentADC0_channel != NULL && currentADC1_channel != NULL)
	{
		uint16_t adc_result1=0;
		uint16_t adc_result2=0;

		adc_result1 = ADC0->R[0];
		adc_result2 = ADC1->R[0];
		adc_result1 = (uint32_t) ((5000*adc_result1)/0xFFF);
		adc_result2 = (uint32_t) ((5000*adc_result2)/0xFFF);

		//get the current channels Name save the read data in the corresponding variable
  		enum pinName channelName = currentADC0_channel->name;
  		switch(channelName)
  		{
  			case BATT_VALUE0 :
  				analogValues.BATT_VALUE0 = (uint32_t)adc_result1;
  				analogValues.BATT_VALUE1 = (uint32_t)adc_result2;
  				break;
  			case CURRENT_VALUE0 :
  				analogValues.CURRENT_VALUE0 = (uint32_t)adc_result1;
  				analogValues.CURRENT_VALUE1 = (uint32_t)adc_result2;
  				break;
  			case INPUT1_ADC0 :
  				analogValues.INPUT1_ADC0 = (uint32_t)adc_result1;
  				analogValues.INPUT1_ADC1 = (uint32_t)adc_result2;
  				break;
  			case INPUT2_ADC0 :
  				analogValues.INPUT2_ADC0 = (uint32_t)adc_result1;
  				analogValues.INPUT2_ADC1 = (uint32_t)adc_result2;
  				break;
  			case INPUT3_ADC0 :
  				analogValues.INPUT3_ADC0 = (uint32_t)adc_result1;
  				analogValues.INPUT3_ADC1 = (uint32_t)adc_result2;
  				break;
  			case INPUT4_ADC0 :
  				analogValues.INPUT4_ADC0 = (uint32_t)adc_result1;
  				analogValues.INPUT4_ADC1 = (uint32_t)adc_result2;
  				break;
  			case INPUT5_ADC0 :
  				analogValues.INPUT5_ADC0 = (uint32_t)adc_result1;
  				analogValues.INPUT5_ADC1 = (uint32_t)adc_result2;
  				break;
  			case INPUT6_ADC0 :
  				analogValues.INPUT6_ADC0 = (uint32_t)adc_result1;
  				analogValues.INPUT6_ADC1 = (uint32_t)adc_result2;
  				break;
  			default : 
  				analogValues.BATT_VALUE0 = (uint32_t)adc_result1;
  				analogValues.BATT_VALUE1 = (uint32_t)adc_result2;
  				break;
  		}
  		//once a read is complete move the pointer to the next channel
  		currentADC0_channel = currentADC0_channel->next;
  		currentADC1_channel = currentADC1_channel->next;
	}	
}
