/*
 * TestTask.c
 *
 *  Created on: Jul 26, 2019
 *      Author: jott
 */
/* test code to exercise the program flash with out having a CAN bus handy */

#include <stdint.h>
#include <stdio.h> //debug
#include <string.h>

#include "UdsFlashProgramming.h"
#include "ECP_UDS.h"
/* Free rtos includes */
#include "FreeRTOS.h"
#include "task.h"
#include "isotp_user.h"
#include "isotp_link.h"

//#include "SEGGER_RTT.h"

/* TEST DATA */
/* make a size a multiple of 16 */

/******* START CODE GENERATE BY OCTAVE SCRIPT *********/
char * headerText = " hello";
uint8_t recordData1[] = {
0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F};

uint8_t* recordData2 = NULL;

uint8_t recordData3[] = {
0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39};

uint8_t* recordData4 = NULL;


typedef struct {
  uint32_t  Address;
  uint32_t  MemorySize;
  uint8_t * Data;
  uint32_t  DataSize;
  uint32_t  Crc;
} MemoryBlocks_t;

MemoryBlocks_t memoryBlocks[] = {
{ 0x40000,
  128,
  recordData1,
  128,
  0x24650D57},
/*{ 0x40200,
  512,
  NULL,
  0,
  0xCBF29445},
{ 0x40600,
  9,
  recordData3,
  9,
  0xCBF43926},
{ 0x40800,
  250,
  NULL,
  0,
  0xA0292F1},
  */
};

uint32_t overallcrc = 0x2F764F27;

#define NUM_MEMORY_BLOCKS 1

/******* END CODE GENERATE BY OCTAVE SCRIPT *********/

#if 0
/* this block contains code snippets that need to be added to ECP_UDS.c and rtos.c in order
 * for the test task to send UDS messages as if the came from an external tester
 */

// 1. In ECP_UDS.c Define a message queue handle
//For testing purposes we are adding a test case here
//to test the UDS parse functions we have setup.
static QueueHandle_t UDS_message_queue = 0;

// 2. in the IMI_UDS() function create the queue before the for (;;) loop
#ifdef FLASHLOADER
	// TODO: remove when test task is no longer needed
	//For testing purposes we are adding a test case here
	//to test the UDS parse functions we have setup.
	UDS_message_queue = xQueueCreate( 10, sizeof( void* ) );
	if( UDS_message_queue == 0 )
	{
		// Queue was not created and must not be used.
		while(1) {

		}
	}
#endif


// 3. In ECP_UDS.c Read messages from queue within the for (;;) loop
#ifdef FLASHLOADER
		//For testing purposes we are adding a test case here
		//to test the UDS parse functions we have setup.
		UDS_message_t *testMessage;
		if(xQueueReceive(UDS_message_queue, &testMessage, 0 ) == pdTRUE)
		{
			UDS_parse(testMessage->data,&testMessage->size);
		}

#endif

// 4. In ECP_UDS.c add function to send messages to queue
#ifdef FLASHLOADER
//For testing purposes we are adding a test case here
//to test the UDS parse functions we have setup.

/* API call to send message to ECP_UDS task
 *
 * Function: UDS_SendMessage
 * Input: 	message - message to send
 * Return: 	0 if success, 1 if message couldn't be set
 * Notes: 	The message is copied upon success
 */
int UDS_SendMessage(UDS_message_t* message)
{
	int ret_val = 1; // assume failure

	if(UDS_message_queue != 0) {
		if (xQueueSend( UDS_message_queue, &message, 0 ) == pdTRUE) {
			ret_val = 0;
			vTaskDelay(0); // let ECP_UDS task read the message
		}
	}
	return ret_val;
}
#endif

// 5. in Flashloader rtos.c add task create for test task
xTaskCreate(TestTask_main, "Test task Task", 256, NULL, 2, NULL);
// end code snippets
#endif

#define DEFAULT_TRANSFER_BUFFER_SIZE 128

// CRC test
uint8_t crcTestData[] = "123456789";
#define CRC_TEST_RESULT  0x377A6011

static UDS_message_t UdsMessage;

volatile bool StartTest = false;
volatile bool StartChild = false;

void TestTask_SendMessage( UDS_message_t * UdsMessage )
{
#if 1
	/* send to local UDS parser */
	UDS_SendMessage(UdsMessage);
	vTaskDelay(pdMS_TO_TICKS(10));
#else
	/* send over isotp link ( via CAN2) */
	isotpSendToChild(child1, UdsMessage->data, UdsMessage->size);
#endif
}

/* RTOS task that implements the UDS Application up date
*
 * Function: TestTask_main
 * Input: 	RTOS parameters (none)
 * Return: 	none
 * Notes: 	Tests Flash programming
 */
void TestTask_main(void * argument)
{

	// TEST code
	uint32_t testCurrentAddress = 0x0000;
	uint32_t testCurrentSize = 128;
	uint32_t testCurrentEndAddress = 0;
	uint8_t * testDataSource = NULL;
	uint16_t testDataSize = 0;
	uint16_t testDataIndex = 0;

	uint8_t transferSequenceNumber = 0;
	uint32_t testBufferSize = DEFAULT_TRANSFER_BUFFER_SIZE;

	uint16_t p = 0;


	// if a child send a tester present to kick off test

	// delay to give other tasks a chance to start
	vTaskDelay(pdMS_TO_TICKS(1000));


	WhoAmI = utillities_GetEcpBankId();
#if 1
	if (WhoAmI == child1) {
		p = 0;
		UdsMessage.data[p++] = TesterPresentRSI;
		UdsMessage.data[p++] = 0x0;
		UdsMessage.size = p;
		isotp_send_ts(&g_Can2PtoC1Link, UdsMessage.data, UdsMessage.size);
	}
	if (WhoAmI == child2) {
		// Let Main_ecp know child is present
		p = 0;
		UdsMessage.data[p++] = TesterPresentRSI;
		UdsMessage.data[p++] = 0x0;
		UdsMessage.size = p;
		isotp_send_ts(&g_Can2PtoC2Link, UdsMessage.data, UdsMessage.size);

		while (StartChild == false);
		// tell Main_ecp to start test
		p = 0;
		UdsMessage.data[p++] = TesterPresent;
		UdsMessage.data[p++] = 0x0;
		UdsMessage.size = p;
		isotp_send_ts(&g_Can2PtoC2Link, UdsMessage.data, UdsMessage.size);
	}
#endif

	if (WhoAmI == main_ecp) {
		vTaskDelay(pdMS_TO_TICKS(3000));
	}

	// wait for a start flag from a child
	while (StartTest == false)
	{
		p = 0;
		vTaskDelay(pdMS_TO_TICKS(3000));
		UdsMessage.data[p++] = TesterPresent;
		UdsMessage.data[p++] = 0x0;
		UdsMessage.size = p;

		isotp_send_ts(&g_Can2PtoC1Link, UdsMessage.data, UdsMessage.size);

		isotp_send_ts(&g_Can2PtoC2Link, UdsMessage.data, UdsMessage.size);

	}


	// UDS_PARSE test code

	uint16_t tp_count = 0;

	while (tp_count > 0) {

		p = 0;
		UdsMessage.data[p++] = TesterPresent;
		UdsMessage.data[p++] = 0x0;
		UdsMessage.size = p;
		TestTask_SendMessage(&UdsMessage);
		vTaskDelay(pdMS_TO_TICKS(2000));
		tp_count--;
	}

	// 9/12/2019 updated to match Monaco logs
	// Securty request Seed
	p = 0;
	UdsMessage.data[p++] = SecurityAccess;
	//UdsMessage.data[p++] = SecurityAccessRequestSeedProgrammingPPR;
	UdsMessage.data[p++] = 0x05;
	UdsMessage.size = p;
	TestTask_SendMessage(&UdsMessage);

	// give ECP_UDS task time to process the message
	vTaskDelay(pdMS_TO_TICKS(300));

	// Security Send Key
	p = 0;
	UdsMessage.data[p++] = SecurityAccess;
	//UdsMessage.data[p++] = SecurityAccessSendKeyProgrammingPPR;
	UdsMessage.data[p++] = 0x06;
	UdsMessage.data[p++] = 0x00;
	UdsMessage.data[p++] = 0x00;
	UdsMessage.data[p++] = 0x19;
	UdsMessage.data[p++] = 0x88;
	UdsMessage.size = p;
	TestTask_SendMessage(&UdsMessage);

	// give ECP_UDS task time to process the message
	vTaskDelay(pdMS_TO_TICKS(1000));

	/* SEND FINGER PRINT */

	uint16_t supplierID = 0x6429;
	uint32_t serialNumber = 0x12345678;
	// monaco
	supplierID = 0x0004;
	serialNumber = 0x00030806;
	p = 0;
	UdsMessage.data[p++] = WriteDataByIdentifier;
	UdsMessage.data[p++] = 0xF1;
	UdsMessage.data[p++] = 0x5A;
	// UdsMessage.data[p++] = 1; //Logical Block 1 // In REV D. we do not write the logical block out.
	UdsMessage.data[p++] = (supplierID>> 8) & 0xFF;
	UdsMessage.data[p++] = (supplierID>> 0) & 0xFF;
	UdsMessage.data[p++] = 0x13;  //year
	UdsMessage.data[p++] = 0x09; // month
	UdsMessage.data[p++] = 0x0C; //day
	UdsMessage.data[p++] = (serialNumber>> 24) & 0xFF;
	UdsMessage.data[p++] = (serialNumber>> 16) & 0xFF;
	UdsMessage.data[p++] = (serialNumber>> 8) & 0xFF;
	UdsMessage.data[p++] = (serialNumber>> 0) & 0xFF;
	UdsMessage.size = p;
	TestTask_SendMessage(&UdsMessage);

	// give ECP_UDS task time to process the message
	vTaskDelay(pdMS_TO_TICKS(500));

	// erase memory
	p = 0;
	UdsMessage.data[p++] = RoutineControl;
	UdsMessage.data[p++] = StartRoutinePPR;
	UdsMessage.data[p++] = (RoutineEraseMemory >> 8) & 0xFF;
	UdsMessage.data[p++] = (RoutineEraseMemory ) & 0xFF;
	// Rev C end here, Rev D and later have the following
	// Monaco uses Rev C
	//UdsMessage.data[p++] = 0x01; //addressFormatIdentifier (always 0x01)
	//UdsMessage.data[p++] = MemoryAddressIndexApplication;  // address index
	UdsMessage.size = p;
	TestTask_SendMessage(&UdsMessage);

	// give ECP_UDS task time to process the message
	vTaskDelay(pdMS_TO_TICKS(1000));

	while ( !UdsFlashProgramming_EraseComplete())
	{
		vTaskDelay(pdMS_TO_TICKS(20));
	}

	for ( int mblock = 0; mblock < NUM_MEMORY_BLOCKS; mblock++) {
		// Download request
		testCurrentAddress = memoryBlocks[mblock].Address;
		testCurrentSize = memoryBlocks[mblock].MemorySize;
		testDataSource = memoryBlocks[mblock].Data;
		testDataSize = memoryBlocks[mblock].DataSize;
		testCurrentEndAddress = testCurrentAddress + testCurrentSize;
		testBufferSize = DEFAULT_TRANSFER_BUFFER_SIZE;
		testDataIndex = 0;

		p = 0;
		UdsMessage.data[p++] = RequestDownload;
		UdsMessage.data[p++] = 0x00;	// Data format Should be 0x00
		UdsMessage.data[p++] = 0x44;	// Size format
		UdsMessage.data[p++] = (testCurrentAddress >> 24) & 0xFF;
		UdsMessage.data[p++] = (testCurrentAddress >> 16) & 0xFF;
		UdsMessage.data[p++] = (testCurrentAddress >>  8) & 0xFF;
		UdsMessage.data[p++] = (testCurrentAddress      ) & 0xFF;
		UdsMessage.data[p++] = (testCurrentSize >> 24) & 0xFF;
		UdsMessage.data[p++] = (testCurrentSize >> 16) & 0xFF;
		UdsMessage.data[p++] = (testCurrentSize >>  8) & 0xFF;
		UdsMessage.data[p++] = (testCurrentSize      ) & 0xFF;
		UdsMessage.size = p;
		TestTask_SendMessage(&UdsMessage);

		// give ECP_UDS task time to process the message
		vTaskDelay(pdMS_TO_TICKS(500));

		transferSequenceNumber = 1; // Start at 1 per spec
		while (testCurrentAddress < testCurrentEndAddress) {

			if ((testCurrentAddress+testBufferSize) > testCurrentEndAddress ) {
				testBufferSize = testCurrentEndAddress - testCurrentAddress;
			}

			// data transfer
			p = 0;
			UdsMessage.data[p++] = TransferData;
			UdsMessage.data[p++] = transferSequenceNumber++;	// Data format Should be 0x00
			for (int i=0; i < testBufferSize; i++) {
				if ( testDataSource != NULL) {
					UdsMessage.data[p++] = testDataSource[testDataIndex];
					testDataIndex = (testDataIndex + 1) % testDataSize;
				} else {
					UdsMessage.data[p++] = (uint8_t) (i & 0xFF);
				}
			}
			UdsMessage.size = p;
			TestTask_SendMessage(&UdsMessage);

			// give ECP_UDS task time to process the message
			vTaskDelay(pdMS_TO_TICKS(1000));

			while(!UdsFlashProgramming_TransferComplete()) {
				//wait until transfer is complete
				vTaskDelay(pdMS_TO_TICKS(1));
			}

			testCurrentAddress += testBufferSize;
		}

		// exit download
		p = 0;
		UdsMessage.data[p++] = RequestTransferExit;

		UdsMessage.size = p;
		TestTask_SendMessage(&UdsMessage);

		// give ECP_UDS task time to process the message
		vTaskDelay(pdMS_TO_TICKS(200));
	} // end for NUM_MEMORY_BLOCKS


	// do check
	uint16_t numCRCbytes = 0; /* set to 4 to add CRC */
	uint16_t numSignatureBytes = 0; /* set to 20 for class C or 128 for class CCC */

	p = 0;
	UdsMessage.data[p++] = RoutineControl;
	UdsMessage.data[p++] = StartRoutinePPR;
	UdsMessage.data[p++] = (RoutineCheckRoutine >> 8) & 0xFF;
	UdsMessage.data[p++] = (RoutineCheckRoutine ) & 0xFF;
	if (numCRCbytes > 0 ) {
		// add CRC number of bytes and CRC
		UdsMessage.data[p++] = (numCRCbytes >> 8) & 0xFF;
		UdsMessage.data[p++] = numCRCbytes & 0xFF;
		for (int i = 0; i < numCRCbytes; i++) {
			UdsMessage.data[p++] =  (overallcrc >> (8*(3-i))) &0xFF;
		}
	}
	// Add Signature number of bytes and Signature
	if (numSignatureBytes > 0 ) {
		UdsMessage.data[p++] = (numSignatureBytes >> 8) & 0xFF;
		UdsMessage.data[p++] = numSignatureBytes & 0xFF;
		for (int i = 0; i < numSignatureBytes; i++) {
			UdsMessage.data[p++] =  0;
		}
	}
	UdsMessage.size = p;
	TestTask_SendMessage(&UdsMessage);

	// give ECP_UDS task time to process the message
	vTaskDelay(pdMS_TO_TICKS(200));

	// do compatibility
	p = 0;
	UdsMessage.data[p++] = RoutineControl;
	UdsMessage.data[p++] = StartRoutinePPR;
	UdsMessage.data[p++] = (RoutineCheckCompatibilityDependencies >> 8) & 0xFF;
	UdsMessage.data[p++] = (RoutineCheckCompatibilityDependencies ) & 0xFF;
	UdsMessage.size = p;
	TestTask_SendMessage(&UdsMessage);

	while (UdsFlashProgramming_MemoryCheckActive()) {
		// wait until verify is complete
		vTaskDelay(pdMS_TO_TICKS(1));
	}


	vTaskDelay(pdMS_TO_TICKS(200));

	/* The session completes with a call for restart */
//	p = 0;
//	UdsMessage.data[p++] = EcuReset;
//	UdsMessage.data[p++] = 1;
//	UdsMessage.size = p;
//	TestTask_SendMessage(&UdsMessage);
	// *** end TEST code


	while(1)
	{
		//wait here

		vTaskDelay(pdMS_TO_TICKS(10000));
	}

}

