/*
 * IMI_NM.h
 *
 *  Created on: Jul 17, 2019
 *      Author: RBailey
 */

#ifndef SOURCES_IMI_NM_H_
#define SOURCES_IMI_NM_H_

/*--Includes--*/
#include <ECP_MASTER_DEFS.h>
#include "CANMapping.h"
#include "canCom1.h"
#include "timers.h"
#include "flash1.h"
#include "isotp.h"
#include "ECP_UDS.h"



/* NM MOdes */
typedef enum {
	LimpHome = 0xFC,
	Ring = 0xFD,
	Alive = 0xFE,
	SignalNotAvailable = 0xFF,
} NMMode;

typedef struct
	{
	uint8_t NM_Ud_Launch : 6;
	uint8_t NM_Sleep_Ack : 1;
	uint8_t NM_Sleep_Ind : 1;
	} opcodept2;

typedef struct
	{
		union
		{
		uint8_t NmOpCode2;
		opcodept2 NmOpCode2u;
		};
	} opcodept21;
/*--Prototypes--*/
void IMI_NM_can(canMessageType*);
int SendNmMessage(uint8_t, uint8_t, uint8_t);
void IMI_NM_Init();

TimerHandle_t  xOneShotTimer3;

extern uint8_t sleep_flag;
#endif /* SOURCES_IMI_NM_H_ */
