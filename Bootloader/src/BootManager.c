/*
 * BootManager.c
 *
 *  Created on: Aug 7, 2019
 *      Author: jcrannell-ash
 */

#include "../../Shared/ConfigSettings.h"
#include "stdbool.h"
#include "S32K144.h"
#include "status.h"
#include "ECP_UDS.h"
#include "crc_util.h"
#include "UdsFlashProgramming.h"

/** DEFINES **/
#define APP_START_ADDRESS 0x00040000

/** PRIVATE FUNCTION DECLARATIONS **/
bool isProgrammingRequestSet();
bool isApplicationValid();
void JumpToApplication(unsigned int userSP, unsigned int userStartup);


/**
 * BootManager_main
 *
 * This function determines if all conditions are good to run the
 * application code. If the system is not requesting a reprogramming
 * and the application code is still valid, the system will boot the
 * application.
 *
 * If either of those options are not set, than the application will
 * not be booted, and instead the FlashLoader code will continue to run.
 *
 * NOTE: EEPROM required to check the above settings
 */
int BootManager_main()
{

	if (!CRCUtil_ValidateApplicationCRC() ) {
		isCRCValid = false;
		return STATUS_ERROR;

	}


	if(false == isProgrammingRequestSet())
	{
//		if(true == isApplicationValid())
//		{
			JumpToApplication(*((uint32_t*)APP_START_ADDRESS), *((uint32_t*)(APP_START_ADDRESS + 4)));
			while(1)
			{
				//Should never get here, the bootmanager
				//should have jumped to the application
			}
//		}
	}

	return STATUS_SUCCESS;
}

/**
 * Check the EEPROM to see if the last time the application
 * ran if the ProgrammingSession was requested.
 * If it was the application will NOT boot.
 */
bool isProgrammingRequestSet()
{
	bool ret = false;
	if(ProgrammingSession == ConfigSettings_GetSessionControl())
	{
		ret = true;
	}
	return ret;
}

/**
 * Check the EEPROM Logical block to see if the
 * application code is valid
 * This is determined at programming time by checking
 * a CRC and Security Signature.
 * If the code is NOT valid. Than the system will NOT boot.
 */
bool isApplicationValid()
{
	bool ret = false;

	uint8_t status = ConfigSettings_StatusInformation(MemoryAddressIndexApplication);
	// Software Programmed and Valid && No SW Missmatch && No Hardware Mismatch
	if ( ((status & isSoftwareValid) == isSoftwareValid)
	  && ((status & isSoftwareMismatch) == 0x0)
	  && ((status & isHardwareMismatch) == 0x0) )
	{
		ret = true;
	}
	else
	{
		isCRCValid = false;
	}
	return ret;
}

/**
 * Used to jump to the entry point of the user application
 * The Vector table of the user application must be located at 0x1000
 *
 * */
void JumpToApplication(unsigned int userSP, unsigned int userStartup)
{
	/* Set up stack pointer */
	__asm("msr msp, r0");
	__asm("msr psp, r0");

	/* Relocate vector table */
	S32_SCB->VTOR = (uint32_t)APP_START_ADDRESS;

	/* Jump to application PC (r1) */
	__asm("mov pc, r1");
}

