/*
 * CAN1.h
 *
 * Edited by R. Bailey
 * 3/25/19
 * 3/29/19	clean up of unused structures and function prototypes
 *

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
#include "isotp_link.h"


/*--Definitions--*/

#define	STATUS1_CYCLE_TIME			100			/*Cycle time in ms for the ECP status update*/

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

//
TimerHandle_t  xOneShotTimer, xOneShotTimer2,mstimer;
BaseType_t xTimer1Started;
status_t MCALstatus,retV;
uint8_t	ComQuite, PressureMeasurementMessageFault;

//status_t ret;        /* Store the driver APIs return code */
uint32_t address;
uint32_t size;
/* Declare a FLASH config struct which initialized by FlashInit, and will be used by all flash operations */
flash_ssd_config_t flashSSDConfig;


//check if valid input
AppStatusTypeDef CAN1_Init(void);
void CAN1_Rec_Init(void);
void initVEPS();
void GoToSleep(void);
void setHighAndLowHeights(float *heightMap);

status_t sendCan1Message(uint8_t instance, uint8_t mailBoxId, const flexcan_data_info_t *txInfo, uint32_t canMsgId, const uint8_t *messageData);


/*Value Defines*/
typedef enum
{
	SDown =		0x0,
	SUnloading = 0x1,
	SLifting =	0x2,
	SUp =		0x3,
	SLowering =	0x4,
	SLoading = 	0x5,
	SError = 	0x6,
	SNotAvailable = 	0x7,
} ElamStatusDefines;

typedef enum
{
	Error =		0xFE,
	NotAvailable =	0xFF,
} ElamPressureCommandDefines;

ElamPressureCommandDefines		LiftAxel1PressureCmd, LiftAxel2PressureCmd, LiftAxel3PressureCmd;


typedef enum
{
	Down =			0x0,
	Up = 			0x1,
	Reserved =		0x2,
	TakeNoAction =	0x3,
} ElamCommandDefines;

ElamCommandDefines		LiftAxel1Cmd, LiftAxel2Cmd, LiftAxel3Cmd;


typedef enum
{
	StopBroadcast =		0x0,
	StartBroadcast =	0x1,
	Reserved1 =			0x2,
	D13TakeNoAction =	0x3,
} DN13CommandDefines;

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

/**************************************************************/
/*  J1939 PGN values for Navistar                             */
/**************************************************************/
/*PGN Defines*/

typedef enum
{
	ECUID =			64965,
	CI = 			65259,
	SOFT = 			65242,
	DM2 = 			65227,
	DM3 = 			65228,
	DM11 =			65235,
	AddressClaimRequest = 60928
} PGNValueDefines;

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

/*************************************************************
 * define for the elacm command message
 *************************************************************/
typedef union
{
	struct
	{
		uint32_t unknown4 : 8;
		uint32_t pressure1_cmd : 8;
		uint32_t pressure2_cmd : 8;
		uint32_t pressure3_cmd : 8;

	}values;
	uint32_t data_reg;
}ELACM_0_32;
typedef union
{
	struct
	{
		uint32_t unknown5 : 32;
	}values;
	uint32_t data_reg;
}ELACM_32_64;

/*************************************************************
 * define for the RQST_SERV1/2 command message
 *************************************************************/
typedef union
{
	struct
	{
		uint32_t PGNLsb : 8;
		uint32_t PGNLsb1 : 8;
		uint32_t PGNMsb : 8;
		uint32_t unknowen : 8;
	}values;
	uint32_t data_reg;
}RQST_SERV_0_32;
typedef union
{
	struct
	{
		uint32_t unknown5 : 32;
	}values;
	uint32_t data_reg;
}RQST_SERV_32_64;

typedef union
{
	struct
	{
		uint32_t BCM_VehSleepStat : 2;
		uint32_t unknown1 : 30;
	}values;
	uint32_t data_reg;
}PropB1_BCM_F8_VehStat_0_32;
typedef union
{
	struct
	{
		uint32_t unknown7 : 2;
		uint32_t BCM_VehIgnGridStat : 2;
		uint32_t BCM_VehAccGridStat : 2;
		uint32_t unknown5 : 19;
		uint32_t BCM_VehStatMsgCnt : 7;
	}values;
	uint32_t data_reg;
}PropB1_BCM_F8_VehStat_32_64;




typedef union
{
	struct
	{
		uint32_t liftAxel1PresStat : 8;
		uint32_t liftAxel2PresStat : 8;
		uint32_t liftAxel3PresStat : 8;
	}values;
	uint32_t data_reg;
}PropB1_BCM_24_LiftAxleStat_0_32;
typedef union
{
	struct
	{
		uint32_t unknown5 : 32;

	}values;
	uint32_t data_reg;
}PropB1_BCM_24_LiftAxleStat_32_64;



typedef union
{
	struct
	{
		uint32_t unknown4 : 20;
		uint32_t LiftAxle1PosCmd : 2;
		uint32_t LiftAxle2PosCmd : 2;

	}values;
	uint32_t data_reg;
}ASC2_BCM_ELAM_0_32;

typedef union
{
	struct
	{
		uint32_t unknown5 : 32;

	}values;
	uint32_t data_reg;
}ASC2_BCM_ELAM_32_64;

typedef union
{
	struct
	{
		uint32_t LiftAxle1Stat : 3;
		uint32_t LiftAxle2Stat : 3;
		uint32_t unknown1 : 2;
		uint32_t LiftAxle3Stat : 3;

	}values;
	uint32_t data_reg;
}ASC7_BCM_ELAM_0_32;

typedef union
{
	struct
	{
		uint32_t unknown5 : 32;

	}values;
	uint32_t data_reg;
}ASC7_BCM_ELAM_32_64;

// Dm13
typedef union
{
	struct
	{
		uint32_t DM13J1939Network1 : 2;
		uint32_t DM13SAEJ1922 : 2;
		uint32_t DM13SAEJ1587 : 2;
		uint32_t DM13CurrentDataLink : 2;
		uint32_t DM13MfgrSpecPort : 2;
		uint32_t DM13SAEJ1850 : 2;
		uint32_t DM13ISO9141 : 2;
		uint32_t DM13J1939Network2 : 2;
		uint32_t DM13J1939Network4 : 2;
		uint32_t DM13ProprietaryNet2 : 2;
		uint32_t DM13ProprietaryNet1 : 2;
		uint32_t DM13J1939Network3 : 2;
		uint32_t DM13SuspendSignal : 4;
		uint32_t DM13HoldSignal : 4;

	}values;
	uint32_t data_reg;
}DM13_0_32;

typedef union
{
	struct
	{
		uint32_t DM13SuspendTime : 16;
		uint32_t unknown5 : 16;

	}values;
	uint32_t data_reg;
}DM13_32_64;


typedef union
{
	struct
	{
		uint32_t LiftAxle3PosCmd : 2;

	}values;
	uint32_t data_reg;
}ASC8_BCM_ELAM_0_32;

typedef union
{
	struct
	{
		uint32_t unknown5 : 32;

	}values;
	uint32_t data_reg;
}ASC8_BCM_ELAM_32_64;

typedef union
{
	struct
	{
		uint32_t unknown5 : 32;

	}values;
	uint32_t data_reg;
}VEP1_ELAM_0_32;

typedef union
{
	struct
	{
		uint32_t BattVoltageInput1 : 16;
		uint32_t KeySwBattVoltage : 16;
	}values;
	uint32_t data_reg;
}VEP1_ELAM_32_64;


/*
 * define for the J1939 message CCVS
 * This is Cruise Control / Vehicle Speed
 */
typedef union
{
	struct
	{
		uint32_t unknown1 : 8;
		uint32_t wheelspeed : 16; //Wheel speed in 1/256 KPH per bit
		uint32_t unknown4 : 8;
	}values;
	uint32_t data_reg;
}j1939_CCVS_0_32;
typedef union
{
	struct
	{
		uint32_t unknown5 : 8;
		uint32_t unknown6 : 8;
		uint32_t unknown7 : 8;
		uint32_t unknown8 : 8;
	}values;
	uint32_t data_reg;
}j1939_CCVS_32_64;
/*
 * define for the J1939 message ASC1
 * air suspension control 1
 */
typedef union
{
	struct
	{
		uint32_t nominalLevelFrontAxle : 4;
		uint32_t nominalLevelRearAxle : 4;
		uint32_t BelowNominalLevelFrontAxle : 2;
		uint32_t BelowNominalLevelRearAxle : 2;
		uint32_t AboveNominalLevelFrontAxle : 2;
		uint32_t AboveNominalLevelRearAxle : 2;
		uint32_t LoweringControlModeFrontAxle : 2;
		uint32_t LoweringControlModeRearAxle : 2;
		uint32_t LiftingControlModeFrontAxle : 2;
		uint32_t LiftingControlModeRearAxle : 2;
		uint32_t KneelingInformation : 4;
		uint32_t LevelControlMode : 4;
	}values;
	uint32_t data_reg;
}j1939_ASC1_0_32;
typedef union
{
	struct
	{

		uint32_t unknown5 : 8;
		uint32_t unknown6 : 8;
		uint32_t unknown7 : 8;
		uint32_t unknown8 : 8;

	}values;
	uint32_t data_reg;
}j1939_ASC1_32_64;

//
// Define for the J1939 PROPB_14 message
//

typedef union
{
	struct
	{
		uint32_t Wing1Angle : 32;

	}values;
	uint32_t data_reg;
}j1939_PROPB14_0_32;
typedef union
{
	struct
	{

		uint32_t Wing2Angle : 32;

	}values;
	uint32_t data_reg;
}j1939_PROPB14_32_64;

//
// Define for the J1939 PROPB_1D message
//

typedef union
{
	struct
	{
		uint32_t Wing1SetPercent : 8;
		uint32_t Wing2SetPercent : 8;
		uint32_t unknown3 : 8;
		uint32_t unknown4 : 8;

	}values;
	uint32_t data_reg;
}j1939_PROPB1D_0_32;
typedef union
{
	struct
	{

		uint32_t unknown5 : 8;
		uint32_t unknown6 : 8;
		uint32_t unknown7 : 8;
		uint32_t unknown8 : 8;

	}values;
	uint32_t data_reg;
}j1939_PROPB1D_32_64;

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
		uint32_t OptAirSol1_Stat_ECP : 2;
		uint32_t OptAirSol2_Stat_ECP : 2;
		uint32_t SnowDoorEngmnt_Stat_ECP : 2;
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
**define structure for CGW_C1
*/
typedef union
{
	struct
	{
		uint32_t : 0; //fill the rest of the bits
	} values;
	uint32_t data_reg;
} cgw_c1_message_0_32;

typedef union
{
	struct
	{
		uint32_t odometer : 32;
	} values;
	uint32_t data_reg;
} cgw_c1_message_32_64;

/*
**define structure for sca_c2
*/
typedef union
{
	struct
	{
		uint32_t ing_sw : 4;
		uint32_t : 0; //fill the rest of the bits
	} values;
	uint32_t data_reg;
} sca_c2_message_0_32;

typedef union
{
	struct
	{
		uint32_t  : 0;
	} values;
	uint32_t data_reg;
} sca_c2_message_32_64;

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
**define structure for xmc_c12_ar_ID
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
		uint32_t SnowDoorSol_Rq : 2;
		uint32_t : 0;
	} values;
	uint32_t data_reg;
} xmc_c12_message_32_64;


/*
 * define structure for NM_ECP and NM_APPL_NWT
 */


typedef union
{
	struct
	{
		uint32_t NM_Mode : 8;
		uint32_t NM_Successor : 8;
		uint32_t NM_Ud_Launch : 6;
		uint32_t NM_Sleep_Ack : 1;
		uint32_t NM_Sleep_Ind : 1;
		uint32_t NM_Ud_Srvv_Cv: 8;
	} values;
	uint32_t data_reg;
} nm_appl_nmt_message_0_32;

typedef union
{
	struct
	{
		uint32_t WakeupRsn : 8;
		uint32_t WakeupCnt_cv_ECP : 8;
		uint32_t : 8; //fill up to bit 48
		uint32_t Nw_Id: 8;
	} values;
	uint32_t data_reg;
} nm_appl_nmt_message_32_64;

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
			DM13_0_32			DM13;
			RQST_SERV_0_32		RQST_SERV;
			VEP1_ELAM_0_32		VEP1ELAM;
			ASC7_BCM_ELAM_0_32	ASC7BCMELAM;
			ASC2_BCM_ELAM_0_32	ASC2BCMELAM;
			ASC8_BCM_ELAM_0_32	ASC8BCMELAM;
			ELACM_0_32 elacm;
			PropB1_BCM_24_LiftAxleStat_0_32	PropB1BCM24LiftAxleStat;
			PropB1_BCM_F8_VehStat_0_32 PropB1BCMF8VehStat;
			ecp_cal_message_0_32 ecp_cal;
			sca_c2_message_0_32 sca_c2;
			ecpcan1_message_0_32 ecpcan1;
			ecpcan2_message_0_32 ecpcan2;
			sca_c23_ar_message_0_32 sca_c23_ar;
			xmc_c09_ar_message_0_32 xmc_c09_ar;
			xmc_c12_message_0_32 xmc_c12;
			nm_appl_nmt_message_0_32 nm_appl_nmt;
			cgw_c1_message_0_32 cgw_c1;
			j1939_CCVS_0_32 CCVS;
			j1939_ASC1_0_32 ASC1;
			j1939_PROPB14_0_32 PROPB14;
			j1939_PROPB1D_0_32 PROPB1D;
		} data0_32bits; //stores bits 0 - 32
		union
		{
			DM13_32_64			DM13;
			RQST_SERV_32_64		RQST_SERV;
			VEP1_ELAM_32_64		VEP1ELAM;
			ASC7_BCM_ELAM_32_64	ASC7BCMELAM;
			ASC2_BCM_ELAM_32_64	ASC2BCMELAM;
			ASC8_BCM_ELAM_32_64	ASC8BCMELAM;
			ELACM_32_64 elacm;
			PropB1_BCM_24_LiftAxleStat_32_64 PropB1BCM24LiftAxleStat;
			PropB1_BCM_F8_VehStat_32_64 PropB1BCMF8VehStat;
			ecp_cal_message_32_64 ecp_cal;
			sca_c2_message_32_64 sca_c2;
			ecpcan1_message_32_64 ecpcan1;
			ecpcan2_message_32_64 ecpcan2;
			sca_c23_ar_message_32_64 sca_c23_ar;
			xmc_c09_ar_message_32_64 xmc_c09_ar;
			xmc_c12_message_32_64 xmc_c12;
			nm_appl_nmt_message_32_64 nm_appl_nmt;
			cgw_c1_message_32_64 cgw_c1;
			j1939_CCVS_32_64 CCVS;
			j1939_ASC1_32_64 ASC1;
			j1939_PROPB14_32_64 PROPB14;
			j1939_PROPB1D_32_64 PROPB1D;
		} data32_64bits; //stores bits 32 to 64
	} data; //stores the message data
} canMessageType;

canMessageType epc_c01,epc_c02,epc_tm,epcTrailer_tm, trailer_height, ACS7ELAM, VEP1;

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
// sends UDS message to CAN1
int SendUdsMessageCAN1(const uint32_t arbitration_id, const uint8_t* data, const uint8_t size);


void CAN1_RecieveMessage(void * argument);

TaskHandle_t	can1_send;
TaskHandle_t	can1_rec;
TaskHandle_t	can2_rec;
TaskHandle_t	convert_acd;
TaskHandle_t	valve_tran;
TaskHandle_t	ECP_UDS1;
TaskHandle_t	istopSendChildTask;
TaskHandle_t	control_State;


#endif /* SOURCES_CAN1_H_ */
