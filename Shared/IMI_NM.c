/*
 * IMI_NM.c
 *
 *  Created on: Jul 17, 2019
 *      Author: RBailey
 */

/*--Includes--*/

#include "string.h"
#include "FreeRTOS.h"
#include "flexcan_driver.h"
#include "CAN1.h"
#include "CAN2.h"
#include "canCom1.h"
#include "CAN2.h"
#include "canCom2.h"
#include "ECP_MASTER_DEFS.h"
#include "pins_driver.h"
#include "CANMapping.h"
#include "Valves.h"
#include "pwrMan1.h"
#include "timers.h"
#include "flash_driver.h"
#include "isotp_user.h"
#include "isotp.h"
#include "ECP_UDS.h"
#include "IMI_NM.h"


/*--Defines--*/
#define SNA  0xFF
#define mainONE_SHOT_TIMER_PERIOD3 pdMS_TO_TICKS( 80 )
/* Function declarations */


/*--Global Variables--*/


int			ret, NMrxCount,NMtxCount;
uint8_t 	DestinationID,SucessorID;
uint8_t  	SenderId,DestId;
opcodept21 OpCodePt2;


/* Allocate send and receive buffer statically in RAM */

/* currently functional addressing is not supported with multi-frame messages */

/*--Prototypes--*/


/*--CODE--*/
static void prvOneShotTimerCallback3( TimerHandle_t xTimer )
	{
		SendNmMessage(Ring,SucessorID,OpCodePt2.NmOpCode2);
	}


void IMI_NM_Init()
{
    /* Create the one shot timer, storing the handle to the created timer in xOneShotTimer. */
    xOneShotTimer3 = xTimerCreate(
    /* Text name for the software timer - not used by FreeRTOS. */
    "2Second",
    /* The software timer's period in ticks. */
    mainONE_SHOT_TIMER_PERIOD3,
    /* Setting uxAutoRealod to pdFALSE creates a one-shot software timer. */
    pdFALSE,
    /* This example does not use the timer id. */
    0,
    /* The callback function to be used by the software timer being created. */
    prvOneShotTimerCallback3);

	NMrxCount = 0;
	NMtxCount = 0;
	DestinationID = NM_ECP_Receiver_ID;
	SucessorID = NM_ECP_Receiver_ID;
	OpCodePt2.NmOpCode2u.NM_Ud_Launch=0;
	OpCodePt2.NmOpCode2u.NM_Sleep_Ack=0;
	OpCodePt2.NmOpCode2u.NM_Sleep_Ind=0;
	SendNmMessage(Alive,DestinationID,OpCodePt2.NmOpCode2);		// send alive message

}


void IMI_NM_can( canMessageType* message)

{
	canMessageType messageStruct;

	SenderId = (message->messageID & 0x000000ff);
	memcpy (&messageStruct.data,&(message->data),8);
	DestId = messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Successor;

/*
 * Did we get skipped?-
 */
	if ((SenderId < DestId && DestId < NM_ECP_Receiver_ID) ||
		(NM_ECP_Receiver_ID < SenderId && SenderId < DestId) ||
		(DestId < NM_ECP_Receiver_ID && NM_ECP_Receiver_ID < SenderId) ||
		(SenderId == DestId))
	{
		DestinationID = NM_ECP_Receiver_ID;
		SucessorID = NM_ECP_Receiver_ID;
		OpCodePt2.NmOpCode2u.NM_Ud_Launch=0;
		OpCodePt2.NmOpCode2u.NM_Sleep_Ack=0;
		OpCodePt2.NmOpCode2u.NM_Sleep_Ind=0;
		SendNmMessage(Alive,SucessorID,OpCodePt2.NmOpCode2);		// send alive message
	}

	/*
	 * New logical successor???
	 */
		if ((SenderId < SucessorID && SucessorID < NM_ECP_Receiver_ID) ||
			(NM_ECP_Receiver_ID < SenderId && SenderId < SucessorID) ||
			(SucessorID < NM_ECP_Receiver_ID && NM_ECP_Receiver_ID < SenderId)||
			(SucessorID == NM_ECP_Receiver_ID))
		{
			SucessorID = SenderId;
		}


	if ( DestId == NM_ECP_Receiver_ID)
	{
		//A keep bus awake while we are awake message
		if (messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Mode == Ring
				&& messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ack == false
				&& sleep_flag == AWAKE
				&& messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ind == false)
		{
			OpCodePt2.NmOpCode2u.NM_Ud_Launch=0;
			OpCodePt2.NmOpCode2u.NM_Sleep_Ack=messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ack;
			OpCodePt2.NmOpCode2u.NM_Sleep_Ind=messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ind;
			xTimerStart(xOneShotTimer3,1);
		}
		//request to go to sleep
		if (messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Mode == Ring
				&& messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ack == false
				//&& sleep_flag == AWAKE
				&& messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ind == true)
		{
			OpCodePt2.NmOpCode2u.NM_Ud_Launch=0;
			OpCodePt2.NmOpCode2u.NM_Sleep_Ack=messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ack;
			OpCodePt2.NmOpCode2u.NM_Sleep_Ind=messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ind;
			xTimerStart(xOneShotTimer3,1);
		}
		//now Go to sleep
		if (messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Mode == Ring
				&& messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ack == true
				//&& sleep_flag == AWAKE
				&& messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ind == true)
		{
			OpCodePt2.NmOpCode2u.NM_Ud_Launch=0;
			OpCodePt2.NmOpCode2u.NM_Sleep_Ack=messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ack;
			OpCodePt2.NmOpCode2u.NM_Sleep_Ind=messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ind;
//			SendNmMessage(Ring,SucessorID,OpCodePt2.NmOpCode2);
			sleep_flag=GO_TO_SLEEP;

// start the sleep delay timer
			xTimerStart(xOneShotTimer2,0);
			//send out the sleep message to the childeren!
			CAN2_SendChildNmMessage(true);
		}
//Wake up message if we are not already awake
		if (messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Mode == Ring
				&& messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ack == false
				&& messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ind == false
				//&& ( sleep_flag == SLEEPING || sleep_flag == WAKEING)
				&& !(sleep_flag == AWAKE)
				)
		{
		// its a wake-up command. resume all scheduler tasks and set the sleep flag to awake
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
		// send alive message
			DestinationID = NM_ECP_Receiver_ID;
			SucessorID = NM_ECP_Receiver_ID;
			OpCodePt2.NmOpCode2u.NM_Ud_Launch=0;
			OpCodePt2.NmOpCode2u.NM_Sleep_Ack=0;
			OpCodePt2.NmOpCode2u.NM_Sleep_Ind=0;

			SendNmMessage(Alive,DestinationID,OpCodePt2.NmOpCode2);		// send alive message
			CAN2_SendChildNmMessage(false); // and try to send a second message...
			vTaskDelay(20);
			CAN2_SendChildNmMessage(false); // and try to send a second message...
		}
	}
}

