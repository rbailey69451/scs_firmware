/*
 * flashLoader.h
 *
 *  Created on: Jul 23, 2019
 *      Author: jcrannell-ash
 */

#ifndef SRC_UDSFLASHPROGRAMMING_H_
#define SRC_UDSFLASHPROGRAMMING_H_
#include <stdbool.h>
#include "isotp_link.h"

#include "../../Shared/ConfigSettings.h"

/* Memory Address Index*/
typedef enum  {
	MemoryAddressIndexApplication = 0,
	MemoryAddressIndexBootlock = 1,
	MemoryAddressIndexIvalid = 0xFF,
}MemoryAddressIndex;

/* Data buffer pool */

typedef struct data_buffer {
	uint16_t buffer_size;	/* size of actual buffer in bytes */
	uint16_t data_size;		/* size of actual data in buffer in bytes */
	uint16_t debug;    		/* used for Debug */
	uint8_t * data;			/* pointer to actual data buffer */
}data_buffer_t;


/* message */
typedef enum FL_MESSAGE_ID {
	FL_MESS_NO_MESS,
	FL_MESS_WRITE_FINGERPRINT,
	FL_MESS_REQUEST_DOWNLOAD,
	FL_MESS_TRANSFER_DATA,			/* message with data to write */
	FL_MESS_ERASE,
	FL_MESS_ABORT,
	FL_MESS_CHECK,
	FL_MESS_COMPATIBILITY,
	FL_MESS_TRANSFER_EXIT,
	/* response messages from child */
	FL_MESS_RSI_WRITE_FINGERPRINT,
	FL_MESS_RSI_REQUEST_DOWNLOAD,
	FL_MESS_RSI_TRANSFER_DATA,
	FL_MESS_RSI_ERASE,
	FL_MESS_RSI_ABORT,
	FL_MESS_RSI_CHECK,
	FL_MESS_RSI_COMPATIBILITY,
	FL_MESS_RSI_TRANSFER_EXIT,
	FL_MESS_RSI_NEGATIVE_RESPONSE,


} eFL_MESSAGE_ID_t;


// A0010023099  section 6.2.5.4 page 87 Table 76 defines Check Memory record and sizes
#define MAX_CRC_BYTES  4
#define MAX_SIGNATURE_BYTES 128
typedef struct {
	uint16_t routineIdentifier;
	uint16_t numCrcBytes;
	uint8_t* CrcBytes;
	uint16_t numSignatureBytes;
	uint8_t*  signatureBytes;
}fl_mess_check_memory_t;

typedef struct  {
	eFL_MESSAGE_ID_t ID;
	WhatAmI_states child;  // only valid for responses from children
	data_buffer_t* p_buffer;
	union {
		fl_mess_check_memory_t checkMemory;
	}payload;
} fl_message_t;

typedef enum
{
	EraseError = 0x01,				// Erase Flash encountered an error
	WriteError = 0x02,				// Flash Write encountered an error
}FlashStatusInformationBits_t;


void UdsFlashProgramming_main(void * argument);

int UdsFlashProgramming_SendMessage(fl_message_t* message);
bool UdsFlashProgramming_Busy( void );
bool UdsFlashProgramming_DownloadActive( void );
bool UdsFlashProgramming_DownloadComplete( void );
bool UdsFlashProgramming_TransferActive( void );
bool UdsFlashProgramming_TransferComplete( void );
bool UdsFlashProgramming_MemoryCheckActive( void );
bool UdsFlashProgramming_MemoryCheckComplete( void );
bool UdsFlashProgramming_EraseComplete( void );

void UdsFlashProgramming_ReturnBufferToPool ( data_buffer_t * buffer );
data_buffer_t * UdsFlashProgramming_GetBufferFromPool ( uint16_t size );

#endif /* SRC_UDSFLASHPROGRAMMING_H_ */
