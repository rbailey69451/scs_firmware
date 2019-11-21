/*
 * crc_util.c
 *
 *  Created on: Aug 19, 2019
 *      Author: jott
 */

#include <stdint.h>
#include "crc_driver.h"
#include "pFlashStorage.h"
#include "GPIO_Debug.h"


#define INST_CRC1 (0U)

#define CRC_CTRL_SEED  (CRC_CTRL_TCRC(1) | CRC_CTRL_WAS(1) | CRC_CTRL_FXOR(0) CRC_CTRL_TOTR(0) | CRC_CTRL_TOT(0) )
#define CRC_CTRL_DATA  (CRC_CTRL_TCRC(1) | CRC_CTRL_WAS(0) | CRC_CTRL_FXOR(0) CRC_CTRL_TOTR(0) | CRC_CTRL_TOT(0) )
// CRC32 / CKSUM
#define CRC_SEED  0xFFFFFFFF
#define CRC_POLY  0x04C11DB7


/* CRC Initialization function
*
 * Function: CRCUtil_Init
 * Input: 	none
 * Return: 	none
 * Notes:   Initializes the CRC module for 32 bit CRC
 *          IEEE 32 CRC (see: https://en.wikipedia.org/wiki/Cyclic_redundancy_check#CRC-32_algorithm)
 *          Ploy = 0x04C11DB7
 *          Seed = 0x00000000
 *
 *          This function should be called prior to starting the CRC calculation.
 *          on return the CRC module is ready to start calculating the CRC
 */
/*  CRC_CTRL_TCRC(1)		// 32 bit CRC
 *  CRC_CTRL_WAS(1)			// set Seed
 *  CRC_CTRL_FXOR(0)		// No XOR on Read of CRC
 *  CRC_CTRL_TOTR(0)		// No transpose on Read
 *  CRC_CTRL_TOT(0)         // No transpose on writes
 */

void CRCUtil_Init( void )
{
	crc_user_config_t crc1_InitConfig0;

	CRC_DRV_GetDefaultConfig(&crc1_InitConfig0);
	CRC_DRV_Init(INST_CRC1, &crc1_InitConfig0);

	// the following is from https://community.nxp.com/thread/113992
	crc1_InitConfig0.complementChecksum = true;
	crc1_InitConfig0.writeTranspose = CRC_TRANSPOSE_BITS_AND_BYTES;
	crc1_InitConfig0.readTranspose = CRC_TRANSPOSE_BITS_AND_BYTES;
	crc1_InitConfig0.seed = CRC_SEED;
	crc1_InitConfig0.polynomial = CRC_POLY;
	crc1_InitConfig0.crcWidth = CRC_BITS_32;


	status_t crc_status = CRC_DRV_Configure(INST_CRC1, &crc1_InitConfig0);

	if (crc_status != STATUS_SUCCESS) {
		// CRC not ready
	}

}

/* CRC Appends a block of bytes to the current CRC calculation
*
 * Function: CRCUtil_WriteData
 * Input: 	data - uint8_t * pointer to data
 *          dataSize - size of data (number of bytes)
 * Return: 	none
 * Notes:   Writes data to compute CRC
 *
 *          This function should be called to append data to current CRC
 *          It can be called multiple times
 */
void CRCUtil_WriteData( uint8_t * data, uint32_t dataSize )
{
	CRC_DRV_WriteData(INST_CRC1, data, dataSize);
}

/* CRC This function returns the current result of the CRC calculation.
*
 * Function: CRCUtil_GetResult
 * Input: 	none
 * Return: 	32 bit CRC
 * Notes:   returns CRC Result
 *
 *          This function should be called to get the results of the current CRC
 */
uint32_t CRCUtil_GetResult( void )
{
	return CRC_DRV_GetCrcResult (INST_CRC1);
}

/* CRC This function computes the CRC calculation over the specified logical block.
*
 * Function: CRCUtil_ComputeCRCLogiclBlock
 * Input: 	startAddress - starting address
 * 			endAddress   - Ending Address (non inclusive)
 * Return: 	32 bit CRC
 * Notes:   returns CRC Result
 *          will skip 8 byte at offset 0x410 as that is where the CRC is located.
 *
 */
uint32_t CRCUtil_ComputeCRCLogiclBlock( uint8_t *startAddress, uint8_t *endAddress )
{
	/* The eight bytes at offset 0x410 are skipped to
	 * match the exclusion of the 8 bytes in the post build CRC step
	 * Increment of the Address by 8 bytes matches the 8 bytes that were skipped
	 */
	uint8_t *currentAddress = startAddress;
	uint8_t *CRCAddress = startAddress + 0x410;
	uint32_t IncAddress = 8;

	GPIO_DEBUG_CRC_CHECK_APP_START;
	CRCUtil_Init();

	while ((currentAddress + IncAddress) < endAddress )
	{
		if (currentAddress != CRCAddress) {
			CRCUtil_WriteData(currentAddress, IncAddress);
		}
		currentAddress += IncAddress;
	}

	// See if there is a partial block
	if (currentAddress < endAddress) {
		IncAddress = endAddress - currentAddress;
		CRCUtil_WriteData((uint8_t*)currentAddress, IncAddress);
	}

	GPIO_DEBUG_CRC_CHECK_APP_END;
	return CRC_DRV_GetCrcResult (INST_CRC1);
}

/* CRC This function computes the CRC of the application Logical block and compares it to the stored CRC.
*
 * Function: CRCUtil_ValidateApplicationCRC
 * Input: 	none
 * Return: 	true if CRCs match, false otherwise
 * Notes:
 *
 */
bool CRCUtil_ValidateApplicationCRC( void )
{
	bool retVal = false;  // assume CRCs don't match
	uint32_t storedCRC  = 0;
	uint8_t  *startAddress, *endAddress;
	uint32_t computedCRC = 0xF;
	/* verify that the pFlash data is up to date by re-initializing it */
	pFlashStorage_init();

	pFlashStorage_getApplicationCRC32(&storedCRC);
	pFlashStorage_getApplicationCRCStartAddress(&startAddress);
	pFlashStorage_getApplicationCRCEndAddress(&endAddress);

	if(startAddress != (uint8_t*)0xFFFFFFFF && endAddress != (uint8_t*)0xFFFFFFFF)
	{
		computedCRC = CRCUtil_ComputeCRCLogiclBlock(startAddress, endAddress);
	}

	if (computedCRC == storedCRC) {
		retVal = true;
	}
	return retVal;
}

/* CRC This function computes the CRC of the Bootlock Logical block and compares it to the stored CRC.
*
 * Function: CRCUtil_ValidateBootloaderCRC
 * Input: 	none
 * Return: 	true if CRCs match, false otherwise
 * Notes:
 *
 */
bool CRCUtil_ValidateBootloaderCRC( void )
{
	bool retVal = false;  // assume CRCs don't match
	uint32_t storedCRC;
	uint8_t *startAddress, *endAddress;

	/* verify that the pFlash data is up to date by re-initializing it */
	pFlashStorage_init();

	pFlashStorage_getBootloaderCRC32(&storedCRC);
	pFlashStorage_getBootloaderCRCStartAddress(&startAddress);
	pFlashStorage_getBootloaderCRCEndAddress(&endAddress);

	uint32_t computedCRC = CRCUtil_ComputeCRCLogiclBlock(startAddress, endAddress);

	if (computedCRC == storedCRC) {
		retVal = true;
	}
	return retVal;
}
