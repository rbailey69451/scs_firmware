/* ###################################################################
**     This component module is auto - generated. Do not modify it.
**     Filename    : CANMapping.c
**     Project     : ECP
**     CAN file    : EXTERIOR_ECP2_dbc_2019_07a_NotReleased
** ###################################################################*/



/*--Includes--*/
#include "S32K144.h"
#include "flexcan_driver.h"
#include "CANMapping.h"
#include "CAN1.h"



/*--CODE--*/
/*
 * Task: initVEPSMap
 * Input:  void
 * Return:  none
 * Notes:   Initializes a VEPS table programatically
 */


void initVEPSMap(void)
{
solenoidIndexMap[0].controlName = CRC_SG_SCA_C23_AR_Pkt;
solenoidIndexMap[0].ECPName = CRC_SG_ECP_C01_AR_Pkt;
solenoidIndexMap[1].controlName = SQC_SG_SCA_C23_AR_Pkt;
solenoidIndexMap[1].ECPName = SQC_SG_ECP_C01_AR_Pkt;
solenoidIndexMap[2].controlName = WnchBrkSol_Cmd_SCA;
solenoidIndexMap[2].ECPName = WnchBrkSol_Stat_ECP;
solenoidIndexMap[3].controlName = TrlrHldSol_Cmd_SCA;
solenoidIndexMap[3].ECPName = TrlrHldSol_Stat_ECP;
solenoidIndexMap[4].controlName = SuspDmpApplySol_Cmd_SCA;
solenoidIndexMap[4].ECPName = SuspDmpApplySol_Stat_ECP;
solenoidIndexMap[5].controlName = SuspDmpRaiseSol_Cmd_SCA;
solenoidIndexMap[5].ECPName = SuspDmpRaiseSol_Stat_ECP;
solenoidIndexMap[6].controlName = SuspDmpRelsSol_Cmd_SCA;
solenoidIndexMap[6].ECPName = SuspDmpRelsSol_Stat_ECP;
solenoidIndexMap[7].controlName = PTO_3_Sol_Cmd_SCA;
solenoidIndexMap[7].ECPName = PTO_3_Sol_Stat_ECP;
solenoidIndexMap[8].controlName = PTO_2_Sol_Cmd_SCA;
solenoidIndexMap[8].ECPName = PTO_2_Sol_Stat_ECP;
solenoidIndexMap[9].controlName = PTO_1_Sol_Cmd_SCA;
solenoidIndexMap[9].ECPName = PTO_1_Sol_Stat_ECP;
solenoidIndexMap[10].controlName = KPinRelSol_Cmd_SCA;
solenoidIndexMap[10].ECPName = KPinRelSol_Stat_ECP;
solenoidIndexMap[11].controlName = DiffLkRA3_Sol_Cmd_SCA;
solenoidIndexMap[11].ECPName = DiffLkRA3_Sol_Stat_ECP;
solenoidIndexMap[12].controlName = DiffLkRA2_Sol_Cmd_SCA;
solenoidIndexMap[12].ECPName = DiffLkRA2_Sol_Stat_ECP;
solenoidIndexMap[13].controlName = DiffLkRA1_Sol_Cmd_SCA;
solenoidIndexMap[13].ECPName = DiffLkRA1_Sol_Stat_ECP;
solenoidIndexMap[14].controlName = DiffLkIAR_Sol_Cmd_SCA;
solenoidIndexMap[14].ECPName = DiffLkIAR_Sol_Stat_ECP;
solenoidIndexMap[15].controlName = DiffLkIAF_Sol_Cmd_SCA;
solenoidIndexMap[15].ECPName = DiffLkIAR2_Sol_Stat_ECP;
solenoidIndexMap[16].controlName = AirSldFthWhlSol_Cmd_SCA;
solenoidIndexMap[16].ECPName = AirSldFthWhlSol_Stat_ECP;
solenoidIndexMap[17].controlName = ActvLubMgmtSol_Cmd_SCA;
solenoidIndexMap[17].ECPName = ActvLubMgmtSol_Stat_ECP;
solenoidIndexMap[18].controlName = BrkChkSol_Cmd_SCA;
solenoidIndexMap[18].ECPName = BrkChkSol_Stat_ECP;
solenoidIndexMap[19].controlName = AuxTxHiPrtSol_Cmd_XMC;
solenoidIndexMap[19].ECPName = AuxTxHiPrtSol_Stat_ECP;
solenoidIndexMap[20].controlName = AuxTxLoPrtSol_Cmd_XMC;
solenoidIndexMap[20].ECPName = AuxTxLoPrtSol_Stat_ECP;
solenoidIndexMap[21].controlName = AuxTxNeuPrtSol_Cmd_XMC;
solenoidIndexMap[21].ECPName = AuxTxNeuPrtSol_Stat_ECP;
solenoidIndexMap[22].controlName = AuxTxOverDrvPrtSol_Cmd_XMC;
solenoidIndexMap[22].ECPName = AuxTxOvrDrvPrtSol_Stat_ECP;
solenoidIndexMap[23].controlName = AuxTxUndrDrvPrtSol_Cmd_XMC;
solenoidIndexMap[23].ECPName = AuxTxUndrDrvPrtSol_Stat_ECP;
solenoidIndexMap[24].controlName = LiftAxle1Sol_Cmd_XMC;
solenoidIndexMap[24].ECPName = LiftAxle1Sol_Stat_ECP;
solenoidIndexMap[25].controlName = LiftAxle2Sol_Cmd_XMC;
solenoidIndexMap[25].ECPName = LiftAxle2Sol_Stat_ECP;
solenoidIndexMap[26].controlName = LiftAxle3Sol_Cmd_XMC;
solenoidIndexMap[26].ECPName = LiftAxle3Sol_Stat_ECP;
solenoidIndexMap[27].controlName = LiftAxle4Sol_Cmd_XMC;
solenoidIndexMap[27].ECPName = LiftAxle4Sol_Stat_ECP;
solenoidIndexMap[28].controlName = NONE;
solenoidIndexMap[28].ECPName = DigIn1_Stat_ECP;
solenoidIndexMap[29].controlName = NONE;
solenoidIndexMap[29].ECPName = DigIn2_Stat_ECP;
solenoidIndexMap[30].controlName = NONE;
solenoidIndexMap[30].ECPName = DigIn3_Stat_ECP;
solenoidIndexMap[31].controlName = NONE;
solenoidIndexMap[31].ECPName = DigIn4_Stat_ECP;
solenoidIndexMap[32].controlName = NONE;
solenoidIndexMap[32].ECPName = DigIn5_Stat_ECP;
solenoidIndexMap[33].controlName = NONE;
solenoidIndexMap[33].ECPName = DigIn6_Stat_ECP;
solenoidIndexMap[34].controlName = TGB_FA_Sol_Cmd_XMC;
solenoidIndexMap[34].ECPName = TGB_FA_PrtSol_Stat_ECP;
solenoidIndexMap[35].controlName = TGB_RA_Sol_Cmd_XMC;
solenoidIndexMap[35].ECPName = TGB_RA_PrtSol_Stat_ECP;
solenoidIndexMap[36].controlName = TGB_LoRngPrtSol_Cmd_XMC;
solenoidIndexMap[36].ECPName = TGB_LoRngPrtSol_Stat_ECP;
solenoidIndexMap[37].controlName = TGB_HiRngPrtSol_Cmd_XMC;
solenoidIndexMap[37].ECPName = TGB_HiRngPrtSol_Stat_ECP;
solenoidIndexMap[38].controlName = TGB_NeuRngPrtSol_Cmd_XMC;
solenoidIndexMap[38].ECPName = TGB_NeuRngPrtSol_Stat_ECP;
solenoidIndexMap[39].controlName = TwoSpdAxleSol_Cmd_XMC;
solenoidIndexMap[39].ECPName = TwoSpdAxleSol_Stat_ECP;
solenoidIndexMap[40].controlName = OptAirSw1_Cmd_SCA;
solenoidIndexMap[40].ECPName = OptAirSol1_Stat_ECP;
solenoidIndexMap[41].controlName = OptAirSw2_Cmd_SCA;
solenoidIndexMap[41].ECPName = OptAirSol2_Stat_ECP;
solenoidIndexMap[42].controlName = SnowDoorSol_Rq;
solenoidIndexMap[42].ECPName = SnowDoorEngmnt_Stat_ECP;
}
