/*
 * isotp_link.c
 *
 *  Created on: Sep 11, 2019
 *      Author: jott
 */

#include "isotp_link.h"
#include "FreeRtos.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "ECP_UDS.h"
#include "CAN1.h"
#include "CAN2.h"



// Flash-1028: The Flashloader shall provide a diagnostic communication input buffer size of at least 4094 Byte.
#define PHYSICAL_RECEIVE_BUFFER_SIZE 4096
#define PHYSICAL_SEND_BUFFER_SIZE 256
#define FUNCTIONAL_BUFFER_SIZE 8

/*--Global Variables--*/
/* Alloc IsoTpLink statically in RAM */
IsoTpLink g_phylink, g_funclink;
IsoTpLink g_Can2PtoC1Link, g_Can2PtoC2Link;

SemaphoreHandle_t g_phylinkMutex = NULL;
SemaphoreHandle_t g_funclinkMutex = NULL;
SemaphoreHandle_t g_Can2PtoC1LinkMutex = NULL;
SemaphoreHandle_t g_Can2PtoC2LinkMutex = NULL;


/* manage buffer space locally and allow access to buffer pointer and size through access functions */
/* Allocate send and receive buffer statically in RAM */
static uint8_t isotpPhyRecvBuf[PHYSICAL_RECEIVE_BUFFER_SIZE] __attribute__((section(".buffer_ram")));
static uint8_t isotpPhySendBuf[PHYSICAL_SEND_BUFFER_SIZE] __attribute__((section(".buffer_ram")));

/* currently functional addressing is not supported with multi-frame messages */
static uint8_t isotpFuncRecvBuf[FUNCTIONAL_BUFFER_SIZE] __attribute__((section(".buffer_ram")));
static uint8_t isotpFuncSendBuf[FUNCTIONAL_BUFFER_SIZE] __attribute__((section(".buffer_ram")));

/* CAN 2 link buffers */
/* Parent
 * 	- child 1 link
 * 	  - receive buffer - isotpCan2SmallBuf1
 * 	  - send Buffer    - isotpCan2LargeBuf
 * 	- child 2 link
 * 	  - receive buffer - isotpCan2SmallBuf2
 * 	  - send Buffer    - isotpCan2LargeBuf
 * Child (1 or 2)
 *  - receive buffer   - isotpCan2LargeBuf
 *  - send buffer      - isotpCan2SmallBuf1
 *
 */
static uint8_t isotpCan2LargeBuf[PHYSICAL_RECEIVE_BUFFER_SIZE] __attribute__((section(".buffer_ram")));
static uint8_t isotpCan2SmallBuf1[PHYSICAL_SEND_BUFFER_SIZE] __attribute__((section(".buffer_ram")));
static uint8_t isotpCan2SmallBuf2[PHYSICAL_SEND_BUFFER_SIZE] __attribute__((section(".buffer_ram"))); // used by parent to receive from child1

/* buffer semaphore to serialize access to buffers that need it */
SemaphoreHandle_t xIsotpPhySendBufSemaphore = NULL;

/* send to Child */
typedef struct {
	WhatAmI_states child;
	const uint8_t * buf;
	uint16_t size;
	bool NoChildCheck;		// send to child even if not present
} SendToChildMessage_t;

void isotpSendToChildrenTask(void * argument);
TaskHandle_t istopSendChildTask = NULL;
static QueueHandle_t isotpSendToChild_queue = 0;

/* mSec timer for isotp */
#define mainmMtimerPeriod pdMS_TO_TICKS( 1 )
static uint32_t msTimer_time;

void prvMsTimerCallback( TimerHandle_t mstimer )
{
	msTimer_time++;
}


/*
 *
 */
static bool isotpInitialized = false;
void	isotpInit() {

	WhatAmI_states myRole = utillities_GetEcpBankId();

	if (isotpInitialized )
	{
		return;
	}


	// create semaphore, null check on use
	xIsotpPhySendBufSemaphore = xSemaphoreCreateMutex();

	// Initialize the isotp links

	// Links
	// ECP_PARENT
	//  - Physical Link		- CAN1
	//  - Functional Link	- CAN1
	//  - CHILD1 Link 		- CAN2
	//  - CHILD2 Link 		- CAN2
	// CHILD
	//  - PARENT			- CAN2

	uint8_t *sendBuf;
	uint8_t *recvBuf;
	if (myRole == main_ecp) {
		// Physical link
		sendBuf = UDS_GetIsotpLinkSendBuf(&g_phylink);
		recvBuf = UDS_GetIsotpLinkRecvBuf(&g_phylink);
		isotp_init_link(&g_phylink, PhyCanRspID,
						sendBuf, UDS_GetIsotpLinkSendBufSize(&g_phylink),
						recvBuf, UDS_GetIsotpLinkRecvBufSize(&g_phylink));
		UDS_ReturnIsotpLinkSendBuf(&g_phylink);
		UDS_ReturnIsotpLinkRecvBuf(&g_phylink);

		// function link
		sendBuf = UDS_GetIsotpLinkSendBuf(&g_funclink);
		recvBuf = UDS_GetIsotpLinkRecvBuf(&g_funclink);
		isotp_init_link(&g_funclink, PhyCanRspID,
						sendBuf, UDS_GetIsotpLinkSendBufSize(&g_funclink),
						recvBuf, UDS_GetIsotpLinkRecvBufSize(&g_funclink));
		UDS_ReturnIsotpLinkSendBuf(&g_funclink);
		UDS_ReturnIsotpLinkRecvBuf(&g_funclink);

		// Can2 parent to child1 link
		sendBuf = UDS_GetIsotpLinkSendBuf(&g_Can2PtoC1Link);
		recvBuf = UDS_GetIsotpLinkRecvBuf(&g_Can2PtoC1Link);
		isotp_init_link(&g_Can2PtoC1Link, PARENT_CHILD1_ID,
						sendBuf, UDS_GetIsotpLinkSendBufSize(&g_Can2PtoC1Link),
						recvBuf, UDS_GetIsotpLinkRecvBufSize(&g_Can2PtoC1Link));
		UDS_ReturnIsotpLinkSendBuf(&g_Can2PtoC1Link);
		UDS_ReturnIsotpLinkRecvBuf(&g_Can2PtoC1Link);

		sendBuf = UDS_GetIsotpLinkSendBuf(&g_Can2PtoC2Link);
		recvBuf = UDS_GetIsotpLinkRecvBuf(&g_Can2PtoC2Link);
		isotp_init_link(&g_Can2PtoC2Link, PARENT_CHILD2_ID,
						sendBuf, UDS_GetIsotpLinkSendBufSize(&g_Can2PtoC2Link),
						recvBuf, UDS_GetIsotpLinkRecvBufSize(&g_Can2PtoC2Link));
		UDS_ReturnIsotpLinkSendBuf(&g_Can2PtoC2Link);
		UDS_ReturnIsotpLinkRecvBuf(&g_Can2PtoC2Link);
}

	if (myRole == child1) {
		// Can2 parent to child1 link
		sendBuf = UDS_GetIsotpLinkSendBuf(&g_Can2PtoC1Link);
		recvBuf = UDS_GetIsotpLinkRecvBuf(&g_Can2PtoC1Link);
		isotp_init_link(&g_Can2PtoC1Link, CHILD1_PARENT_ID,
						sendBuf, UDS_GetIsotpLinkSendBufSize(&g_Can2PtoC1Link),
						recvBuf, UDS_GetIsotpLinkRecvBufSize(&g_Can2PtoC1Link));
		UDS_ReturnIsotpLinkSendBuf(&g_Can2PtoC1Link);
		UDS_ReturnIsotpLinkRecvBuf(&g_Can2PtoC1Link);
	}

	if (myRole == child2) {
		// Can2 parent to child2 link
		sendBuf = UDS_GetIsotpLinkSendBuf(&g_Can2PtoC2Link);
		recvBuf = UDS_GetIsotpLinkRecvBuf(&g_Can2PtoC2Link);
		isotp_init_link(&g_Can2PtoC2Link, CHILD2_PARENT_ID,
						sendBuf, UDS_GetIsotpLinkSendBufSize(&g_Can2PtoC2Link),
						recvBuf, UDS_GetIsotpLinkRecvBufSize(&g_Can2PtoC2Link));
		UDS_ReturnIsotpLinkSendBuf(&g_Can2PtoC2Link);
		UDS_ReturnIsotpLinkRecvBuf(&g_Can2PtoC2Link);
	}

	// initial mutes for links after links are initialized
	g_phylinkMutex = xSemaphoreCreateMutex();
	g_funclinkMutex = xSemaphoreCreateMutex();
	g_Can2PtoC1LinkMutex = xSemaphoreCreateMutex();
	g_Can2PtoC2LinkMutex = xSemaphoreCreateMutex();

    /*
     * ms timer for ISO-TP
     */

	/* Create the one shot timer, storing the handle to the created timer in xOneShotTimer. */
	mstimer = xTimerCreate(
		/* Text name for the software timer - not used by FreeRTOS. */
		"mstimer",
		/* The software timer's period in ticks. */
		mainmMtimerPeriod,
		/* Setting uxAutoRealod to pdTRUE creates a continuous software timer. */
		pdTRUE,
		/* This example does not use the timer id. */
		0,
		/* The callback function to be used by the software timer being created. */
		prvMsTimerCallback );
	xTimerStart(mstimer,0);

	xTaskCreate(isotpSendToChildrenTask, "ISTOP SEND to Child", 256, NULL, 3, &istopSendChildTask);

	isotpInitialized = true;
}



/* functions declared in isopt_user.h and used by isopt stack to access CAN bus */

/* required, this must send a single CAN message with the given arbitration
 * ID (i.e. the CAN message ID) and data. The size will never be more than 8
 * bytes. */
int  isotp_user_send_can(const uint32_t arbitration_id,
						 const uint8_t* data, const uint8_t size)
{

	/* Choose the CAN bus based on Arbitration ID */
	if ((arbitration_id == FunCanID) || ( arbitration_id == PhyCanRspID)) {
		return SendUdsMessageCAN1(arbitration_id, data, size);
	} else {
		return CAN2_SendUdsMessage(arbitration_id, data, size);
	}
}

/* required, return system tick, unit is millisecond */
uint32_t isotp_user_get_ms(void) {
	//TODO: This only works because we are running at 1kHz for context switches
	// in the future it would be good to make this a Periodic interrupt (NXP)
	return  xTaskGetTickCount();
}

/* optional, provide to receive debugging log messages */
void isotp_user_debug(const char* message, ...) {
	// ...
}


// Buffer access functions
/* Buffer access function for send buffer size
*
 * Function: UDS_GetIsotpLinkSendBufSize
 * Input: 	pointer to link
 * Return: 	size of requested buffer
 * Notes:
 */
int UDS_GetIsotpLinkSendBufSize(IsoTpLink * link)
{
	int size  = 0;
	if (link == &g_phylink) {
		size = sizeof(isotpPhySendBuf);
	} else if (link == &g_funclink) {
		size = sizeof(isotpFuncSendBuf);
	} else if (( link == &g_Can2PtoC1Link)|| ( link == &g_Can2PtoC2Link)) {
		if (utillities_GetEcpBankId() == main_ecp) {
			size = sizeof(isotpCan2LargeBuf);
		} else {
			size = sizeof(isotpCan2SmallBuf1);
		}

	}
	return size;
}

/* Buffer access function for send buffer
*
 * Function: UDS_GetIsotpLinkSendBuf
 * Input: 	pointer to link
 * Return: 	pointer to requested buffer
 * Notes: 	If buffer access need to be serialized this function will wait for the appropriate semaphore
 *          Always call UDS_GetIsotpLinkSendBuf() to return buffer after use
 */
uint8_t * UDS_GetIsotpLinkSendBuf(IsoTpLink * link)
{
	uint8_t * buf = NULL;
	while ( link->send_status == ISOTP_SEND_STATUS_INPROGRESS)
	{
		// if link is busy sending wait
		vTaskDelay(1);
	}
	if (link == &g_phylink) {
		// use semaphore to serialize access to buffer and hence sending messages
		// helps make messages thread safe
		if(xIsotpPhySendBufSemaphore != NULL) xSemaphoreTake(xIsotpPhySendBufSemaphore,portMAX_DELAY);
		buf = isotpPhySendBuf;
	} else if (link == &g_funclink) {
		buf = isotpFuncSendBuf;
	} else if ( (link == &g_Can2PtoC1Link) || (link == &g_Can2PtoC2Link)) {
		// If parent the send buffer is large while for child it is small
		if (utillities_GetEcpBankId() == main_ecp) {
			buf = isotpCan2LargeBuf;
		} else {
			buf = isotpCan2SmallBuf1;
		}
	}

	return buf;
}

/* Buffer access function to return send buffer
*
 * Function: UDS_ReturnIsotpLinkSendBuf
 * Input: 	pointer to link
 * Return: 	none
 * Notes: 	If buffer access need to be serialized this function will indicate that the buffer is free
 *          Always call this function after UDS_GetIsotpLinkSendBuf() to return buffer after use
 */
void UDS_ReturnIsotpLinkSendBuf(IsoTpLink * link)
{
	/* only need to do something for link buffers that need to be serialized */
	if (link == &g_phylink) {
		if(xIsotpPhySendBufSemaphore != NULL) xSemaphoreGive(xIsotpPhySendBufSemaphore);
	}
}

/* Buffer access function for Receive buffer size
*
 * Function: UDS_GetIsotpLinkRecvBufSize
 * Input: 	pointer to link
 * Return: 	size of requested buffer
 * Notes:
 */
int UDS_GetIsotpLinkRecvBufSize(IsoTpLink * link)
{
	int size  = 0;
	if (link == &g_phylink) {
		size = sizeof(isotpPhyRecvBuf);
	} else if (link == &g_funclink) {
		size = sizeof(isotpFuncRecvBuf);
	} else if (link == &g_Can2PtoC1Link) {
		// If parent the receive buffer is small while for child it is large
		if (utillities_GetEcpBankId() == main_ecp) {
			size = sizeof(isotpCan2SmallBuf1);
		} else {
			size = sizeof(isotpCan2LargeBuf);
		}
	} else if (link == &g_Can2PtoC2Link) {
		// If parent the receive buffer is small while for child it is large
		if (utillities_GetEcpBankId() == main_ecp) {
			size = sizeof(isotpCan2SmallBuf2);
		} else {
			size = sizeof(isotpCan2LargeBuf);
		}
	}
	return size;
}

/* Buffer access function for Receive buffer
*
 * Function: UDS_GetIsotpLinkRecvBuf
 * Input: 	pointer to link
 * Return: 	pointer to requested buffer
 * Notes: 	If buffer access need to be serialized this function will wait for the appropriate semaphore
 *          Always call UDS_ReturnIsotpLinkRecvBuf() to return buffer after use
 */
uint8_t * UDS_GetIsotpLinkRecvBuf(IsoTpLink * link)
{
	uint8_t * buf = NULL;
	if (link == &g_phylink) {
		buf = isotpPhyRecvBuf;
	} else if (link == &g_funclink) {
		buf = isotpFuncRecvBuf;
	} else if (link == &g_Can2PtoC1Link) {
		// If parent the receive buffer is small while for child it is large
		if (utillities_GetEcpBankId() == main_ecp) {
			buf = isotpCan2SmallBuf1;
		} else {
			buf = isotpCan2LargeBuf;
		}
	} else if (link == &g_Can2PtoC2Link) {
		// If parent the receive buffer is small while for child it is large
		if (utillities_GetEcpBankId() == main_ecp) {
			buf = isotpCan2SmallBuf2;
		} else {
			buf = isotpCan2LargeBuf;
		}
	}

	return buf;
}

/* Buffer access function to return receive buffer
*
 * Function: UDS_ReturnIsotpLinkRecvBuf
 * Input: 	pointer to link
 * Return: 	none
 * Notes: 	If buffer access need to be serialized this function will indicate that the buffer is free
 *          Always call this function after UDS_GetIsotpLinkRecvBuf() to return buffer after use
 */
void UDS_ReturnIsotpLinkRecvBuf(IsoTpLink * link)
{
	/* only need to do something for link buffers that need to be serialized */
}

// End Buffer access functions


// send to children
/*
 *  UDS Send to Children
 *
 *   Since CAN2 is a shared resource sending needs to be handle serially
 *
 */


/* send UDS message to child over ISO-TP
*
 * Function: UDS_ReturnIsotpLinkRecvBuf
 * Input: 	child  - child to send to
 *          buf - pointer to UDS message
 *          size - size of UDS message
 * Return: 	0 if success, 1 if failed to send message
 * Notes:  caller needs to hold on to buffer until child is done.
 *         this can be done by waiting for child responses.
 */
int isotpSendToChild(WhatAmI_states child, const uint8_t * buf, uint16_t size)
{
	int ret_val = 1; // assume failure
	SendToChildMessage_t messageToSend;

	if ( isotpSendToChild_queue != 0)
	{
		messageToSend.child = child;
		messageToSend.buf = buf;
		messageToSend.size = size;
		if (buf[0] == TesterPresent)
		{
			// send to child without checking to see if they are already present.
			// WARNING: DO not send any UDS message longer than 6 bytes without checking for child present
			messageToSend.NoChildCheck = true;
		} else {
			messageToSend.NoChildCheck = false;
		}
		if (xQueueSend( isotpSendToChild_queue, &messageToSend, 0 ) == pdTRUE) {
			ret_val = 0;
			// use task delay to give UdsFlashProgram task chance to run and process message
			vTaskDelay(1);
		}
	}
	return ret_val;
}


/* task for sending UDS message to child over ISO-TP
*
 * Function: isotpSendToChildrenTask
 * Input: 	argument  - not used
 *
 * Return: 	none
 * Notes:
 */
void isotpSendToChildrenTask(void * argument)
{
	SendToChildMessage_t messageIn;

	isotpSendToChild_queue = xQueueCreate( 10, sizeof( SendToChildMessage_t ) );
	if( isotpSendToChild_queue == 0 )
	{
		/* Queue was not created and must not be used.
		 * Without a queue no messages will be posted.
		 * It is up to the routines posting a message to do error checking
		 */
		while(1) {
			vTaskDelay(1000);

		}
	}
	while (1) {
		if (xQueueReceive(isotpSendToChild_queue, &messageIn, 100 ) == pdTRUE) {

			/* wait if either child is busy sending */
			while (g_Can2PtoC1Link.send_status == ISOTP_SEND_STATUS_INPROGRESS )
				{
				isotp_poll_ts(&g_Can2PtoC1Link);
				vTaskDelay(pdMS_TO_TICKS(1));
				}
			while (g_Can2PtoC2Link.send_status == ISOTP_SEND_STATUS_INPROGRESS )
				{
				isotp_poll_ts(&g_Can2PtoC2Link);
				vTaskDelay(pdMS_TO_TICKS(1));
				}

			if ( (messageIn.child == child1) &&
				 (UDS_isChild1Present() || (messageIn.NoChildCheck == true)) )
			{
				isotp_send_ts(&g_Can2PtoC1Link, messageIn.buf, messageIn.size);
			}
			if ( (messageIn.child == child2) &&
				 (UDS_isChild2Present() || (messageIn.NoChildCheck == true)) )
			{
				isotp_send_ts(&g_Can2PtoC2Link, messageIn.buf, messageIn.size);
				vTaskDelay(1);
			}

			if ((messageIn.buf[0] == 0x1F) && (messageIn.buf[1] == 0xFA) && (messageIn.buf[2] == 0x36))
			{
				// transfer data
				vTaskDelay(pdMS_TO_TICKS(200));
			}
		}

	}
}

/* the ISO-TP stack uses the link structure to handle the link control. Since this link Structure is
 * passed to every isotp call it makes the isotp call not task safe, since the isotp calls are called
 * from several tasks.
 *
 * To make the calls task safe a mutex is placed around the link structure. Each call to a task safe function
 * will attempt to get that link's mutex. If successful the isotp function call is made.
 *
 * A 100 mSec timeoout is chosen since it is expected that any task blocked will be unblock in a few mSec at best.
 *
 */


/* private Function to Get Mutex handle for ISO-TP link
 *
 * Function: getLinkMutexHandle
 * Input: 	link - pointer to isotp link
 *
 * Return: 	Mutex handle for that link, NULL if not found.
 *
 * Notes:
 */
static SemaphoreHandle_t getLinkMutexHandle(IsoTpLink *link)
{
	if (link == &g_phylink ) return g_phylinkMutex;
	if (link == &g_funclink ) return g_funclinkMutex;
	if (link == &g_Can2PtoC1Link ) return g_Can2PtoC1LinkMutex;
	if (link == &g_Can2PtoC2Link ) return g_Can2PtoC2LinkMutex;
	return NULL;
}


/* Private function to take Mutex for ISO-TP link
 *
 * Function: takeLinkMutex
 * Input: 	link - pointer to isotp link
 *
 * Return: 	pdTRUE if Mutex is taken, pdFALSE if not.
 *
 * Notes:
 */
static BaseType_t takeLinkMutex (IsoTpLink *link)
{
	SemaphoreHandle_t mutexHandle = getLinkMutexHandle(link);

	if (mutexHandle != NULL)
	{
		return xSemaphoreTake(mutexHandle,pdMS_TO_TICKS(100));
	}

	return pdFALSE;
}

/* Private function to give Mutex for ISO-TP link
 *
 * Function: giveLinkMutex
 * Input: 	link - pointer to isotp link
 *
 * Return: 	pdTRUE if Mutex is given, pdFALSE if not.
 *
 * Notes:
 */
static BaseType_t giveLinkMutex (IsoTpLink *link)
{
	SemaphoreHandle_t mutexHandle = getLinkMutexHandle(link);

	if (mutexHandle != NULL)
	{
		return xSemaphoreGive(mutexHandle);
	}

	return pdFALSE;
}

/* thread safe wrapper for iostp_poll
 *
 * Function: isotp_poll_ts
 * Input: 	link - pointer to isotp link
 *
 * Return: none.
 *
 * Notes:
 */
void isotp_poll_ts(IsoTpLink *link)
{
	if ( takeLinkMutex(link) == pdTRUE )
	{
		isotp_poll(link);
		giveLinkMutex(link);
	}
}

/* thread safe wrapper for isotp_on_can_message
 *
 * Function: isotp_on_can_message_ts
 * Input: 	link - pointer to isotp link
 *          data - pointer to received data
 *          len  - length of data
 *
 * Return: none.
 *
 * Notes:
 */
void isotp_on_can_message_ts(IsoTpLink *link, uint8_t *data, uint8_t len)
{
	if ( takeLinkMutex(link) == pdTRUE )
	{
		isotp_on_can_message(link, data, len);
		giveLinkMutex(link);
	}
}

/* thread safe wrapper for isotp_send
 *
 * Function: isotp_send_ts
 * Input: 	link    - pointer to isotp link
 *          payload - pointer to received data
 *          size    - length of data
 *
 * Return: none.
 *
 * Notes: If CAN bus is busy re-try up to 10 times
 */
int isotp_send_ts(IsoTpLink *link, const uint8_t payload[], uint16_t size)
{
	int attempt_count = 0;
	int ret_val = ISOTP_RET_TIMEOUT;
	if ( takeLinkMutex(link) == pdTRUE )
	{
		while (((ret_val = isotp_send(link, payload, size)) == STATUS_BUSY) && (attempt_count < 10 ))
		{
			vTaskDelay(1);
			attempt_count++;
		}
		giveLinkMutex(link);
	}

	return ret_val;
}

/* thread safe wrapper for isotp_send_with_id
 *
 * Function: isotp_send_with_id_ts
 * Input: 	link    - pointer to isotp link
 *          id      - id
 *          payload - pointer to received data
 *          size    - length of data
 *
 * Return: none.
 *
 * Notes: If CAN bus is busy re-try up to 10 times
 */
int isotp_send_with_id_ts(IsoTpLink *link, uint32_t id, const uint8_t payload[], uint16_t size)
{
	int ret_val = ISOTP_RET_TIMEOUT;
	if ( takeLinkMutex(link) == pdTRUE )
	{
		int attempt_count = 0;
		while (((ret_val = isotp_send_with_id(link, id, payload, size)) == STATUS_BUSY) && (attempt_count < 10 ))
		{
			vTaskDelay(1);
			attempt_count++;
		}
		giveLinkMutex(link);
	}

	return ret_val;
}

/* thread safe wrapper for isotp_receive
 *
 * Function: isotp_receive_ts
 * Input: 	link    - pointer to isotp link
 *          payload - pointer to received data
 *          size    - length of payload buffer
 *          out_size- size of data returned
 *
 * Return: none.
 *
 * Notes:
 */
int isotp_receive_ts(IsoTpLink *link, uint8_t *payload, const uint16_t payload_size, uint16_t *out_size)
{
	int ret_val = ISOTP_RET_TIMEOUT;
	if ( takeLinkMutex(link) == pdTRUE )
	{
		ret_val = isotp_receive(link, payload, payload_size, out_size);
		giveLinkMutex(link);
	}

	return ret_val;
}

