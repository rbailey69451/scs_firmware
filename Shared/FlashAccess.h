/*
 * FlashAccess.h
 *
 *  Created on: Aug 29, 2019
 *      Author: jcrannell-ash
 */

#ifndef SHARED_FLASHACCESS_H_
#define SHARED_FLASHACCESS_H_

int FlashAccess_Init();
int FlashAccess_GetEmulatedEEPROMStartAddress();
int FlashAccess_WriteEmulatedEEPROM(uint32_t address, uint32_t size, uint8_t *data);
int FlashAccess_ErasePFlash(uint32_t eraseAddress, uint32_t size);
int FlashAccess_ProgramPFlash(uint32_t addressCurrent, uint32_t sizeToWrite, uint8_t *ptrDataToWrite);

#endif /* SHARED_FLASHACCESS_H_ */
