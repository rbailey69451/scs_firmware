/*
 * FlashAccess.c
 *
 *  Created on: Aug 29, 2019
 *      Author: jcrannell-ash
 */

#include "Flash1.h"
#include "flash_driver.h"

/* Declare a FLASH config struct which initialized by FlashInit, and will be used by all flash operations */
flash_ssd_config_t flashSSDConfig;

int FlashAccess_Init()
{
	int ret = STATUS_SUCCESS;
	/* Always initialize the driver before calling other functions */
	ret = FLASH_DRV_Init(&Flash1_InitConfig0, &flashSSDConfig);
	DEV_ASSERT(STATUS_SUCCESS == ret);

	/* Config FlexRAM as EEPROM if it is currently used as traditional RAM */
	if (flashSSDConfig.EEESize == 0u)
	{
#if 0 /* disable erasing all PFlash */
	        /* First, erase all Flash blocks if code is placed in RAM to ensure
	         * the IFR region is blank before partitioning FLexNVM and FlexRAM */
	        ret = FLASH_DRV_EraseAllBlock(&flashSSDConfig);
	        DEV_ASSERT(STATUS_SUCCESS == ret);

	        /* Verify the erase operation at margin level value of 1 */
	        ret = FLASH_DRV_VerifyAllBlock(&flashSSDConfig, 1u);
	        DEV_ASSERT(STATUS_SUCCESS == ret);
#endif
	        /* Configure FlexRAM as EEPROM and FlexNVM as EEPROM backup region,
	         * DEFlashPartition will be failed if the IFR region isn't blank.
	         * Refer to the device document for valid EEPROM Data Size Code
	         * and FlexNVM Partition Code. For example on S32K144:
	         * - EEEDataSizeCode = 0x02u: EEPROM size = 4 Kbytes
	         * - DEPartitionCode = 0x08u: EEPROM backup size = 64 Kbytes */
	        ret = FLASH_DRV_DEFlashPartition(&flashSSDConfig, 0x02u, 0x08u, 0x0u, false, true);
	        DEV_ASSERT(STATUS_SUCCESS == ret);

	        /* Re-initialize the driver to update the new EEPROM configuration */
	        ret = FLASH_DRV_Init(&Flash1_InitConfig0, &flashSSDConfig);
	        DEV_ASSERT(STATUS_SUCCESS == ret);

	        /* Make FlexRAM available for EEPROM */
	        ret = FLASH_DRV_SetFlexRamFunction(&flashSSDConfig, EEE_ENABLE, 0x00u, NULL);
	        DEV_ASSERT(STATUS_SUCCESS == ret);
	    }
	    else    /* FLexRAM is already configured as EEPROM */
	    {
	        /* Make FlexRAM available for EEPROM, make sure that FlexNVM and FlexRAM
	         * are already partitioned successfully before */
	        ret = FLASH_DRV_SetFlexRamFunction(&flashSSDConfig, EEE_ENABLE, 0x00u, NULL);
	        DEV_ASSERT(STATUS_SUCCESS == ret);
	    }

	    return ret;
}


int FlashAccess_GetEmulatedEEPROMStartAddress()
{
	return flashSSDConfig.EERAMBase;
}



int FlashAccess_WriteEmulatedEEPROM(uint32_t address, uint32_t size, uint8_t *data)
{
	return FLASH_DRV_EEEWrite(&flashSSDConfig, address, size, data);
}

int FlashAccess_ErasePFlash(uint32_t eraseAddress, uint32_t size)
{
	return FLASH_DRV_EraseSector(&flashSSDConfig, eraseAddress, size);
}

int FlashAccess_ProgramPFlash(uint32_t addressCurrent, uint32_t sizeToWrite, uint8_t *ptrDataToWrite)
{
	return FLASH_DRV_Program(&flashSSDConfig, addressCurrent, sizeToWrite, ptrDataToWrite);
}
