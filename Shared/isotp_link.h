/*
 * isotp_link.h
 *
 *  Created on: Sep 11, 2019
 *      Author: jott
 *
 *      update by Rbailey 3/1/22 for FEM address read.
 */

#ifndef SHARED_ISOTP_LINK_H_
#define SHARED_ISOTP_LINK_H_

#include <stdint.h>
#include "isotp_user.h"
#include "isotp.h"
#include "utilities.h"


/*
 * J1939 message ID's
 */

#define CCSV_ID			0x0CFEF100
#define ASC1_ID			0x18FE5A2F
#define PROPB_14_ID		0x18FF1448
#define PROPB_15_ID		0x18FF1548
#define PROPB_1D_ID		  0x18FF1D88
#define FEM_Environmental 0x18FF018F

/*
 * CAN message Defines
 * ECP send - non UDS
 */

#define ECP_C01_ID		0x14FF00DA					/*First status message that comes from the ECP*/
#define ECP_C02_ID		0x14FF01DA					/*Second status message that comes from the ECP*/
#define NM_ECP_ID		0x18FF80DA					/*NM that comes from the ECP*/
#define DM1MSG			0x10FECADA

/*
 * Arbitration IDs
 * ECP receive - non UDS
 */

#define SCA_C23_AR_ID	0x14FF2321					/*Command message from SCA*/
#define XMC_C09_AR_ID	0x18FF09E6					/*Command message 1 from XMC*/
#define XMC_C12_ID		0x18FF0BE6					/*Command message 2 from XMC*/
#define CGW_C1			0x18FF0025



//These are all NM messages that we would like to turn into a mask
#define NM_SCA			0x18ff8021
#define NM_CGW			0x18ff8025
#define NM_APPL_NWT_ID	0x18FF8026


#define NM_CLCS			0x18ff802f
#define NM_EAPU			0x18ff8030
#define NM_ASA			0x18ff8038
#define NM_SCH			0x18ff8047
#define NM_BESO			0x18ff8080
#define NM_APS			0x18ff8082
#define NM_RPS			0x18ff8083
#define NM_MUX4			0x18ff808D
#define NM_MUX5			0x18ff808E
#define NM_MUX7			0x18ff8090
#define NM_EHPS2		0x18ff80A5
#define NM_EHPS3		0x18ff80A6
#define NM_ECP_RX_ID	0x18FF80DA
#define NM_ECP_Receiver_ID		0xDA

/* ECP UDS CAN Identifiers */
#define FunCanID		0x18DBFFF1					/* CAN identifier for functional requests */
#define PhyCanReqID		0x18DADAF1					/* CAN identifier for physical requests */
#define PhyCanRspID		0x18DAF1DA					/* CAN identifier for physical response */


// can stuff for legacy stuff - remove before flight
#define SCA_C2			0x10FF0021
#define ECP_CAL			0x18FFFF0F

#define IMI_test_ID		0x12345678					/*Test message for sleep testing*/
#define IMI_stest_ID	0x18FFEEDA					/*Test message for sleep testing*/


/* Link arbitration IDs for CAN2 */
// IMI CAN messages from children
#define IMI_ID_00	0x10ffff00	//child 1
#define IMI_ID_01	0x10ffff01	//child 2

#define IMI_ID_10	0x10ffff10	//child 1
#define IMI_ID_20	0x10ffff20	//child 1
#define IMI_ID_11	0x10ffff11	//child 2
#define IMI_ID_21	0x10ffff21	//child 2

// IMI CAN messages to children
#define IMI_ID_04	0x10ffff04	//child 1
#define IMI_ID_05	0x10ffff05	//child 2

#define IMI_ID_14	0x10ffff14	//child 1
#define IMI_ID_15	0x10ffff15	//child 2

// Bootloader CAN messages from children
#define CHILD1_PARENT_ID	0x1affff00
#define CHILD2_PARENT_ID	0x1affff01
// Bootloader CAN messages to children
#define PARENT_CHILD1_ID	0x1affff04
#define PARENT_CHILD2_ID	0x1affff05

/*Function List*/

/*--Global Variables--*/
extern IsoTpLink g_phylink, g_funclink;
extern IsoTpLink g_Can2PtoC1Link, g_Can2PtoC2Link;

void isotpInit(void);
// exported buffer access fucntions
int UDS_GetIsotpLinkSendBufSize(IsoTpLink * link);
uint8_t * UDS_GetIsotpLinkSendBuf(IsoTpLink * link);
void UDS_ReturnIsotpLinkSendBuf(IsoTpLink * link);
int UDS_GetIsotpLinkRecvBufSize(IsoTpLink * link);
uint8_t * UDS_GetIsotpLinkRecvBuf(IsoTpLink * link);
void UDS_ReturnIsotpLinkRecvBuf(IsoTpLink * link);
int isotpSendToChild(WhatAmI_states child, const uint8_t * buf, uint16_t size);

// thread safe isotp calls
void isotp_poll_ts(IsoTpLink *link);
int isotp_send_ts(IsoTpLink *link, const uint8_t payload[], uint16_t size);
int isotp_send_with_id_ts(IsoTpLink *link, uint32_t id, const uint8_t payload[], uint16_t size);
int isotp_receive_ts(IsoTpLink *link, uint8_t *payload, const uint16_t payload_size, uint16_t *out_size);
void isotp_on_can_message_ts(IsoTpLink *link, uint8_t *data, uint8_t len);

#endif /* SHARED_ISOTP_LINK_H_ */
