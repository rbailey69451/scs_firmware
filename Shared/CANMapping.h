/* ###################################################################
**     This component module is auto - generated. Do not modify it.
**     Filename    : CANMapping.h
**     Project     : ECP
**     CAN file    : EXTERIOR_ECP2_dbc_2019_07a_NotReleased
** ###################################################################*/



/*--Includes--*/
#include "S32K144.h"
#include "flexcan_driver.h"
#include "CAN1.h"



#ifndef SOURCES_CANMapping_H_
#define SOURCES_CANMapping_H_



#define NUM_SOLENOIDS 18
#define NUM_SOLENOIDS_BOARD 6
#define NUM_ECPS      3
#define NUM_Stat_Maps      42


void initVEPSMap();


typedef enum
{ 
	NONE = 0,
	CRC_SG_ECP_C01_AR_Pkt = 1,
	SQC_SG_ECP_C01_AR_Pkt = 2,
	WnchBrkSol_Stat_ECP = 3,
	TrlrHldSol_Stat_ECP = 4,
	SuspDmpApplySol_Stat_ECP = 5,
	SuspDmpRaiseSol_Stat_ECP = 6,
	SuspDmpRelsSol_Stat_ECP = 7,
	PTO_3_Sol_Stat_ECP = 8,
	PTO_2_Sol_Stat_ECP = 9,
	PTO_1_Sol_Stat_ECP = 10,
	KPinRelSol_Stat_ECP = 11,
	DiffLkRA3_Sol_Stat_ECP = 12,
	DiffLkRA2_Sol_Stat_ECP = 13,
	DiffLkRA1_Sol_Stat_ECP = 14,
	DiffLkIAR_Sol_Stat_ECP = 15,
	DiffLkIAR2_Sol_Stat_ECP = 16,
	AirSldFthWhlSol_Stat_ECP = 17,
	ActvLubMgmtSol_Stat_ECP = 18,
	BrkChkSol_Stat_ECP = 19,
	AuxTxHiPrtSol_Stat_ECP = 20,
	AuxTxLoPrtSol_Stat_ECP = 21,
	AuxTxNeuPrtSol_Stat_ECP = 22,
	AuxTxOvrDrvPrtSol_Stat_ECP = 23,
	AuxTxUndrDrvPrtSol_Stat_ECP = 24,
	LiftAxle1Sol_Stat_ECP = 25,
	LiftAxle2Sol_Stat_ECP = 26,
	LiftAxle3Sol_Stat_ECP = 27,
	LiftAxle4Sol_Stat_ECP = 28,
	DigIn1_Stat_ECP = 29,
	DigIn2_Stat_ECP = 30,
	DigIn3_Stat_ECP = 31,
	DigIn4_Stat_ECP = 32,
	DigIn5_Stat_ECP = 33,
	DigIn6_Stat_ECP = 34,
	TGB_FA_PrtSol_Stat_ECP = 35,
	TGB_RA_PrtSol_Stat_ECP = 36,
	TGB_LoRngPrtSol_Stat_ECP = 37,
	TGB_HiRngPrtSol_Stat_ECP = 38,
	TGB_NeuRngPrtSol_Stat_ECP = 39,
	TwoSpdAxleSol_Stat_ECP = 40,
	OptAirSol1_Stat_ECP = 41,
	OptAirSol2_Stat_ECP = 42,
	CRC_SG_SCA_C23_AR_Pkt = 43,
	SQC_SG_SCA_C23_AR_Pkt = 44,
	SuspDmpApplySol_Cmd_SCA = 45,
	SuspDmpRaiseSol_Cmd_SCA = 46,
	SuspDmpRelsSol_Cmd_SCA = 47,
	PTO_3_Sol_Cmd_SCA = 48,
	PTO_2_Sol_Cmd_SCA = 49,
	PTO_1_Sol_Cmd_SCA = 50,
	KPinRelSol_Cmd_SCA = 51,
	DiffLkRA3_Sol_Cmd_SCA = 52,
	DiffLkRA2_Sol_Cmd_SCA = 53,
	DiffLkRA1_Sol_Cmd_SCA = 54,
	DiffLkIAR_Sol_Cmd_SCA = 55,
	DiffLkIAF_Sol_Cmd_SCA = 56,
	AirSldFthWhlSol_Cmd_SCA = 57,
	ActvLubMgmtSol_Cmd_SCA = 58,
	BrkChkSol_Cmd_SCA = 59,
	PTO_1_SolOff_Cmd_SCA = 60,
	PTO_2_SolOff_Cmd_SCA = 61,
	PTO_3_SolOff_Cmd_SCA = 62,
	OptAirSw1_Cmd_SCA = 63,
	OptAirSw2_Cmd_SCA = 64,
	WnchBrkSol_Cmd_SCA = 65,
	TrlrHldSol_Cmd_SCA = 66,
	CRC_SG_XMC_C09_Pkt = 67,
	SQC_SG_XMC_C09_Pkt = 68,
	TwoSpdAxleSol_Cmd_XMC = 69,
	TGB_FA_PrtSol_Cmd_XMC = 70,
	TGB_RA_PrtSol_Cmd_XMC = 71,
	TGB_HiRngPrtSol_Cmd_XMC = 72,
	TGB_LoRngPrtSol_Cmd_XMC = 73,
	TGB_NeuRngPrtSol_Cmd_XMC = 74,
	TGB_FA_Sol_Cmd_XMC = 75,
	TGB_RA_Sol_Cmd_XMC = 76,
	TGB_HiRngSol_Cmd_XMC = 77,
	TGB_LoRngSol_Cmd_XMC = 78,
	TGB_NeuRngSol_Cmd_XMC = 79,
	LiftAxle1Sol_Cmd_XMC = 80,
	LiftAxle2Sol_Cmd_XMC = 81,
	LiftAxle3Sol_Cmd_XMC = 82,
	LiftAxle4Sol_Cmd_XMC = 83,
	AuxTxUndrDrvPrtSol_Cmd_XMC = 84,
	AuxTxLoPrtSol_Cmd_XMC = 85,
	AuxTxNeuPrtSol_Cmd_XMC = 86,
	AuxTxOverDrvPrtSol_Cmd_XMC = 87,
	AuxTxHiPrtSol_Cmd_XMC = 88,
	IgnSw_Stat_SCA = 89,
	SysVolt_Stat = 90,
	EngCrk_Stat = 91,
	LoBm_Cmd = 92,
	HiBm_Cmd = 93,
	TurnSglLt_Cmd_SCA = 94,
	TurnSglRt_Cmd_SCA = 95,
	FogLmpFt_Cmd = 96,
	HazLgtInd_Cmd_SCA = 97,
	TurnSglIndTrlrLt_Cmd = 98,
	TurnSglIndTrlrRt_Cmd = 99,
	ML_TrtrLt_Cmd = 100,
	ML_TrtrRt_Cmd = 101,
	ML_TrlrLt_Cmd = 102,
	ML_TrlrRt_Cmd = 103,
	PNM_Grp_Stat = 104,
	PNM_Grp2_Stat = 105,
	PNM_Grp3_Stat = 106,
	PNM_Grp4_Stat = 107,
	PNM_Grp5_Stat = 108,
	PNM_Grp6_Stat = 109,
	PNM_Grp7_Stat = 110,
	PNM_Grp8_Stat = 111,
	PNM_Grp9_Stat = 112,
	PNM_Grp10_Stat = 113,
	PNM_Grp11_Stat = 114,
	PNM_Grp12_Stat = 115,
	PNM_PrdctnMd_Stat = 116,
	PNM_TrpMd_Stat = 117,
	PNM_Err_Stat = 118,
	PNM_SNA_Stat = 119,
	HiBmActv_Stat = 120,
	DispSysVolt_Stat = 121,
	CmflMd_Stat = 122,
	PanelLmp_Cmd = 123,
	PanelLmpDim_Cval = 124,
	SnowDoorSol_Rq = 125,
	SnowDoorEngmnt_Stat_ECP = 126,
} controlTypeNames;


#endif /* SOURCES_CANMapping_H_ */


