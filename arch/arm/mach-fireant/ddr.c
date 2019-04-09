// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2018 Microsemi Corporation
 */

#include <common.h>
#include <asm/io.h>
#include <debug_uart.h>

#include "fa_helpers.h"
#include "ddr.h"

#include "mscc_fa_regs_cpu.h"
#if !defined(CONFIG_TARGET_FIREANT_VELOCE)
#include "mscc_fa_regs_ddr_phy.h"
#endif
#include "mscc_fa_regs_ddr_umctl2.h"

enum {
	WAIT_START = 0x1,
	WAIT_FINISH,
	TIMEOUT,
	ERROR_MSG,
	SUCCESS,
};

static inline void my_print(u16 val, u16 msg)
{
	printch('*');
	printhex2(msg);
}

static inline void wait_n_cycles(const u32 cycles)
{
	for (u32 i = 0; i < cycles; i++)
		asm volatile("nop");
}

static inline void my_wait(const u32 t_nsec, const uint16_t msg)
{
	//printch('w');
	//printhex2(msg);
	wait_n_cycles(t_nsec / CPU_CLK_NS);
}

static inline void config_ddr34_memory_controller_reg(void)
{
	u32 var;

	/* Read the master register */
	var = readl(MSCC_DDR_UMCTL2_MSTR);
	// # Write in Master counter, by default DDR3 is enabled, so enable  DDR4
	if (params_mem_type == DDR4) {
		var &= ~MSCC_M_DDR_UMCTL2_MSTR_DDR3;
		var |= MSCC_M_DDR_UMCTL2_MSTR_DDR4;
	}
	var &= ~MSCC_M_DDR_UMCTL2_MSTR_ACTIVE_RANKS;
	var |= MSCC_F_DDR_UMCTL2_MSTR_ACTIVE_RANKS(params_active_ranks);

	var &= ~MSCC_M_DDR_UMCTL2_MSTR_DEVICE_CONFIG;
	var |= MSCC_F_DDR_UMCTL2_MSTR_DEVICE_CONFIG(params_device_config);

	writel(var, MSCC_DDR_UMCTL2_MSTR);

	// ###### DDR3/4 INIT register ########################
	var = readl(MSCC_DDR_UMCTL2_INIT0);
	var &= ~MSCC_M_DDR_UMCTL2_INIT0_PRE_CKE_X1024;
	var |= MSCC_F_DDR_UMCTL2_INIT0_PRE_CKE_X1024(params_wait_init); // ;# IKO Shouldn't it be F instead of X?
	// ;# tdave Yes, it should be F instead of X

	var &= ~MSCC_M_DDR_UMCTL2_INIT0_POST_CKE_X1024;
	var |= MSCC_F_DDR_UMCTL2_INIT0_POST_CKE_X1024(params_wait_post); // ;#[expr $params(tXPR)/$params(dfi_unit)]; #Unit : 1024 DFI CLOCK CYCLE : FIX ME

	writel(var, MSCC_DDR_UMCTL2_INIT0);

	var = readl(MSCC_DDR_UMCTL2_INIT1);
	var &= ~MSCC_M_DDR_UMCTL2_INIT1_DRAM_RSTN_X1024;
	var |= MSCC_F_DDR_UMCTL2_INIT1_DRAM_RSTN_X1024(params_wait_reset);
	writel(var, MSCC_DDR_UMCTL2_INIT1);

	// Updating INIT3.MR and INIT3.EMR register fields in a single write operation
	var = readl(MSCC_DDR_UMCTL2_INIT3);
	var &= ~MSCC_M_DDR_UMCTL2_INIT3_MR;
	var |= MSCC_F_DDR_UMCTL2_INIT3_MR(params_reg_ddrc_mr);
	var &= ~MSCC_M_DDR_UMCTL2_INIT3_EMR;
	var |= MSCC_F_DDR_UMCTL2_INIT3_EMR(params_reg_ddrc_emr);
	writel(var, MSCC_DDR_UMCTL2_INIT3);

	var = readl(MSCC_DDR_UMCTL2_INIT4);
	var &= ~MSCC_M_DDR_UMCTL2_INIT4_EMR3;
	var |= MSCC_F_DDR_UMCTL2_INIT4_EMR3(params_reg_ddrc_emr3);
	var &= ~MSCC_M_DDR_UMCTL2_INIT4_EMR2;
	var |= MSCC_F_DDR_UMCTL2_INIT4_EMR2(params_reg_ddrc_emr2);
	writel(var, MSCC_DDR_UMCTL2_INIT4);

	var = readl(MSCC_DDR_UMCTL2_INIT5);
	var &= ~MSCC_M_DDR_UMCTL2_INIT5_DEV_ZQINIT_X32;
	// tdave: Updated value of ZQINIT field from 0x10 to 0x11
	var |= MSCC_F_DDR_UMCTL2_INIT5_DEV_ZQINIT_X32(params_zqinit_x32); //;#[expr ($params(tZQinitc)/(2*32*$params(dfi_clk_period)))]
	writel(var, MSCC_DDR_UMCTL2_INIT5);

	if (params_mem_type == DDR4) {
		var = readl(MSCC_DDR_UMCTL2_INIT6);
		var &= ~MSCC_M_DDR_UMCTL2_INIT6_MR5;
		var |= MSCC_F_DDR_UMCTL2_INIT6_MR5(params_reg_ddrc_mr5);
		var &= ~MSCC_M_DDR_UMCTL2_INIT6_MR4;
		var |= MSCC_F_DDR_UMCTL2_INIT6_MR4(params_reg_ddrc_mr4);
		writel(var, MSCC_DDR_UMCTL2_INIT6);

		var = readl(MSCC_DDR_UMCTL2_INIT7);
		var &= ~MSCC_M_DDR_UMCTL2_INIT7_MR6;
		var |= MSCC_F_DDR_UMCTL2_INIT7_MR6(params_reg_ddrc_mr6);
		writel(var, MSCC_DDR_UMCTL2_INIT7);

		var = readl(MSCC_DDR_UMCTL2_DBICTL);
		var &= ~MSCC_M_DDR_UMCTL2_DBICTL_DM_EN;
		var |= MSCC_F_DDR_UMCTL2_DBICTL_DM_EN(1);
		writel(var, MSCC_DDR_UMCTL2_DBICTL);
	}

	if (params_mem_type == DDR4) {
		var = readl(MSCC_DDR_UMCTL2_ODTCFG);
		var &= ~MSCC_M_DDR_UMCTL2_ODTCFG_WR_ODT_HOLD;
		var |= MSCC_F_DDR_UMCTL2_ODTCFG_WR_ODT_HOLD(5 + params_WR_PREAMBLE);
		var &= ~MSCC_M_DDR_UMCTL2_ODTCFG_RD_ODT_HOLD;
		var |= MSCC_F_DDR_UMCTL2_ODTCFG_RD_ODT_HOLD(5 + params_RD_PREAMBLE);
		var &= ~MSCC_M_DDR_UMCTL2_ODTCFG_RD_ODT_DELAY;
		var |= MSCC_F_DDR_UMCTL2_ODTCFG_RD_ODT_DELAY(params_CLc - params_CWLc - params_RD_PREAMBLE + params_WR_PREAMBLE);
		writel(var, MSCC_DDR_UMCTL2_ODTCFG);
	}

//  ###### DDR3/4 DRAM Timing register ########################
	u32 val_rd2wr, val_wr2rd, val_tCCD, val_tRRD;

	if (params_mem_type == DDR4) {
		val_rd2wr = params_RL + (params_BL / 2) + 1 + params_WR_PREAMBLE - params_WL;
		val_wr2rd = params_CWLc + params_tPLc + (params_BL/2) + params_tWTRc + params_write_preamble;
		val_tCCD  = (params_tCCDc_L / 2) + 1;
		val_tRRD  = (params_tRRDc_L / 2) + 1;
	} else {
		val_rd2wr = params_RL + (params_BL / 2) + 2 - params_WL;
		val_wr2rd = params_CWLc + (params_BL / 2) + params_tWTRc;
		val_tCCD  = params_tCCDc / 2;
		val_tRRD  = params_tRRDc / 2;
	}

	var = readl(MSCC_DDR_UMCTL2_DRAMTMG0);
	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG0_WR2PRE;
	if (params_write_preamble == 1)
		var |= MSCC_F_DDR_UMCTL2_DRAMTMG0_WR2PRE((params_WL + (params_BL / 2) + params_tWRc + 2) / 2); // # add 2 tck when write_preamble = 1
	else
		var |= MSCC_F_DDR_UMCTL2_DRAMTMG0_WR2PRE((params_WL + (params_BL / 2) + params_tWRc) / 2);

	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG0_T_FAW;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG0_T_FAW((params_tFAWc / 2) + 1);

	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG0_T_RAS_MIN;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG0_T_RAS_MIN(params_tRASc_min / 2);

	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG0_T_RAS_MAX;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG0_T_RAS_MAX((params_tRAS_max - 1) / (2 * params_tCK_min * 1024));

	writel(var, MSCC_DDR_UMCTL2_DRAMTMG0);

	var = readl(MSCC_DDR_UMCTL2_DRAMTMG1);

	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG1_T_RC;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG1_T_RC((params_tRCc / 2) + 1);

	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG1_T_XP;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG1_T_XP((params_tXPc / 2) + 1);

	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG1_RD2PRE;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG1_RD2PRE((params_AL + params_tRTPc) / 2);

	writel(var, MSCC_DDR_UMCTL2_DRAMTMG1);

	var = readl(MSCC_DDR_UMCTL2_DRAMTMG2);

	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG2_WR2RD;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG2_WR2RD((val_wr2rd / 2) + 1);

	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG2_RD2WR;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG2_RD2WR((val_rd2wr / 2) + 1);

	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG2_WRITE_LATENCY;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG2_WRITE_LATENCY((params_WL / 2) + 1);

	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG2_READ_LATENCY;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG2_READ_LATENCY((params_RL / 2) + 1);

	writel(var, MSCC_DDR_UMCTL2_DRAMTMG2);

	var = readl(MSCC_DDR_UMCTL2_DRAMTMG3);

	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG3_T_MRD;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG3_T_MRD((params_tMRDc / 2) + 1);

	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG3_T_MOD;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG3_T_MOD((params_tWR_MPRc / 2) + 1);

	writel(var, MSCC_DDR_UMCTL2_DRAMTMG3);

	var = readl(MSCC_DDR_UMCTL2_DRAMTMG4);

	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG4_T_RCD;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG4_T_RCD(((params_tRCDc - params_AL) / 2) + 1);

	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG4_T_RP;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG4_T_RP(((params_tRPc / 2) - 1) + 1);

	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG4_T_CCD;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG4_T_CCD(val_tCCD);

	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG4_T_RRD;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG4_T_RRD(val_tRRD);

	writel(var, MSCC_DDR_UMCTL2_DRAMTMG4);

	var = readl(MSCC_DDR_UMCTL2_DRAMTMG5);
	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG5_T_CKSRX;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG5_T_CKSRX((params_tCKSRXc / 2) + 1);
	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG5_T_CKSRE;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG5_T_CKSRE((params_tCKSREc / 2) + 1);
	var &= MSCC_M_DDR_UMCTL2_DRAMTMG5_T_CKESR;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG5_T_CKESR(((params_tCKEc + 1) / 2) + 1);
	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG5_T_CKE;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG5_T_CKE((params_tCKEc / 2) + 1);
	writel(var, MSCC_DDR_UMCTL2_DRAMTMG5);

	var = readl(MSCC_DDR_UMCTL2_DRAMTMG8);
	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG8_T_XS_X32;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG8_T_XS_X32(((params_tXS_tRFCc / 2) + 1)/(params_tCK_min * 32));
	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG8_T_XS_DLL_X32;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG8_T_XS_DLL_X32(((params_tDLLKc / 2) + 1) / 32);
	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG8_T_XS_ABORT_X32;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG8_T_XS_ABORT_X32(((params_tXS_tRFC4c / 2) + 1)/(params_tCK_min * 32));
	var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG8_T_XS_FAST_X32;
	var |= MSCC_F_DDR_UMCTL2_DRAMTMG8_T_XS_FAST_X32(((params_tXS_tRFC4c / 2) + 1)/(params_tCK_min * 32));
	writel(var, MSCC_DDR_UMCTL2_DRAMTMG8);

	if (params_mem_type == DDR4) {
		var = readl(MSCC_DDR_UMCTL2_DRAMTMG9);
		var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG9_DDR4_WR_PREAMBLE;
		var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG9_T_CCD_S;
		var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG9_T_RRD_S;
		var &= ~MSCC_M_DDR_UMCTL2_DRAMTMG9_WR2RD_S;
		var |= MSCC_F_DDR_UMCTL2_DRAMTMG9_DDR4_WR_PREAMBLE(params_write_preamble);
		var |= MSCC_F_DDR_UMCTL2_DRAMTMG9_T_CCD_S((params_tCCDc_S / 2) + 1);
		var |= MSCC_F_DDR_UMCTL2_DRAMTMG9_T_RRD_S((params_tRRDc_S / 2) + 1);
		var |= MSCC_F_DDR_UMCTL2_DRAMTMG9_WR2RD_S(((params_CWLc + params_tPLc + (params_BL / 2)  + params_tWTRc_S + params_write_preamble) / 2) + 1); // FIX ME = FIXED
		writel(var, MSCC_DDR_UMCTL2_DRAMTMG9);
	}

	// ## Set DFI Timings register for AXI write/read operation
	var = readl(MSCC_DDR_UMCTL2_DFITMG0);
	var &= ~MSCC_M_DDR_UMCTL2_DFITMG0_DFI_TPHY_WRLAT;
	var &= ~MSCC_M_DDR_UMCTL2_DFITMG0_DFI_TPHY_WRDATA;
	var &= ~MSCC_M_DDR_UMCTL2_DFITMG0_DFI_T_RDDATA_EN;
	var &= ~MSCC_M_DDR_UMCTL2_DFITMG0_DFI_T_CTRL_DELAY;
	var |= MSCC_F_DDR_UMCTL2_DFITMG0_DFI_TPHY_WRLAT((params_WL - 2) / 2);
	var |= MSCC_F_DDR_UMCTL2_DFITMG0_DFI_TPHY_WRDATA(0x1);
	var |= MSCC_F_DDR_UMCTL2_DFITMG0_DFI_T_RDDATA_EN((params_RL - 4) / 2);
	var |= MSCC_F_DDR_UMCTL2_DFITMG0_DFI_T_CTRL_DELAY(0x2); // FIX ME
	writel(var, MSCC_DDR_UMCTL2_DFITMG0);

	var = readl(MSCC_DDR_UMCTL2_DFITMG1);
	var &= ~MSCC_M_DDR_UMCTL2_DFITMG1_DFI_T_DRAM_CLK_ENABLE;
	var &= ~MSCC_M_DDR_UMCTL2_DFITMG1_DFI_T_DRAM_CLK_DISABLE;
	var &= ~MSCC_M_DDR_UMCTL2_DFITMG1_DFI_T_WRDATA_DELAY;
	var |= MSCC_F_DDR_UMCTL2_DFITMG1_DFI_T_DRAM_CLK_ENABLE(params_dram_clk_enable);
	var |= MSCC_F_DDR_UMCTL2_DFITMG1_DFI_T_DRAM_CLK_DISABLE(params_dram_clk_enable);
	var |= MSCC_F_DDR_UMCTL2_DFITMG1_DFI_T_WRDATA_DELAY(0x3);
	writel(var, MSCC_DDR_UMCTL2_DFITMG1);

	var = readl(MSCC_DDR_UMCTL2_DFIUPD0);
	var &= ~MSCC_M_DDR_UMCTL2_DFIUPD0_DIS_AUTO_CTRLUPD_SRX;
	var |= MSCC_F_DDR_UMCTL2_DFIUPD0_DIS_AUTO_CTRLUPD_SRX(1);
	writel(var, MSCC_DDR_UMCTL2_DFIUPD0);

	var = readl(MSCC_DDR_UMCTL2_DFIUPD1);
	var &= ~MSCC_M_DDR_UMCTL2_DFIUPD1_DFI_T_CTRLUPD_INTERVAL_MIN_X1024;
	var |= MSCC_F_DDR_UMCTL2_DFIUPD1_DFI_T_CTRLUPD_INTERVAL_MIN_X1024(0x40);
	var &= ~MSCC_M_DDR_UMCTL2_DFIUPD1_DFI_T_CTRLUPD_INTERVAL_MAX_X1024;
	var |= MSCC_F_DDR_UMCTL2_DFIUPD1_DFI_T_CTRLUPD_INTERVAL_MAX_X1024(0xFF);
	writel(var, MSCC_DDR_UMCTL2_DFIUPD1);

	var = readl(MSCC_DDR_UMCTL2_RFSHCTL0);
	var &= ~MSCC_M_DDR_UMCTL2_RFSHCTL0_REFRESH_BURST;
	var |= MSCC_F_DDR_UMCTL2_RFSHCTL0_REFRESH_BURST(1);
	writel(var, MSCC_DDR_UMCTL2_RFSHCTL0);

	var = readl(MSCC_DDR_UMCTL2_RANKCTL);
	var &= ~MSCC_M_DDR_UMCTL2_RANKCTL_DIFF_RANK_RD_GAP;
	var &= ~MSCC_M_DDR_UMCTL2_RANKCTL_DIFF_RANK_WR_GAP;
	var |= MSCC_F_DDR_UMCTL2_RANKCTL_DIFF_RANK_RD_GAP(4);
	var |= MSCC_F_DDR_UMCTL2_RANKCTL_DIFF_RANK_WR_GAP(4);
	writel(var, MSCC_DDR_UMCTL2_RANKCTL);

	var = readl(MSCC_DDR_UMCTL2_RFSHTMG);
	var &= ~MSCC_M_DDR_UMCTL2_RFSHTMG_T_RFC_MIN;
	var |= MSCC_F_DDR_UMCTL2_RFSHTMG_T_RFC_MIN((params_tRFCc / 2) + 1);
	var &= ~MSCC_M_DDR_UMCTL2_RFSHTMG_T_RFC_NOM_X32;
	var |= MSCC_F_DDR_UMCTL2_RFSHTMG_T_RFC_NOM_X32(0xA2); // tRFEI (7.8 us) ((7800000 / 2) / itck * 32) where itck = 750 ps
	writel(var, MSCC_DDR_UMCTL2_RFSHTMG);

	var = readl(MSCC_DDR_UMCTL2_RFSHCTL1);
	var &= ~MSCC_M_DDR_UMCTL2_RFSHCTL1_REFRESH_TIMER0_START_VALUE_X32;
	var |= MSCC_F_DDR_UMCTL2_RFSHCTL1_REFRESH_TIMER0_START_VALUE_X32(0x20);
	var &= ~MSCC_M_DDR_UMCTL2_RFSHCTL1_REFRESH_TIMER1_START_VALUE_X32;
	var |= MSCC_F_DDR_UMCTL2_RFSHCTL1_REFRESH_TIMER1_START_VALUE_X32(0x40);
	writel(var, MSCC_DDR_UMCTL2_RFSHCTL1);

//  ## Address mapping
	var = readl(MSCC_DDR_UMCTL2_ADDRMAP0);
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP0_ADDRMAP_CS_BIT0;
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP0_ADDRMAP_CS_BIT0(params_addrmap_cs_bit0); //#Internal Base: 6, thus hif_bit = 6 + 23 = 29
	writel(var, MSCC_DDR_UMCTL2_ADDRMAP0);

	var = readl(MSCC_DDR_UMCTL2_ADDRMAP1);
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP1_ADDRMAP_BANK_B0;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP1_ADDRMAP_BANK_B1;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP1_ADDRMAP_BANK_B2;
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP1_ADDRMAP_BANK_B0(params_addrmap_bank_b0);  // #Internal Base: 2, thus hif_bit = 2 + 24 = 26
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP1_ADDRMAP_BANK_B1(params_addrmap_bank_b1);  // #Internal Base: 3, thus hif_bit = 3 + 24 = 27
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP1_ADDRMAP_BANK_B2(63);  // #Internal Base: 4, ####################### NOT USED
	writel(var, MSCC_DDR_UMCTL2_ADDRMAP1);

	var = readl(MSCC_DDR_UMCTL2_ADDRMAP2);
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP2_ADDRMAP_COL_B2;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP2_ADDRMAP_COL_B3;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP2_ADDRMAP_COL_B4;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP2_ADDRMAP_COL_B5;
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP2_ADDRMAP_COL_B2(0);  // #Internal Base: 2, thus hif_bit = 2 + 0 = 2
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP2_ADDRMAP_COL_B3(0);  // #Internal Base: 3, thus hif_bit = 3 + 0 = 3
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP2_ADDRMAP_COL_B4(0);  // #Internal Base: 4, thus hif_bit = 4 + 0 = 4
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP2_ADDRMAP_COL_B5(0);  // #Internal Base: 5, thus hif_bit = 5 + 0 = 5
	writel(var, MSCC_DDR_UMCTL2_ADDRMAP2);

	var = readl(MSCC_DDR_UMCTL2_ADDRMAP3);
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP3_ADDRMAP_COL_B6;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP3_ADDRMAP_COL_B7;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP3_ADDRMAP_COL_B8;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP3_ADDRMAP_COL_B9;
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP3_ADDRMAP_COL_B6(0);  // #Internal Base: 6, thus hif_bit = 6 + 0 = 6
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP3_ADDRMAP_COL_B7(0);  // #Internal Base: 7, thus hif_bit = 7 + 0 = 7
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP3_ADDRMAP_COL_B8(0);  // #Internal Base: 8, thus hif_bit = 8 + 0 = 8
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP3_ADDRMAP_COL_B9(0);  // #Internal Base: 9, thus hif_bit = 9 + 0 = 9
	writel(var, MSCC_DDR_UMCTL2_ADDRMAP3);

	var = readl(MSCC_DDR_UMCTL2_ADDRMAP4);
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP4_ADDRMAP_COL_B10;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP4_ADDRMAP_COL_B11;
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP4_ADDRMAP_COL_B10(31); //  #Internal Base: 10, ###################### NOT USED
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP4_ADDRMAP_COL_B11(31); //  #Internal Base: 11, ###################### NOT USED
	writel(var, MSCC_DDR_UMCTL2_ADDRMAP4);

	var = readl(MSCC_DDR_UMCTL2_ADDRMAP5);
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP5_ADDRMAP_ROW_B0;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP5_ADDRMAP_ROW_B1;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP5_ADDRMAP_ROW_B2_10;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP5_ADDRMAP_ROW_B11;
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP5_ADDRMAP_ROW_B0(4);      //  #Internal Base: 6,  thus hif_bit =  6 + 4 = 10
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP5_ADDRMAP_ROW_B1(4);      //  #Internal Base: 7,  thus hif_bit =  7 + 4 = 11
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP5_ADDRMAP_ROW_B2_10(4);   //  #Internal Base: 8,  thus hif_bit =  8..16 + 4 = 12..20
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP5_ADDRMAP_ROW_B11(4);     //  #Internal Base: 17, thus hif_bit = 17 + 4 = 21
	writel(var, MSCC_DDR_UMCTL2_ADDRMAP5);

	var = readl(MSCC_DDR_UMCTL2_ADDRMAP6);
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP6_ADDRMAP_ROW_B12;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP6_ADDRMAP_ROW_B13;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP6_ADDRMAP_ROW_B14;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP6_ADDRMAP_ROW_B15;
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP6_ADDRMAP_ROW_B12(4); // #Internal Base: 18, thus hif_bit = 18 + 4 = 22
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP6_ADDRMAP_ROW_B13(4); // #Internal Base: 19, thus hif_bit = 19 + 4 = 23
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP6_ADDRMAP_ROW_B14(params_addrmap_bank_b14); // #Internal Base: 20, thus hif_bit = 20 + 4 = 24
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP6_ADDRMAP_ROW_B15(params_addrmap_bank_b15); // #Internal Base: 21, thus hif_bit = 21 + 4 = 25
	writel(var, MSCC_DDR_UMCTL2_ADDRMAP6);

	var = readl(MSCC_DDR_UMCTL2_ADDRMAP7);
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP7_ADDRMAP_ROW_B16;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP7_ADDRMAP_ROW_B17;
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP7_ADDRMAP_ROW_B16(15);  //  #Internal Base: 22, ###################### NOT USED
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP7_ADDRMAP_ROW_B17(15);  //  #Internal Base: 23, ###################### NOT USED
	writel(var, MSCC_DDR_UMCTL2_ADDRMAP7);

	var = readl(MSCC_DDR_UMCTL2_ADDRMAP8);
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP8_ADDRMAP_BG_B0;
	var &= ~MSCC_M_DDR_UMCTL2_ADDRMAP8_ADDRMAP_BG_B1;
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP8_ADDRMAP_BG_B0(params_addrmap_bg_b0); //  #Internal Base: 2, thus hif_bit = 2 + 26 = 28
	var |= MSCC_F_DDR_UMCTL2_ADDRMAP8_ADDRMAP_BG_B1(params_addrmap_bg_b1); //  #Internal Base: 3, ###################### NOT USED
	writel(var, MSCC_DDR_UMCTL2_ADDRMAP8);

#if defined(CONFIG_TARGET_FIREANT_VELOCE)
	// Configuring ECC Mode. 0x0 = ECC disabled, 0x4 = SECDED over 1 beat, 0x5 = Advance ECC
	var = readl(MSCC_DDR_UMCTL2_ECCCFG0);
	var &= ~MSCC_M_DDR_UMCTL2_ECCCFG0_ECC_MODE;
	var |= MSCC_F_DDR_UMCTL2_ECCCFG0_ECC_MODE(4);
	writel(var, MSCC_DDR_UMCTL2_ECCCFG0);
#endif
}

#if !defined(CONFIG_TARGET_FIREANT_VELOCE)
static inline void config_PHY_initialization_reg(void)
{
	u32 var;

	var = readl(MSCC_DDR_PHY_PGCR1);
	var &= ~MSCC_M_DDR_PHY_PGCR1_IODDRM;
	var |= MSCC_F_DDR_PHY_PGCR1_IODDRM(0x01);
	writel(var, MSCC_DDR_PHY_PGCR1);

	var = readl(MSCC_DDR_PHY_PGCR2);
	var &= ~MSCC_M_DDR_PHY_PGCR2_TREFPRD;
	var |= MSCC_F_DDR_PHY_PGCR2_TREFPRD(params_tRASc_max - 400); // FIX ME
	writel(var, MSCC_DDR_PHY_PGCR2);

	var = readl(MSCC_DDR_PHY_PTR0);
	var &= ~MSCC_M_DDR_PHY_PTR0_TPLLGS;
	var &= ~MSCC_M_DDR_PHY_PTR0_TPLLPD;
	var |= MSCC_F_DDR_PHY_PTR0_TPLLGS(25); // #[format "%.0f" [expr 4000/$params(ctl_clk_period)]] ; # 4 us
	var |= MSCC_F_DDR_PHY_PTR0_TPLLPD(7);  // #[format "%.0f" [expr 1000/$params(ctl_clk_period)]] ; # 1 us
	writel(var, MSCC_DDR_PHY_PTR0);

	var = readl(MSCC_DDR_PHY_PTR1);
	var &= ~MSCC_M_DDR_PHY_PTR1_TPLLLOCK;
	var &= ~MSCC_M_DDR_PHY_PTR1_TPLLRST;
	var |= MSCC_F_DDR_PHY_PTR1_TPLLLOCK(110); // #[format "%.0f" [expr 100000/$params(ctl_clk_period)]] ; # 100 us
	var |= MSCC_F_DDR_PHY_PTR1_TPLLRST(57);   // #[format "%.0f" [expr 9000/$params(ctl_clk_period)]] ; # 9 us
	writel(var, MSCC_DDR_PHY_PTR1);

	//## FIX ME : FIXED PGWAIT = 7 for ctl_clk > 467 MHz
	var = readl(MSCC_DDR_PHY_ZQCR);
	var &= ~MSCC_M_DDR_PHY_ZQCR_PGWAIT;
	var |= MSCC_F_DDR_PHY_ZQCR_PGWAIT(7);
	writel(var, MSCC_DDR_PHY_ZQCR);
}

static inline void config_DRAMinit_and_DATAtraining_reg(void)
{
	// set DDRMD [expr {$mem_type == "DDR4"} ? 0x4 : 0x3];         # for DDR4 = 0x4 and DDR3 = 0x3
	// /## DRAM Configuration register
	u32 var;

	var = readl(MSCC_DDR_PHY_DCR);
	var &= ~MSCC_M_DDR_PHY_DCR_DDRMD;
	var |= MSCC_F_DDR_PHY_DCR_DDRMD(params_DDRMD); //  #$params(DDRMD);  # DDR3 = 3'b011 and DDR4 = 3'b100
	writel(var, MSCC_DDR_PHY_DCR);

	// ## MODE register
	if (params_mem_type == DDR4) {
		writel(params_reg_ddrc_mr, MSCC_DDR_PHY_MR0_DDR4);
		writel(params_reg_ddrc_emr, MSCC_DDR_PHY_MR1_DDR4);
		writel(params_reg_ddrc_emr2, MSCC_DDR_PHY_MR2_DDR4);
		writel(params_reg_ddrc_emr3, MSCC_DDR_PHY_MR3_DDR4);
		writel(params_reg_ddrc_mr4, MSCC_DDR_PHY_MR4_DDR4);
		writel(params_reg_ddrc_mr5, MSCC_DDR_PHY_MR5_DDR4);
		writel(params_reg_ddrc_mr6, MSCC_DDR_PHY_MR6_DDR4);
	} else { //;# DDR3
		writel(params_reg_ddrc_mr, MSCC_DDR_PHY_MR0);
		writel(params_reg_ddrc_emr, MSCC_DDR_PHY_MR1);
		writel(params_reg_ddrc_emr2, MSCC_DDR_PHY_MR2);
		writel(params_reg_ddrc_emr3, MSCC_DDR_PHY_MR3);
	}

	// ## DRAM timing parameter register
	var = readl(MSCC_DDR_PHY_DTPR0);
	var &= ~MSCC_M_DDR_PHY_DTPR0_TRTP;
	var &= ~MSCC_M_DDR_PHY_DTPR0_TRP;
	var &= ~MSCC_M_DDR_PHY_DTPR0_TRAS;
	var &= ~MSCC_M_DDR_PHY_DTPR0_TRRD;
	var |= MSCC_F_DDR_PHY_DTPR0_TRTP(params_tRTPc);
	var |= MSCC_F_DDR_PHY_DTPR0_TRP(params_tRPc);
	var |= MSCC_F_DDR_PHY_DTPR0_TRAS(params_tRASc_min);
	var |= MSCC_F_DDR_PHY_DTPR0_TRRD(params_tRRDc);
	writel(var, MSCC_DDR_PHY_DTPR0);

	var = readl(MSCC_DDR_PHY_DTPR1);
	var &= ~MSCC_M_DDR_PHY_DTPR1_TMRD;
	var &= ~MSCC_M_DDR_PHY_DTPR1_TMOD;
	var &= ~MSCC_M_DDR_PHY_DTPR1_TFAW;
	var &= ~MSCC_M_DDR_PHY_DTPR1_TWLMRD;
	var |= MSCC_F_DDR_PHY_DTPR1_TMRD(params_tMRDc);
	var |= MSCC_F_DDR_PHY_DTPR1_TMOD(params_tMOD);
	var |= MSCC_F_DDR_PHY_DTPR1_TFAW(params_tFAWc);
	var |= MSCC_F_DDR_PHY_DTPR1_TWLMRD(params_tWLMRDc);
	writel(var, MSCC_DDR_PHY_DTPR1);

	var = readl(MSCC_DDR_PHY_DTPR2);
	var &= ~MSCC_M_DDR_PHY_DTPR2_TXS;
	var &= ~MSCC_M_DDR_PHY_DTPR2_TCKE;
	var |= MSCC_F_DDR_PHY_DTPR2_TXS(params_tXSc);
	var |= MSCC_F_DDR_PHY_DTPR2_TCKE(params_tCKEc);
	writel(var, MSCC_DDR_PHY_DTPR2);

	var = readl(MSCC_DDR_PHY_DTPR3);
	var &= ~MSCC_M_DDR_PHY_DTPR3_TDLLK;
	var |= MSCC_F_DDR_PHY_DTPR3_TDLLK(params_tDLLKc);
	writel(var, MSCC_DDR_PHY_DTPR3);

	var = readl(MSCC_DDR_PHY_DTPR4);
	var &= ~MSCC_M_DDR_PHY_DTPR4_TXP;
	var &= ~MSCC_M_DDR_PHY_DTPR4_TRFC;
	var |= MSCC_F_DDR_PHY_DTPR4_TXP(params_tXPc);
	var |= MSCC_F_DDR_PHY_DTPR4_TRFC(params_tRFCc);
	writel(var, MSCC_DDR_PHY_DTPR4);

	var = readl(MSCC_DDR_PHY_DTPR5);
	var &= ~MSCC_M_DDR_PHY_DTPR5_TWTR;
	var &= ~MSCC_M_DDR_PHY_DTPR5_TRCD;
	var &= ~MSCC_M_DDR_PHY_DTPR5_TRC;
	var |= MSCC_F_DDR_PHY_DTPR5_TWTR(params_tWTRc);
	var |= MSCC_F_DDR_PHY_DTPR5_TRCD(params_tRCDc);
	var |= MSCC_F_DDR_PHY_DTPR5_TRC(params_tRCc);
	writel(var, MSCC_DDR_PHY_DTPR5);

	// ## PHY timing register
	var = readl(MSCC_DDR_PHY_PTR3);
	var &= ~MSCC_M_DDR_PHY_PTR3_TDINIT0;
	var &= ~MSCC_M_DDR_PHY_PTR3_TDINIT1;
	var |= MSCC_F_DDR_PHY_PTR3_TDINIT0(params_wait_init); // # 500 us
	var |= MSCC_F_DDR_PHY_PTR3_TDINIT1(params_tRFCc + 15); // # (tRFC + 10 ns)
	writel(var, MSCC_DDR_PHY_PTR3);

	var = readl(MSCC_DDR_PHY_PTR4);
	var &= ~MSCC_M_DDR_PHY_PTR4_TDINIT2;
	var &= ~MSCC_M_DDR_PHY_PTR4_TDINIT3;
	var |= MSCC_F_DDR_PHY_PTR4_TDINIT2(params_wait_reset); // # 200 us
	var |= MSCC_F_DDR_PHY_PTR4_TDINIT3(params_tZQinitc);   // # tZQinit
	writel(var, MSCC_DDR_PHY_PTR4);

	// ## DATX8 command configuration register
	var = readl(MSCC_DDR_PHY_DXCCR);
	var &= ~MSCC_M_DDR_PHY_DXCCR_DQSRES;
	var &= ~MSCC_M_DDR_PHY_DXCCR_DQSNRES;
	var |= MSCC_F_DDR_PHY_DXCCR_DQSRES(0x4);  //  # 500 ohms
	var |= MSCC_F_DDR_PHY_DXCCR_DQSNRES(0xC); //  # 500 ohms
	writel(var, MSCC_DDR_PHY_DXCCR);

	// ## DDR system general configuration register
	var = readl(MSCC_DDR_PHY_DSGCR);
	var &= ~MSCC_M_DDR_PHY_DSGCR_CUAEN;
	var &= ~MSCC_M_DDR_PHY_DSGCR_SDRMODE;
	var |= MSCC_F_DDR_PHY_DSGCR_CUAEN(0x1);
	var |= MSCC_F_DDR_PHY_DSGCR_SDRMODE(0x0); // # Both controller and PHY run in HDR mode
	writel(var, MSCC_DDR_PHY_DSGCR);

	var = readl(MSCC_DDR_PHY_DTCR0);
	var &= ~MSCC_M_DDR_PHY_DTCR0_DTMPR;
	var &= ~MSCC_M_DDR_PHY_DTCR0_RFSHDT;
	var |= MSCC_F_DDR_PHY_DTCR0_DTMPR(1);
	var |= MSCC_F_DDR_PHY_DTCR0_RFSHDT(2); // #FIX_ME : FIXED The value must match the size of the refresh burst issued by memory controller.
	writel(var, MSCC_DDR_PHY_DTCR0);

	var = readl(MSCC_DDR_PHY_DTCR1);
	var &= ~MSCC_M_DDR_PHY_DTCR1_RANKEN;
	var |= MSCC_F_DDR_PHY_DTCR1_RANKEN(0x1); // # No of rank Rank Enable : required for data training
	writel(var, MSCC_DDR_PHY_DTCR1);

	var = readl(MSCC_DDR_PHY_PGCR7);
	var &= ~MSCC_M_DDR_PHY_PGCR7_WRPSTEX;
	var |= MSCC_F_DDR_PHY_PGCR7_WRPSTEX(0x1); //  # Disable Write Post-amble extension
	writel(var, MSCC_DDR_PHY_PGCR7);

	// # Disable un-used byte lanes by writing DXnGCR0[0] = 1'b0 (DXEN).
	if (params_dq_bits_used == x32) {
		// echo "Disable unused bytes in x32."
		clrbits_le32(MSCC_DDR_PHY_DX4GCR0, MSCC_M_DDR_PHY_DX4GCR0_DX4GCR0_DXEN);
	} else if (params_dq_bits_used == x16) {
		// echo "Disable unused bytes in x16."
		clrbits_le32(MSCC_DDR_PHY_DX4GCR0, MSCC_M_DDR_PHY_DX4GCR0_DX4GCR0_DXEN);
		clrbits_le32(MSCC_DDR_PHY_DX3GCR0, MSCC_M_DDR_PHY_DX3GCR0_DX3GCR0_DXEN);
		clrbits_le32(MSCC_DDR_PHY_DX2GCR0, MSCC_M_DDR_PHY_DX2GCR0_DX2GCR0_DXEN);
	}

	//# To capture valid read data
	var = readl(MSCC_DDR_PHY_DX0GTR0);
	var &= ~MSCC_M_DDR_PHY_DX0GTR0_DX0GTR0_DGSL;
	var |= MSCC_F_DDR_PHY_DX0GTR0_DX0GTR0_DGSL(0x2);
	writel(var, MSCC_DDR_PHY_DX0GTR0);

	var = readl(MSCC_DDR_PHY_DX1GTR0);
	var &= ~MSCC_M_DDR_PHY_DX1GTR0_DX1GTR0_DGSL;
	var |= MSCC_F_DDR_PHY_DX1GTR0_DX1GTR0_DGSL(0x2);
	writel(var, MSCC_DDR_PHY_DX1GTR0);

	var = readl(MSCC_DDR_PHY_DX2GTR0);
	var &= ~MSCC_M_DDR_PHY_DX2GTR0_DX2GTR0_DGSL;
	var |= MSCC_F_DDR_PHY_DX2GTR0_DX2GTR0_DGSL(0x2);
	writel(var, MSCC_DDR_PHY_DX2GTR0);

	var = readl(MSCC_DDR_PHY_DX3GTR0);
	var &= ~MSCC_M_DDR_PHY_DX3GTR0_DX3GTR0_DGSL;
	var |= MSCC_F_DDR_PHY_DX3GTR0_DX3GTR0_DGSL(0x2);
	writel(var, MSCC_DDR_PHY_DX3GTR0);

	var = readl(MSCC_DDR_PHY_DX4GTR0);
	var &= ~MSCC_M_DDR_PHY_DX4GTR0_DX4GTR0_DGSL;
	var |= MSCC_F_DDR_PHY_DX4GTR0_DX4GTR0_DGSL(0x2);
	writel(var, MSCC_DDR_PHY_DX4GTR0);

	// ## VREF IO control register
	var = readl(MSCC_DDR_PHY_IOVCR0);
	var |= MSCC_M_DDR_PHY_IOVCR0_ACVREFIEN;
	var |= MSCC_M_DDR_PHY_IOVCR0_ACVREFSEN;
	var &= ~MSCC_M_DDR_PHY_IOVCR0_ACVREFPEN;
	writel(var, MSCC_DDR_PHY_IOVCR0);

	setbits_le32(MSCC_DDR_PHY_IOVCR1, MSCC_M_DDR_PHY_IOVCR1_ZQVREFPEN);
}

static inline uint8_t PHY_initialization(void)
{
	u32 timeout = 1000;
	u8 idone;

	// # write PHY initialization register for PLL initialization, Delay line calibration, PHY reset and Impedence Calibration
	writel(0x00000073, MSCC_DDR_PHY_PIR);

	//> Waiting for PHY initialization done."

	config_DRAMinit_and_DATAtraining_reg(); //    ## Configure PUB/PHY register for SDRAM initialization and DATA training

	// #read PHY general status register 0
	do {
		idone = MSCC_X_DDR_PHY_PGSR0_IDONE(readl(MSCC_DDR_PHY_PGSR0));
		timeout -= 1;
		if (idone == 0)
			my_wait(10, 1);
	} while (timeout > 0 && idone == 0);
	if (timeout == 0)
		my_print(TIMEOUT, 1);
	return idone;
}

static inline u8 DRAM_initialization_by_pub(void)
{
	u8 timeout = 20;
	u8 didone;

	//# write PHY initialization register for SDRAM initialization
	writel(0x00000181, MSCC_DDR_PHY_PIR);

	// echo "> Waiting for DRAM initialization done by PUB."
	//#read PHY general status register 0
	do {
		my_wait(500, 2);
		didone = MSCC_X_DDR_PHY_PGSR0_DIDONE(readl(MSCC_DDR_PHY_PGSR0));
		timeout -= 1;
	} while (timeout > 0 && didone == 0);
	if (timeout == 0)
		my_print(TIMEOUT, 2);
	return didone;
}

static inline u8 DRAM_initialization_by_memctrl(void)
{
	u32 timeout = 1000;
	u8 idone, didone;

	//# write PHY initialization register for SDRAM initialization
	writel(0x00040001, MSCC_DDR_PHY_PIR);

	//echo "> Waiting for DRAM initialization done by Memory Controller."
	//#read PHY general status register 0
	do {
		idone = MSCC_X_DDR_PHY_PGSR0_IDONE(readl(MSCC_DDR_PHY_PGSR0));
		timeout -= 1;
		if (idone == 0)
			my_wait(10, 3);
	} while (timeout > 0 && idone == 0);
	if (timeout == 0)
		my_print(TIMEOUT, 3);
	// IKO: FIX ME didone or idone? tdave: didone
	didone = MSCC_X_DDR_PHY_PGSR0_DIDONE(readl(MSCC_DDR_PHY_PGSR0));
	return didone;
}

static inline u32 DATA_training(void)
{
	u8 timeout = 200;
	u8 idone;
	u32 var;

	// # Write leveling, DQS gate training, Write_latency adjustment must be executed in
	// # asynchronous read mode. After these training are finished, then static read mode
	// # can be set and rest of the training can be executed with a second PIR register.
	//
	// ##########################################################
	// # Write leveling, DQS gate training, Write_latency adjustment is performed in
	// # asynchronous read mode.
	// # By default asynchronous read mode is set : PGCR3.RDMODE = 2'b00

	// # write PHY initialization register for Write leveling, DQS gate training, Write_latency adjustment.
	writel(0x00000E01, MSCC_DDR_PHY_PIR);
	// echo "> Waiting for Write leveling, DQS gate training, Write_latency adjustment done."
	// #read PHY general status register 0
	do {
		my_wait(100, 4);
		idone = MSCC_X_DDR_PHY_PGSR0_IDONE(readl(MSCC_DDR_PHY_PGSR0));
		timeout -= 1;
	} while (timeout > 0 && idone == 0);
	if (timeout == 0) {
		my_print(TIMEOUT, 4);
		return 0;
	}
	// ##########################################################
	// # Static read training must be performed in static read mode.
	// # read/write bit Deskew, read/write Eye Centering training, VREF training
	// # can be performed in static read mode or asynchronous read mode.
	//
	// # Set static read mode : PGCR3.RDMODE = 2'b011
	var = readl(MSCC_DDR_PHY_PGCR3);
	var &= ~MSCC_M_DDR_PHY_PGCR3_RDMODE;
	var |= MSCC_F_DDR_PHY_PGCR3_RDMODE(0x1);
	writel(var, MSCC_DDR_PHY_PGCR3);

	// # write PHY initialization register for Static read training, read/write bit Deskew, read/write Eye Centering training and VREF training
	writel(0x0003F001, MSCC_DDR_PHY_PIR);
	// echo "> Waiting for DATA training done."
	// #read PHY general status register 0
	timeout = 200;
	do {
		my_wait(500, 5);
		idone = MSCC_X_DDR_PHY_PGSR0_IDONE(readl(MSCC_DDR_PHY_PGSR0));
		timeout -= 1;
	} while (timeout > 0 && idone == 0);
	if (timeout == 0) {
		my_print(TIMEOUT, 5);
		return 0;
	}

	var = readl(MSCC_DDR_PHY_PGSR0);
	// IKO is this required?
	// var2 = MSCC_DDR_PHY_DX0GSR0;
	return var;
}
#endif

static inline u8 DDR_initialization(void)
{
	u32 var;

#if 0 /* Already in reset at power-up */
	/* Assert the core_ddrc_rstn reset */
	setbits_le32(MSCC_CPU_RESET,
			     MSCC_M_CPU_RESET_MEM_RST);
#endif

	/* After power-up:
	 * 1. Assert the resets (presetn, core_ddrc_rstn, aresetn_n)
	 * 2. Start the clocks (pclk, core_ddrc_core_clk, aclk_n)
	 * 3. Deassert presetn once the clocks are active and stable
	 * 4. Allow 10 cycles for synchronization of presetn to core_ddrc_core_clk and aclk domains and to permit
	 * initialization of end logic.
	 * 5. Initialize the registers
	 * 6. Deassert the resets (core_ddrc_rstn and aresetn_n)
	 */

	/* Assert resets */
	setbits_le32(MSCC_CPU_DDRCTRL_RST,
			     MSCC_M_CPU_DDRCTRL_RST_DDRC_RST |
			     MSCC_M_CPU_DDRCTRL_RST_DDR_AXI_RST |
			     MSCC_M_CPU_DDRCTRL_RST_DDR_APB_RST |
			     MSCC_M_CPU_DDRCTRL_RST_DDRPHY_CTL_RST |
			     MSCC_M_CPU_DDRCTRL_RST_DDRPHY_APB_RST);

	/* Start the clocks */
	var = MSCC_M_CPU_DDRCTRL_CLK_DDR_CLK_ENA |
		MSCC_M_CPU_DDRCTRL_CLK_DDR_AXI_CLK_ENA |
		MSCC_M_CPU_DDRCTRL_CLK_DDR_APB_CLK_ENA |
		MSCC_M_CPU_DDRCTRL_CLK_DDRPHY_CTL_CLK_ENA;
#if !defined(CONFIG_TARGET_FIREANT_VELOCE)
	var |= MSCC_M_CPU_DDRCTRL_CLK_DDRPHY_APB_CLK_ENA;
#endif
	setbits_le32(MSCC_CPU_DDRCTRL_CLK, var);

	my_wait(5, 0x60);

	/* Deassert presetn once the clocks are active and stable */
	clrbits_le32(MSCC_CPU_DDRCTRL_RST,
			     MSCC_M_CPU_DDRCTRL_RST_DDR_APB_RST);

	/* Configure Memory Controller Register for DDR3/4 */
	config_ddr34_memory_controller_reg();

	my_wait(5, 0x61);

	/* Deassert the core_ddrc_rstn reset */
	clrbits_le32(MSCC_CPU_RESET,
			     MSCC_M_CPU_RESET_MEM_RST);

	/* Deassert the core_ddrc_rstn, Deassert aresetn_0, Deassert the DDR MPHY reset */
	clrbits_le32(MSCC_CPU_DDRCTRL_RST,
#if !defined(CONFIG_TARGET_FIREANT_VELOCE)
			     /* Deassert the DDR MPHY APB reset */
			     MSCC_M_CPU_DDRCTRL_RST_DDRPHY_APB_RST |
#endif
			     MSCC_M_CPU_DDRCTRL_RST_DDRC_RST |
			     MSCC_M_CPU_DDRCTRL_RST_DDR_AXI_RST |
			     MSCC_M_CPU_DDRCTRL_RST_DDRPHY_CTL_RST);

	my_wait(5, 7);

#if !defined(CONFIG_TARGET_FIREANT_VELOCE)

	config_PHY_initialization_reg();              // ## Configure PUB/PHY register for initialization

	//################ SDRAM Initialization  ###########################
	if (PHY_initialization()) {           // ## check PHY initialization status
		//my_wait(32*params_ctl_clk_period,8);  // ## wait atleast 32 ctrl_clk cycle
		if (init_by_pub) {
			if (DRAM_initialization_by_pub() == 0) {
				my_print(ERROR_MSG, 2);
				return 0;
			}
		} else {
			if (DRAM_initialization_by_memctrl() == 0) {
				my_print(ERROR_MSG, 3);
				return 0;
			}
		}
	} else {
		my_print(ERROR_MSG, 1);
		return 0;
	}
#endif

	clrbits_le32(MSCC_DDR_UMCTL2_SWCTL,
			     MSCC_M_DDR_UMCTL2_SWCTL_SW_DONE);

	setbits_le32(MSCC_DDR_UMCTL2_DFIMISC,
#if defined(CONFIG_TARGET_FIREANT_VELOCE)
			     // DFI_INIT_START qualify the
			     // “DFI_FREQ_RATIO” signal.  On Veloce
			     // DDR4 DFI will drive DRAM clock. uMCTL2
			     // (MC) and DDR4 multi-PHY do not support
			     // DFI_FREQ_RATIO signal.
			     MSCC_M_DDR_UMCTL2_DFIMISC_DFI_INIT_START |
#endif
			     MSCC_M_DDR_UMCTL2_DFIMISC_DFI_INIT_COMPLETE_EN);

	setbits_le32(MSCC_DDR_UMCTL2_SWCTL,
			     MSCC_M_DDR_UMCTL2_SWCTL_SW_DONE);

	// wait for SWSTAT.sw_done_ack to become '1'
	u32 timeout = 100;
	do {
		var = MSCC_X_DDR_UMCTL2_SWSTAT_SW_DONE_ACK(readl(MSCC_DDR_UMCTL2_SWSTAT));
		timeout -= 1;
		if (var == 0)
			my_wait(10, 0x91);
	} while (var == 0 && timeout > 0);
	if (timeout == 0) {
		my_print(TIMEOUT, 0x60);
		return 0;
	}

#if defined(CONFIG_TARGET_FIREANT_VELOCE)
	timeout = 100;
	do {
		var = MSCC_X_DDR_UMCTL2_DFISTAT_DFI_INIT_COMPLETE(readl(MSCC_DDR_UMCTL2_DFISTAT));
		timeout -= 1;
		if (var == 0) {
			my_wait(10, 0x92);
		}
	} while (var == 0 && timeout > 0);
	if (timeout == 0) {
		my_print(TIMEOUT, 0x61);
		return 0;
	}
#endif

	// wait for STAT.operating_mode to become "normal"
	timeout = 1000;
	do {
		var = MSCC_X_DDR_UMCTL2_STAT_OPERATING_MODE(readl(MSCC_DDR_UMCTL2_STAT));
		timeout -= 1;
		if (var == 0)
			my_wait(100, 0xa);
	} while (var == 0 && timeout > 0);

	if (timeout == 0) {
		my_print(TIMEOUT, 7);
		return 0;
	}

#if defined(CONFIG_TARGET_FIREANT_VELOCE)
	setbits_le32(MSCC_DDR_UMCTL2_RFSHCTL3, MSCC_M_DDR_UMCTL2_RFSHCTL3_DIS_AUTO_REFRESH);
#endif

#if !defined(CONFIG_TARGET_FIREANT_VELOCE)
	//################ DATA training  ###########################

	if (params_data_training) {
		setbits_le32(MSCC_DDR_UMCTL2_RFSHCTL3, MSCC_M_DDR_UMCTL2_RFSHCTL3_DIS_AUTO_REFRESH);
		clrbits_le32(MSCC_DDR_UMCTL2_PWRCTL, MSCC_M_DDR_UMCTL2_PWRCTL_POWERDOWN_EN);
		clrbits_le32(MSCC_DDR_UMCTL2_DFIMISC, MSCC_M_DDR_UMCTL2_DFIMISC_DFI_INIT_COMPLETE_EN);

		if (DATA_training() != 0x80006fff) {
			//Failure, write sth to gpr to monitor in simulation
			my_print(ERROR_MSG, 0xbad);
			return 0;
		}

		//Success, write sth to gpr to monitor in simulation
		my_print(SUCCESS, 0xeeee);

		clrbits_le32(MSCC_DDR_UMCTL2_RFSHCTL3, MSCC_M_DDR_UMCTL2_RFSHCTL3_DIS_AUTO_REFRESH);
		clrbits_le32(MSCC_DDR_UMCTL2_PWRCTL, MSCC_M_DDR_UMCTL2_PWRCTL_POWERDOWN_EN);
		setbits_le32(MSCC_DDR_UMCTL2_DFIMISC, MSCC_M_DDR_UMCTL2_DFIMISC_DFI_INIT_COMPLETE_EN);
	}

	my_wait(10, 0xb);
#endif

	// Enable AXI port
	setbits_le32(MSCC_DDR_UMCTL2_PCTRL_0, MSCC_M_DDR_UMCTL2_PCTRL_0_PORT_EN);
	my_wait(10, 0xc);
	return 1;
}

#define DDR_BASE 0x700000000
void ddr_setup(void)
{
	int res = DDR_initialization();
	printascii("ddr=");
	printhex4(res);
	printch('\r');
	u32 i;
	u32 *ptr = (void*) DDR_BASE;
	for (i = 0, ptr = (void*) DDR_BASE; i < 100; i++, ptr++) {
		*ptr = ~i;
	}
	for (i = 0, ptr = (void*) DDR_BASE; i < 100; i++, ptr++) {
		if (*ptr != ~i) {
			printascii("BAD");
			writel(0XDEADBEE0, MSCC_CPU_GPR(0));
			return;
		}
	}
	for (i = 0, ptr = (void*) DDR_BASE; i < 100; i++, ptr++) {
		*ptr = 0xBED0CAFE;
	}
	printascii("GOOD\r");
}
