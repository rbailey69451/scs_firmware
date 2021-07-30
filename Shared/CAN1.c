/*
 * CAN1.c
 *
 * Edited by R. Bailey
 * 4/20/19
 *
 *
 *
 *  Created on: Jan 8, 2020
 *      Author: Richard Bailey
 */

#include "string.h"
#include "FreeRTOS.h"
#include "flexcan_driver.h"
#include "CAN1.h"
#include "CAN2.h"
#include "ADC.h"
#include "utilities.h"
#include "ECP_MASTER_DEFS.h"
#include "canCom1.h"
#include "pins_driver.h"
#include "CANMapping.h"
#include "ConfigSettings.h"
#include "Valves.h"
#include "pwrMan1.h"
#include "timers.h"
#include "flash_driver.h"
#include "IMI_NM.h"
#include "ECP_UDS.h"
#include "SEGGER_SYSVIEW.h"
#include "isotp_link.h"
#include "J1939_DTC.h"
#include "allInOneDefines.h"
#include "control.h"
#include "Estimator.h"
#include "controller.h"
#include "Valves.h"

/*--Defines--*/

#define CAN_INST_2 1	//CAN instance 2 (channel 2) TODO need better way to do this


//TODO: THESE NEED TO BE SETUP SO THEY MATCH THE CHECK IN FLEXCAN_SetTxMsgBuff()
//If we increase the size of the RX filters table it will cause an overflow and never send stat message
//Status 1 is used for the response messages other than Transmit J1939 and for the periodic VEP01
#define STATUS1_TX_MB 12	/*Status 1  Message Buffer*/
//STATUS2 is used for the ASC7_ELAM message
#define STATUS2_TX_MB 13 /*Status 2 Message Buffer*/
//Status3 is used for PROPB1_ELAM_00_PressStat
#define STATUS3_TX_MB 14 /*Status 2 Message Buffer*/
//STATUS4 is used for DM01_ELAM and J1939 BAM1 and BAM2 message and header
#define STATUS4_TX_MB 15 /*Status 2 Message Buffer*/
//STATUS5 is used for the
//#define STATUS5_TX_MB 16 /*Status 2 Message Buffer*/

#define STATUS1_RX_MB 0	/*Status 1  Message Buffer*/

#define SEND_RETRY_COUNTER 200

#define mainONE_SHOT_TIMER_PERIOD pdMS_TO_TICKS( 5000 )
#define mainONE_SHOT_TIMER_PERIOD2 pdMS_TO_TICKS( 2000 )
#define mainONE_SHOT_TIMER_PERIOD3 pdMS_TO_TICKS( 51 )
/*
 * flash variables declared here
 */
/* Write your local variable definition here */
//    status_t ret;        /* Store the driver APIs return code */
//    uint32_t address;
//    uint32_t size;
uint32_t failAddr;
uint32_t i,j;
TickType_t	temp1;
flash_callback_t pCallBack;

/* Data source for program operation */
//#define BUFFER_SIZE         0x100u          /* Size of data source */
//uint8_t sourceBuffer[BUFFER_SIZE];

/* Function declarations */
//void CCIF_Handler(void);


/*--Global Variables--*/
TaskHandle_t StatusHandle;
uint8_t functionStatus[CAL_VARIENTS+1];
uint8_t digitalStatus[6] = {0};
flexcan_data_info_t statData;
uint8_t PressureMeasurementMessageCounter;

QueueHandle_t xQueue1;
port_interrupt_config_t temp;
pins_channel_type_t temp1;
pins_channel_type_t temp2;
uint8_t intcounter,beenhere1,beenhere2,beenhere3,Vep1Count,VehSleepStat,VehIgnStat,VehAccStat;

status_t MCALstatus;
flexcan_data_info_t statData1, statData2, statData3, statData4, statData5;
uint8_t payload1[8], payload2[8], payload3[8];
uint8_t ECUSN[10];

uint16_t	dtc_odometer;
uint8_t		ing_switch_status, ing_switch_status_last;
ElamCommandDefines		LiftAxel1Cmd, LiftAxel2Cmd, LiftAxel3Cmd;

float highHeight1, lowHeight1, highHeight2, lowHeight2;
float pressure1_cmd,pressure2_cmd, pressure3_cmd;
uint8_t Wing1DesiredAngle, Wing2DesiredAngle;
uint8_t pressure1_cmd_fb,pressure2_cmd_fb, pressure3_cmd_fb;
uint16_t	BCMDM1Counter,ECMDM1Counter,VehStatCounter;
uint8_t VehMessageCounter,VehMessageCounterLast,VehMessageCounterErrorCounter,VehMessageCounterGoodCounter;
uint8_t VehIgnGridStatLast,VehIgnGridStat;
uint8_t battAvghighcounter,battAvgLowcounter,StopBroadcastCounter;

uint32_t	PGN;
byte_T msgComponentID[] = {"INT  *4240729C1*123456789a**"};
byte_T msgECUID[] = {"4240729C1*123456789a*Rear Chassis*Electronic Lift Axle Module*International**"};
byte_T msgSOFT[] = {"201.32*01.41*"};

uint8_t msgDTC[100];

uint8_t MSGLen,MesLen, j1939TransmitBusy;

/*--Prototypes--*/
void checkForValve(uint8_t ,  controlTypeNames );
void j1939Transmit(uint32_t DestinationADD , uint8_t* Message, uint8_t MSGLen, uint16_t PGN);
void AddressClaimReq(void);


/*--CODE--*/


/*
 * Interrupt service routine for sleep - serviced the PTE4 interrupt generated
 * by activity on the CAN bus when we are asleep
 */
void SleepISR(void)
{
	/* Clear button IRQ flag */
	PINS_DRV_ClearPortIntFlagCmd(PORTE);

	//When the Wake on pin ISR happens we just clear the IRQ
	//The code will than excute directly after the _WFI call that put the MCU to sleep.
	//The wake up code should all be handled back in that functoin and not in this ISR.
}
void SleepISR2(void)
{
	/* Clear button IRQ flag */
	PINS_DRV_ClearPortIntFlagCmd(PORTA);

	//When the Wake on pin ISR happens we just clear the IRQ
	//The code will than excute directly after the _WFI call that put the MCU to sleep.
	//The wake up code should all be handled back in that functoin and not in this ISR.
}

/*
 * timer service routine for sleep delay
 */
static void prvOneShotTimerCallback2( TimerHandle_t xTimer )
{
#ifndef FLASHLOADER
	// set the sleep flag to go to sleep state which tells the idle task to put the ECP to sleep
	//	sleep_flag=GO_TO_SLEEP;
	if(sleep_flag == GO_TO_SLEEP)
	{
		// suspend all tasks.  this will force the scheduler to run the idle task
		// which put us to sleep

		vTaskSuspend(can1_send);
		vTaskSuspend(convert_acd);
		vTaskSuspend(valve_tran);
		vTaskSuspend(istopSendChildTask);
		vTaskSuspend(can1_rec);
		//		vTaskSuspend(can2_rec);
		vTaskSuspend(ECP_UDS1);
	}
	//xTimerStop(xOneShotTimer2,0);
#endif
}

/*
 * timer service routine for sleep/wakeup verification
 */
static void prvOneShotTimerCallback( TimerHandle_t xTimer )
{
#ifndef FLASHLOADER
	if(sleep_flag == WAKEING)
	{
		beenhere3++;
		// set the sleep flag to go to sleep state which tells the idle task to put the ECP to sleep
		sleep_flag=GO_TO_SLEEP;
		// suspend this task.  this will force the scheduler to run the idle task
		// which put us to sleep
		vTaskSuspend(can1_send);
		vTaskSuspend(convert_acd);
		vTaskSuspend(valve_tran);
		vTaskSuspend(istopSendChildTask);
		vTaskSuspend(can1_rec);
		//		vTaskSuspend(can2_rec);
		vTaskSuspend(ECP_UDS1);
		//xTimerStop(xOneShotTimer,0);
	}
#endif
}

/*
 * timer service routine for navistar pressure status message
 */
static void prvOneShotTimerCallback3( TimerHandle_t xTimer )
{
#ifndef FLASHLOADER

	if (PressureMeasurementMessageCounter < 10 ) PressureMeasurementMessageCounter++;
	if (PressureMeasurementMessageCounter == 2 && (VehIgnStat == 1 || VehAccStat == 1)) PressureMeasurementMessageFault=1;
	if (PressureMeasurementMessageCounter == 5 && (VehIgnStat == 1 || VehAccStat == 1)) PressureStatusMessageNotReceivedsetdtc();

#endif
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

	//Turn the PWM select lines off
#ifndef FLASHLOADER
	clearPWMDirections();
#endif
	// DEBUG stuff - remove for flight
	temp = PINS_DRV_GetPinIntSel(PORTE,4);
	temp1 = PINS_DRV_GetPinsDirection(PTE);
	temp2 = PINS_DRV_ReadPins(PTE);
	//Pulling the PortE config so we can write it back on wake
	uint32_t temp3 = PORTE->PCR[4];
	uint32_t temp4	= PORTA->PCR[12];


	// kill the CAN interface

	FLEXCAN_DRV_AbortTransfer(CAN_INST_1, STATUS1_TX_MB);
	FLEXCAN_DRV_AbortTransfer(CAN_INST_1, STATUS2_TX_MB);
	FLEXCAN_DRV_AbortTransfer(CAN_INST_1, STATUS3_TX_MB);
	FLEXCAN_DRV_AbortTransfer(CAN_INST_1, STATUS4_TX_MB);
//	FLEXCAN_DRV_AbortTransfer(CAN_INST_1, STATUS5_TX_MB);
//	FLEXCAN_DRV_AbortTransfer(CAN_INST_1, STATUS1_RX_MB);

	//	FLEXCAN_DRV_AbortTransfer(CAN_INST_2, STATUS1_TX_MB);
	//	FLEXCAN_DRV_AbortTransfer(CAN_INST_2, STATUS2_TX_MB);
	//	FLEXCAN_DRV_AbortTransfer(CAN_INST_2, STATUS3_TX_MB);
	//	FLEXCAN_DRV_AbortTransfer(CAN_INST_2, STATUS4_TX_MB);
	//	FLEXCAN_DRV_AbortTransfer(CAN_INST_2, STATUS1_RX_MB);

	MCALstatus = FLEXCAN_DRV_Deinit(CAN_INST_1);
	//	MCALstatus = FLEXCAN_DRV_Deinit(CAN_INST_2);



	//Put the CAN Transceivers into standby mode before enabling the IRQ
	//If it is on, noise on the line fires the RX pin IRQ
	PINS_DRV_WritePin(PTE, 3, 1);

	//set and enable the interrupt for the CAN1 /can2 rx pin.  Enable high to low transition for an interrupt
	//this sets PortE4 to be a GPIO instead of CAN1. will need set back before using CAN1
	PINS_DRV_SetMuxModeSel(PORTE, 4, PORT_MUX_AS_GPIO);

	PINS_DRV_SetPinIntSel(PORTE, 4, PORT_INT_FALLING_EDGE);
	PINS_DRV_ClearPinIntFlagCmd(PORTE, 4);
	PINS_DRV_ClearPortIntFlagCmd(PORTE);

	//this sets PortE4 to be a GPIO instead of CAN2. will need set back before using CAN2
	PINS_DRV_SetMuxModeSel(PORTA, 12, PORT_MUX_AS_GPIO);

	PINS_DRV_SetPinIntSel(PORTA, 12, PORT_INT_FALLING_EDGE);
	PINS_DRV_ClearPinIntFlagCmd(PORTA, 12);
	PINS_DRV_ClearPortIntFlagCmd(PORTA);
	//enable the system level IRQ for portE and portA
	INT_SYS_EnableIRQ(PORTE_IRQn);
	INT_SYS_EnableIRQ(PORTA_IRQn);

	//Disable the Systick timer so the MCU does not wake up in a short time
	/* Stop and clear the SysTick. */
	S32_SysTick->CSR = 0;
	S32_SysTick->CVR = 0;

	//clear any pending systick irq
	S32_SCB->ICSR = S32_SCB_ICSR_PENDSTCLR(0);

	// set sleep status to SLEEPING
	sleep_flag=SLEEPING;

	// and finally set the power system to VLPS - "sleep deeply" and wait for an interrupt generated by
	// a high to low transition on CAN receive pin
	retV = POWER_SYS_SetMode(VLPS, POWER_MANAGER_POLICY_AGREEMENT);

	//This is setting the CAN pin back to be used for CAN1
	PORTE->PCR[4] = temp3;
	PINS_DRV_ClearPinIntFlagCmd(PORTE, 4);
	PINS_DRV_ClearPortIntFlagCmd(PORTE);
	//This is setting the CAN pin back to be used for CAN2
	PORTA->PCR[12] = temp4;
	PINS_DRV_ClearPinIntFlagCmd(PORTA, 12);
	PINS_DRV_ClearPortIntFlagCmd(PORTA);

	//This pulls the CAN Transceivers out of standby
	PINS_DRV_WritePin(PTE, 3, 0);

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

	dtc_odometer = 0x0FFFF;
	ECMDM1Counter=0;
	BCMDM1Counter=0;
	VehStatCounter = 0;

	beenhere1 = 0;
	beenhere2 = 0;
	beenhere3 = 0;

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

	statData4.data_length = 8;
	statData4.enable_brs = false;
	statData4.fd_enable = false;
	statData4.fd_padding = 0;
	statData4.is_remote = false;
	statData4.msg_id_type = FLEXCAN_MSG_ID_EXT;

	statData5.data_length = 8;
	statData5.enable_brs = false;
	statData5.fd_enable = false;
	statData5.fd_padding = 0;
	statData5.is_remote = false;
	statData5.msg_id_type = FLEXCAN_MSG_ID_EXT;

	MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_1, STATUS1_TX_MB, &statData1, PROPB_14_ID);
	MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_1, STATUS2_TX_MB, &statData2, ECP_C02_ID);
	MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_1, STATUS3_TX_MB, &statData3, PhyCanRspID);
	MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_1, STATUS4_TX_MB, &statData4, IMI_stest_ID);
//	MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_1, STATUS5_TX_MB, &statData5, BAM2);

	/*init using NXP libraries*/
	MCALstatus = FLEXCAN_DRV_Init(CAN_INST_1, &canCom1_State, &canCom1_InitConfig0);

	INT_SYS_InstallHandler(PORTE_IRQn, SleepISR, (isr_t *)0);
	INT_SYS_InstallHandler(PORTA_IRQn, SleepISR2, (isr_t *)0);

	/* Create the one shot timer, storing the handle to the created timer in xOneShotTimer. */
	xOneShotTimer = xTimerCreate(
			/* Text name for the software timer - not used by FreeRTOS. */
			"5Second",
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
			"2Second",
			/* The software timer's period in ticks. */
			mainONE_SHOT_TIMER_PERIOD2,
			/* Setting uxAutoRealod to pdFALSE creates a one-shot software timer. */
			pdFALSE,
			/* This example does not use the timer id. */
			0,
			/* The callback function to be used by the software timer being created. */
			prvOneShotTimerCallback2 );

	/* Create the one shot timer, storing the handle to the created timer in xOneShotTimer. */
	xOneShotTimer3 = xTimerCreate(
			/* Text name for the software timer - not used by FreeRTOS. */
			"21mSecond",
			/* The software timer's period in ticks. */
			mainONE_SHOT_TIMER_PERIOD3,
			/* Setting uxAutoRealod to pdFALSE creates a one-shot software timer. */
			pdTRUE,
			/* This example does not use the timer id. */
			0,
			/* The callback function to be used by the software timer being created. */
			prvOneShotTimerCallback3 );

#ifndef FLASHLOADER
	setDesiredHeight(0.0, 0.0,0.0 );
#endif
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
					.isExtendedFrame = true,	//0
					.id = ASC2_BCM_ELAM
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//1
					.id = PhyCanReqID
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//2
					.id = PropB1_BCM_24_LiftAxleStat
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//3
					.id = ASC8_BCM_ELAM
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//4
					.id = RQST_SERV2
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//5
					.id = ECP_CAL
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//6
					.id = RQST_SERV1a
			},

			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//7
					.id = PropA1_BCM_ELAM
			},

			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//8
					.id = RQST_SERV2a
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//9
					.id = SCA_C23_AR_ID

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//10
					.id = RQST_SERV1

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//11
					.id = PropB1_BCM_F8_VehStat

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//12
					.id = DM01_ECM

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//13
					.id = DM01_BCM

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//14
					.id = DM01_BCM1

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//15
					.id = DM01_ECM1

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//16
					.id = DM13_SERV1

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//17
					.id = DM13_SERV2

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//18
					.id = BAM1_BCM

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//19
					.id = BAM1_ECM

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//20
					.id = DM13_SERV1a

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//21
					.id = DM13_SERV2a

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,	//22
					.id = RQST_TOOL

			}

	};


	FLEXCAN_DRV_ConfigRxFifo(CAN_INST_1, FLEXCAN_RX_FIFO_ID_FORMAT_A, IDTable);

	FLEXCAN_DRV_SetRxMaskType(CAN_INST_1,FLEXCAN_RX_MASK_INDIVIDUAL );
	FLEXCAN_DRV_SetRxIndividualMask(CAN_INST_1, FLEXCAN_MSG_ID_EXT , 6 , 0x1FFFFF00);
	FLEXCAN_DRV_SetRxIndividualMask(CAN_INST_1, FLEXCAN_MSG_ID_EXT , 10 , 0x1FFF00FF);
	FLEXCAN_DRV_SetRxIndividualMask(CAN_INST_1, FLEXCAN_MSG_ID_EXT , 12 , 0x1FFFFF00);
	backdoor=0;
	ECMDM1Counter=0;
	BCMDM1Counter=0;
	VehStatCounter = 0;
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
	status_t result= STATUS_BUSY;
	xQueue1 = ( QueueHandle_t) parameters;

	canMessageType messageStruct;
	flexcan_msgbuff_t recievedData;
	const static flexcan_msgbuff_t emptyData = {0};
	uint8_t bitFieldValue,ii;

	ECMDM1Counter=0;
	BCMDM1Counter=0;
	VehStatCounter = 0;


	/***************************************************
	 *			Start CODE
	 *
	 *			Initialize the CAN 1 interface for FIFO receive operation
	 *
	 **************************************************/

	CAN1_Rec_Init();

	//Setup the on boot sleep time out
	//	sleep_flag=GO_TO_SLEEP;
	//	xTimerStart(xOneShotTimer2,1);
	uint8_t productionTestReturn[8];
	productionTestReturn[0] = BUILD_ID;
	ComQuite = StartBroadcast;
	StopBroadcastCounter =0;

#ifndef FLASHLOADER
	valveTest();
	Estimator_initialize();

	// address claim
	AddressClaimReq();


	xTimerStart(xOneShotTimer3,0);


#endif
	for( ;; )
	{

		//if we woke up from sleeping start the 5 second to go back to sleep
		if (sleep_flag == SLEEPING)
		{
			xTimerStart(xOneShotTimer,1);
			sleep_flag = WAKEING;
		}

		WhoAmI = utillities_GetEcpBankId();
#ifndef FLASHLOADER
		recievedData = emptyData;
#endif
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

#ifndef FLASHLOADER
		if(messageStruct.messageID == PropA1_BCM_ELAM )
		{


			if (LiftAxel1Cmd == Down) pressure1_cmd = (145.038/255.0)*((float)messageStruct.data.data0_32bits.elacm.values.pressure1_cmd);
			if (LiftAxel1Cmd == Up) pressure1_cmd = 0.0;
			if (LiftAxel2Cmd == Down) pressure2_cmd = (145.038/255.0)*((float)messageStruct.data.data0_32bits.elacm.values.pressure2_cmd);
			if (LiftAxel2Cmd == Up) pressure2_cmd = 0.0;
			if (LiftAxel3Cmd == Down) pressure3_cmd = (145.038/255.0)*((float)messageStruct.data.data0_32bits.elacm.values.pressure3_cmd);
			if (LiftAxel3Cmd == Up) pressure3_cmd = 0.0;

			setDesiredHeight(pressure1_cmd, pressure2_cmd, pressure3_cmd );
			pressure1_cmd_fb=messageStruct.data.data0_32bits.elacm.values.pressure1_cmd;
			pressure2_cmd_fb=messageStruct.data.data0_32bits.elacm.values.pressure2_cmd;
			pressure3_cmd_fb=messageStruct.data.data0_32bits.elacm.values.pressure3_cmd;

		}
		if(messageStruct.messageID == PropB1_BCM_24_LiftAxleStat )
		{
			Estimator_U.valve1isopenclosedsignal1 = controller_Y.liftaxel1valve1isopenclosed;
			Estimator_U.valve1isopenclosedsignal2 = controller_Y.liftaxel2valve1isopenclosed;
			Estimator_U.valve1isopenclosedsignal3 = controller_Y.liftaxel3valve1isopenclosed;

			Estimator_U.measuredpressurein[0] =  (295.0/255.0)*((float)messageStruct.data.data0_32bits.PropB1BCM24LiftAxleStat.values.liftAxel1PresStat);
			Estimator_U.measuredpressurein[1] =  (295.0/255.0)*((float)messageStruct.data.data0_32bits.PropB1BCM24LiftAxleStat.values.liftAxel2PresStat);
			Estimator_U.measuredpressurein[2] =  (295.0/255.0)*((float)messageStruct.data.data0_32bits.PropB1BCM24LiftAxleStat.values.liftAxel3PresStat);

			Estimator_U.estimatedpressurein[0] =  controller_Y.estimatedpressure1[0];
			Estimator_U.estimatedpressurein[1] =  controller_Y.estimatedpressure1[1];
			Estimator_U.estimatedpressurein[2] =  controller_Y.estimatedpressure1[2];

			LiftAxel1PressureCmd = messageStruct.data.data0_32bits.PropB1BCM24LiftAxleStat.values.liftAxel1PresStat;
			LiftAxel2PressureCmd = messageStruct.data.data0_32bits.PropB1BCM24LiftAxleStat.values.liftAxel2PresStat;
			LiftAxel3PressureCmd = messageStruct.data.data0_32bits.PropB1BCM24LiftAxleStat.values.liftAxel3PresStat;
			PressureMeasurementMessageCounter = 0;
			PressureMeasurementMessageFault=0;
			PressureStatusMessageNotReceivedcleardtc();

			Estimator_step();
		}

		if(messageStruct.messageID == PropB1_BCM_F8_VehStat )
		{
			VehSleepStat = messageStruct.data.data0_32bits.PropB1BCMF8VehStat.values.BCM_VehSleepStat;
			VehIgnStat = messageStruct.data.data32_64bits.PropB1BCMF8VehStat.values.BCM_VehIgnGridStat;
			VehAccStat = messageStruct.data.data32_64bits.PropB1BCMF8VehStat.values.BCM_VehAccGridStat;
			VehStatCounter = 0;

			if (VehSleepStat == 1)
			{
				sleep_flag=GO_TO_SLEEP;
				// start the sleep delay timer
				xTimerStart(xOneShotTimer2,0);
			}

			if (VehSleepStat == 0 && !(sleep_flag == AWAKE))
			{
				// its a wake-up command. resume all scheduler tasks and set the sleep flag to awake

				LiftAxel1Cmd = TakeNoAction;
				LiftAxel2Cmd = TakeNoAction;
				LiftAxel3Cmd = TakeNoAction;

				taskENTER_CRITICAL();
				valveInit();
				vTaskResume(can1_send);
				vTaskResume(convert_acd);
				vTaskResume(valve_tran);

				vTaskResume(ECP_UDS1);
				vTaskResume(istopSendChildTask);
				sleep_flag=AWAKE;

				xTimerStop(xOneShotTimer,0);
				xTimerStop(xOneShotTimer2,0);
				taskEXIT_CRITICAL();
				// address claim
				AddressClaimReq();
			}

			VehMessageCounter = messageStruct.data.data32_64bits.PropB1BCMF8VehStat.values.BCM_VehStatMsgCnt;

			VehMessageCounterLast++;
			if(VehMessageCounterLast == 128) VehMessageCounterLast=0;

			if((VehMessageCounter != VehMessageCounterLast) && (VehMessageCounterErrorCounter < 5))
			{
				VehMessageCounterErrorCounter++;
				VehMessageCounterGoodCounter == 0;
			}

			if (VehMessageCounterErrorCounter == 5)
			{
				VSMsetdtc();
			}

			if(VehMessageCounter == VehMessageCounterLast)
			{
				VehMessageCounterErrorCounter=0;
				if (VehMessageCounterGoodCounter < 11)  VehMessageCounterGoodCounter++;
				if (VehMessageCounterGoodCounter == 10) VSMcleardtc();
			}

			VehMessageCounterLast = VehMessageCounter;

			VehIgnGridStat = messageStruct.data.data32_64bits.PropB1BCMF8VehStat.values.BCM_VehIgnGridStat;
			if (VehIgnGridStat != VehIgnGridStatLast)
			{
				if ((VehIgnGridStatLast == 0) && (VehIgnGridStat == 1))
				{
					VehicleUsageCycle();
				}
				VehIgnGridStatLast = VehIgnGridStat;
			}

		}

		if(messageStruct.messageID == ASC2_BCM_ELAM )
		{
			LiftAxel1Cmd = messageStruct.data.data0_32bits.ASC2BCMELAM.values.LiftAxle1PosCmd;
			LiftAxel2Cmd = messageStruct.data.data0_32bits.ASC2BCMELAM.values.LiftAxle2PosCmd;
		}
		if(messageStruct.messageID == ASC8_BCM_ELAM )
		{
			LiftAxel3Cmd = messageStruct.data.data0_32bits.ASC8BCMELAM.values.LiftAxle3PosCmd;
		}

		if((messageStruct.messageID == DM01_BCM) ||
				(messageStruct.messageID == DM01_BCM1) ||
				(messageStruct.messageID == BAM1_BCM))
		{
			BCMDM1Counter =0;
			bcmcleardtc();
		}

		if((messageStruct.messageID == DM01_ECM) ||
				(messageStruct.messageID == DM01_ECM1) ||
				(messageStruct.messageID == BAM1_ECM))
		{
			ECMDM1Counter =0;
			ecmcleardtc();
		}

		if (ComQuite == StopBroadcast)
		{
			ECMDM1Counter =0;
			BCMDM1Counter =0;
		}

		if((messageStruct.messageID == DM13_SERV1) || (messageStruct.messageID == DM13_SERV2) ||
				(messageStruct.messageID == DM13_SERV1a) || (messageStruct.messageID == DM13_SERV2a))
		{
			if((messageStruct.data.data0_32bits.DM13.values.DM13J1939Network1 == StopBroadcast) ||
					(messageStruct.data.data0_32bits.DM13.values.DM13J1939Network2 == StopBroadcast) ||
					(messageStruct.data.data0_32bits.DM13.values.DM13J1939Network3 == StopBroadcast) ||
					(messageStruct.data.data0_32bits.DM13.values.DM13J1939Network4 == StopBroadcast) ||
					(messageStruct.data.data0_32bits.DM13.values.DM13CurrentDataLink == StopBroadcast) ||
					(messageStruct.data.data0_32bits.DM13.values.DM13HoldSignal == 0) ||
					(messageStruct.data.data0_32bits.DM13.values.DM13HoldSignal == 1))
			{
				ComQuite = StopBroadcast;
				StopBroadcastCounter =0;
			}
			else if((messageStruct.data.data0_32bits.DM13.values.DM13J1939Network1 == StartBroadcast) ||
					(messageStruct.data.data0_32bits.DM13.values.DM13J1939Network2 == StartBroadcast) ||
					(messageStruct.data.data0_32bits.DM13.values.DM13J1939Network3 == StartBroadcast) ||
					(messageStruct.data.data0_32bits.DM13.values.DM13J1939Network4 == StartBroadcast) ||
					(messageStruct.data.data0_32bits.DM13.values.DM13CurrentDataLink == StartBroadcast))
			{
				ComQuite = StartBroadcast;
				StopBroadcastCounter =0;
			}
		}

		if(messageStruct.messageID == RQST_SERV1 ||
				messageStruct.messageID == RQST_SERV2 ||
				messageStruct.messageID == RQST_SERV2a ||
				messageStruct.messageID == RQST_SERV1a ||
				messageStruct.messageID == RQST_TOOL)
		{
			PGN = ((uint32_t)messageStruct.data.data0_32bits.RQST_SERV.values.PGNMsb << 16)
						+((uint32_t)messageStruct.data.data0_32bits.RQST_SERV.values.PGNLsb1 << 8)
						+(uint32_t)messageStruct.data.data0_32bits.RQST_SERV.values.PGNLsb;
			/*
			 * 	ECUID =			64965,
				CI = 			65259,
				SOFT = 			65242
			 */
			switch(PGN)
			{
			case ECUID:
				MSGLen = strlen(msgECUID);
				ConfigSettings_GetNavistarELAMPartNumber(ECUSN);
				memcpy(msgECUID,ECUSN, 9);
				ConfigSettings_GetSerialNumber(ECUSN);
				memcpy(&msgECUID[10],ECUSN, 10);

				j1939Transmit(ECUID_ELAM,&msgECUID[0],MSGLen,PGN);
				break;

			case CI:
				MSGLen = strlen(msgComponentID);
				ConfigSettings_GetNavistarELAMPartNumber(ECUSN);
				memcpy(&msgComponentID[6],ECUSN, 9);
				ConfigSettings_GetSerialNumber(ECUSN);
				memcpy(&msgComponentID[16],ECUSN, 10);
				j1939Transmit(CI_ELAM,&msgComponentID[0],MSGLen,PGN);
				break;

			case SOFT:
				MSGLen = strlen(msgSOFT);
				msgSOFT[0] = 2;
				j1939Transmit(SOFT_ELAM,&msgSOFT[0],MSGLen,PGN);
				break;
			case DM2:
				memset(msgDTC,0xff,100);
				GetInActiveFaults(msgDTC, &MSGLen);
				if (MSGLen >6)
				{
					j1939Transmit(DM02_ELAM1,&msgDTC[0],MSGLen,0xFECB);
				}
				else
				{
					payload3[0] = msgDTC[0];
					payload3[1] = msgDTC[1];
					payload3[2] = msgDTC[2];
					payload3[3] = msgDTC[3];
					payload3[4] = msgDTC[4];
					payload3[5] = msgDTC[5];
					payload3[6] = 0xff;
					payload3[7] = 0xff;

					result = sendCan1Message(
							CAN_INST_1,
							STATUS1_TX_MB,
							&statData1,
							DM02_ELAM,
							(uint8_t*)payload3);

				}
				break;

			case DM3:
				ClearPreviouslyActiveDTCs();
				payload3[0] = 0x0;
				payload3[1] =  0xff;
				payload3[2] =  0xff;
				payload3[3] =  0xff;
				payload3[4] = 0xff;
				payload3[5] = (uint8_t) PGN;
				payload3[6] = (uint8_t) (PGN>>8);
				payload3[7] = 0x0;

				result = sendCan1Message(
						CAN_INST_1,
						STATUS1_TX_MB,
						&statData1,
						AckNack,
						(uint8_t*)payload3);


				break;
			case DM11:
				ClearActiveDTCs();
				BCMDM1Counter =0;
				ECMDM1Counter =0;
				payload3[0] = 0x0;
				payload3[1] =  0xff;
				payload3[2] =  0xff;
				payload3[3] =  0xff;
				payload3[4] = 0xff;
				payload3[5] = (uint8_t) PGN;
				payload3[6] = (uint8_t) (PGN>>8);
				payload3[7] = 0x0;

				result = sendCan1Message(
						CAN_INST_1,
						STATUS1_TX_MB,
						&statData1,
						AckNack,
						(uint8_t*)payload3);


				break;

			case AddressClaimRequest:
				AddressClaimReq();
				break;

			default:
				if(messageStruct.messageID == RQST_SERV1 ||
						messageStruct.messageID == RQST_SERV2 ||
						messageStruct.messageID == RQST_TOOL)
				{
					payload3[0] = 0x1;
					payload3[1] =  0xff;
					payload3[2] =  0xff;
					payload3[3] =  0xff;
					payload3[4] =  0xff;	//(uint8_t) messageStruct.messageID;
					payload3[5] = (uint8_t) PGN;
					payload3[6] = (uint8_t) (PGN>>8);
					payload3[7] = 0x0;

					result = sendCan1Message(
							CAN_INST_1,
							STATUS1_TX_MB,
							&statData1,
							AckNack,
							(uint8_t*)payload3);

				}

			} //end switch

		} // end if
#endif
		if(messageStruct.messageID == SCA_C23_AR_ID)
		{
#ifndef FLASHLOADER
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
			//			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.DiffLkIAR2_Sol_Cmd_SCA;
			//			checkForValve(bitFieldValue, DiffLkIAR2_Sol_Cmd_SCA);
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
#endif
		}

		//We want all NM messageID's
		else if((messageStruct.messageID & 0xffffff00) == 0x18ff8000)
		{
#ifndef FLASHLOADER
			IMI_NM_can((canMessageType*)&messageStruct);
#endif
		}

		else if(messageStruct.messageID == ECP_CAL)
		{
			//its a facade babies
			if((messageStruct.data.data0_32bits.ecp_cal.data_reg == 0xcafa5a17) &&(messageStruct.data.data32_64bits.ecp_cal.data_reg == 0xe5b1bade) )
			{
				if (backdoor == 0)
				{
					backdoor=1;
				}
				else
				{
					backdoor=0;
				}
			}
			//decaf coffee laced
			if((messageStruct.data.data0_32bits.ecp_cal.data_reg == 0xffccade) &&(messageStruct.data.data32_64bits.ecp_cal.data_reg == 0xedace1fe) )
			{
				//return the production build IDCODE
				/*send ECP_C01 message*/
				sendCan1Message(
						CAN_INST_1,
						STATUS1_TX_MB,
						&statData1,
						IMI_stest_ID,
						productionTestReturn);

			}
#ifndef FLASHLOADER
			if((messageStruct.data.data0_32bits.ecp_cal.data_reg == 0x11000011) &&(messageStruct.data.data32_64bits.ecp_cal.data_reg == 0x11000011) )
			{
				closeDumpValve();
			}
			if((messageStruct.data.data0_32bits.ecp_cal.data_reg == 0x22000022) &&(messageStruct.data.data32_64bits.ecp_cal.data_reg == 0x22000022) )
			{
				openDumpValve();
			}
#endif
		}

		else if(messageStruct.messageID == FunCanID)
		{
			isotp_on_can_message_ts(&g_funclink, (uint8_t*)&recievedData.data, 8);
		}
		else if(messageStruct.messageID == PhyCanReqID)
		{
			isotp_on_can_message_ts(&g_phylink, (uint8_t*)&recievedData.data, 8);
		}

		//A value of zero allows another task to run, but will come back to this one the others are done.
		vTaskDelay(0);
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

	valveStartParam controlMessage;
	BaseType_t sent;

	uint8_t solenoidMap[SOLENOID_MAP_SIZE];
	ConfigSettings_GetSolenoidMap(solenoidMap);

	for(uint32_t i = 0; i < NUM_SOLENOIDS; i++)
	{
		if(solenoidMap[i] != NONE )
		{
			if(solenoidMap[i] == commandName
					&& ( bitFieldValue == DISENGG || bitFieldValue == ENGG)) //control name matches the valve
			{
				controlMessage.Valve = i;	// loop counter+1 represents the valve number

				if(bitFieldValue == DISENGG)
				{
					controlMessage.ValveDir = VALVE_CLOSED;
				}
				else
				{
					controlMessage.ValveDir = VALVE_OPEN;
				}

				if (i<6)
				{
					// Check to see if the valve is in the correct commanded state
					if (valveCurrentStates[i].valveState != controlMessage.ValveDir)
					{
						beenhere2++;
						UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
						sent = xQueueSend( xQueue1, &controlMessage, 0 );	// valve states are different so send the command to valves.c
					}
				} else if (i>5 && i<12)
				{
					// Check to see if the valve is in the correct commanded state
					if (valveCurrentStates[i].valveState != controlMessage.ValveDir)
					{
						beenhere2++;
						CAN2_SendChild1Message(controlMessage.Valve ,controlMessage.ValveDir);
					}
				} else
				{
					if (valveCurrentStates[i].valveState != controlMessage.ValveDir)
					{
						beenhere2++;
						CAN2_SendChild2Message(controlMessage.Valve ,controlMessage.ValveDir);
					}

				}


			}
		}
	}

}


/***************************************************************************
 *
 *
 ******************************************************************************/
void checkForValve_Child1(uint8_t ValveNum, uint8_t ValveDir)
{
	valveStartParam controlMessage;
	BaseType_t sent;

	controlMessage.Valve = ValveNum-6;	// loop counter+1 represents the valve number
	controlMessage.ValveDir = ValveDir;

	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	sent = xQueueSend( xQueue1, &controlMessage, 0 );	// valve states are different so send the command to valves.c
}

/***************************************************************************
 *
 *
 ******************************************************************************/
void checkForValve_Child2(uint8_t ValveNum, uint8_t ValveDir)
{
	valveStartParam controlMessage;
	BaseType_t sent;

	controlMessage.Valve = ValveNum-12;	// loop counter+1 represents the valve number
	controlMessage.ValveDir = ValveDir;

	beenhere2++;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	sent = xQueueSend( xQueue1, &controlMessage, 0 );	// valve states are different so send the command to valves.c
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
	//	functionalID = 0xA68403023;

	uint8_t solenoidMap[SOLENOID_MAP_SIZE];
	ConfigSettings_GetSolenoidMap(solenoidMap);

	// This is really ugly but good enough for now to remember the delay prior to sleep
	if ( solenoidMap[19] > 0)
	{
		temp1 = pdMS_TO_TICKS( solenoidMap[19]*1000 );

	}
	else
	{
		temp1 = pdMS_TO_TICKS( 1000 );

	}

	xTimerChangePeriod(xOneShotTimer2, temp1 ,0);

	initVEPSMap();
	//Grab the desired heights from eeprom
	float heightMap[HEIGHT_MAP_SIZE];
	ConfigSettings_GetHeightMap(heightMap);
	setHighAndLowHeights(heightMap);

}


/*
 * Task: CAN1_SendStatus
 * Input: 	vTaskCreate argument
 * Return: 	none
 * Notes: 	task for periodically sending the status of the ECP
 */
void CAN1_SendStatus(void * argument)
{

	uint8_t	ii=0;
	uint8_t payloadChild[8],payload[8],MesLen;
	status_t result= STATUS_BUSY;

	//while the condition is true, perform these tasks.

	while(1)
	{
#ifndef FLASHLOADER
		//only send the status if we are fully awake, incase the task happens to run when transtioning...
		if(AWAKE == sleep_flag)
		{
			/*
			uint8_t* tempTmptr = getTm_elacm();
			memcpy (&(epc_tm.data), tempTmptr, 8);
			result = STATUS_BUSY;
			ii=0;
			while((result == STATUS_BUSY) && (ii < 200))
			{
				result = FLEXCAN_DRV_Send(
						CAN_INST_1,
						STATUS2_TX_MB,
						&statData4,
						PROPB_15_ID,
						(uint8_t*)&epc_tm.data);
				ii=ii+1;
			}
			 */
			ACS7ELAM.data.data0_32bits.ASC7BCMELAM.data_reg=0xffffffff;
			ACS7ELAM.data.data32_64bits.ASC7BCMELAM.data_reg=0xffffffff;
			switch (LiftAxel1Cmd)
			{
			case Down:
				ACS7ELAM.data.data0_32bits.ASC7BCMELAM.values.LiftAxle1Stat = SDown;
				break;
			case Up:
				ACS7ELAM.data.data0_32bits.ASC7BCMELAM.values.LiftAxle1Stat = SUp;
				break;
			default:
				break;
			}
			switch (LiftAxel2Cmd)
			{
			case Down:
				ACS7ELAM.data.data0_32bits.ASC7BCMELAM.values.LiftAxle2Stat = SDown;
				break;
			case Up:
				ACS7ELAM.data.data0_32bits.ASC7BCMELAM.values.LiftAxle2Stat = SUp;
				break;
			default:
				break;
			}
			switch (LiftAxel3Cmd)
			{
			case Down:
				ACS7ELAM.data.data0_32bits.ASC7BCMELAM.values.LiftAxle3Stat = SDown;
				break;
			case Up:
				ACS7ELAM.data.data0_32bits.ASC7BCMELAM.values.LiftAxle3Stat = SUp;
				break;
			default:
				break;
			}
			if (ComQuite != StopBroadcast)
			{

				result = sendCan1Message(
						CAN_INST_1,
						STATUS2_TX_MB,
						&statData2,
						ASC7_ELAM,
						(uint8_t*)&ACS7ELAM.data);

				payload[0] = pressure1_cmd_fb;
				payload[1] = pressure2_cmd_fb;
				payload[2] = pressure3_cmd_fb;
				payload[3] = 0xff;
				payload[4] = 0xff;
				payload[5] = 0xff;
				payload[6] = 0xff;
				payload[7] = 0xff;

				result = sendCan1Message(
						CAN_INST_1,
						STATUS3_TX_MB,
						&statData3,
						PropB1_ELAM_00_PressStat,
						(uint8_t*)payload);

			}
			if (Vep1Count == 10)
			{
				uint32_t batt0 = analogValues.BATT_VALUE0;
				uint32_t batt1 = analogValues.BATT_VALUE1;
				uint32_t battAvg = ((batt0+batt1)/2);
				if (battAvg > 2958)
				{
					if (battAvghighcounter < 31) battAvghighcounter++;
					if (battAvghighcounter ==30) PowerHighsetdtc();
				}
				else
				{
					battAvghighcounter =0;
					PowerHighcleardtc();
				}

				if (battAvg < 1672)
				{
					if (battAvgLowcounter < 31) battAvgLowcounter++;
					if (battAvgLowcounter ==30) PowerLowsetdtc();
				}
				else
				{
					battAvgLowcounter =0;
					PowerLowcleardtc();
				}

				Vep1Count = 1;
				if (ComQuite == StopBroadcast)
				{
					StopBroadcastCounter++;
					if (StopBroadcastCounter > 5)
					{
						StopBroadcastCounter = 0;
						ComQuite = StartBroadcast;
					}
				}

				if (ComQuite != StopBroadcast)
				{
					VEP1.data.data0_32bits.VEP1ELAM.data_reg = 0xffffffff;
					VEP1.data.data32_64bits.VEP1ELAM.data_reg = 0xffffffff;
					VEP1.data.data32_64bits.VEP1ELAM.values.BattVoltageInput1 = (uint16_t)(analogValues.BATT_VALUE0 * 0.1077);
					VEP1.data.data32_64bits.VEP1ELAM.values.KeySwBattVoltage = (uint16_t)(analogValues.BATT_VALUE0 * 0.1077);

					result = sendCan1Message(
							CAN_INST_1,
							STATUS1_TX_MB,
							&statData1,
							VEP1_ELAM,
							(uint8_t*)&VEP1.data);

				}

				/*
				 * DM1 message generation
				 */
				memset(msgDTC,0xff,100);
				GetActiveFaults(msgDTC, &MesLen);
				if (MesLen >6)
				{

					if (j1939TransmitBusy == 0)
						j1939Transmit(DM01_ELAM1,&msgDTC[0],MesLen,0xFECA);
				}
				else
				{
					payload[0] = msgDTC[0];
					payload[1] = msgDTC[1];
					payload[2] = msgDTC[2];
					payload[3] = msgDTC[3];
					payload[4] = msgDTC[4];
					payload[5] = msgDTC[5];
					payload[6] = 0xff;
					payload[7] = 0xff;

					result = sendCan1Message(
							CAN_INST_1,
							STATUS4_TX_MB,
							&statData4,
							DM01_ELAM,
							(uint8_t*)payload);

				}
				if (ComQuite == StopBroadcast || backdoor==1 )
				{
					ECMDM1Counter =0;
					BCMDM1Counter =0;
					VehStatCounter = 0;
				}

				if (VehStatCounter < 6)
				{
					VehStatCounter++;
				}
				else if (VehStatCounter == 6)
				{
					VehStatCounter++;
					sleep_flag=GO_TO_SLEEP;
					// start the sleep delay timer
					xTimerStart(xOneShotTimer2,0);
				}


				if (BCMDM1Counter<4)
				{
					BCMDM1Counter++;
				}
				else if (BCMDM1Counter == 4)
				{
					BCMDM1Counter++;
					if (VehIgnStat == 1 || VehAccStat == 1)
					{
					bcmsetdtc();
					}
				}

				if (ECMDM1Counter<4)
				{
					ECMDM1Counter++;
				}
				else if (ECMDM1Counter == 4)
				{
					ECMDM1Counter++;
					if (VehIgnStat == 1 || VehAccStat == 1)
					{
						ecmsetdtc();
					}
				}

			} else {
				Vep1Count++;
			}
		}
#endif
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



int SendNmMessage(uint8_t MmMode , uint8_t DestinationID, uint8_t OpCodePt2)
{
	payload3[0]=MmMode;
	payload3[1]=DestinationID;
	payload3[2]= OpCodePt2;
	payload3[3]=0;
	payload3[4]=0;

	//send IMI NM message
	return sendCan1Message(
			CAN_INST_1,
			STATUS4_TX_MB,
			&statData4,
			NM_ECP_RX_ID,
			payload3);

}

int SendUdsMessageCAN1(const uint32_t arbitration_id,
		const uint8_t* data, const uint8_t size)
{
	return sendCan1Message(
			CAN_INST_1,
			STATUS3_TX_MB,
			&statData3,
			arbitration_id,
			data);
}

void setHighAndLowHeights(float *heightMap)
{
	highHeight1 = heightMap[0];
	lowHeight1 = heightMap[1];
	highHeight2 = heightMap[2];
	lowHeight2 = heightMap[3];
#ifndef	FLASHLOADER
	//	setDesiredHeight(lowHeight1, lowHeight2 );
#endif
}


void j1939Transmit(uint32_t DestinationADD , uint8_t* Message, uint8_t MSGLen, uint16_t PGN)
{
	uint8_T	NumMsg = MSGLen/7;
	uint8_T	NumMsgRe = MSGLen%7;
	uint8_T loopCtr,payload[8],ii;
	status_t result;
	j1939TransmitBusy = 1;

	if (NumMsgRe>0) NumMsg++;

	/*
	 *  BAM Header
	 */
	payload[0] = 32;
	payload[1] = MSGLen;
	payload[2] = 0;
	payload[3] = NumMsg;
	payload[4] = 0xff;
	payload[5] = (uint8_t) PGN;
	payload[6] = (uint8_t) (PGN>>8);
	payload[7] = 0x0;

	result = sendCan1Message(
			CAN_INST_1,
			STATUS4_TX_MB,
			&statData4,
			BAM1,
			(uint8_t*)payload);



	for (loopCtr = 1; loopCtr <= NumMsg; loopCtr++)
	{
		payload[0] = loopCtr;
		memcpy(&payload[1], &Message[(loopCtr-1)*7], 7);

		vTaskDelay(50);
		result = sendCan1Message(
				CAN_INST_1,
				STATUS4_TX_MB,
				&statData4,
				BAM2,
				(uint8_t*)payload);


	} // end for
	j1939TransmitBusy = 0;
}

void 	AddressClaimReq()
{
	uint8_T loopCtr,payload3[8],ii;
	status_t result;

	payload3[0]=0;
	payload3[1]=0;
	payload3[2]= 96;
	payload3[3]=5;
	payload3[4]=8;
	payload3[5]=35;
	payload3[6]=0;
	payload3[7]=0;

	/*send IMI NM message*/
	sendCan1Message(
			CAN_INST_1,
			STATUS1_TX_MB,
			&statData1,
			address_claim,
			payload3);

}


status_t sendCan1Message(uint8_t instance, uint8_t mailBoxId, const flexcan_data_info_t *txInfo, uint32_t canMsgId, const uint8_t *messageData)
{
	uint16_t retryCount = 0;
	status_t result= STATUS_BUSY;

	while((result == STATUS_BUSY) && (retryCount < SEND_RETRY_COUNTER))
	{
		result =FLEXCAN_DRV_Send(instance,mailBoxId,txInfo,canMsgId,messageData);
		retryCount++;
	}
	if(retryCount >= SEND_RETRY_COUNTER)
	{

		FLEXCAN_SetMsgBuffIntCmd(CAN0, mailBoxId, true);
	}
	return result;
}


