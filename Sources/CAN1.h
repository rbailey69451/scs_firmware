/*
 * CAN1.h
 *
 * Edited by R. Bailey
 * 3/25/19
 * 3/29/19	clean up of unused structures and function prototypes
 *
 *edited by chris nee 2/6
 *edited
 *  Created on: Jan 8, 2019
 *      Author: dskinner
 */

#ifndef SOURCES_CAN1_H_
#define SOURCES_CAN1_H_

/*--Includes--*/
#include <ECP_MASTER_DEFS.h>
#include "CANMapping.h"
#include "canCom1.h"
#include "timers.h"
#include "flash1.h"
/*--Definitions--*/

#define	STATUS1_CYCLE_TIME			100			/*Cycle time in ms for the ECP status update*/

/*CAN message Defines*/
#define ECP_C01_ID		0x14FF00DA					/*First status message that comes from the ECP*/
#define ECP_C02_ID		0x14FF01DA					/*Second status message that comes from the ECP*/
#define SCA_C23_AR_ID	0x14FF2321					/*Command message from SCA*/
#define XMC_C09_AR_ID	0x18FF09E6					/*Command message 1 from XMC*/
#define XMC_C12_ID		0x18FF0BE6					/*Command message 2 from XMC*/

#define SCA_C2			0x10FF0021
#define ECP_CAL			0x18FFFF0F

#define IMI_test_ID		0x12345678					/*Test message for sleep testing*/
#define IMI_stest_ID	0x87654321					/*Test message for sleep testing*/


/*Function List*/

#define CAN_INST_1 0	/*CAN instance 1 (channel 1)*/
/* Definition of power modes indexes, as configured in Power Manager Component
 *  Refer to the Reference Manual for details about the power modes.
 */
#define RUN   (0u) /* Run                 */
#define VLPR  (1u) /* Very low power run  */
#define STOP1 (2u) /* Stop option 1       */
#define STOP2 (3u) /* Stop option 2       */
#define VLPS  (4u) /* Very low power stop */


/*--Public Prototypes--*/
static TimerHandle_t  xOneShotTimer, xOneShotTimer2;
BaseType_t xTimer1Started;
status_t MCALstatus,retV;
uint8_t solenoidMap[20];

//check if valid input
AppStatusTypeDef CAN1_Init(void);
void CAN1_Rec_Init(void);
void initVEPS();
void GoToSleep(void);

/*Value Defines*/
typedef enum
{
	AWAKE =			0x0,
	SLEEPING = 		0x1,
	GO_TO_SLEEP =	0x2,
	WAKEUP =		0x3,
	WAKEING = 		0x4,
} sleepValueDefines;

/*Value Defines*/
typedef enum
{
	DISENGG =			0x0,
	ENGG = 				0x1,
	ERR = 				0x2,
	SNA = 				0x3
} twobitValueDefines;

/*Structure Defines*/

/* message name defines */

twobitValueDefines get_status(controlTypeNames);


typedef enum
{
	OPEN_VALVE,
	CLOSE_VALVE
} valveCommand;

/*
**define structure for ECP_CAL_ID
**all bitfields start filling at least sig bit (little endian)
*/
typedef union
{
	struct
	{
		uint32_t Sol_Cal1 : 8;
		uint32_t Sol_Cal2 : 8;
		uint32_t Sol_Cal3 : 8;
		uint32_t Sol_Cal4 : 8;
	} values;
	uint32_t data_reg;
} ecp_cal_message_0_32;

typedef union
{
	struct
	{
		uint32_t Sol_Cal5 : 8;
		uint32_t Sol_Cal6 : 8;
		uint32_t DigIn_Cal1 : 1;
		uint32_t DigIn_Cal2 : 1;
		uint32_t DigIn_Cal3 : 1;
		uint32_t DigIn_Cal4 : 1;
		uint32_t DigIn_Cal5 : 1;
		uint32_t DigIn_Cal6 : 1;
		uint32_t NONE		: 2;

		uint32_t Ignition_Time_Cal : 8;

	} values;
	uint32_t data_reg;
} ecp_cal_message_32_64;


/*
**define structure for SCA_C2_ID
**all bitfields start filling at least sig bit (little endian)
*/
typedef union
{
	struct
	{
		uint32_t IgnSw_Stat_SCA : 4;
		uint32_t SysVolt_Stat : 2;
		uint32_t EngCrk_Stat : 2;
		uint32_t LoBm_Cmd : 2;
		uint32_t HiBm_Cmd : 2;
		uint32_t TurnSglLt_Cmd_SCA : 2;
		uint32_t TurnSglRt_Cmd_SCA : 2;
		uint32_t FogLmpFt_Cmd : 2;
		uint32_t HazLgtInd_Cmd_SCA : 2;
		uint32_t TurnSglIndTrlrLt_Cmd : 2;
		uint32_t TurnSglIndTrlrRt_Cmd : 2;
		uint32_t ML_TrtrLt_Cmd : 2;
		uint32_t ML_TrtrRt_Cmd : 2;
		uint32_t ML_TrlrLt_Cmd : 2;
		uint32_t ML_TrlrRt_Cmd : 2;
	} values;
	uint32_t data_reg;
} sca_c2_message_0_32;

typedef union
{
	struct
	{
		uint32_t PNM_Grp_Stat : 1;
		uint32_t PNM_Grp2_Stat : 1;
		uint32_t PNM_Grp3_Stat : 1;
		uint32_t PNM_Grp4_Stat : 1;
		uint32_t PNM_Grp5_Stat : 1;
		uint32_t PNM_Grp6_Stat : 1;
		uint32_t PNM_Grp7_Stat : 1;
		uint32_t PNM_Grp8_Stat : 1;
		uint32_t PNM_Grp9_Stat : 1;
		uint32_t PNM_Grp10_Stat : 1;
		uint32_t PNM_Grp11_Stat : 1;
		uint32_t PNM_Grp12_Stat : 1;

		uint32_t PNM_PrdctnMd_Stat : 1;
		uint32_t PNM_TrpMd_Stat : 1;
		uint32_t PNM_Err_Stat : 1;
		uint32_t PNM_SNA_Stat : 1;

		uint32_t HiBmActv_Stat : 2;
		uint32_t DispSysVolt_Stat : 2;
		uint32_t CmflMd_Stat : 2;
		uint32_t PanelLmp_Cmd : 2;

		uint32_t PanelLmpDim_Cval : 8;

	} values;
	uint32_t data_reg;
} sca_c2_message_32_64;
/*                                       
**define structure for ecpcan1_ID
**all bitfields start filling at least sig bit (little endian)
*/

typedef union
{
	struct
	{
		uint32_t CRC_SG_ECP_C01_AR_Pkt : 8;
		uint32_t SQC_SG_ECP_C01_AR_Pkt : 4;
		uint32_t WnchBRKSol_Stat_ECP : 2;
		uint32_t TrlrHldSol_Stat_ECP : 2;
		uint32_t SuspDmpApplySol_Stat_ECP : 2;
		uint32_t SuspDmpRaiseSol_Stat_ECP : 2;
		uint32_t SuspDmpRelsSol_Stat_ECP : 2;
		uint32_t PTO_3_Sol_Stat_ECP : 2;
		uint32_t PTO_2_Sol_Stat_ECP : 2;
		uint32_t PTO_1_Sol_Stat_ECP : 2;
		uint32_t KPinRelSol_Stat_ECP : 2;
		uint32_t DiffLkRA3_Sol_Stat_ECP : 2;
	} values;
	uint32_t data_reg;
} ecpcan1_message_0_32;

typedef union
{
	struct
	{
		uint32_t DiffLkRA2_Sol_Stat_ECP : 2;
		uint32_t DiffLkRA1_Sol_Stat_ECP : 2;
		uint32_t DiffLkIAR_Sol_Stat_ECP : 2;
		uint32_t DiffLkIAR2_Sol_Stat_ECP : 2;

		uint32_t AirSldFthWhlSol_stat_ECP : 2;
		uint32_t ActvLubMgmtSol_stat_ECP : 2;
		uint32_t BrkChkSol_Stat_ECP : 2;
		uint32_t AuxTxHiPrtSol_Stat_ECP : 2;

		uint32_t AuxTxLoPrtSol_Stat_ECP : 2;
		uint32_t AuxTxNeuPrtSol_Stat_ECP : 2;
		uint32_t AuxTxOvrPrtSol_Stat_ECP : 2;
		uint32_t AuxTxUndrPrtSol_Stat_ECP : 2;

		uint32_t LiftAxle1Sol_Stat_ECP : 2;
		uint32_t LiftAxle2Sol_stat_ECP : 2;
		uint32_t LiftAxle3Sol_stat_ECP : 2;
		uint32_t LiftAxle4Sol_stat_ECP : 2;
	} values;
	uint32_t data_reg;
} ecpcan1_message_32_64;


/*                                       
**define structure for ecpcan2_ID
*/
typedef union
{
	struct
	{
		uint32_t DigIn1_Stat_ECP: 2;
		uint32_t DigIn2_Stat_ECP: 2;
		uint32_t DigIn3_Stat_ECP: 2;
		uint32_t DigIn4_Stat_ECP: 2;
		uint32_t DigIn5_Stat_ECP: 2;
		uint32_t DigIn6_Stat_ECP: 2;
		uint32_t TGB_FA_PrtSol_Stat_ECP: 2; 
		uint32_t TGB_RA_PrtSol_Stat_ECP: 2;
		uint32_t TGB_LoRngPrtSol_Stat_ECP: 2;
		uint32_t TGB_HiRngPrtSol_Stat_ECP: 2;
		uint32_t TGB_NeuRngPrtSol_Stat_ECP: 2;
		uint32_t TwoSpdAxleSol_Stat_ECP : 2;
		uint32_t : 0; //fill the other bits with the rest
	} values;
	uint32_t data_reg;
} ecpcan2_message_0_32;


typedef union
{
	struct
	{
		uint32_t : 0; //nothing in the most sig for this type
	} values;
	uint32_t data_reg;
} ecpcan2_message_32_64;


/*                                       
**define structure for sca_c23_ar_ID
*/
typedef union
{
	struct
	{
		uint32_t CRC_SG_SCA_C23_AR_Pkt : 8;
		uint32_t SQC_SG_SCA_C23_AR_Pkt : 4;
		uint32_t :4;
		uint32_t SuspDmpApplySol_Cmd_SCA : 2;
		uint32_t SuspDmpRaiseSol_Cmd_SCA : 2;
		uint32_t SuspDmpRelsSol_Cmd_SCA : 2;
		uint32_t PTO_3_Sol_Cmd_SCA : 2;
		uint32_t PTO_2_Sol_Cmd_SCA : 2; 
		uint32_t PTO_1_Sol_Cmd_SCA : 2;
		uint32_t KPinRelSol_Cmd_SCA : 2;
		uint32_t DiffLkRA3_Sol_Cmd_SCA : 2;
	} values;
	uint32_t data_reg;
} sca_c23_ar_message_0_32;

typedef union
{
	struct
	{

		uint32_t DiffLkRA2_Sol_Cmd_SCA : 2;
		uint32_t DiffLkRA1_Sol_Cmd_SCA : 2;
		uint32_t DiffLkIAR_Sol_Cmd_SCA : 2;
		uint32_t DiffLkIAF_Sol_Cmd_SCA : 2;
		uint32_t AirSldFthWhlSol_Cmd_SCA : 2;
		uint32_t ActvLubMgmtSol_Cmd_SCA : 2;
		uint32_t BrkChkSol_Dmd_SCA : 2;
		uint32_t PTO_1_SolOff_Cmd_SCA : 2;
		uint32_t PTO_2_SolOff_Cmd_SCA : 2;
		uint32_t PTO_3_SolOff_Cmd_SCA : 2; 
		uint32_t OptAirSw1_Cmd_SCA	: 2;
		uint32_t OptAirSw2_Cmd_SCA	: 2;
		uint32_t WnchBrkSol_Cmd_SCA : 2;
		uint32_t TrlrHldSol_Cmd_SCA : 2;
		uint32_t : 0;
	} values;
	uint32_t data_reg;
} sca_c23_ar_message_32_64;

/*                                       
**define structure for xmc_c09_ar_ID
*/
typedef union
{
	struct
	{
		uint32_t CRS_SG_XMC_C09_Pkt : 8;
		uint32_t SQC_SG_XMC_C09_Pkt : 4;
		uint32_t : 0; //fill the rest of the bits
	} values;
	uint32_t data_reg;
} xmc_c09_ar_message_0_32;

typedef union
{
	struct
	{
		uint32_t : 0; //nothing in the most sig for this type
	} values;
	uint32_t data_reg;
} xmc_c09_ar_message_32_64;


/*                                       
**define structure for xmc_c09_ar_ID
*/
typedef union
{
	struct
	{
		uint32_t : 12; //fill up to the start bit
		uint32_t TwoSpdAxleSol_Cmd_XMC : 2;
		uint32_t TGB_FA_PrtSol_Cmd_XMC : 2;
		uint32_t TGB_RA_PrtSol_Cmd_XMC : 2;
		uint32_t TGB_HiRngPrtSol_Cmd_XMC : 2;
		uint32_t TGB_LoRngPrtSol_Cmd_XMC : 2;
		uint32_t TGB_NeuRngPrtSol_Cmd_XMC : 2;
		uint32_t : 6; //fill up to bit 30
		uint32_t TGB_FA_Sol_Cmd_XMC : 2;
	} values;
	uint32_t data_reg;
} xmc_c12_message_0_32;

typedef union
{
	struct
	{
		uint32_t TGB_RA_Sol_Cmd_XMC : 2;
		uint32_t TGB_HiRngSol_Cmd_XMC : 2;
		uint32_t TGB_LoRngSol_Cmd_XMC : 2;
		uint32_t TGB_NeuRngSol_Cmd_XMC : 2;
		uint32_t LiftAxle1Sol_Cmd_XMC : 2;
		uint32_t LiftAxle2Sol_Cmd_XMC : 2;
		uint32_t LiftAxle3Sol_Cmd_XMC : 2;
		uint32_t LiftAxle4Sol_Cmd_XMC : 2;
		uint32_t AuxTxUndrDrvPrtSol_Cmd_XMC : 2;
		uint32_t AuxTxLoPrtSol_Cmd_XMC : 2;
		uint32_t AuxTxNeuPrtSol_Cmd_XMC : 2;
		uint32_t AuxTxOverDrvPrtSol_Cmd_XMC : 2;
		uint32_t AuxTxHiPrtSol_Cmd_XMC : 2;
		uint32_t : 0;
	} values;
	uint32_t data_reg;
} xmc_c12_message_32_64;

/*                                       
**define structure for a can message
**
*/
typedef struct
{
	uint32_t messageID; //message ID (stores the type of message)
	struct
	{
		//each part of the data is a union of types, only 1 type can be stored
		union
		{
			ecp_cal_message_0_32 ecp_cal;
			sca_c2_message_0_32 sca_c2;
			ecpcan1_message_0_32 ecpcan1;
			ecpcan2_message_0_32 ecpcan2;
			sca_c23_ar_message_0_32 sca_c23_ar;
			xmc_c09_ar_message_0_32 xmc_c09_ar;
			xmc_c12_message_0_32 xmc_c12;
		} data0_32bits; //stores bits 0 - 32
		union
		{
			ecp_cal_message_32_64 ecp_cal;
			sca_c2_message_32_64 sca_c2;
			ecpcan1_message_32_64 ecpcan1;
			ecpcan2_message_32_64 ecpcan2;
			sca_c23_ar_message_32_64 sca_c23_ar;
			xmc_c09_ar_message_32_64 xmc_c09_ar;
			xmc_c12_message_32_64 xmc_c12;
		} data32_64bits; //stores bits 32 to 64
	} data; //stores the message data
} canMessageType;

canMessageType epc_c01,epc_c02;

typedef struct
{
	uint32_t physicalID;
	bool isActive;
} electronicControllerDef;

typedef struct
{
	controlTypeNames controlName;
	controlTypeNames ECPName;
//	valveCommand command;
} controlMappingVEPS;

/* Programmatic VEPSING Table:                  */
controlMappingVEPS solenoidIndexMap[NUM_Stat_Maps];

/*Function List*/

uint32_t physicalID; //physical local ID for the ECP
uint32_t functionalID; //Truck CAN network functional ID
electronicControllerDef ecp_ids[10]; //six total ECP controllers

//sends status to ECP
void CAN1_SendStatus(void * argument);

void CAN1_RecieveMessage(void * argument);



#endif /* SOURCES_CAN1_H_ */
