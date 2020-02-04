/*
 * pwm_input.c
 *
 *  Created on: Jan 22, 2020
 *      Author: ldanzer
 */


#include "pwm_input.h"
#include "ftm_hw_access.h"
#include "S32K144.h"

uint16_t	input3HighCount = 0, input3LowCount = 0, input4HighCount =0, input4LowCount=0;
uint16_t	input3HighStart = 0, input3LowStart = 0, input3HighEnd = 0, input3LowEnd =0;
uint16_t	input4HighStart = 0, input4LowStart = 0, input4HighEnd = 0, input4LowEnd =0;
uint32_t input3Period = 0, input4Period = 0;
float lastGoodDuty3 =0, lastGoodDuty4;

void FTM1_init(void)
{

	//setup the FTM module
	FTM_DRV_InitModule(FTM1, FTM_CLOCK_DIVID_BY_4);


	//set the inputs to trigger on rising and falling edges and their IRQ
	FTM1->CONTROLS[2].CnSC =  FTM_CnSC_ELSA_MASK | FTM_CnSC_ELSB_MASK | FTM_CnSC_CHIE_MASK;
	INT_SYS_EnableIRQ(g_ftmIrqId[1][2]);

	FTM1->CONTROLS[3].CnSC =  FTM_CnSC_ELSA_MASK | FTM_CnSC_ELSB_MASK | FTM_CnSC_CHIE_MASK;
	INT_SYS_EnableIRQ(g_ftmIrqId[1][3]);


	//reset the counter
	FTM1->CNT =0;
	FTM1->MOD = 0xFFFF;

	//turn the FTM on
	FTM_DRV_SetClockSource(FTM1, FTM_CLOCK_SOURCE_SYSTEMCLK);

}

void FTM1_Ch2_Ch3_IRQHandler(void)
{
	//Handle the FTM1 Channel2 = INPUT3 = Height1
	if(FTM_DRV_HasChnEventOccurred(FTM1, 2))
	{
		//check if we just measured the high or low state
		if((((FTM1)->CONTROLS[2].CnSC) & FTM_CnSC_CHIS_MASK) != 0U)
		{
			//the input is now high, so the current time is the low count
			input3HighStart = FTM1->CONTROLS[2].CnV;
			input3LowEnd = input3HighStart;


			input3LowCount = input3LowEnd - input3LowStart;

		}
		else
		{
			//the input is now low so the current time is the High count
			input3LowStart = FTM1->CONTROLS[2].CnV;
			input3HighEnd = input3LowStart;


			input3HighCount = input3HighEnd - input3HighStart;

			//we also need to sum the total counts once per cycle
			input3Period = input3HighCount + input3LowCount;
		}


		//clear the channel flag
		FTM_DRV_ClearChnEventFlag(FTM1, 2);
	}




	//Handle the FTM1 Channel3 = INPUT4 = Height2
	if((((FTM1)->CONTROLS[3].CnSC) & FTM_CnSC_CHF_MASK) != 0U)
	{
		//check if we just measured the high or low state
		if((((FTM1)->CONTROLS[3].CnSC) & FTM_CnSC_CHIS_MASK) != 0U)
		{
			//the input is now high, so the current time is the low count
			input4HighStart = FTM1->CONTROLS[3].CnV;
			input4LowEnd = input4HighStart;


			input4LowCount = input4LowEnd - input4LowStart;

		}
		else
		{
			//the input is now low so the current time is the High count
			input4LowStart = FTM1->CONTROLS[3].CnV;
			input4HighEnd = input4LowStart;


			input4HighCount = input4HighEnd - input4HighStart;

			//we also need to sum the total counts once per cycle
			input4Period = input4HighCount + input4LowCount;
		}


		//clear the channel flag
		FTM_DRV_ClearChnEventFlag(FTM1, 3);
	}


}


float getInput3DutyCycle(void)
{

	if ((40000 < input3Period) && (input3Period < 70000))
	{

			lastGoodDuty3 = (((float)input3HighCount/(float)input3Period) *100);
			return lastGoodDuty3;

	}
	else
	{
		//error condtion
		return lastGoodDuty3;
	}
}

float getInput4DutyCycle(void)
{

	if ((40000 < input4Period) && (input4Period < 70000))
	{
		lastGoodDuty4 = (((float)input4HighCount/(float)input4Period) *100);
		return lastGoodDuty4;
	}
	else
	{
		//error condtion
		return lastGoodDuty4;
	}
}
