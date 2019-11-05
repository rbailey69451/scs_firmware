/*
 * CAN1.c
 *
 * Edited by R. Bailey
 * 3/21/19
 *
 *
 * Edited by Chris Nee
 * 2/6/19
 *
 *  Created on: Jan 8, 2019
 *      Author: dskinner
 */

#include "string.h"
#include "FreeRTOS.h"
#include "flexcan_driver.h"
#include "ftm_ic_driver.h"
#include "CAN1.h"
#include "ECP_MASTER_DEFS.h"
#include "canCom1.h"
#include "pins_driver.h"
#include "CANMapping.h"
#include "Valves.h"
#include "pwrMan1.h"
#include "timers.h"
#include "flash_driver.h"

/*
 * Height sensor include files
 */

#include "S32K144.h"


/*******************************************************************************
 * Local functions for the height sensor
 *******************************************************************************/
void clock_configuration(void);
void port_configuration(void);
void FTM1_PWM_init(void);
void FTM1_PWM_set_duty(uint16_t duty_cycle_ptc);
void FTM1_PWM_set_period(uint16_t duty_ticks);
void FTM1_PWM_period_set(uint16_t period_ticks);
void FTM1_PWM_SW_synchronization(void);
void FTM1_PWM_start(void);
void FTM1_PWM_stop(void);

/*--Defines--*/

#define CAN_INST_2 1	/*CAN instance 2 (channel 2)*/
#define STATUS1_TX_MB 8	/*Status 1  Message Buffer*/
#define STATUS2_TX_MB 9 /*Status 2 Message Buffer*/
#define STATUS3_TX_MB 10 /*Status 2 Message Buffer*/
#define STATUS1_RX_MB 0	/*Status 1  Message Buffer*/

#define mainONE_SHOT_TIMER_PERIOD pdMS_TO_TICKS( 5000 )
#define mainONE_SHOT_TIMER_PERIOD2 pdMS_TO_TICKS( 2000 )
/*adding PWM over FTM
 *
 */

#define PWM_OVER_FTM
#define PWM_OVER_EMIOS
#define PWM_OVER_ETIMER
/*
 * flash variables declared here
 */
  /* Write your local variable definition here */
    status_t ret;        /* Store the driver APIs return code */
    uint32_t address;
    uint32_t size;
    uint32_t failAddr;
    uint32_t i,j;
    TickType_t	temp1;
    flash_callback_t pCallBack;



/* Declare a FLASH config struct which initialized by FlashInit, and will be used by all flash operations */
flash_ssd_config_t flashSSDConfig;

/* Data source for program operation */
#define BUFFER_SIZE         0x100u          /* Size of data source */
uint8_t sourceBuffer[BUFFER_SIZE];

/* Function declarations */
void CCIF_Handler(void);


/*--Global Variables--*/
TaskHandle_t StatusHandle;
uint8_t functionStatus[CAL_VARIENTS+1];
uint8_t digitalStatus[6] = {0};
flexcan_data_info_t statData;

QueueHandle_t xQueue1;
port_interrupt_config_t temp;
pins_channel_type_t temp1;
pins_channel_type_t temp2;
uint8_t sleep_flag, intcounter,beenhere1,beenhere2,beenhere3;
/*
 * Global variables - task handles
 */

TaskHandle_t	can1_send;
TaskHandle_t	can1_rec;
TaskHandle_t	convert_acd;
TaskHandle_t	valve_tran;
TaskHandle_t	valve_state;



const flexcan_user_config_t canCom1_Config_freez = {
    .fd_enable = false,
    .pe_clock = FLEXCAN_CLK_SOURCE_OSC,
    .max_num_mb = 16,
    .num_id_filters = FLEXCAN_RX_FIFO_ID_FILTERS_8,
    .is_rx_fifo_needed = true,
    .flexcanMode = FLEXCAN_FREEZE_MODE,
    .payload = FLEXCAN_PAYLOAD_SIZE_8,
    .bitrate = {
        .propSeg = 7,
        .phaseSeg1 = 4,
        .phaseSeg2 = 1,
        .preDivider = 0, //this preDiv is designed to get PEclock/(preDivider+1)=8mhz
        .rJumpwidth = 1
    },
    .bitrate_cbt = {
        .propSeg = 7,
        .phaseSeg1 = 4,
        .phaseSeg2 = 1,
        .preDivider = 0,
        .rJumpwidth = 1
    },
    .transfer_type = FLEXCAN_RXFIFO_USING_INTERRUPTS,
    .rxFifoDMAChannel = 0U
};

const flexcan_user_config_t canCom1_Config_disable = {
    .fd_enable = false,
    .pe_clock = FLEXCAN_CLK_SOURCE_OSC,
    .max_num_mb = 16,
    .num_id_filters = FLEXCAN_RX_FIFO_ID_FILTERS_8,
    .is_rx_fifo_needed = true,
    .flexcanMode = FLEXCAN_DISABLE_MODE,
    .payload = FLEXCAN_PAYLOAD_SIZE_8,
    .bitrate = {
        .propSeg = 7,
        .phaseSeg1 = 4,
        .phaseSeg2 = 1,
        .preDivider = 0, //this preDiv is designed to get PEclock/(preDivider+1)=8mhz
        .rJumpwidth = 1
    },
    .bitrate_cbt = {
        .propSeg = 7,
        .phaseSeg1 = 4,
        .phaseSeg2 = 1,
        .preDivider = 0,
        .rJumpwidth = 1
    },
    .transfer_type = FLEXCAN_RXFIFO_USING_INTERRUPTS,
    .rxFifoDMAChannel = 0U
};



/*--Prototypes--*/
void checkForValve(uint8_t ,  controlTypeNames );

/*--CODE--*/


/*
 * Interrupt service routine for sleep - serviced the PTE4 interrupt generated
 * by activity on the CAN bus when we are asleep
 */
void SleepISR(void)
{
    /* Clear button IRQ flag */
    PINS_DRV_ClearPortIntFlagCmd(PORTE);

    //set the sleep flag to wake up - signal to idle mode in rtos.c
//    sleep_flag=WAKEUP;

    //DEBUG stuff
    intcounter++;
}

/*
 * timer service routine for sleep delay
 */
static void prvOneShotTimerCallback2( TimerHandle_t xTimer )
{
// set the sleep flag to go to sleep state which tells the idle task to put the ECP to sleep
//	sleep_flag=GO_TO_SLEEP;
	if(sleep_flag == GO_TO_SLEEP)
	{
// suspend all tasks.  this will force the scheduler to run the idle task
// which put us to sleep

		vTaskSuspend(can1_send);
		vTaskSuspend(convert_acd);
		vTaskSuspend(valve_tran);
		vTaskSuspend(valve_state);
		vTaskSuspend(can1_rec);
	}
	xTimerStop(xOneShotTimer2,0);
}

/*
 * timer service routine for sleep/wakeup verification
 */
static void prvOneShotTimerCallback( TimerHandle_t xTimer )
{
	if(sleep_flag == WAKEING)
	{
		beenhere3++;
// set the sleep flag to go to sleep state which tells the idle task to put the ECP to sleep
		sleep_flag=GO_TO_SLEEP;
// suspend this task.  this will force the scheduler to run the idle task
// which put us to sleep
		vTaskSuspend(can1_send);
		vTaskSuspend(can1_rec);
		xTimerStop(xOneShotTimer,0);
	}
}


void GoToSleep(void)
{
/*
* this procedure puts the ECP to sleep and wakes on transition (high to low) on the CAN receive pin.
* the following are the steps required
* 		1)	Deinit CAN
* 		3)	Set CAN receive pin to interrupt on transition to low
* 		4)	set power system to VLPS
* 	the system should be asleep
*/

// DEBUG stuff - remove for flight
	temp = PINS_DRV_GetPinIntSel(PORTE,4);
	temp1 = PINS_DRV_GetPinsDirection(PTE);
	temp2 = PINS_DRV_ReadPins(PTE);

// kill the CAN interface
	MCALstatus = FLEXCAN_DRV_Deinit(CAN_INST_1);

//set and enable the interrupt for the CAN rx pin.  Enable high to low transition for an interrupt
	PINS_DRV_SetPinIntSel(PORTE, 4, PORT_INT_FALLING_EDGE);
    PINS_DRV_ClearPortIntFlagCmd(PORTE);
	INT_SYS_EnableIRQ(PORTE_IRQn);


// set sleep status to SLEEPING
	sleep_flag=SLEEPING;

// and finally set the power system to VLPS - "sleep deeply" and wait for an interrupt generated by
// a high to low transition on CAN receive pin
	retV = POWER_SYS_SetMode(VLPS, POWER_MANAGER_POLICY_AGREEMENT);
}

/*
 * Function: CAN1_Init
 * Input: 	none
 * Return: 	AppStatus - did function succeed?
 * Notes: 	Setup CAN1 to operate on DTNA Exterior CAN
 */

AppStatusTypeDef CAN1_Init(void)
{
	AppStatusTypeDef AppStatus = APP_OK;
	status_t MCALstatus;
	BaseType_t RTOSstatus;

	beenhere1 = 0;
	beenhere2 = 0;
	beenhere3 = 0;




    /* Always initialize the driver before calling other functions */
    ret = FLASH_DRV_Init(&Flash1_InitConfig0, &flashSSDConfig);
    DEV_ASSERT(STATUS_SUCCESS == ret);

    /* Configure FlexRAM as EEPROM if it is currently used as traditional RAM */
    if (flashSSDConfig.EEESize == 0u)
    {

    ret = FLASH_DRV_DEFlashPartition(&flashSSDConfig, 0x02u, 0x08u, 0x0, false, true);
    DEV_ASSERT(STATUS_SUCCESS == ret);

    // Re-initialize the driver to update the new EEPROM configuration
    ret = FLASH_DRV_Init(&Flash1_InitConfig0, &flashSSDConfig);
    DEV_ASSERT(STATUS_SUCCESS == ret);
    }

    /* Make FlexRAM available for EEPROM */
    ret = FLASH_DRV_SetFlexRamFunction(&flashSSDConfig, EEE_ENABLE, 0x00u, NULL);
    DEV_ASSERT(STATUS_SUCCESS == ret);




/* Init source data
    for (i = 0u; i < BUFFER_SIZE; i++)
    {
        sourceBuffer[i] = i;
    }
    address = flashSSDConfig.EERAMBase;
    size = sizeof(uint32_t);
    ret = FLASH_DRV_EEEWrite(&flashSSDConfig, address, size, sourceBuffer);
    DEV_ASSERT(STATUS_SUCCESS == ret);
*/





	/*init using NXP libraries*/
	MCALstatus = FLEXCAN_DRV_Init(CAN_INST_1, &canCom1_State, &canCom1_InitConfig0);

    INT_SYS_InstallHandler(PORTE_IRQn, SleepISR, (isr_t *)0);


    /* Create the one shot timer, storing the handle to the created timer in xOneShotTimer. */
    xOneShotTimer = xTimerCreate(
    /* Text name for the software timer - not used by FreeRTOS. */
    "OneShot",
    /* The software timer's period in ticks. */
    mainONE_SHOT_TIMER_PERIOD,
    /* Setting uxAutoRealod to pdFALSE creates a one-shot software timer. */
    pdFALSE,
    /* This example does not use the timer id. */
    0,
    /* The callback function to be used by the software timer being created. */
    prvOneShotTimerCallback );

    /* Create the one shot timer, storing the handle to the created timer in xOneShotTimer. */
    xOneShotTimer2 = xTimerCreate(
    /* Text name for the software timer - not used by FreeRTOS. */
    "OneShot",
    /* The software timer's period in ticks. */
    mainONE_SHOT_TIMER_PERIOD2,
    /* Setting uxAutoRealod to pdFALSE creates a one-shot software timer. */
    pdFALSE,
    /* This example does not use the timer id. */
    0,
    /* The callback function to be used by the software timer being created. */
    prvOneShotTimerCallback2 );


	if(STATUS_SUCCESS != MCALstatus)
	{
		AppStatus = APP_ERROR;
	}
	return AppStatus;
}

/*
 * Function: CAN1_Rec_Init
 * Input: 	none
 * Return: 	none
 * Notes: 	Setup FIFO receive ID's to operate on DTNA Exterior CAN
 */
void CAN1_Rec_Init(void)
{
	// set ID table elements, specifies an IDs to be used as acceptance criteria for the FIFO
    const flexcan_id_table_t IDTable[] = {
		{
			.isRemoteFrame = 0U,
			.isExtendedFrame = true,
			.id = SCA_C23_AR_ID
		},
		{
			.isRemoteFrame = 0U,
			.isExtendedFrame = true,
			.id = XMC_C09_AR_ID
		},
		{
			.isRemoteFrame = 0U,
			.isExtendedFrame = true,
			.id = XMC_C12_ID
		},
		{
			.isRemoteFrame = 0U,
			.isExtendedFrame = true,
			.id = SCA_C2			// DEBUG - remove for flight
		},
		{
			.isRemoteFrame = 0U,
			.isExtendedFrame = true,
			.id = ECP_CAL
		},
		{
			.isRemoteFrame = 0U,
			.isExtendedFrame = true,
			.id = 0
		},
		{
			.isRemoteFrame = 0U,
			.isExtendedFrame = true,
			.id = 0
		},
		{
			.isRemoteFrame = 0U,
			.isExtendedFrame = true,
			.id = 0
		}
	};


	FLEXCAN_DRV_ConfigRxFifo(CAN_INST_1, FLEXCAN_RX_FIFO_ID_FORMAT_A, IDTable);

}

/*
 * Task: CAN1_RecieveMessage
 * Input: 	vTaskCreate argument
 * Return: 	none
 * Notes: 	task for periodically checking for a received message and
 *			sending it forward on the task queue
 */
void CAN1_RecieveMessage(void * parameters)
{
	status_t rxStatus2;
	xQueue1 = ( QueueHandle_t) parameters;;

	canMessageType messageStruct;
	flexcan_msgbuff_t recievedData;
	uint8_t bitFieldValue;

/***************************************************
*			Start CODE
*
*			Initialize the CAN 1 interface for FIFO receive operation
*
**************************************************/

	CAN1_Rec_Init();

	for( ;; )
	{
		if (sleep_flag == SLEEPING)
		{
			xTimerStart(xOneShotTimer,0);
			sleep_flag = WAKEING;
		}

		xTimerReset(xOneShotTimer2,0);

/* Start receive data after a Rx FIFO interrupt occurs */
		FLEXCAN_DRV_RxFifo(CAN_INST_1, &recievedData);

/* Wait until the previous FlexCAN receive is completed */
		while(FLEXCAN_DRV_GetTransferStatus(CAN_INST_1, STATUS1_RX_MB) == STATUS_BUSY);

// copy data from CAN message to message structure for processing by the following code
		messageStruct.messageID = recievedData.msgId;
// TODO: FIx length from hard define of 8
		memcpy (&messageStruct.data,&recievedData.data,8);
		beenhere1++;
		bitFieldValue = 0;

		if(messageStruct.messageID == SCA_C23_AR_ID)
		{
			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.CRC_SG_SCA_C23_AR_Pkt;
			//do nothing with this for now

			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.SQC_SG_SCA_C23_AR_Pkt;
			//do nothing with this for now


			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.SuspDmpApplySol_Cmd_SCA;
			checkForValve(bitFieldValue, SuspDmpApplySol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.SuspDmpRaiseSol_Cmd_SCA;
			checkForValve(bitFieldValue, SuspDmpRaiseSol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.SuspDmpRelsSol_Cmd_SCA;
			checkForValve(bitFieldValue, SuspDmpRelsSol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.PTO_3_Sol_Cmd_SCA;
			checkForValve(bitFieldValue, PTO_3_Sol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.PTO_2_Sol_Cmd_SCA;
			checkForValve(bitFieldValue, PTO_2_Sol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.PTO_1_Sol_Cmd_SCA;
			checkForValve(bitFieldValue, PTO_1_Sol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.KPinRelSol_Cmd_SCA;
			checkForValve(bitFieldValue, KPinRelSol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.DiffLkRA3_Sol_Cmd_SCA;
			checkForValve(bitFieldValue, DiffLkRA3_Sol_Cmd_SCA);
			//start bits 32 - 64
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.DiffLkRA2_Sol_Cmd_SCA;
			checkForValve(bitFieldValue, DiffLkRA2_Sol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.DiffLkRA1_Sol_Cmd_SCA;
			checkForValve(bitFieldValue, DiffLkRA1_Sol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.DiffLkIAR_Sol_Cmd_SCA;
			checkForValve(bitFieldValue, DiffLkIAR_Sol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.DiffLkIAF_Sol_Cmd_SCA;
			checkForValve(bitFieldValue, DiffLkIAF_Sol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.AirSldFthWhlSol_Cmd_SCA;
			checkForValve(bitFieldValue, AirSldFthWhlSol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.ActvLubMgmtSol_Cmd_SCA;
			checkForValve(bitFieldValue, ActvLubMgmtSol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.BrkChkSol_Dmd_SCA;
			checkForValve(bitFieldValue,  BrkChkSol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.PTO_1_SolOff_Cmd_SCA;
			checkForValve(bitFieldValue, PTO_1_SolOff_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.PTO_2_SolOff_Cmd_SCA;
			checkForValve(bitFieldValue, PTO_2_SolOff_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.PTO_3_SolOff_Cmd_SCA;
			checkForValve(bitFieldValue, PTO_3_SolOff_Cmd_SCA);

			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.OptAirSw1_Cmd_SCA;
			checkForValve(bitFieldValue, OptAirSw1_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.OptAirSw2_Cmd_SCA;
			checkForValve(bitFieldValue, OptAirSw2_Cmd_SCA);

			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.WnchBrkSol_Cmd_SCA;
			checkForValve(bitFieldValue, WnchBrkSol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.TrlrHldSol_Cmd_SCA;
			checkForValve(bitFieldValue, TrlrHldSol_Cmd_SCA);
		}
		else if(messageStruct.messageID == XMC_C09_AR_ID)
		{

		}
		else if(messageStruct.messageID == XMC_C12_ID)
		{
			bitFieldValue = messageStruct.data.data0_32bits.xmc_c12.values.TwoSpdAxleSol_Cmd_XMC;
			checkForValve(bitFieldValue, TwoSpdAxleSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data0_32bits.xmc_c12.values.TGB_FA_PrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_FA_PrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data0_32bits.xmc_c12.values.TGB_RA_PrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_RA_PrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data0_32bits.xmc_c12.values.TGB_HiRngPrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_HiRngPrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data0_32bits.xmc_c12.values.TGB_LoRngPrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_LoRngPrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data0_32bits.xmc_c12.values.TGB_NeuRngPrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_NeuRngPrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data0_32bits.xmc_c12.values.TGB_FA_Sol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_FA_Sol_Cmd_XMC);
			//start bits 32 - 64
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.TGB_RA_Sol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_RA_Sol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.TGB_HiRngSol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_HiRngSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.TGB_LoRngSol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_LoRngSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.TGB_NeuRngSol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_NeuRngSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.LiftAxle1Sol_Cmd_XMC;
			checkForValve(bitFieldValue, LiftAxle1Sol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.LiftAxle2Sol_Cmd_XMC;
			checkForValve(bitFieldValue, LiftAxle2Sol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.LiftAxle3Sol_Cmd_XMC;
			checkForValve(bitFieldValue, LiftAxle3Sol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.LiftAxle4Sol_Cmd_XMC;
			checkForValve(bitFieldValue, LiftAxle4Sol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.AuxTxUndrDrvPrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, AuxTxUndrDrvPrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.AuxTxLoPrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, AuxTxLoPrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.AuxTxNeuPrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, AuxTxNeuPrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.AuxTxOverDrvPrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, AuxTxOverDrvPrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.AuxTxHiPrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, AuxTxHiPrtSol_Cmd_XMC);

		}
		else if(messageStruct.messageID == SCA_C2)
		{
/*
* check to see if its a sleep command - IgnSw_Stat_SCA == 0
* else its a wakeup command
*/
			bitFieldValue = messageStruct.data.data0_32bits.sca_c2.values.IgnSw_Stat_SCA;
			if (bitFieldValue == 0 && sleep_flag == AWAKE)
			{
				sleep_flag=GO_TO_SLEEP;
				// start the sleep delay timer
				xTimerStart(xOneShotTimer2,0);
			}
			if (bitFieldValue == 1 && ( sleep_flag == SLEEPING || sleep_flag == WAKEING))
			{
	// its a wake-up command. resume all scheduler tasks and set the sleep flag to awake
				taskENTER_CRITICAL();
				vTaskResume(can1_send);
				vTaskResume(convert_acd);
				vTaskResume(valve_tran);
				vTaskResume(valve_state);
				sleep_flag=AWAKE;
				xTimerStop(xOneShotTimer,0);
				taskEXIT_CRITICAL();
			}

		}
		else if(messageStruct.messageID == ECP_CAL)
		{
			solenoidMap[0] = messageStruct.data.data0_32bits.ecp_cal.values.Sol_Cal1;
			solenoidMap[1] = messageStruct.data.data0_32bits.ecp_cal.values.Sol_Cal2;
			solenoidMap[2] = messageStruct.data.data0_32bits.ecp_cal.values.Sol_Cal3;
			solenoidMap[3] = messageStruct.data.data0_32bits.ecp_cal.values.Sol_Cal4;
			solenoidMap[4] = messageStruct.data.data32_64bits.ecp_cal.values.Sol_Cal5;
			solenoidMap[5] = messageStruct.data.data32_64bits.ecp_cal.values.Sol_Cal6;

	// This is really ugly but good enough for now to remember the delay prior to sleep
			solenoidMap[19] = messageStruct.data.data32_64bits.ecp_cal.values.Ignition_Time_Cal;

		    address = flashSSDConfig.EERAMBase;
		    size = sizeof(solenoidMap);
		    ret = FLASH_DRV_EEEWrite(&flashSSDConfig, address, size, solenoidMap);
		    DEV_ASSERT(STATUS_SUCCESS == ret);


			for(uint32_t i = 0; i < TOT_NUM_SOLINOIDS; i++)
			{
				//for each in the VEPSING table check if this valve exists in the ECP
					valveCurrentStates[i].valveState = VALVE_UNKNOWN;
					valveCurrentStates[i].valveTransitionState = VALVE_IDLE;
					valveCurrentStates[i].controlName = solenoidMap[i];
			}
			if ( solenoidMap[19] > 0)
			{
				temp1 = pdMS_TO_TICKS( solenoidMap[19]*1000 );

			}
			else
			{
				temp1 = pdMS_TO_TICKS( 10 );

			}

			xTimerChangePeriod(xOneShotTimer2, temp1 ,0);
		}

	}
}

/***************************************************************************
 *
 *	takes in a message command (containing command name) and a bitfield value
 *	if command was found in the VEPSING table, a message command is sent to the queue
 *
 ******************************************************************************/
void checkForValve(uint8_t bitFieldValue, controlTypeNames commandName)
{

	controlTypeNames solenoidControlName;
	valveStartParam controlMessage;
	BaseType_t sent;

	for(uint32_t i = 0; i < NUM_SOLENOIDS_BOARD; i++)
	{
		if(solenoidMap[i] != NONE )
		{
			if(solenoidMap[i] == commandName
					&& ( bitFieldValue == DISENGG || bitFieldValue == ENGG)) //control name matches the valve
			{
				controlMessage.Valve = i+1;	// loop counter+1 represents the valve number

				if(bitFieldValue == DISENGG)
				{
					controlMessage.ValveDir = VALVE_CLOSED;
				}
				else
				{
					controlMessage.ValveDir = VALVE_OPEN;
				}

				// Check to see if the valve is in the correct commanded state
				if (valveCurrentStates[i].valveState != controlMessage.ValveDir)
				{
					beenhere2++;
					UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
					sent = xQueueSend( xQueue1, &controlMessage, 0 );	// valve states are different so send the command to valves.c
				}
			}
		}
	}

}

void initVEPS()
{
	/* Define the Physical ID's
	** This would be located in flash later
	*/
	ecp_ids[0].isActive = true;
	ecp_ids[0].physicalID = 0xF1F1;
//	ecp_ids[0].functionalID = 0xA68403023;
	ecp_ids[1].isActive = true;
	ecp_ids[1].physicalID = 0xF3F3;
	ecp_ids[2].isActive = true;
	ecp_ids[2].physicalID = 0xF4F4;

	for(int i = 3; i < NUM_ECPS; i++)
	{
		ecp_ids[i].physicalID = 0;
		ecp_ids[i].isActive = false;
	}

	//define the local physical ID of the ECP
	physicalID = ecp_ids[0].physicalID;
	functionalID = 0xA68403023;


    address = flashSSDConfig.EERAMBase;
    for (i=0; i<20; i++)
    {
    	solenoidMap[i] = *((uint8_t *)(address+i));
    }

	// This is really ugly but good enough for now to remember the delay prior to sleep
	if ( solenoidMap[19] > 0)
	{
		temp1 = pdMS_TO_TICKS( solenoidMap[19]*1000 );

	}
	else
	{
		temp1 = pdMS_TO_TICKS( 10 );

	}

			xTimerChangePeriod(xOneShotTimer2, temp1 ,0);



    initVEPSMap();

}


/*
 * Task: CAN1_SendStatus
 * Input: 	vTaskCreate argument
 * Return: 	none
 * Notes: 	task for periodically sending the status of the ECP
 */
void CAN1_SendStatus(void * argument)
{
	status_t MCALstatus;
	flexcan_data_info_t statData1, statData2, statData3;
	uint8_t payload1[8], payload2[8], payload3[8];

	statData1.data_length = 8;
	statData1.enable_brs = false;
	statData1.fd_enable = false;
	statData1.fd_padding = 0;
	statData1.is_remote = false;
	statData1.msg_id_type = FLEXCAN_MSG_ID_EXT;

	statData2.data_length = 8;
	statData2.enable_brs = false;
	statData2.fd_enable = false;
	statData2.fd_padding = 0;
	statData2.is_remote = false;
	statData2.msg_id_type = FLEXCAN_MSG_ID_EXT;

	statData3.data_length = 8;
	statData3.enable_brs = false;
	statData3.fd_enable = false;
	statData3.fd_padding = 0;
	statData3.is_remote = false;
	statData3.msg_id_type = FLEXCAN_MSG_ID_EXT;

	MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_1, STATUS1_TX_MB, &statData1, ECP_C01_ID);
	MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_1, STATUS2_TX_MB, &statData2, ECP_C02_ID);
	MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_1, STATUS3_TX_MB, &statData3, IMI_stest_ID);

	//while the condition is true, perform these tasks.

	while(1)
	{

		epc_c01.data.data0_32bits.ecpcan1.values.WnchBRKSol_Stat_ECP = get_status(WnchBrkSol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.TrlrHldSol_Stat_ECP = get_status(TrlrHldSol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.SuspDmpApplySol_Stat_ECP = get_status(SuspDmpApplySol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.SuspDmpRaiseSol_Stat_ECP = get_status(SuspDmpRaiseSol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.SuspDmpRelsSol_Stat_ECP = get_status(SuspDmpRelsSol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.PTO_3_Sol_Stat_ECP = get_status(PTO_3_Sol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.PTO_2_Sol_Stat_ECP = get_status(PTO_2_Sol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.PTO_1_Sol_Stat_ECP = get_status(PTO_1_Sol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.KPinRelSol_Stat_ECP = get_status(KPinRelSol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.DiffLkRA3_Sol_Stat_ECP = get_status(DiffLkRA3_Sol_Stat_ECP);

		epc_c01.data.data32_64bits.ecpcan1.values.DiffLkRA2_Sol_Stat_ECP = get_status(DiffLkRA2_Sol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.DiffLkRA1_Sol_Stat_ECP = get_status(DiffLkRA1_Sol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.DiffLkIAR_Sol_Stat_ECP = get_status(DiffLkIAR_Sol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.DiffLkIAR2_Sol_Stat_ECP = get_status(DiffLkIAR2_Sol_Stat_ECP);

		epc_c01.data.data32_64bits.ecpcan1.values.AirSldFthWhlSol_stat_ECP = get_status(AirSldFthWhlSol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.ActvLubMgmtSol_stat_ECP = get_status(ActvLubMgmtSol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.BrkChkSol_Stat_ECP = get_status(BrkChkSol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.AuxTxHiPrtSol_Stat_ECP = get_status(AuxTxHiPrtSol_Stat_ECP);

		epc_c01.data.data32_64bits.ecpcan1.values.AuxTxLoPrtSol_Stat_ECP = get_status(AuxTxLoPrtSol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.AuxTxNeuPrtSol_Stat_ECP = get_status(AuxTxNeuPrtSol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.AuxTxOvrPrtSol_Stat_ECP = get_status(AuxTxOvrDrvPrtSol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.AuxTxUndrPrtSol_Stat_ECP = get_status(AuxTxUndrDrvPrtSol_Stat_ECP);

		epc_c01.data.data32_64bits.ecpcan1.values.LiftAxle1Sol_Stat_ECP = get_status(LiftAxle1Sol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.LiftAxle2Sol_stat_ECP = get_status(LiftAxle2Sol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.LiftAxle3Sol_stat_ECP = get_status(LiftAxle3Sol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.LiftAxle4Sol_stat_ECP = get_status(LiftAxle4Sol_Stat_ECP);

		epc_c02.data.data0_32bits.ecpcan2.values.DigIn1_Stat_ECP = get_status(DigIn1_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.DigIn2_Stat_ECP = get_status(DigIn2_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.DigIn3_Stat_ECP = get_status(DigIn3_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.DigIn4_Stat_ECP = get_status(DigIn4_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.DigIn5_Stat_ECP = get_status(DigIn5_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.DigIn6_Stat_ECP = get_status(DigIn6_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.TGB_FA_PrtSol_Stat_ECP = get_status(TGB_FA_PrtSol_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.TGB_RA_PrtSol_Stat_ECP = get_status(TGB_RA_PrtSol_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.TGB_LoRngPrtSol_Stat_ECP = get_status(TGB_LoRngPrtSol_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.TGB_HiRngPrtSol_Stat_ECP = get_status(TGB_HiRngPrtSol_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.TGB_NeuRngPrtSol_Stat_ECP = get_status(TGB_NeuRngPrtSol_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.TwoSpdAxleSol_Stat_ECP = get_status(TwoSpdAxleSol_Stat_ECP);


		/*send ECP_C01 message*/
		FLEXCAN_DRV_Send(
			CAN_INST_1,
			STATUS1_TX_MB,
		    &statData1,
		    ECP_C01_ID,
			(uint8_t*)&epc_c01.data);

		/*send ECP_C02 message*/
		FLEXCAN_DRV_Send(
			CAN_INST_1,
			STATUS2_TX_MB,
		    &statData2,
		    ECP_C02_ID,
			(uint8_t*)&epc_c02.data);


		payload3[0]=sleep_flag;
		payload3[1]=beenhere1;
		payload3[2]=beenhere2;
		payload3[3]=beenhere3;
		payload3[4]=intcounter;

/*send IMI test message
		FLEXCAN_DRV_Send(
			CAN_INST_1,
			STATUS3_TX_MB,
		    &statData3,
			IMI_stest_ID,
			payload3);
*/

//	Wait for 100ms ish to send next status messages
		vTaskDelay(STATUS1_CYCLE_TIME);
	}
}
/*
 * Task: get_status
 * Input: 	controlName
 * Return: 	twobitValueDefines
 * Notes: 	This task receives the control name and returns the 2-bit status that will be inserted
 * 			into the ECP_C0x status messages
 */
twobitValueDefines	get_status(controlTypeNames controlName)
	{
	twobitValueDefines return_2_bit;
	ValveStateTypeDef	state;
	controlTypeNames indexName, CommandName;
	return_2_bit = SNA;		// Default value/status if there is no match in the VESPing tables
	for(uint32_t i = 0; i < NUM_Stat_Maps; i++)
		{
			indexName = solenoidIndexMap[i].ECPName;
			if (indexName == controlName)
			{
				CommandName = solenoidIndexMap[i].controlName;
				for(uint32_t j = 0; j < TOT_NUM_SOLINOIDS; j++)
				{
					if (CommandName == valveCurrentStates[j].controlName)
					{
						state = valveCurrentStates[j].valveState;
						switch(state)
						{
							case VALVE_OPEN:
								return return_2_bit = ENGG;
								break;
							case VALVE_CLOSED:
								return return_2_bit = DISENGG;
								break;
							case VALVE_UNKNOWN:
								return return_2_bit = SNA;
								break;
							case VALVE_ERR:
								return return_2_bit = ERR;
								break;
							default:
								break;
						}
					}
				}
			}
		}
		return return_2_bit;
	}


/*
 * Generating 2 PWM signals (two height sensors)
 *
 * Owner:  Chris Nee
 * Date:  6/24/19
 *
 * Period should be updated continously
 */


/*******************************************************************************
clock_configuration
*******************************************************************************/
void clock_configuration(void)
{
    // Crystal 8MHz
    SCG->SOSCDIV=0x00000101;
    // [8-10] SOSCDIV2 = 1 (divide by 1, 8MHz)
    // [2-0]  SOSCDIV1 = 1 (divide by 1, 8MHz)
    SCG->SOSCCFG=0x00000024;
    // [4-5]  Range = 2 (Medium - SOSC between 1MHz-8MHz)
    // [2]    EREFS = 1 (Input is external XTAL)

    while(SCG->SOSCCSR & SCG_SOSCCSR_LK_MASK);
    // Make sure SOSCCSR is unlocked

    SCG->SOSCCSR=0x00000001;
    // [0] SOSCEN   = 1 (Enable oscillator)

    while(!(SCG->SOSCCSR & SCG_SOSCCSR_SOSCVLD_MASK));
    // Wait for valid clock

    // Peripheral Clock Controller
    PCC->PCCn[PCC_FTM1_INDEX] &= ~PCC_PCCn_CGC_MASK;
    PCC->PCCn[PCC_FTM1_INDEX] |= PCC_PCCn_PCS(0b001) |  PCC_PCCn_CGC_MASK;
    // Enable clock for FTM
    // Clock option 1 which is SOSCDIV1_CLK (8MHz)
}

/*******************************************************************************
port_conf
*******************************************************************************/
void port_configuration(void)
{
    PCC->PCCn[PCC_PORTB_INDEX] |= PCC_PCCn_CGC_MASK;    // Bus_clk
    // Enable clock for PORTB

    PORTB->PCR[2] |= PORT_PCR_MUX(2);
    // PortB2: MUX = ALT2, FTM1_CH0
}

/*******************************************************************************
FTM1_PWM_init
*******************************************************************************/
void FTM1_PWM_init(void)
{
    FTM1->MODE = 0x05;
    // [7] FAULTIE = 0 (Fault control interrupt is disabled)
    // [6-5] FAULTM = 0b00 (Fault control is disabled for all channels)
    // [4] CAPTEST = 0 (Capture test mode is disabled)
    // [3] PWMSYNC = 0 (No restrictions. Software and hardware triggers can be used by MOD, CnV, OUTMASK, and FTM counter synchronization)
    // [2] WPDIS = 1 (Disable Write protect to registers (such as FTM_COMBINE, CnSC))
    // [0] FTMEN = 1 (Free running counter and synchronization are different from TPM behavior)

    FTM1->SYNCONF = 0x00000280;
    // [9] SWWRBUF = 1 (The software trigger activates MOD, HCR, CNTIN, and CV registers synchronization)
    // [7] SYNCMODE = 1 (Enhanced PWM synchronization is selected)

    FTM1->SC = 0x00010003;
    // [27–24] FLTPS  = 0 (divide by 1);
    // [16]    PWMEN0 = 1 (Channel 0 PWM enable)
    // [8]     TOIE   = 0 (Timer Overflow Interrupt disable)
    // [4–3]   CLKS   = 0 (Peripheral clock disabled)
    // [0-2]   PS     = 0b011 (Prescaler: 8)

    // CNT initial value.
    FTM1->CNTIN = 0x0000;

    // Polarity for all channels is active high
    FTM1->POL = 0x00000000;

    FTM1->COMBINE = 0x00000020;
    // [5] SYNCEN0 = 1 (The PWM synchronization in this pair of channels is enabled)

    // Channel (n) Status And Control Register
    FTM1->CONTROLS[0].CnSC = 0x00000028;
    // [6]   CHIE      = 0 (Disable channel (n) interrupt)
    // [5-4] MSB:MSA   = 0b10 (Edge-Aligned PWM)
    // [3-2] ELSB:ELSA = 0b10 (High-true pulses. Clear output on match)
    // [1]   ICRST     = 0 (FTM counter is not reset when the selected channel (n) input event is detected)
    // [0]   DMA       = 0 (Disable DMA transfers)
}

/*******************************************************************************
FTM1_PWM_set_duty
*******************************************************************************/
void FTM1_PWM_set_duty(uint16_t duty_ticks)
{
    FTM1->CONTROLS[0].CnV = duty_ticks;
}

/*******************************************************************************
FTM1_PWM_set_period
********************************************************************************/
void FTM1_PWM_set_period(uint16_t period_ticks)
{
    FTM1->MOD = period_ticks - 1;  // FTM1 counter overflow value
}

/*******************************************************************************
FTM1_PWM_synchronization
********************************************************************************/
void FTM1_PWM_SW_synchronization(void){

    // SW Trigger
    //FTM1->SYNC = 0x81;
    FTM1->SYNC = 0x82;
    // [7] SWSYNC = 1 (Software trigger)
    // [0] CNTMIN = 1 (The minimum loading point is enabled)
}

/*******************************************************************************
FTM1_PWM_start
********************************************************************************/
void FTM1_PWM_start()
{
    FTM1->SC |= FTM_SC_CLKS(3);
    // Start FTM1 counter with clk selected in PCC module (SOSCDIV1_CLK, 8MHz)
}

/*******************************************************************************
FTM1_PWM_stop
********************************************************************************/
void FTM1_PWM_stop()
{
    FTM1->SC &= ~FTM_SC_CLKS(3);
    // Stop FTM1 counter

    FTM1->CNT = 0x0000;
    // Set CNT to CNTIN

}
/*******************************************************************************
delay
********************************************************************************/
void delay(uint32_t i){
    while(i--){

    }
}

/*******************************************************************************
start reaching PWM signal, call last
********************************************************************************/
void START_PWM_FTM()
{

    clock_configuration();
    port_configuration();                  // PWM output PortB2
    FTM1_PWM_init();
    FTM1_PWM_start();             // Start counter
                                  // At this point the output is HIGH
                                  // MOD = CnV = CNTIN = 0x0000

    delay(100000);

    while(1)
    {
        FTM1_PWM_set_duty(200);         // Duty in ticks (20%)
        FTM1_PWM_set_period(1000);      // Period in ticks (1ms)
        FTM1_PWM_SW_synchronization();
        delay(100000);

        FTM1_PWM_set_duty(800);         // Duty in ticks (40%)
        FTM1_PWM_set_period(2000);      // Period in ticks (2ms)
        FTM1_PWM_SW_synchronization();
        delay(100000);

        FTM1_PWM_set_duty(1800);        // Duty in ticks (60%)
        FTM1_PWM_set_period(3000);      // Period in ticks (3ms)
        FTM1_PWM_SW_synchronization();
        delay(100000);

        FTM1_PWM_set_duty(3200);        // Duty in ticks (80%)
        FTM1_PWM_set_period(4000);      // Period in ticks (4ms)
        FTM1_PWM_SW_synchronization();
        delay(100000);
    }

    /* to avoid the warning message for GHS and IAR: statement is unreachable*/
#if defined (__ghs__)
#pragma ghs nowarning 111
#endif
#if defined (__ICCARM__)
#pragma diag_suppress=Pe111
#endif

}

