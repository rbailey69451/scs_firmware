/*
 * flashLoader.c
 *
 *  Created on: Jul 23, 2019
 *      Author: jcrannell-ash
 */

#include <stdint.h>
#include <stdio.h> //debug
#include <string.h>

#include "UdsFlashProgramming.h"
#include "ECP_UDS.h"
#include "FlashAccess.h"
#include "flash1.h"
/* Free rtos includes */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "crc_util.h"
/* Debug */
#include "GPIO_Debug.h"
#include "SEGGER_RTT.h"

/* local variables */
/* Memory Access Index mapping */
typedef struct {
	MemoryAddressIndex index;
	uint32_t StartAddress;
	uint32_t Length;
	uint32_t FlashBlockSize;		// FEATURE_FLS_PF_BLOCK_SECTOR_SIZE for Program Flash and FEATURE_FLS_DF_BLOCK_SECTOR_SIZE for Data flash
	uint8_t  Erasable;				// 1 means that the logical block can be erased and reporgrammed
}MemoryIndexMap;

#define MEMORY_INDEX_MAP_SIZE 2
// Start address and size must be based on sectors size of 4096 (0x1000)
MemoryIndexMap fl_MemoryIndexMap[MEMORY_INDEX_MAP_SIZE] = {
		// Logical Block Index				Start addr		Size			Flash erase sector Size				Erasable
		{ MemoryAddressIndexBootlock, 		0x00000000, 	0x00040000,		FEATURE_FLS_PF_BLOCK_SECTOR_SIZE,	0	},
		{ MemoryAddressIndexApplication, 	0x00040000, 	0x00040000,		FEATURE_FLS_PF_BLOCK_SECTOR_SIZE,	1	},
};


/* Data buffer pool */
// Flash-1028: The Flashloader shall provide a diagnostic communication input buffer size of at least 4094 Byte.
#define BUFFER_LARGE_SIZE 4096
#define BUFFER_SMALL_SIZE 128
#define BUFFERS_IN_LARGE_POOL	1		// 1 needed for receiving UDS data transfer messages
#define BUFFERS_IN_SMALL_POOL	8       // used by most others UDS messages and responses
#define BUFFERS_IN_POOL	BUFFERS_IN_LARGE_POOL + BUFFERS_IN_SMALL_POOL
#define BUFFER_STATUS_FREE   1
#define BUFFER_STATUS_INUSE  0
static data_buffer_t bufferPool[BUFFERS_IN_POOL];
static uint8_t bufferPoolDataLarge[ BUFFER_LARGE_SIZE * BUFFERS_IN_LARGE_POOL ] __attribute__((section(".buffer_ram")));
static uint8_t bufferPoolDataSmall[ BUFFER_SMALL_SIZE * BUFFERS_IN_SMALL_POOL ] __attribute__((section(".buffer_ram")));
static uint8_t bufferPoolFree[BUFFERS_IN_POOL];
static uint8_t bufferPoolInitialized = 0;
SemaphoreHandle_t bufferMutex = NULL;

/* Seed and Key */
uint16_t lastSeedSent = 2019;
uint8_t  ProgrammingIsLocked = 1;

/* task control */
#define IDLE_WAIT_TIME_MS      pdMS_TO_TICKS(100)
#define WRITE_WAIT_TIME_MS     pdMS_TO_TICKS(5)
#define NO_WAIT_TIME           0

typedef enum fl_state {
	FL_STATE_IDLE,
	FL_STATE_READY_FOR_ERASE,
	FL_STATE_ERASE,
	FL_STATE_READY_FOR_PROGRAMMING,
	FL_STATE_WAIT_FOR_TRANSFER_DATA,
	FL_STATE_WRITE,
	FL_STATE_READY_FOR_CHECK_MEMORY,
	FL_STATE_READY_FOR_COMPATIBILITY,
} fl_state_t;

static uint32_t addressStart = 0;
static uint32_t addressCurrent = 0;
static uint32_t addressCRC = 0;
static uint32_t downloadBytesRequested = 0;
static uint32_t downloadBytesReceived = 0;
static uint32_t	transferBytesToWrite = 0;
static uint32_t	transferBytesSize = 0;
static uint8_t * ptrToBufferData = NULL;
static uint8_t FingerPrint[sizeof(FingerPrint_t)];
/* When writing to the Flash writes must be 8 bytes and address must be on 8 byte boundary
 * The transfer hold buffer is used to hold data if the data transfer is not a multiple of 8 bytes
 */
#define TRANSFER_HOLD_DATA_SIZE	8
static uint8_t transferHoldData[TRANSFER_HOLD_DATA_SIZE];
static bool transferHoldNotEmpty = false;
static uint8_t transferHoldSize = 0;
static uint8_t flashStatus = 0;			// see FlashStatusInformationBits_t
static uint32_t eraseAddress = 0;
static uint32_t eraseSize = 0;
static uint32_t eraseBlockSize = 0;
static uint8_t eraseAddressIndex = 0;
static bool eraseSurpressPPR = false;
static data_buffer_t * dataBufferWriteFP = NULL;
static data_buffer_t * dataBufferErase = NULL;
static data_buffer_t * dataBufferDownload = NULL;
static data_buffer_t * dataBufferDataTransfer = NULL;
static data_buffer_t * dataBufferExitTransfer = NULL;
static data_buffer_t * dataBufferCheckMemory = NULL;
static data_buffer_t * dataBufferCheckCompat = NULL;
static fl_state_t currentState = FL_STATE_READY_FOR_ERASE;
//  static fl_state_t currentState = FL_STATE_IDLE;
static uint32_t stateEnterTime = 0;
static bool downloadActive = false;
static bool transferActive = false;
static uint8_t transferSequenceNumber;
static bool memoryCheckActive = false;
static uint16_t memoryCheckRoutineId = 0;
static bool memoryCheckComplete = false;
static uint32_t memoryCheckCRC = 0;
static uint8_t  memoryCheckStatus = 0;
// check Memory status bit fields see table 73 in A0010023099
#define CHECK_VERIF_FAIL_GENERAL  			0x01
#define CHECK_VERIF_CRC_CHECK_FAILED		0x02
#define CHECK_VERIF_SIGNATURE_CHECK_FAILED	0x04
#define CHECK_VERIF_READ_WRITE_MEM_FAILURE  0x80

static uint8_t compatiblityCheckStatus = 0;
// check Compatibility return codes see table 78 in A0010023099
#define DEPENDENCIES_CHECK_PASSED    					0x00
#define DEPENDENCIES_CHECK_FAILED    					0x01
#define DEPDEPENDENCIES_CHECK_HW_SW_MISMATCH			0x02
#define DEPDEPENDENCIES_CHECK_SW_SW_MISMATCH			0x03
#define DEPDEPENDENCIES_CHECK_INVALID_LOGICAL_BLOCK		0x04

/* responses from childern when needed to track individual responses */
static uint8_t child1ResponseCode = 0;
static uint8_t child2ResponseCode = 0;
static bool waitForChildResponses = false;
static int numberPositiveChildResponsesReceived;
static int numberNegativeChildResponsesReceived;

/* message */
static QueueHandle_t FL_message_queue = 0;
static fl_message_t messageIn;
static uint32_t numMessages = 0;


/* static functions */
static void udsProcessDownLoadRequestMessage ( void );
static void UdsFlashProgramming_BufferPoolInit ( void );
static MemoryIndexMap * UdsFlashProgramming_GetMemoryMap( uint16_t index);
void exitTransferData();
void checkMemoryCRC(uint16_t numberCRCBytes);

/* RTOS task that implements the UDS Application up date
*
 * Function: UdsFlashProgramming_main
 * Input: 	RTOS parameters (none)
 * Return: 	none
 * Notes: 	Execute check for received messages for flash processing
 */
volatile static int debug_count_ID = 0;
void UdsFlashProgramming_main(void * argument)
{
	eFL_MESSAGE_ID_t currentMessage = FL_MESS_NO_MESS;
	TickType_t waitTime = IDLE_WAIT_TIME_MS;
	int ret = STATUS_SUCCESS;

	UdsFlashProgramming_BufferPoolInit();

	FL_message_queue = xQueueCreate( 10, sizeof( fl_message_t ) );
	if( FL_message_queue == 0 )
	{
		/* Queue was not created and must not be used.
		 * Without a queue no messages will be posted.
		 * It is up to the routines posting a message to do error checking
		 */
		while(1) {
			vTaskDelay(IDLE_WAIT_TIME_MS);

		}
	}

	WhoAmI = utillities_GetEcpBankId ();

	while(1)
	{
		static bool isMessageConsumed;
		static int unhandledMessages = 0;

		// wait on message
		if (xQueueReceive(FL_message_queue, &messageIn, waitTime ) )
		{
			// message received
			numMessages++;
			currentMessage = messageIn.ID;
			isMessageConsumed = false;
			if (messageIn.ID == FL_MESS_RSI_TRANSFER_DATA)
			{
				debug_count_ID++;
			}
		}
		else
		{
			currentMessage = FL_MESS_NO_MESS;
			messageIn.ID = FL_MESS_NO_MESS;
			messageIn.p_buffer = NULL;
			isMessageConsumed = true;
		}

		 /* Give a 1 tick delay to allow the send task to handle the current message
		 */
		vTaskDelay(1);


		/* No matter what state we are in, if we get an ABORT
		 * message we need to handle that immediatly and move to the idle state
		 * FL_MESS_ABORT
		 */

		if(currentMessage== FL_MESS_ABORT)
		{
			currentState = FL_STATE_IDLE;
			isMessageConsumed = true;
			downloadActive = false;
			memoryCheckActive = false;
			memoryCheckComplete = false;
			transferActive = false;
		}



		switch(currentState)
		{
			/*Default case */
			case FL_STATE_IDLE:
			{
				waitTime = IDLE_WAIT_TIME_MS;
				bool isMessageWriteFP = false;
				if(currentMessage == FL_MESS_WRITE_FINGERPRINT)
				{
					isMessageConsumed = true;
					isMessageWriteFP = true;
					// hold on to buffer until chidren are done
					dataBufferWriteFP = messageIn.p_buffer;
					memcpy(FingerPrint,&messageIn.p_buffer->data[3], sizeof(FingerPrint_t));
					if ((WhoAmI == main_ecp) && (UDS_numberOfChildrenPresent() > 0 ) )
					{
						UDS_sendToChildren(messageIn.p_buffer->data, messageIn.p_buffer->data_size);
						waitForChildResponses = true;
						numberPositiveChildResponsesReceived = 0;
						numberNegativeChildResponsesReceived = 0;
						child1ResponseCode = RequestCorrectRecievedResponsePending;
						child2ResponseCode = RequestCorrectRecievedResponsePending;
					} else {
						/* children and main_ecps without children
						 * go to next state with out waiting
						 */
						waitForChildResponses = false;
						currentState = FL_STATE_READY_FOR_ERASE;
					}
				}

				// Handle Child responses
				if(currentMessage == FL_MESS_RSI_WRITE_FINGERPRINT)
				{
					isMessageConsumed = true;
					isMessageWriteFP = true;
					numberPositiveChildResponsesReceived++;
					// release buffer from response
					UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
				}

				if(  (currentMessage == FL_MESS_RSI_NEGATIVE_RESPONSE)
				  && (messageIn.p_buffer->data[1] == WriteDataByIdentifier) )
				{
					isMessageConsumed = true;
					isMessageWriteFP = true;
					if (messageIn.p_buffer->data[2] != RequestCorrectRecievedResponsePending)
					{
						numberNegativeChildResponsesReceived++;
						if (messageIn.child == child1)
						{
							child1ResponseCode = messageIn.p_buffer->data[2];
						}
						if (messageIn.child == child2)
						{
							child2ResponseCode = messageIn.p_buffer->data[2];
						}
					}
					// release buffer from response
					UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
				}

				if((numberPositiveChildResponsesReceived + numberNegativeChildResponsesReceived) >= UDS_numberOfChildrenPresent())
				{
					waitForChildResponses = false;
				}

				if ((isMessageWriteFP == true) && (waitForChildResponses == false))
				{

					if (numberPositiveChildResponsesReceived >= UDS_numberOfChildrenPresent())
					{
						currentState = FL_STATE_READY_FOR_ERASE;
						PositiveResponseMessageWriteDataByIdentifier( WriteSWFingerPrint);
						waitForChildResponses = false;
					} else {
						uint8_t errorCode = child1ResponseCode;
						if (errorCode == RequestCorrectRecievedResponsePending)
						{
							errorCode = child2ResponseCode;
						}
						NegativeResponseMessage(WriteDataByIdentifier, errorCode);
					}
					// Children are done with message release the buffer
					waitForChildResponses = false;
					UdsFlashProgramming_ReturnBufferToPool(dataBufferWriteFP );

				}
			}
			break;
			/* Store the FingerPrint for writing later */
			case FL_STATE_READY_FOR_ERASE:
			{
				if(currentMessage == FL_MESS_ERASE)
				{
					isMessageConsumed = true;
					MemoryIndexMap * eraseMemoryMap = NULL;
					dataBufferErase = NULL;

					/* Increment the reprogramming attempt counter, and check if we can still reprogram */
					if(ConfigSettings_IncrementReprogrammingAttemptCounter())
					{
						// get start address and length to erase from memory map
						eraseAddressIndex = messageIn.p_buffer->data[5];
						if (((eraseMemoryMap = UdsFlashProgramming_GetMemoryMap(eraseAddressIndex)) != NULL) && eraseMemoryMap->Erasable) {
							if ((WhoAmI == main_ecp) && (UDS_numberOfChildrenPresent() > 0 ) )
							{
								// hold on to buffer for children
								dataBufferErase = messageIn.p_buffer;
								// all checks pass OK to Erase, First send to Children
								UDS_sendToChildren(messageIn.p_buffer->data, messageIn.p_buffer->data_size);
								// Track child responses, default to SuccessfullyRunToCompletion
								child1ResponseCode = SuccessfullyRunToCompletion;
								child2ResponseCode = SuccessfullyRunToCompletion;
								waitForChildResponses = true;
								numberPositiveChildResponsesReceived = 0;
								numberNegativeChildResponsesReceived = 0;
							} else {
								/* children and main_ecp w/o CHildren do not wait for responses */
								waitForChildResponses = false;
								/* set child responses to positive for later testing */
								child1ResponseCode = SuccessfullyRunToCompletion;
								child2ResponseCode = SuccessfullyRunToCompletion;
							}

							eraseAddress = eraseMemoryMap->StartAddress;
							eraseSize = eraseMemoryMap->Length;
							eraseBlockSize = eraseMemoryMap->FlashBlockSize;
							/* We are about to write the fingerprint. Which means the software no longer matches the
							 * fingerprint. Therefore we will set the status to invalid.
							 */
							ConfigSettings_SetStatusInformation(MemoryAddressIndexApplication, LogicalBlk_SetSoftwareInvalid);
							ConfigSettings_SetFingerPrint(eraseAddressIndex, FingerPrint);


							/* Get ready to switch states */
							currentState = FL_STATE_ERASE;
							waitTime = NO_WAIT_TIME;
							eraseSurpressPPR = false; // always send positive response
							// clear any erase error in status
							flashStatus &= ~EraseError;
							GPIO_DEBUG_FLASH_ERASE_ALL_START;
						} else {
							// FLASH-137 send RequestOutOfRange if address index is invalid
							NegativeResponseMessage(RoutineControl, RequestOutOfRange);
						}
					}
					else
					{
						NegativeResponseMessage(RoutineControl, GeneralPromgrammingFailure);
					}

					if (dataBufferErase == NULL)
					{
						// don't need to save buffer for children, release it
						UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
					}
				}
			}
			break;
			/* Erase the data at the section */
			case FL_STATE_ERASE:
			{
				uint32_t size = eraseBlockSize;
				if (eraseSize > 0)
				{
					// NOTE: address and size must be 16 bytes for P flash and 8 for D Flash
					// INterrupts must be disabled.
					INT_SYS_DisableIRQGlobal();
					GPIO_DEBUG_FLASH_ERASE_SECTOR_START;
					ret = FlashAccess_ErasePFlash(eraseAddress, size);
					GPIO_DEBUG_FLASH_ERASE_SECTOR_END;
					INT_SYS_EnableIRQGlobal();
					eraseAddress += size;
					eraseSize -= size;
					if (ret != STATUS_SUCCESS){
						// Indicate failure in Flash erase
						flashStatus |= EraseError;
						// terminate Erase by seting the size to zero
						eraseSize = 0;
					}
				}

				/* check for messages from children */
				if((currentMessage == FL_MESS_RSI_NEGATIVE_RESPONSE) && (messageIn.p_buffer->data[1] == RoutineControl))
				{
					isMessageConsumed = true;
					if (messageIn.p_buffer->data[2] != RequestCorrectRecievedResponsePending)
					{
						if (messageIn.child == child1)
						{
							child1ResponseCode = messageIn.p_buffer->data[2];
						}
						if (messageIn.child == child2)
						{
							child2ResponseCode = messageIn.p_buffer->data[2];
						}
						/* child reported an error */
						flashStatus |= EraseError;
						numberNegativeChildResponsesReceived++;
					}
					// Release buffer for response
					UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
				}

				if(currentMessage == FL_MESS_RSI_ERASE)
				{
					isMessageConsumed = true;
					// the 5th byte contains the status from the child
					if (messageIn.child == child1)
					{
						child1ResponseCode = messageIn.p_buffer->data[4];
					}
					if (messageIn.child == child2)
					{
						child2ResponseCode = messageIn.p_buffer->data[4];
					}

					numberPositiveChildResponsesReceived++;
					// Release buffer for response
					UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
				}

				if ((numberPositiveChildResponsesReceived + numberNegativeChildResponsesReceived) >= UDS_numberOfChildrenPresent())
				{
					waitForChildResponses = false;
				}

				if ( (eraseSize == 0) && (waitForChildResponses == false))
				{
					GPIO_DEBUG_FLASH_ERASE_ALL_END;
					uint8_t status;
					// Positive response status table 66 in A0010023099_2018_07
					if (  ((flashStatus & EraseError) != 0 )
						||(child1ResponseCode != SuccessfullyRunToCompletion)
						||(child2ResponseCode != SuccessfullyRunToCompletion) )
					{
						/* UDS 1014 (10747) - negative response with generalProgrammingFailure if error detected during erase/write.
						 * Conflicts with FLASH-134  (10761)
						 * Flash-134: The ECU shall respond a positive response if the routine execution was possible.
						 * NOTE – The routine execution result (positive or negative) is part of the positive response parameters.
						 * Implement Flash-134
						 */
						status = GeneralPromgrammingFailure;
						currentState = FL_STATE_IDLE;
					} else  {
						status = SuccessfullyRunToCompletion;
						currentState = FL_STATE_READY_FOR_PROGRAMMING;

						/* The memory is now erased */
						ConfigSettings_SetStatusInformation(MemoryAddressIndexApplication, LogicalBlk_SetMemeoryErased);

						CRCUtil_Init();
					}

					if (!eraseSurpressPPR)
					{
						PositiveResponseMessageRoutineControl(StartRoutinePPR, RoutineEraseMemory, &status, sizeof(status));
					}
					waitTime = IDLE_WAIT_TIME_MS;

					if (dataBufferErase != NULL)
					{
						// Children are done with message release the buffer
						UdsFlashProgramming_ReturnBufferToPool(dataBufferErase );
					}
				}
			}
				break;

			case FL_STATE_READY_FOR_PROGRAMMING:
			{
				bool downloadMessage = false;
				if(currentMessage == FL_MESS_REQUEST_DOWNLOAD)
				{
					isMessageConsumed = true;
					downloadMessage = true;
					udsProcessDownLoadRequestMessage();
				}

				// handle children responses
				if(currentMessage == FL_MESS_RSI_REQUEST_DOWNLOAD)
				{
					isMessageConsumed = true;
					downloadMessage = true;
					numberPositiveChildResponsesReceived++;
					// Release buffer for response
					UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
				}

				if(  (currentMessage == FL_MESS_RSI_NEGATIVE_RESPONSE)
				  && (messageIn.p_buffer->data[1] == RequestDownload) )
				{
					isMessageConsumed = true;
					downloadMessage = true;
					if (messageIn.p_buffer->data[2] != RequestCorrectRecievedResponsePending)
					{
						numberNegativeChildResponsesReceived++;
						if (messageIn.child == child1)
						{
							child1ResponseCode = messageIn.p_buffer->data[2];
						}
						if (messageIn.child == child2)
						{
							child2ResponseCode = messageIn.p_buffer->data[2];
						}
					}
					// Release buffer for response
					UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
				}

				if ((numberPositiveChildResponsesReceived + numberNegativeChildResponsesReceived) >= UDS_numberOfChildrenPresent())
				{
					waitForChildResponses = false;
				}

				if (( downloadMessage == true) && (waitForChildResponses == false) )
				{
					if (numberPositiveChildResponsesReceived >= UDS_numberOfChildrenPresent())
					{
						GPIO_DEBUG_FLASH_PROG_ALL_START;
						currentState = FL_STATE_WAIT_FOR_TRANSFER_DATA;
						waitTime = IDLE_WAIT_TIME_MS;
						PositiveResponseMessageDownloadRequest();
						waitForChildResponses = false;
					} else {
						uint8_t errorCode = child1ResponseCode;
						if (errorCode == RequestCorrectRecievedResponsePending)
						{
							errorCode = child2ResponseCode;
						}
						NegativeResponseMessage(RequestDownload, errorCode);

					}
					// Children are done with message release the buffer
					UdsFlashProgramming_ReturnBufferToPool(dataBufferDownload);
				}
			}
				break;
			case FL_STATE_WAIT_FOR_TRANSFER_DATA:
			{
				bool transferExitMessage = false;
				if( currentMessage == FL_MESS_TRANSFER_DATA)
				{
					isMessageConsumed = true;
					if( downloadActive && !UdsFlashProgramming_DownloadComplete()) {
						dataBufferDataTransfer = messageIn.p_buffer;
						// first 2 bytes in message are request ID and Sequence number, ignore
						transferBytesToWrite = dataBufferDataTransfer->data_size - 2;
						transferBytesSize = transferBytesToWrite;
						ptrToBufferData = &dataBufferDataTransfer->data[2];
						transferSequenceNumber = dataBufferDataTransfer->data[1];
						if ((WhoAmI == main_ecp) && (UDS_numberOfChildrenPresent() > 0 ) )
						{
							/* it was seen during testing that back to back transfer messages could cause child 2 to hang
							 * so send message to one child and then then wait for its response before sending to the next child
							 */
							if(UDS_isChild1Present())
							{
								isotpSendToChild(child1, dataBufferDataTransfer->data, dataBufferDataTransfer->data_size );
							} else if(UDS_isChild2Present()) {
								isotpSendToChild(child2, dataBufferDataTransfer->data, dataBufferDataTransfer->data_size );
							}

							// Track child responses, default to 0
							child1ResponseCode = RequestCorrectRecievedResponsePending;
							child2ResponseCode = RequestCorrectRecievedResponsePending;
							waitForChildResponses = true;
							numberPositiveChildResponsesReceived = 0;
							numberNegativeChildResponsesReceived = 0;
						} else {
							/* children and main_ecp w/o children do not wait for responses */
							waitForChildResponses = false;
							/* set child responses to 0 */
							child1ResponseCode = 0;
							child2ResponseCode = 0;
						}
						currentState = FL_STATE_WRITE;
						stateEnterTime = isotp_user_get_ms();
						transferActive = true;
						waitTime = NO_WAIT_TIME;
					} else {
						// NOTE: shouldn't get here due to condition handling in ECP_UDS.c::UDS_parse()
						// UDS 1014 - negative response with generalProgrammingFailure if error detected during erase/write.
						NegativeResponseMessage(TransferData, GeneralPromgrammingFailure);
					}
				}
				else if(currentMessage == FL_MESS_TRANSFER_EXIT)
				{
					isMessageConsumed = true;
					transferExitMessage = true;
					dataBufferExitTransfer = messageIn.p_buffer;
					if ((WhoAmI == main_ecp) && (UDS_numberOfChildrenPresent() > 0 ) )
					{
						UDS_sendToChildren(messageIn.p_buffer->data, messageIn.p_buffer->data_size);
						// Track child responses, default to RequestCorrectRecievedResponsePending for later checking
						child1ResponseCode = RequestCorrectRecievedResponsePending;
						child2ResponseCode = RequestCorrectRecievedResponsePending;
						waitForChildResponses = true;
						numberPositiveChildResponsesReceived = 0;
						numberNegativeChildResponsesReceived = 0;
					} else {
						/* children and main_ecp w/o children do not wait for responses */
						waitForChildResponses = false;
						/* set child responses to RequestCorrectRecievedResponsePending */
						child1ResponseCode = RequestCorrectRecievedResponsePending;
						child2ResponseCode = RequestCorrectRecievedResponsePending;
					}
					downloadActive = false;
					exitTransferData();
					waitTime = IDLE_WAIT_TIME_MS;
				}

				// waiting for transfer exit responses from children here
				/* check for messages from children */
				if((currentMessage == FL_MESS_RSI_NEGATIVE_RESPONSE) && (messageIn.p_buffer->data[1] == RequestTransferExit))
				{
					isMessageConsumed = true;
					transferExitMessage = true;
					if (messageIn.p_buffer->data[2] != RequestCorrectRecievedResponsePending)
					{
						if (messageIn.child == child1)
						{
							child1ResponseCode = messageIn.p_buffer->data[2];
						}
						if (messageIn.child == child2)
						{
							child2ResponseCode = messageIn.p_buffer->data[2];
						}
						numberNegativeChildResponsesReceived++;
					}
					// Release buffer for response
					UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
				}

				if(currentMessage == FL_MESS_RSI_TRANSFER_EXIT)
				{
					isMessageConsumed = true;
					transferExitMessage = true;
					numberPositiveChildResponsesReceived++;
					// Release buffer for response
					UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
				}

				if ((numberPositiveChildResponsesReceived + numberNegativeChildResponsesReceived) >= UDS_numberOfChildrenPresent())
				{
					waitForChildResponses = false;
				}

				// only check for exit conditions if message was a transfer exit message
				if ( (transferExitMessage == true) && (waitForChildResponses == false))
				{
					// check for negative responses from children, use RequestCorrectRecievedResponsePending
					uint8_t negativeResponseCode = RequestCorrectRecievedResponsePending;
					if (child1ResponseCode != RequestCorrectRecievedResponsePending)
					{
						negativeResponseCode = child1ResponseCode;
					} else if(child1ResponseCode != RequestCorrectRecievedResponsePending)
					{
						negativeResponseCode = child2ResponseCode;
					}

					if (negativeResponseCode == RequestCorrectRecievedResponsePending)
					{
						// every thing is good move to next state
						PositiveResponseMessageTransferExit( );
						currentState = FL_STATE_READY_FOR_CHECK_MEMORY;
						waitTime = IDLE_WAIT_TIME_MS;
					} else {
						NegativeResponseMessage(RequestTransferExit, negativeResponseCode);
					}
						// Children are done with message release the buffer
						UdsFlashProgramming_ReturnBufferToPool(dataBufferExitTransfer );
					}
			}
			break;

			/*Write some Data*/
			case FL_STATE_WRITE:
			{
				uint32_t sizeToWrite = FEATURE_FLS_PF_BLOCK_WRITE_UNIT_SIZE;
				uint32_t transferBytesWritten = FEATURE_FLS_PF_BLOCK_WRITE_UNIT_SIZE;
				uint8_t * ptrDataToWrite = NULL;
				if (transferBytesToWrite == 0)
				{
					// transfer done waiting for responses from children
					sizeToWrite = 0;
					transferBytesWritten = 0;
					ptrDataToWrite = NULL;
				} else if ( sizeToWrite > transferBytesToWrite) {
					// Not enough data to write to Flash
					// place data in hold register and wait to see if there if more data
					sizeToWrite = transferBytesToWrite;
					memcpy(transferHoldData, ptrToBufferData, sizeToWrite);
					transferHoldNotEmpty = true;
					transferHoldSize = sizeToWrite;
					sizeToWrite = 0;
					transferBytesToWrite = 0;
					transferBytesWritten = 0;
				} else if (transferHoldNotEmpty) {
					// there is Data on hold from last transfer
					transferBytesWritten = FEATURE_FLS_PF_BLOCK_WRITE_UNIT_SIZE - transferHoldSize;
					memcpy(&transferHoldData[transferHoldSize], ptrToBufferData, transferBytesWritten);
					ptrDataToWrite = transferHoldData;
					ptrToBufferData += transferBytesWritten;
					sizeToWrite = FEATURE_FLS_PF_BLOCK_WRITE_UNIT_SIZE;
					// reset hold buffer
					transferHoldNotEmpty = false;
					transferHoldSize = 0;
				} else {
					// write data from buffer
					transferBytesWritten = sizeToWrite;
					ptrDataToWrite = ptrToBufferData;
					ptrToBufferData += transferBytesWritten;
				}

				// When ptrDataToWrite == NULL it means that there was a partial buffer
				// No data will be written, but it is a SUCCESS so set ret value accordingly
				ret = STATUS_SUCCESS;
				if ( ptrDataToWrite != NULL) {
					INT_SYS_DisableIRQGlobal();
					GPIO_DEBUG_FLASH_PROG_PHASE_START;
					ret = FlashAccess_ProgramPFlash(addressCurrent, sizeToWrite, ptrDataToWrite);
					GPIO_DEBUG_FLASH_PROG_PHASE_END;
					INT_SYS_EnableIRQGlobal();
					// read data from Flash for CRC
					if (addressCurrent != addressCRC) {
						CRCUtil_WriteData((uint8_t *)addressCurrent, sizeToWrite);
					}
				}


				if (ret == STATUS_SUCCESS) {
					// decrement count and advance address and data pointers
					transferBytesToWrite -= transferBytesWritten;
					addressCurrent += sizeToWrite;
				} else {
					// Indicate failure in Flash write
					flashStatus |= WriteError;
					// terminate transfer by setting bytes to 0
					transferBytesToWrite = 0;
				}

				/* check for messages from children */
				if((currentMessage == FL_MESS_RSI_NEGATIVE_RESPONSE) && (messageIn.p_buffer->data[1] == TransferData))
				{
					isMessageConsumed = true;
					if (messageIn.p_buffer->data[2] != RequestCorrectRecievedResponsePending)
					{
						if (messageIn.child == child1)
						{
							child1ResponseCode = messageIn.p_buffer->data[2];
							/* child 1 responded send message to child 2 */
							if(UDS_isChild2Present()) {
								isotpSendToChild(child2, dataBufferDataTransfer->data, dataBufferDataTransfer->data_size );
							}
						}
						if (messageIn.child == child2)
						{
							child2ResponseCode = messageIn.p_buffer->data[2];
						}
						/* child reported an error */
						flashStatus |= WriteError;
						numberNegativeChildResponsesReceived++;
					}
					// Release buffer for Response
					UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
				}

				if(currentMessage == FL_MESS_RSI_TRANSFER_DATA)
				{
					isMessageConsumed = true;
					// the 2nd byte contains the sequence number
					if (messageIn.child == child1)
					{
						child1ResponseCode = messageIn.p_buffer->data[1];
						/* child 1 responded send message to child 2 */
						if(UDS_isChild2Present()) {
							isotpSendToChild(child2, dataBufferDataTransfer->data, dataBufferDataTransfer->data_size );
						}
					}
					if (messageIn.child == child2)
					{
						child2ResponseCode = messageIn.p_buffer->data[1];
					}

					numberPositiveChildResponsesReceived++;
					// Release buffer for Response
					UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
				}

				/* check for time out, NOTE it can take 2 secs to transfer 4K so set time out to more than 2 times that
				 * Also this should be a little less than the Diagnostic Session time out
				 */
				if ((isotp_user_get_ms()-stateEnterTime) > 5000)
				{
					/* timeout waiting for a child response, set number of neg response to the remaining responses */
					numberNegativeChildResponsesReceived = UDS_numberOfChildrenPresent() - numberPositiveChildResponsesReceived;
					/* indicate a child had an error */
					flashStatus |= WriteError;
				}

				if ((numberPositiveChildResponsesReceived + numberNegativeChildResponsesReceived) >= UDS_numberOfChildrenPresent())
				{
					waitForChildResponses = false;
				}

				if ( (transferBytesToWrite == 0) && ( waitForChildResponses == false) )
				{
					downloadBytesReceived += transferBytesSize;

					// Send response
					if ( (flashStatus & WriteError) != 0 )
					{
						// UDS 1014 - negative response with generalProgrammingFailure if error detected during erase/write.
						NegativeResponseMessage(TransferData, GeneralPromgrammingFailure);
						currentState = FL_STATE_IDLE;
					} else {
						PositiveResponseMessageTransferData(transferSequenceNumber, NULL , 0);
						currentState = FL_STATE_WAIT_FOR_TRANSFER_DATA;
					}
					// every one is done with message release the buffer
					UdsFlashProgramming_ReturnBufferToPool(dataBufferDataTransfer);
					waitTime = IDLE_WAIT_TIME_MS;
					transferActive = false;
				}
			}
				break;

			case FL_STATE_READY_FOR_CHECK_MEMORY:
			{
				bool CheckMessage = false;
				if(currentMessage == FL_MESS_CHECK)
				{
					/* The Application is now programmed, so set the bit */
					ConfigSettings_SetStatusInformation(MemoryAddressIndexApplication, LogicalBlk_SetMemeoryProgrammed);

					isMessageConsumed = true;
					CheckMessage = true;
					memoryCheckActive = true;
					memoryCheckRoutineId = messageIn.payload.checkMemory.routineIdentifier;
					memoryCheckCRC = 0;
					dataBufferCheckMemory = NULL;
					for (int i = 0; i < messageIn.payload.checkMemory.numCrcBytes; i++) {
						// assumes length is 4
						memoryCheckCRC |= ((uint32_t)messageIn.payload.checkMemory.CrcBytes[i]) << (8*(3-i));
					}
					// TODO add signature when required

					checkMemoryCRC(messageIn.payload.checkMemory.numCrcBytes);

					if ((WhoAmI == main_ecp) && (UDS_numberOfChildrenPresent() > 0 ) )
					{
						UDS_sendToChildren(messageIn.p_buffer->data, messageIn.p_buffer->data_size);
						dataBufferCheckMemory = messageIn.p_buffer;
						// Track child responses, default to RequestCorrectRecievedResponsePending for later checking
						child1ResponseCode = RequestCorrectRecievedResponsePending;
						child2ResponseCode = RequestCorrectRecievedResponsePending;
						waitForChildResponses = true;
						numberPositiveChildResponsesReceived = 0;
						numberNegativeChildResponsesReceived = 0;
					} else {
						/* children and main_ecp w/o children do not wait for responses */
						waitForChildResponses = false;
						/* set child responses to 0 */
						child1ResponseCode = 0;
						child2ResponseCode = 0;
					}
					// release buffer
					UdsFlashProgramming_ReturnBufferToPool(dataBufferDataTransfer);

					// check our flash status here
					if (flashStatus) {
						// there was an issue with flash
						memoryCheckStatus |= CHECK_VERIF_READ_WRITE_MEM_FAILURE;
					} else {
						// Clear flash failure bit
						memoryCheckStatus &= ~CHECK_VERIF_READ_WRITE_MEM_FAILURE;
						ConfigSettings_SetStatusInformation(MemoryAddressIndexApplication, LogicalBlk_SetSoftwareValid);
						// With Monaco the check hardware compatibility state is never called, so set these positive here
						// if Compatibility check is called they will be set accordingly
						ConfigSettings_SetStatusInformation(MemoryAddressIndexApplication, LogicalBlk_SetHardwareNoMismatch);
						ConfigSettings_SetStatusInformation(MemoryAddressIndexApplication, LogicalBlk_SetSoftwareNoMismatch);
					}

				}
				else if(currentMessage == FL_MESS_REQUEST_DOWNLOAD)
				{
					isMessageConsumed = true;
					// calling udsProcessDownLoadRequestMessage() will set the next state
					udsProcessDownLoadRequestMessage();
				}

				/* check for messages from children */
				if((currentMessage == FL_MESS_RSI_NEGATIVE_RESPONSE) && (messageIn.p_buffer->data[1] == RoutineControl))
				{
					isMessageConsumed = true;
					CheckMessage = true;
					if (messageIn.p_buffer->data[2] != RequestCorrectRecievedResponsePending)
					{
						if (messageIn.child == child1)
						{
							child1ResponseCode = messageIn.p_buffer->data[2];
						}
						if (messageIn.child == child2)
						{
							child2ResponseCode = messageIn.p_buffer->data[2];
						}
						/* child reported an error */
						flashStatus |= WriteError;
						numberNegativeChildResponsesReceived++;
					}
					// Release buffer for Response
					UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
				}

				if(currentMessage == FL_MESS_RSI_CHECK)
				{
					isMessageConsumed = true;
					CheckMessage = true;
					// the 4th byte contains the status
					if (messageIn.child == child1)
					{
						child1ResponseCode = messageIn.p_buffer->data[4];
					}
					if (messageIn.child == child2)
					{
						child2ResponseCode = messageIn.p_buffer->data[4];
					}

					numberPositiveChildResponsesReceived++;
					// Release buffer for Response
					UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
				}

				if ((numberPositiveChildResponsesReceived + numberNegativeChildResponsesReceived) >= UDS_numberOfChildrenPresent())
				{
					waitForChildResponses = false;
				}

				if ((CheckMessage == true) && (waitForChildResponses == false) )
				{

					// Send positive response
					// Positive response status table 73 in A0010023099_2018_07
					uint8_t status;
					status = memoryCheckStatus;
					if(WhoAmI == main_ecp) {
						// Check status from child, first non zero status is used
						if ((status == 0) && (child1ResponseCode != 0))
						{
							status = child1ResponseCode;
						}
						if ((status == 0) && (child1ResponseCode != 0))
						{
							status = child2ResponseCode;
						}
					}
					PositiveResponseMessageRoutineControl(StartRoutinePPR, memoryCheckRoutineId, &status, sizeof(status));

					memoryCheckActive = false;
					// Children are done with message release the buffer
					UdsFlashProgramming_ReturnBufferToPool(dataBufferCheckMemory );

					currentState = FL_STATE_READY_FOR_COMPATIBILITY;
					waitTime = IDLE_WAIT_TIME_MS;
				}
			}
			break;

			case FL_STATE_READY_FOR_COMPATIBILITY:
			{
				bool compatibilityMessage = false;
				if(currentMessage == FL_MESS_COMPATIBILITY)
				{
					isMessageConsumed = true;
					compatibilityMessage = true;
					dataBufferCheckCompat = messageIn.p_buffer;
					//TODO: Perform hardware Software compatibility check here

					if ((WhoAmI == main_ecp) && (UDS_numberOfChildrenPresent() > 0 ) )
					{
						UDS_sendToChildren(messageIn.p_buffer->data, messageIn.p_buffer->data_size);
						// Track child responses, default to DEPENDENCIES_CHECK_PASSED for later checking
						child1ResponseCode = DEPENDENCIES_CHECK_PASSED;
						child2ResponseCode = DEPENDENCIES_CHECK_PASSED;
						waitForChildResponses = true;
						numberPositiveChildResponsesReceived = 0;
						numberNegativeChildResponsesReceived = 0;
					} else {
						/* children and main_ecp w/o children do not wait for responses */
						waitForChildResponses = false;
						/* set child responses to 0 */
						child1ResponseCode = DEPENDENCIES_CHECK_PASSED;
						child2ResponseCode = DEPENDENCIES_CHECK_PASSED;
					}

					// The Monaco external tester never send the compatibility check, so we need to set these positive above, and turn them negative here
					ConfigSettings_SetStatusInformation(MemoryAddressIndexApplication, LogicalBlk_SetHardwareNoMismatch);
					ConfigSettings_SetStatusInformation(MemoryAddressIndexApplication, LogicalBlk_SetSoftwareNoMismatch);
				}

				/* check for messages from children */
				if((currentMessage == FL_MESS_RSI_NEGATIVE_RESPONSE) && (messageIn.p_buffer->data[1] == RoutineControl))
				{
					isMessageConsumed = true;
					compatibilityMessage = true;
					if (messageIn.p_buffer->data[2] != RequestCorrectRecievedResponsePending)
					{
						if (messageIn.child == child1)
						{
							child1ResponseCode = messageIn.p_buffer->data[2];
						}
						if (messageIn.child == child2)
						{
							child2ResponseCode = messageIn.p_buffer->data[2];
						}
						/* child reported an error */
						flashStatus |= WriteError;
						numberNegativeChildResponsesReceived++;
					}
					// Release buffer for response
					UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
				}

				if(currentMessage == FL_MESS_RSI_COMPATIBILITY)
				{
					isMessageConsumed = true;
					compatibilityMessage = true;
					// the 4th byte contains the status
					if (messageIn.child == child1)
					{
						child1ResponseCode = messageIn.p_buffer->data[4];
					}
					if (messageIn.child == child2)
					{
						child2ResponseCode = messageIn.p_buffer->data[4];
					}

					numberPositiveChildResponsesReceived++;
					// Release buffer for response
					UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
				}

				if ((numberPositiveChildResponsesReceived + numberNegativeChildResponsesReceived) >= UDS_numberOfChildrenPresent())
				{
					waitForChildResponses = false;
				}

				if ((compatibilityMessage == true) && (waitForChildResponses == false))
				{

					// Send positive response
					// Positive response status table 78 in A0010023099_2018_07
					uint8_t status;
					status = compatiblityCheckStatus;
					if(WhoAmI == main_ecp) {
						// Check status from child, first non zero status is used
						if ((status == DEPENDENCIES_CHECK_PASSED) && (child1ResponseCode != DEPENDENCIES_CHECK_PASSED))
						{
							status = child1ResponseCode;
						}
						if ((status == DEPENDENCIES_CHECK_PASSED) && (child2ResponseCode != DEPENDENCIES_CHECK_PASSED))
						{
							status = child2ResponseCode;
						}
					}
					PositiveResponseMessageRoutineControl(StartRoutinePPR, RoutineCheckCompatibilityDependencies, &status, sizeof(status));

					memoryCheckActive = false;
					// Children are done with message release the buffer
					UdsFlashProgramming_ReturnBufferToPool(dataBufferCheckCompat );
					currentState = FL_STATE_READY_FOR_COMPATIBILITY;
					waitTime = IDLE_WAIT_TIME_MS;
				}

			}
			break;

			default:
				currentState = FL_STATE_IDLE;
				waitTime = IDLE_WAIT_TIME_MS;
				break;
		}


		if(isMessageConsumed == false)
		{
			//We recieved a message and didn't handle it,
			// this is an error case we should deal with.
			//NegativeResponseMessage(TransferData, RequestSequenceError);
			unhandledMessages = unhandledMessages + 1;
			if (messageIn.p_buffer != NULL)
			{
				UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
			}
		}
	}
}

static void udsProcessDownLoadRequestMessage ( void )
{
	dataBufferDownload = NULL;
	if ((WhoAmI == main_ecp) && (UDS_numberOfChildrenPresent() > 0 ) )
	{
		// all checks pass OK to Erase, First send to Children
		UDS_sendToChildren(messageIn.p_buffer->data, messageIn.p_buffer->data_size);
		waitForChildResponses = true;
		numberPositiveChildResponsesReceived = 0;
		numberNegativeChildResponsesReceived = 0;
		child1ResponseCode = RequestCorrectRecievedResponsePending;
		child2ResponseCode = RequestCorrectRecievedResponsePending;
		// wait for responses from children
		currentState = FL_STATE_READY_FOR_PROGRAMMING;
		// hold on to message buffer until children are done
		dataBufferDownload = messageIn.p_buffer;
	} else {
		// children and main_ecp w/o children don't need to wait
		waitForChildResponses = false;
		// move on to next state
		currentState = FL_STATE_WAIT_FOR_TRANSFER_DATA;
		// no need to hold on to message buffer release it
		UdsFlashProgramming_ReturnBufferToPool(messageIn.p_buffer);
	}
	// save start address and size
	// Data is expected to be uncompressed unencrypted, format checking handled in UDS_parse()
	uint8_t MemoryAddressSize = messageIn.p_buffer->data[2] & 0x0F;
	uint8_t MemoryDataSize = (messageIn.p_buffer->data[2] & 0xF0) >> 4;
	uint8_t DataIndex;
	uint32_t MemoryAddess = 0;
	uint32_t MemorySize = 0;

	// Parse memory address and size
	DataIndex = 3;
	for ( int i = 0; i < MemoryAddressSize; i++ ) {
		MemoryAddess = MemoryAddess << 8;
		MemoryAddess = MemoryAddess | messageIn.p_buffer->data[DataIndex++];
	}
	for ( int i = 0; i < MemoryDataSize; i++ ) {
		MemorySize = MemorySize << 8;
		MemorySize = MemorySize | messageIn.p_buffer->data[DataIndex++];
	}

	addressStart = MemoryAddess;
	addressCurrent = addressStart;
	/* CRC data is expected to be in the 8 bytes at offset 0x410 */
	addressCRC = addressStart + 0x410;
	downloadBytesRequested = MemorySize;
	downloadBytesReceived = 0;
	// clear any write error in status
	flashStatus &= ~WriteError;
	downloadActive = true;
	memoryCheckComplete = false;
	memoryCheckStatus = 0;
	compatiblityCheckStatus = DEPENDENCIES_CHECK_PASSED;
	// reset transfer hold data
	transferHoldNotEmpty = false;
	transferHoldSize = 0;

}
/* API call to see if flashProgramming is busy
*
 * Function: UdsFlashProgramming_Busy
 * Input: 	None
 * Return: 	0 if idle, 1 busy
 * Notes:
 */
bool UdsFlashProgramming_Busy( void )
{
	return ( currentState != FL_STATE_IDLE );
}

/* API call to see if download is active
*
 * Function: UdsFlashProgramming_DownloadActive
 * Input: 	None
 * Return: 	0 if idle, 1 Download Active
 * Notes:
 */
bool UdsFlashProgramming_DownloadActive( void )
{
	return downloadActive;
}

/* API call to see if Download is complete
*
 * Function: UdsFlashProgramming_DownloadComplete
 * Input: 	None
 * Return: 	0 if not complete, 1 if download complete
 * Notes:
 */
bool UdsFlashProgramming_DownloadComplete( void )
{
	return (downloadBytesRequested == downloadBytesReceived);

}

/* API call to see if transfer is complete
*
 * Function: UdsFlashProgramming_TransferComplete
 * Input: 	None
 * Return: 	0 if not complete, 1 if download complete
 * Notes:
 */
bool UdsFlashProgramming_TransferComplete( void )
{
	return (transferBytesToWrite == 0);

}

/* API call to see if transfer is active
*
 * Function: UdsFlashProgramming_TransferActive
 * Input: 	None
 * Return: 	0 if idle, 1 Transfer Active
 * Notes:
 */

bool UdsFlashProgramming_TransferActive( void )
{
	return transferActive;
}

/* API call to see if memory check is active
*
 * Function: UdsFlashProgramming_memoryCheckActive
 * Input: 	None
 * Return: 	0 if idle, 1 memory check Active
 * Notes:
 */

bool UdsFlashProgramming_MemoryCheckActive( void )
{
	return memoryCheckActive;
}

/* API call to see if memory Check is complete
*
 * Function: UdsFlashProgramming_memoryCheckComplete
 * Input: 	None
 * Return: 	0 if idle, 1 memorycCheck complete
 * Notes:
 */

bool UdsFlashProgramming_MemoryCheckComplete( void )
{
	return memoryCheckComplete;
}

/* API call to see if erase is complete
*
 * Function: UdsFlashProgramming_EraseComplete
 * Input: 	None
 * Return: 	0 if not complete, 1 if Erase complete
 * Notes:
 */
bool UdsFlashProgramming_EraseComplete( void )
{
	return (eraseSize == 0);

}

/* API call to send message to flashloader task
*
 * Function: UdsFlashProgramming_SendMessage
 * Input: 	message - message to send
 * Return: 	STATUS_SUCCESS if success, STATUS_ERROR if message couldn't be set
 * Notes: 	The message is copied upon success
 */
volatile static int udsfl_missedMessages = 0;
int UdsFlashProgramming_SendMessage(fl_message_t* message)
{
	int ret_val = STATUS_ERROR; // assume failure

	if(FL_message_queue != 0) {
		if (xQueueSend( FL_message_queue, message, 0 ) == pdTRUE) {
			ret_val = STATUS_SUCCESS;
			// use task delay to give UdsFlashProgram task chance to run and process message
			vTaskDelay(1);
		} else {
			udsfl_missedMessages++;
		}
	} else {
		udsfl_missedMessages++;
	}
	return ret_val;
}


/* API call to initialize buffer pool
*
 * Function: UdsFlashProgramming_BufferPoolInit
 * Input: 	none
 * Return: 	none
 * Notes:
 */
static void UdsFlashProgramming_BufferPoolInit ( void )
{
	bufferMutex = xSemaphoreCreateMutex();
	if (bufferMutex != NULL ) {
		int p = 0;
		for (int i=0; i <BUFFERS_IN_LARGE_POOL; i++) {
			bufferPoolFree[p] = BUFFER_STATUS_FREE;
			bufferPool[p].buffer_size = BUFFER_LARGE_SIZE;
			bufferPool[p].data_size = 0;
			bufferPool[p].data = &(bufferPoolDataLarge[i*BUFFER_LARGE_SIZE]);
			p++;
		}
		for (int i=0; i <BUFFERS_IN_SMALL_POOL; i++) {
			bufferPoolFree[p] = BUFFER_STATUS_FREE;
			bufferPool[p].buffer_size = BUFFER_SMALL_SIZE;
			bufferPool[p].data_size = 0;
			bufferPool[p].data = &(bufferPoolDataSmall[i*BUFFER_SMALL_SIZE]);
			p++;
		}

		bufferPoolInitialized = 1;
	}
}

/* API call to get buffer from buffer pool
*
 * Function: UdsFlashProgramming_GetBufferFromPool
 * Input: 	size - size of data to store in buffer
 * Return: 	pointer to buffer or NULL if none
 * Notes:
 */
volatile int numberBufferNotFound = 0;
data_buffer_t * UdsFlashProgramming_GetBufferFromPool ( uint16_t  size)
{
	data_buffer_t * buffer = NULL;
	uint16_t buffer_size = BUFFER_SMALL_SIZE; /* assume small buffer */

	if (size > BUFFER_SMALL_SIZE) {
		buffer_size = BUFFER_LARGE_SIZE;
	}

	if (bufferPoolInitialized) {
		if (xSemaphoreTake(bufferMutex, portMAX_DELAY) == pdTRUE ) {
			for (int i=0; i <BUFFERS_IN_POOL; i++) {
				if ( (bufferPoolFree[i] == BUFFER_STATUS_FREE ) && (bufferPool[i].buffer_size == buffer_size)){
					bufferPoolFree[i] = BUFFER_STATUS_INUSE;
					buffer = &bufferPool[i];
					bufferPool[i].data_size = 0;
					break;
				}
			}
			if (buffer == NULL) {
				numberBufferNotFound++;
			}
			xSemaphoreGive(bufferMutex);
		}
	}

	return buffer;
}

/* API call to return buffer to buffer pool
*
 * Function: UdsFlashProgramming_ReturnBufferToPool
 * Input: 	pointer to buffer to return
 * Return: 	none
 * Notes: OK to pass in null pointer it is a NOP
 */
void UdsFlashProgramming_ReturnBufferToPool ( data_buffer_t * buffer )
{
	if (bufferPoolInitialized) {
		if (xSemaphoreTake(bufferMutex, portMAX_DELAY) == pdTRUE ) {
			for (int i=0; i <BUFFERS_IN_POOL; i++) {
				if ( &bufferPool[i] == buffer ) {
					bufferPoolFree[i] = BUFFER_STATUS_FREE;
				}
			}
			xSemaphoreGive(bufferMutex);
		}
	}
}

/* API call to get memory start address and length from memoryAddressIndex
*
 * Function: UdsFlashProgramming_GetMemoryMap
 * Input: 	memory address index
 * Return: 	pointer to memory map if valid index, startAddress and Length return, NULL if index is invalid
 * Notes:
 */
static MemoryIndexMap * UdsFlashProgramming_GetMemoryMap( uint16_t index)
{
	MemoryIndexMap * found = NULL;

	for (int i=0; i < MEMORY_INDEX_MAP_SIZE; i++ ) {
		if (fl_MemoryIndexMap[i].index == index) {
			found = &fl_MemoryIndexMap[i];
			break;
		}
	}

	return found;
}

/******************************** PRIVATE FUNCTIONS *********************************/

/**
 * exitTransferData()
 *
 * When we get a message to Request Transfer Exit
 * This is the data that needs to be called
 *
 * This writes any data that wasn't written in the previous
 * transfer data commands.
 */
void exitTransferData()
{
	/* Do any clean up from download */
	if (transferHoldNotEmpty) {
		// still data to write to Flash
		uint32_t sizeToWrite = FEATURE_FLS_PF_BLOCK_WRITE_UNIT_SIZE - transferHoldSize;
		// set reset of buffer to FF
		memset(&transferHoldData[transferHoldSize], 0xFF, sizeToWrite);
		sizeToWrite = FEATURE_FLS_PF_BLOCK_WRITE_UNIT_SIZE;
		INT_SYS_DisableIRQGlobal();
		GPIO_DEBUG_FLASH_PROG_PHASE_START;
		int ret = FlashAccess_ProgramPFlash(addressCurrent, sizeToWrite, transferHoldData);
		GPIO_DEBUG_FLASH_PROG_PHASE_END;
		INT_SYS_EnableIRQGlobal();
		// add last data to CRC
		CRCUtil_WriteData((uint8_t *)addressCurrent, transferHoldSize);

		if (ret != STATUS_SUCCESS) {
			// Indicate failure in Flash write
			flashStatus |= WriteError;
		}

		transferHoldSize = 0;
		transferHoldNotEmpty = false;
	}
	downloadActive = false;
	// end of download
	GPIO_DEBUG_FLASH_PROG_ALL_END;
}

/**
 * checkMemoryCRC()
 *
 * Check the memory from the flash writing
 *
 * These currently need to be implemented for the
 * CRC and security Hash/signature
 */
void checkMemoryCRC(uint16_t numberCRCBytes)
{
	bool result = false; // assume CRCs don't match
	/*Check the data at the block we wrote */

	// CRC
	uint32_t localCRC = CRCUtil_GetResult();

	if (numberCRCBytes > 0) {
		// use CRC from UDS message
		result = memoryCheckCRC == localCRC;
	} else {
		result = CRCUtil_ValidateApplicationCRC();
	}

	if ( result) {
		// Clear CRC failure bit
		//SEGGER_RTT_printf(0,"CRC Passed !!!! %d\n", localCRC);
		memoryCheckStatus &= ~CHECK_VERIF_CRC_CHECK_FAILED;
	} else {
		// Set bit to indicate CRC failure
		//SEGGER_RTT_printf(0,"CRC Failed %d\n", localCRC);
		memoryCheckStatus |= CHECK_VERIF_CRC_CHECK_FAILED;
	}

}

