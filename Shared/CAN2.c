/*
 * CAN2.c
 *
 * Author: R. Bailey
 * 8/8/19
 *

 */

#include "string.h"
#include "FreeRTOS.h"
#include "flexcan_driver.h"
#include "CAN2.h"
#include "CAN1.h"
#include "ECP_MASTER_DEFS.h"
#include "canCom2.h"
#include "pins_driver.h"
#include "CANMapping.h"
#include "ConfigSettings.h"
#include "Valves.h"
#include "pwrMan1.h"
#include "timers.h"
#include "flash_driver.h"
#include "isotp_user.h"
#include "isotp.h"
#include "IMI_NM.h"
#include "ECP_UDS.h"
#include "utilities.h"
#include "isotp_link.h"
#include "UDS_DTC.h"

#include "control.h"

/*--Defines--*/


#define STATUS1_TX_MB 12	/*Status 1  Message Buffer*/
#define STATUS2_TX_MB 13 /*Status 2 Message Buffer*/
#define STATUS3_TX_MB 14 /*Status 2 Message Buffer*/
#define STATUS4_TX_MB 15 /*Status 2 Message Buffer*/
#define STATUS5_TX_MB 16
#define STATUS1_RX_MB 0	/*Status 1  Message Buffer*/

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

    void checkForValve_Child1(uint8_t, controlTypeNames );
    void checkForValve_Child2(uint8_t, controlTypeNames );

/* Data source for program operation */
#define BUFFER_SIZE         0x100u          /* Size of data source */
uint8_t sourceBuffer[BUFFER_SIZE];


/*--Global Variables--*/

flexcan_data_info_t CstatData1, CstatData2, CstatData3, CstatData4;
uint8_t payload1[8], payload2[8], payload3[8];


/*
 * Global variables - task handles
 */


/*--CODE--*/



/*
 *Function: CAN2_Init
 * Input: 	none
 * Return: 	AppStatus - did function succeed?
 * Notes: 	Setup CAN2 to operate on IMI CAN
 */

AppStatusTypeDef CAN2_Init(void)
{
	AppStatusTypeDef AppStatus = APP_OK;
	status_t MCALstatus;
	BaseType_t RTOSstatus;


    CstatData1.data_length = 8;
    CstatData1.enable_brs = false;
    CstatData1.fd_enable = false;
    CstatData1.fd_padding = 0;
    CstatData1.is_remote = false;
    CstatData1.msg_id_type = FLEXCAN_MSG_ID_EXT;

    CstatData2.data_length = 8;
    CstatData2.enable_brs = false;
    CstatData2.fd_enable = false;
    CstatData2.fd_padding = 0;
    CstatData2.is_remote = false;
    CstatData2.msg_id_type = FLEXCAN_MSG_ID_EXT;

    CstatData3.data_length = 8;
    CstatData3.enable_brs = false;
    CstatData3.fd_enable = false;
    CstatData3.fd_padding = 0;
    CstatData3.is_remote = false;
    CstatData3.msg_id_type = FLEXCAN_MSG_ID_EXT;

    CstatData4.data_length = 8;
    CstatData4.enable_brs = false;
    CstatData4.fd_enable = false;
    CstatData4.fd_padding = 0;
    CstatData4.is_remote = false;
    CstatData4.msg_id_type = FLEXCAN_MSG_ID_EXT;


    MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_2, STATUS1_TX_MB, &CstatData1, IMI_ID_04);
    MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_2, STATUS2_TX_MB, &CstatData2, IMI_ID_05);
    MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_2, STATUS3_TX_MB, &CstatData3, PARENT_CHILD1_ID);
    MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_2, STATUS4_TX_MB, &CstatData4, PARENT_CHILD2_ID);

	/*init using NXP libraries*/
	MCALstatus = FLEXCAN_DRV_Init(CAN_INST_2, &canCom2_State, &canCom2_InitConfig0);


	if(STATUS_SUCCESS != MCALstatus)
	{
		AppStatus = APP_ERROR;
	}
	CAN2_Rec_Init();

	return AppStatus;
}

/*
 * Function: CAN2_Rec_Init
 * Input: 	none
 * Return: 	none
 * Notes: 	Setup FIFO receive ID's to operate on DTNA Exterior CAN
 */
void CAN2_Rec_Init(void)
{
	// set ID table elements, specifies an IDs to be used as acceptance criteria for the FIFO
	const flexcan_id_table_t IDTable2[] = {
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_00
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_01
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_04
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_05
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = CHILD1_PARENT_ID
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = CHILD2_PARENT_ID
			},

			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = PARENT_CHILD1_ID
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = PARENT_CHILD2_ID
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_10
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_11
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_14
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_15
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_20
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_21
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_APPL_NWT_ID
			}


	};


	FLEXCAN_DRV_ConfigRxFifo(CAN_INST_2, FLEXCAN_RX_FIFO_ID_FORMAT_A, IDTable2);
	//We would like to use a mask for ALL NM messages, but need to know the range
	//And how the masking works on this chip before we use it...
	//FLEXCAN_DRV_SetRxIndividualMask(CAN_INST_1,FLEXCAN_MSG_ID_EXT , );

}

/*
 * Task: CAN2_RecieveMessage
 * Input: 	vTaskCreate argument
 * Return: 	none
 * Notes: 	task for periodically checking for a received message and
 *			sending it forward on the task queue
 */
void CAN2_RecieveMessage(void * parameters)
{
	status_t rxStatus2;

	canMessageType messageStruct;
	flexcan_msgbuff_t recievedData;
	const static flexcan_msgbuff_t emptyData = {0};

	uint8_t	ii=0;

	status_t result= STATUS_BUSY;
/***************************************************
*			Start CODE
*
*			Initialize the CAN 1 interface for FIFO receive operation
*
**************************************************/



	for( ;; )
	{
/*
		if (sleep_flag == SLEEPING)
		{
			xTimerStart(xOneShotTimer,0);
			sleep_flag = WAKEING;
		}

//		xTimerReset(xOneShotTimer2,0);
*/

		WhoAmI = utillities_GetEcpBankId();

#ifndef FLASHLOADER
		recievedData = emptyData;
#endif

/* Start receive data after a Rx FIFO interrupt occurs */
		FLEXCAN_DRV_RxFifo(CAN_INST_2, &recievedData);

/* Wait until the previous FlexCAN receive is completed */
		while(FLEXCAN_DRV_GetTransferStatus(CAN_INST_2, STATUS1_RX_MB) == STATUS_BUSY);

// copy data from CAN message to message structure for processing by the following code
		messageStruct.messageID = recievedData.msgId;
// TODO: FIx length from hard define of 8
		memcpy (&messageStruct.data,&recievedData.data,8);


		if(messageStruct.messageID == PARENT_CHILD1_ID)
		{
			if (WhoAmI == child1 ) {
				isotp_on_can_message_ts(&g_Can2PtoC1Link, (uint8_t*)&recievedData.data, 8);
			}
		}
		if(messageStruct.messageID == PARENT_CHILD2_ID)
		{
			if (WhoAmI == child2 ) {
				isotp_on_can_message_ts(&g_Can2PtoC2Link, (uint8_t*)&recievedData.data, 8);
			}
		}
		else if(messageStruct.messageID == CHILD1_PARENT_ID)
		{

			if (WhoAmI == main_ecp) {
				isotp_on_can_message_ts(&g_Can2PtoC1Link, (uint8_t*)&recievedData.data, 8);
			}
		}
		else if(messageStruct.messageID == CHILD2_PARENT_ID)
		{
			if (WhoAmI == main_ecp) {
				isotp_on_can_message_ts(&g_Can2PtoC2Link, (uint8_t*)&recievedData.data, 8);
			}
		}
		//This message is being repoposed as CCSV1 from parent to child1
		else if(messageStruct.messageID == IMI_ID_04 && WhoAmI == child1 )	//child 1
		{
#ifndef FLASHLOADER
			//we divide by 256 because this spn is 1/256 kph per bit
			currentTruckSpeed = messageStruct.data.data0_32bits.CCVS.values.wheelspeed /256;
			if(currentTruckSpeed < SUSP_HIGH_SPEED)
			{
				isHighSetting = true;
								setDesiredHeight(highHeight1, highHeight2 );
			}
			else if (currentTruckSpeed > SUSP_LOW_SPEED)
			{
				isHighSetting = false;
				setDesiredHeight(lowHeight1, lowHeight2);
			}
#endif
		}
		else if(messageStruct.messageID == IMI_ID_05 && WhoAmI == child2)	//child 2
		{
			checkForValve_Child2(recievedData.data[0], recievedData.data[1]);
		}
		else if(messageStruct.messageID == IMI_ID_00)
		{
			//valveCurrentStates[recievedData.data[0]+6].valveState = recievedData.data[1];
			result = STATUS_BUSY;
		    memcpy (&(trailer_height.data), &(recievedData.data), 8);
			ii=0;
			while((result == STATUS_BUSY) && (ii < 200))
			{
				result = 			FLEXCAN_DRV_Send(
						CAN_INST_1,
						STATUS2_TX_MB,
						&CstatData4,
						PROPB_16_ID,
						(uint8_t*)&trailer_height.data);
				ii=ii+1;
			}
		}
		else if(messageStruct.messageID == IMI_ID_01)
		{
			//valveCurrentStates[recievedData.data[0]+12].valveState = recievedData.data[1];
<<<<<<< HEAD
			//
			result = STATUS_BUSY;
		    memcpy (&(epcTrailer_tm.data), &(recievedData.data), 8);
			ii=0;
			while((result == STATUS_BUSY) && (ii < 200))
			{
				result = 			FLEXCAN_DRV_Send(
						CAN_INST_1,
						STATUS2_TX_MB,
						&CstatData4,
						PROPB_17_ID,
						(uint8_t*)&epcTrailer_tm.data);
				ii=ii+1;
			}
=======
>>>>>>> 51be0177a400113c4aaea2eeb1e85e4a4bacaa5f
		}
		else if(messageStruct.messageID == IMI_ID_10 && WhoAmI == main_ecp)
		{
			//valveTestStatus(recievedData.data[0], recievedData.data[1]+6);
		}
		else if(messageStruct.messageID == IMI_ID_11 && WhoAmI == main_ecp)
		{
			//valveTestStatus(recievedData.data[0], recievedData.data[1]+12);
		}
		else if(messageStruct.messageID == IMI_ID_20 && WhoAmI == main_ecp)
		{
			boardTestStatusChild(child1, recievedData.data[0]);
		}
		else if(messageStruct.messageID == IMI_ID_21 && WhoAmI == main_ecp)
		{
			boardTestStatusChild(child2, recievedData.data[0]);
		}
		else if(WhoAmI != main_ecp && ((messageStruct.messageID & 0xffffff00) == 0x18ff8000) )
		{
#ifndef FLASHLOADER
			IMI_NM_can((canMessageType*)&messageStruct);
#endif
		}
		//A value of zero allows another task to run, but will come back to this one the others are done.
		vTaskDelay(2);
	}

}
/*send child 1 message*/
void CAN2_SendCCSVToChild(uint16_t speed)
{
	canMessageType	payloadChild;
	uint8_t i;
	status_t result= STATUS_BUSY;
	payloadChild.data.data0_32bits.CCVS.values.wheelspeed = speed;
		i=0;
		while((result == STATUS_BUSY) && (i < 200))
		{
				result = FLEXCAN_DRV_Send(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_04,(uint8_t*)&payloadChild.data);
				i=i+1;
		}

}
void CAN2_SendChild1Message(uint8_t ValveID , uint8_t ValveDirection)
{
	uint8_t	payloadChild[8],i;
	status_t result= STATUS_BUSY;
	payloadChild[0] = ValveID;
	payloadChild[1] = ValveDirection;
		i=0;
		while((result == STATUS_BUSY) && (i < 200))
		{
				result = FLEXCAN_DRV_Send(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_04,payloadChild);
				i=i+1;
		}
}
/*send child 1 DTC message*/
void CAN2_SendChild1DTCMessage(bool pass, uint8_t valve)
{
	uint8_t	payloadChild[8],i;
	status_t result= STATUS_BUSY;
	payloadChild[0] = pass;
	payloadChild[1] = valve;
		i=0;
		while((result == STATUS_BUSY) && (i < 200))
		{
				result = FLEXCAN_DRV_Send(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_14,payloadChild);
				i=i+1;
		}
}
/*send child 2 message*/
void CAN2_SendChild2Message(uint8_t ValveID , uint8_t ValveDirection)
{
	uint8_t	payloadChild[8],i;
	status_t result= STATUS_BUSY;
	payloadChild[0] = ValveID;
	payloadChild[1] = ValveDirection;
		i=0;
		while((result == STATUS_BUSY) && (i < 200))
		{
				result = FLEXCAN_DRV_Send(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_05,payloadChild);
				i=i+1;
		}
}
/*send child 2 DTC message*/
void CAN2_SendChild2DTCMessage(bool pass, uint8_t valve)
{
	uint8_t	payloadChild[8],i;
	status_t result= STATUS_BUSY;
	payloadChild[0] = pass;
	payloadChild[1] = valve;
		i=0;
		while((result == STATUS_BUSY) && (i < 200))
		{
				result = FLEXCAN_DRV_Send(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_15,payloadChild);
				i=i+1;
		}
}

/*send the postion sensor data back*/
void CAN2_SendParentFromChild1Height(float tempAngle1 , float tempAngle2)
{
	canMessageType payloadChild;
	uint8_t	i;
	status_t result= STATUS_BUSY;

	memcpy (&(payloadChild.data.data0_32bits.PROPB14.data_reg), &tempAngle1,4);
	memcpy (&(payloadChild.data.data32_64bits.PROPB14.data_reg), &tempAngle2, 4);
		while(result == STATUS_BUSY)
		{
				result = FLEXCAN_DRV_Send(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_00,(uint8_t*)&payloadChild.data);
				i=i+1;
		}
}
/*send child 1 to parent message*/
void CAN2_SendParentFromChild1Message(uint8_t ValveID , uint8_t ValveState)
{
	uint8_t	payloadChild[8],i;
	status_t result= STATUS_BUSY;
	payloadChild[0] = ValveID;
	payloadChild[1] = ValveState;
		while(result == STATUS_BUSY)
		{
				result = FLEXCAN_DRV_Send(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_00,payloadChild);
				i=i+1;
		}
}
/*send child 1 to parent DTC message*/
void CAN2_SendParentFromChild1DTCMessage(bool pass, uint8_t valve)
{
	uint8_t	payloadChild[8],i;
	status_t result= STATUS_BUSY;
	payloadChild[0] = pass;
	payloadChild[1] = valve;
		while(result == STATUS_BUSY)
		{
				result = FLEXCAN_DRV_Send(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_10,payloadChild);
				i=i+1;
		}
}

/*send child 1 to parent DTC message*/
void CAN2_SendParentFromChild1DTC1Message(bool pass)
{
	uint8_t	payloadChild[8],i;
	status_t result= STATUS_BUSY;
	payloadChild[0] = pass;
		while(result == STATUS_BUSY)
		{
				result = FLEXCAN_DRV_Send(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_20,payloadChild);
				i=i+1;
		}
}
/*send child 2 to parent message*/
void CAN2_SendParentFromChild2Message(uint8_t ValveID , uint8_t ValveState)
{
	uint8_t	payloadChild[8],i;
	status_t result= STATUS_BUSY;
	payloadChild[0] = ValveID;
	payloadChild[1] = ValveState;
		while(result == STATUS_BUSY)
		{
				result = FLEXCAN_DRV_Send(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_01,payloadChild);
				i=i+1;
		}
}

/*send the TM message back to the master*/
void CAN2_SendTM2Message(void)
{
#ifndef FLASHLOADER
	uint8_t	i;
	status_t result= STATUS_BUSY;
	uint8_t* tempTmptr = getTm();

	memcpy (&(epcTrailer_tm.data), tempTmptr, 8);
		while(result == STATUS_BUSY)
		{
				result = FLEXCAN_DRV_Send(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_01,(uint8_t*)&epcTrailer_tm.data);
				i=i+1;
		}
#endif
}

/*send child 2 to parent DTC message*/
void CAN2_SendParentFromChild2DTCMessage(bool pass, uint8_t valve)
{
	uint8_t	payloadChild[8],i;
	status_t result= STATUS_BUSY;
	payloadChild[0] = pass;
	payloadChild[1] = valve;
		while(result == STATUS_BUSY)
		{
				result = FLEXCAN_DRV_Send(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_11,payloadChild);
				i=i+1;
		}
}
/*send child 2 to parent DTC message*/
void CAN2_SendParentFromChild2DTC1Message(bool pass)
{
	uint8_t	payloadChild[8],i;
	status_t result= STATUS_BUSY;
	payloadChild[0] = pass;
		while(result == STATUS_BUSY)
		{
				result = FLEXCAN_DRV_Send(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_21,payloadChild);
				i=i+1;
		}
}
//Send NM Message from Parent to the chileren, only ment for wake and sleep....
void CAN2_SendChildNmMessage(bool goToSleep)
{
	canMessageType messageStruct;
	uint8_t payloadChild[8];
	status_t result= STATUS_BUSY;
	if(WhoAmI == main_ecp)
	{
		payloadChild[0]= 0xFD ;
		payloadChild[1]= 0xDA ;
		if(goToSleep == true)
		{
			payloadChild[2]= 0xC4 ;
		}
		else
		{
			payloadChild[2]= 0x04 ;
		}
		payloadChild[3]= 0x0F ;
		payloadChild[4]= 0x30 ;
		payloadChild[5]= 0x00 ;
		payloadChild[6]= 0xFF ;
		payloadChild[7]= 0x04 ;

	result =FLEXCAN_DRV_Send(CAN_INST_2,STATUS2_TX_MB,&CstatData2,NM_APPL_NWT_ID,payloadChild);



	}
}

/*
 * Task: CAN2_SendStatus
 * Input: 	vTaskCreate argument
 * Return: 	none
 * Notes: 	task for periodically sending the status of the ECP
 */
void CAN2_SendStatus(void * argument)
{

}


int CAN2_SendUdsMessage(const uint32_t arbitration_id,
		 const uint8_t* data, const uint8_t size)
{
	status_t result= STATUS_BUSY;
	uint8_t send_mb_idx = STATUS3_TX_MB;  // child 1 MB
	flexcan_data_info_t * send_mb_status = &CstatData3;
	int ret_val = ISOTP_RET_OK;

	if ((arbitration_id == CHILD2_PARENT_ID) ||(arbitration_id == PARENT_CHILD2_ID)) {
		send_mb_idx = STATUS4_TX_MB; // child 2 MB
		send_mb_status = &CstatData4;
	}

	while(result == STATUS_BUSY)
	{
		result = FLEXCAN_DRV_Send(
					CAN_INST_2,
					send_mb_idx,
					send_mb_status,
					arbitration_id,
					data);
	}

	return ret_val;
}
