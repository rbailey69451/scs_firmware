/*
 * pFlashStorage.h
 *
 *  Created on: Aug 5, 2019
 *      Author: jcrannell-ash
 */

#ifndef SHARED_PFLASHSTORAGE_H_
#define SHARED_PFLASHSTORAGE_H_

#include <stdio.h>

#define PFLASH_DATA_SIZE 256

/* THESE MUST MATCH WHAT IS IN THE LINKER FILES */
#define PFLASH_APP_DATA_MEMEORY_LOCATION  0x00040410
#define PFLASH_BOOT_DATA_MEMEORY_LOCATION 0x00000410

typedef struct
{
	uint8_t year;
	uint8_t week;
	uint8_t patch;
}SoftwareVersion_t;

typedef union
{
	uint8_t allData[PFLASH_DATA_SIZE];
	struct{
		// CRC for logical block reserve 8 bytes since that is the Flash programming size
		// CRC MUST be first in block followed by CRC start and end addresses
		union {
			uint8_t BlockCRC[8];
			uint32_t CRC32Bit;
		} CRC32;
		uint8_t * CRCStartAddress;
		uint8_t * CRCEndAddress;
		uint8_t VersionNumber;
		uint16_t MinimumHardwareVersionSupported;
		SoftwareVersion_t softwareVersion;
		uint8_t FreightlinerECUIdentificationSWPartNumber[13]; // Application only
	}dataStruct;
}pFLashData_t;


int pFlashStorage_init();
uint8_t pFlashStorage_getApplicationVersionNumber();
uint8_t pFlashStorage_getBootLoaderVersionNumber();
uint8_t pFlashStorage_getMyVersionNumber();
void pFlashStorage_getApplicationSoftwareVersion(SoftwareVersion_t *softwareVersion);
void pFlashStorage_getBootLoaderSoftwareVersion(SoftwareVersion_t *softwareVersion);
/* Application CRC access functions */
void pFlashStorage_getApplicationCRC32(uint32_t *CRC32);
void pFlashStorage_getApplicationCRCStartAddress(uint8_t **startAddress);
void pFlashStorage_getApplicationCRCEndAddress(uint8_t **endAddress);
/* Bootloader CRC access functions */
void pFlashStorage_getBootloaderCRC32(uint32_t *CRC32);
void pFlashStorage_getBootloaderCRCStartAddress(uint8_t **startAddress);
void pFlashStorage_getBootloaderCRCEndAddress(uint8_t **endAddress);
void pFlashStorage_getFreightlinerECUIdentificationSWPartNumber(uint8_t *PartNumber);

#endif /* SHARED_PFLASHSTORAGE_H_ */
