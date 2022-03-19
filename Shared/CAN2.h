/*
 * CAN2.h
 *
 *      Author: R. Bailey
 */

#ifndef SOURCES_CAN2_H_
#define SOURCES_CAN2_H_

/*--Includes--*/
#include <ECP_MASTER_DEFS.h>
#include "CANMapping.h"
#include "canCom2.h"
#include "timers.h"


/*--Definitions--*/



#define CAN_INST_2 1	/*CAN instance 1 (channel 1)*/
/* Definition of power modes indexes, as configured in Power Manager Component
 *  Refer to the Reference Manual for details about the power modes.
 */


/*--Public Prototypes--*/



//check if valid input
AppStatusTypeDef CAN2_Init(void);
void CAN2_Rec_Init(void);
void CAN2_RecieveMessage(void * argument);
void CAN2_SendChild1Message(uint8_t , uint8_t);
void CAN2_SendParentFromChild1Message(uint8_t ,uint8_t);

<<<<<<< HEAD
=======
void CAN2_SendCCSVToChild(uint16_t speed);
void CAN2_SendParentFromChild1Height(float tempAngle1 , float tempAngle2);
void CAN2_SendTM2Message(void);

>>>>>>> 51be0177a400113c4aaea2eeb1e85e4a4bacaa5f
void CAN2_SendChild1DTCMessage(bool pass, uint8_t valve);
void CAN2_SendChild2DTCMessage(bool pass, uint8_t valve);
void CAN2_SendParentFromChild1DTCMessage(bool pass, uint8_t valve);
void CAN2_SendParentFromChild2DTCMessage(bool pass, uint8_t valve);
void CAN2_SendParentFromChild1DTC1Message(bool pass);
void CAN2_SendParentFromChild2DTC1Message(bool pass);
void CAN2_SendChildNmMessage(bool goToSleep);

// sends UDS message to CAN2
int CAN2_SendUdsMessage(const uint32_t arbitration_id, const uint8_t* data, const uint8_t size);
// Send message to Child2
void CAN2_SendChild2Message(uint8_t ValveID , uint8_t ValveDirection);
// Send message to parent from Child2
void CAN2_SendParentFromChild2Message(uint8_t ValveID , uint8_t ValveState);

TaskHandle_t	can1_send;
TaskHandle_t	can1_rec;
TaskHandle_t	can2_rec;
TaskHandle_t	convert_acd;
TaskHandle_t	valve_tran;
TaskHandle_t	ECP_UDS1;

/*Structure Defines*/

/* message name defines */


/*                                       
**define structure for a can message
**
*/

//sends status to ECP


#endif /* SOURCES_CAN1_H_ */
