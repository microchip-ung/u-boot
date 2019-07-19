// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Microsemi Corporation
 */
#include <common.h>
#include <asm/io.h>
#include <debug_uart.h>
#include <command.h>

#include "mscc_fa_regs_cpu.h"
#include "mscc_fa_regs_devcpu_gcb.h"
#include "mscc_fa_regs_pciephywrap.h"
#include "mscc_fa_regs_pcie_dm_ep.h"
#include "mscc_fa_regs_sdpcie_pma.h"
#include "mscc_fa_regs_sdpcie_phy.h"

static unsigned int write_delay, quiet;

static inline u32 reg_read(void * addr, const char *name)
{
	u32 val;

	if (!quiet) {
		printf("R,%s(0x%08llx)=", name, (u64)addr);
	}
	val = readl(addr);
	if (!quiet) {
		printf("0x%08x\n", val);
	}
	return val;
}

static inline void reg_write(u32 val, void * addr, const char *name)
{
	if (!quiet) {
		printf("W,%s(0x%08llx)=0x%08x", name, (u64)addr, val);
	}
	writel(val, addr);
	dmb();
	if (write_delay)
		udelay(write_delay * 1000);
	if (!quiet) {
		printch('\n');
	}
}

#define regname(tgt, reg)  #tgt ":" #reg
#define fldname(tgt, reg, fld)  #tgt ":" #reg ":" #fld

// write field, source shadow, destination reg
#define expect_fld(tgt,reg,fld,fld_val) \
	{								\
		u32 val;						\
		printascii("E;" fldname(tgt, reg, fld) "=");		\
		printhex2(fld_val);					\
		printch(';');						\
		if (MSCC_X_##tgt##_##reg##_##fld((val = readl(MSCC_##tgt##_##reg))) \
		       != fld_val) {					\
			printhex2(val);					\
			printch('!');					\
			printascii("FAIL\n");				\
		} else {						\
			printascii("OK\n");				\
		}							\
	}

// write register
#define wr_reg(tgt,reg,val) \
	reg_write(val, MSCC_##tgt##_##reg, regname(tgt, reg))

#define rd_reg(tgt,reg) \
	reg_read(MSCC_##tgt##_##reg, regname(tgt, reg))

// write field, source shadow, destination shadow
#define wr_fld_s_s(shadow_val,tgt,reg,fld,fld_val) \
    ((shadow_val & (~MSCC_M_##tgt##_##reg##_##fld)) | MSCC_F_##tgt##_##reg##_##fld(fld_val) )

// write field, source shadow, destination reg
#define wr_fld_s_r(shadow_val,tgt,reg,fld,fld_val) \
    wr_reg(tgt,reg,wr_fld_s_s(shadow_val,tgt,reg,fld,fld_val))

// write field, source reg, destination reg
#define wr_fld(tgt,reg,fld,fld_val) \
    wr_fld_s_r(rd_reg(tgt,reg),tgt,reg,fld,fld_val)

#define print_reg(tgt,reg)				\
	{						\
		printascii(#tgt ":" #reg "="); \
		printhex8(readl(MSCC_##tgt##_##reg));	\
		printch('\n');				\
	}

static void msleep(int n)
{
	if (!quiet) {
		printf("msleep(%d)", n);
	}
	udelay(n * 1000);
	if (!quiet) {
		printch('\n');
	}
}

static int do_pcie(cmd_tbl_t *cmdtp, int flag, int argc, char * const argv[])
{
	argv++, argc--;

	quiet = write_delay = 0;
	while (argc) {
		if (strlen(argv[0]) == 2 && argv[0][0] == '-') {
			switch (argv[0][1]) {
			case 'q':
				quiet++;
				break;
			case 'h':
				return CMD_RET_USAGE;
			default:
				printf("Illegal option: %s\n", argv[0]);
				return CMD_RET_USAGE;
			}
			argv++, argc--;
		} else {
			break;
		}
	}

	if (argc == 1) {
		write_delay = simple_strtoul(argv[0], NULL, 10);
		printf("Using write-delay of %u msec\n", write_delay);
	}

	printascii("Releasing reset to the PCIe PHY register block\n");
	wr_fld(PCIEPHYWRAP, PCIE_PHY_CFG, EXT_CFG_RST, 0);
	msleep(1000);
	/* Setting up PCS registers different than default according to GUC config application note v002 */
	/* New July 7th REXT10K internal setting was missing */
	wr_reg(SDPCIE_PMA, PMA_CMU_FF, 0);
	wr_fld(SDPCIE_PMA, PMA_CMU_00, CFG_PLL_TP_SEL_1_0, 0x3);
	wr_fld(SDPCIE_PMA, PMA_CMU_1F, CFG_VTUNE_SEL, 1);
	/* Commands that makes PC link using macro registers/HWT pins - used by default */
	wr_reg(SDPCIE_PMA, PMA_CMU_FF, 1);
	wr_fld(SDPCIE_PMA, PMA_LANE_93, R_DWIDTHCTRL_FROM_HWT, 1);
	/* Overwriting PCS phymodes (sdpcie_phy) default values to get link working */
	/* Gen 1 settings */
	wr_fld(SDPCIE_PHY, PHY_LINK_24, R_PMA_PHYMODE_G1, 0x4);
	wr_fld(SDPCIE_PHY, PHY_LINK_24, R_PMA_RXDIV_SEL_G1, 0x2);
	wr_fld(SDPCIE_PHY, PHY_LINK_24, R_PMA_TXCK_SEL_G1, 0x2);
	wr_fld(SDPCIE_PHY, PHY_LINK_24, R_PMA_DATA_WIDTH_SEL_G1, 0x2);
	wr_fld(SDPCIE_PHY, PHY_LINK_24, R_PMA_RXRATE_SEL_G1, 0x2);
	wr_fld(SDPCIE_PHY, PHY_LINK_24, R_PMA_TXRATE_SEL_G1, 0x2);
	wr_fld(SDPCIE_PHY, PHY_LINK_24, R_PMA_VCO_DIV_SEL_G1, 0x0);
	wr_fld(SDPCIE_PHY, PHY_LINK_24, R_PMA_CFG_SEL_DIV_G1, 0x3);
	/* Gen 2 settings - not tested */
	wr_fld(SDPCIE_PHY, PHY_LINK_25, R_PMA_PHYMODE_G2, 0x4);
	wr_fld(SDPCIE_PHY, PHY_LINK_25, R_PMA_RXDIV_SEL_G2, 0x2);
	wr_fld(SDPCIE_PHY, PHY_LINK_25, R_PMA_TXCK_SEL_G2, 0x2);
	wr_fld(SDPCIE_PHY, PHY_LINK_25, R_PMA_DATA_WIDTH_SEL_G2, 0x2);
	wr_fld(SDPCIE_PHY, PHY_LINK_25, R_PMA_RXRATE_SEL_G2, 0x1);
	wr_fld(SDPCIE_PHY, PHY_LINK_25, R_PMA_TXRATE_SEL_G2, 0x1);
	wr_fld(SDPCIE_PHY, PHY_LINK_25, R_PMA_VCO_DIV_SEL_G2, 0x0);
	wr_fld(SDPCIE_PHY, PHY_LINK_25, R_PMA_CFG_SEL_DIV_G2, 0x3);
	/* Gen 3 settings - not tested */
	wr_fld(SDPCIE_PHY, PHY_LINK_26, R_PMA_PHYMODE_G3, 0x12);
	wr_fld(SDPCIE_PHY, PHY_LINK_26, R_PMA_RXDIV_SEL_G3, 0x2);
	wr_fld(SDPCIE_PHY, PHY_LINK_26, R_PMA_TXCK_SEL_G3, 0x2);
	wr_fld(SDPCIE_PHY, PHY_LINK_26, R_PMA_DATA_WIDTH_SEL_G3, 0x2);
	wr_fld(SDPCIE_PHY, PHY_LINK_26, R_PMA_RXRATE_SEL_G3, 0x1);
	wr_fld(SDPCIE_PHY, PHY_LINK_26, R_PMA_TXRATE_SEL_G3, 0x1);
	wr_fld(SDPCIE_PHY, PHY_LINK_26, R_PMA_VCO_DIV_SEL_G3, 0x0);
	wr_fld(SDPCIE_PHY, PHY_LINK_26, R_PMA_CFG_SEL_DIV_G3, 0x12);
	msleep(1000);
	/* Settings in GUC config app note v002 different than default values */
	/* Config application note Table 2.1-1 */
	wr_reg(SDPCIE_PMA, PMA_CMU_FF, 0);
	wr_fld(SDPCIE_PMA, PMA_CMU_42, R_EN_PRE_CAL_VCO, 1);
	wr_fld(SDPCIE_PMA, PMA_CMU_42, R_AUTO_PWRCHG_EN, 0);
	wr_fld(SDPCIE_PMA, PMA_CMU_1B, CFG_RESERVE_7_0, 0x8);
	/* Config application note Table 2.1-2 */
	wr_fld(SDPCIE_PMA, PMA_CMU_4A, R_SW_8G_GEN12, 1);
	wr_fld(SDPCIE_PMA, PMA_CMU_4A, R_SW_10G_GEN12, 1);
	wr_fld(SDPCIE_PMA, PMA_CMU_4A, R_SW_8G_GEN34, 0);
	wr_fld(SDPCIE_PMA, PMA_CMU_4A, R_SW_10G_GEN34, 0);
	/* Config application note Table 2.1-3 */
	wr_fld(SDPCIE_PMA, PMA_CMU_48, R_GEN12_SEL_DIV_5_0, 0x3);
	wr_fld(SDPCIE_PMA, PMA_CMU_49, R_GEN34_SEL_DIV_5_0, 0x12);
	/* Config application note Table 2.1-4 */
	wr_fld(SDPCIE_PMA, PMA_CMU_0B, CFG_I_VCO_3_0, 0x8);
	wr_fld(SDPCIE_PMA, PMA_CMU_0B, CFG_ICP_BASE_SEL_3_0, 0xF);
	wr_fld(SDPCIE_PMA, PMA_CMU_0C, CFG_ICP_SEL_2_0, 0x5);
	wr_fld(SDPCIE_PMA, PMA_CMU_0C, CFG_RSEL_2_0, 0x6);
	wr_fld(SDPCIE_PMA, PMA_CMU_4D, CFG_I_VCO_GEN34_3_0, 0x8);
	wr_fld(SDPCIE_PMA, PMA_CMU_4D, CFG_ICP_SEL_GEN34_2_0, 0x3);
	/*erf_wr sdpcie_pma pma_cmu_4d 0x88; #Fix for the above issue assuming that the width is 4 bits */
	wr_fld(SDPCIE_PMA, PMA_CMU_4E, CFG_ICP_BASE_SEL_GEN34_3_0, 0x4);
	wr_fld(SDPCIE_PMA, PMA_CMU_4E, CFG_RSEL_GEN34_2_0, 0x5);
	/* Reset CMU after configuration */
	wr_fld(SDPCIE_PMA, PMA_CMU_44, R_PLL_RSTN, 0);
	wr_fld(SDPCIE_PMA, PMA_CMU_44, R_PLL_RSTN, 1);
	msleep(1000);
	/*Enable check of CMU lock */
	wr_fld(SDPCIE_PMA, PMA_CMU_30, R_PLL_DLOL_EN, 1);
	wr_fld(SDPCIE_PMA, PMA_CMU_42, R_LOL_RESET, 1);
	wr_fld(SDPCIE_PMA, PMA_CMU_42, R_LOL_RESET, 0);
	msleep(100);
	expect_fld(SDPCIE_PMA, PMA_CMU_E0, PLL_LOL_UDL, 0);
	print_reg(SDPCIE_PMA, PMA_CMU_E0);
	/* Config application note Table 2.1-6 */
	wr_reg(SDPCIE_PMA, PMA_CMU_FF, 1);
	wr_fld(SDPCIE_PMA, PMA_LANE_42, CFG_CDR_KF_GEN1_2_0, 1);
	wr_fld(SDPCIE_PMA, PMA_LANE_42, CFG_CDR_KF_GEN2_2_0, 1);
	/* r_cdr_m_gen1_7_0: PCIE Gen1 / SATA I / SAS 1.5G/other rate */
	/*[7:5] : PI bandwidth control, */
	/*[4:0] : 1st CDR digital low pass filter select. */
	wr_fld(SDPCIE_PMA, PMA_LANE_0F, R_CDR_M_GEN1_7_0, 0xA4);
	wr_fld(SDPCIE_PMA, PMA_LANE_10, R_CDR_M_GEN2_7_0, 0xA4);
	wr_fld(SDPCIE_PMA, PMA_LANE_11, R_CDR_M_GEN3_7_0, 0x64);
	wr_fld(SDPCIE_PMA, PMA_LANE_12, R_CDR_M_GEN4_7_0, 0x64);
	wr_fld(SDPCIE_PMA, PMA_LANE_24, CFG_PI_BW_GEN1_3_0, 0xD);
	wr_fld(SDPCIE_PMA, PMA_LANE_24, CFG_PI_BW_GEN2_3_0, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_25, CFG_PI_BW_GEN3_3_0, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_25, CFG_PI_BW_GEN4_3_0, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_26, CFG_ISCAN_EXT_DAC_7_0, 0x82);
	wr_fld(SDPCIE_PMA, PMA_LANE_BB, CFG_ISCAN_EXT_DAC_B4TOB0_GEN2_4_0, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_BC, CFG_ISCAN_EXT_DAC_B4TOB0_GEN3_4_0, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_BD, CFG_ISCAN_EXT_DAC_B4TOB0_GEN4_4_0, 0x9);
	wr_fld(SDPCIE_PMA, PMA_LANE_14, CFG_PI_EXT_DAC_7_0, 0x2);
	wr_fld(SDPCIE_PMA, PMA_LANE_B9, CFG_PI_EXT_DAC_B3TOB0_GEN2_3_0, 0x3);
	wr_fld(SDPCIE_PMA, PMA_LANE_B9, CFG_PI_EXT_DAC_B3TOB0_GEN3_3_0, 0x5);
	wr_fld(SDPCIE_PMA, PMA_LANE_BA, CFG_PI_EXT_DAC_B3TOB0_GEN4_3_0, 0xC);
	wr_fld(SDPCIE_PMA, PMA_LANE_15, CFG_PI_EXT_DAC_15_8, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_16, CFG_PI_EXT_DAC_23_16, 0x20);
	wr_fld(SDPCIE_PMA, PMA_LANE_B2, CFG_PI_EXT_DAC_B17TOB14_GEN2_3_0, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_B2, CFG_PI_EXT_DAC_B17TOB14_GEN3_3_0, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_B3, CFG_PI_EXT_DAC_B17TOB14_GEN4_3_0, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_16, CFG_PI_EXT_DAC_23_16, 0x20);
	wr_fld(SDPCIE_PMA, PMA_LANE_B3, CFG_PI_EXT_DAC_B21_GEN2, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_B3, CFG_PI_EXT_DAC_B21_GEN3, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_B3, CFG_PI_EXT_DAC_B21_GEN4, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_B6, CFG_PI_OFFSET_GEN4_3_0, 0x6);
	wr_fld(SDPCIE_PMA, PMA_LANE_1A, CFG_PI_FLOOP_STEPS_GEN1_1_0, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_A7, CFG_PI_FLOOP_STEPS_GEN2_1_0, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_A7, CFG_PI_FLOOP_STEPS_GEN3_1_0, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_A8, CFG_PI_FLOOP_STEPS_GEN4_1_0, 0x2);
	wr_fld(SDPCIE_PMA, PMA_LANE_B8, CFG_TACC_SEL_GEN4_1_0, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_B4, CFG_RX_SSC_LH_GEN4, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_38, CFG_RXFILT_Z_GEN1_1_0, 0x2);
	wr_fld(SDPCIE_PMA, PMA_LANE_B0, CFG_RXFILT_Z_GEN2_1_0, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_B1, CFG_DIS_2NDORDER_GEN4, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_27, CFG_ISCAN_EXT_DAC_15_8, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_A9, CFG_ISCAN_EXT_DAC_B12TOB8_GEN2_4_0, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_AA, CFG_ISCAN_EXT_DAC_B12TOB8_GEN3_4_0, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_AB, CFG_ISCAN_EXT_DAC_B12TOB8_GEN4_4_0, 0x1f);
	wr_fld(SDPCIE_PMA, PMA_LANE_29, CFG_ISCAN_EXT_DAC_30_24, 0x68);
	wr_fld(SDPCIE_PMA, PMA_LANE_BE, CFG_ISCAN_EXT_DAC_B30_GEN2, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_BE, CFG_ISCAN_EXT_DAC_B30_GEN3, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_BE, CFG_ISCAN_EXT_DAC_B30_GEN4, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_31, CFG_RSTN_DFEDIG_GEN1, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_BE, CFG_RSTN_DFEDIG_GEN2, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_BE, CFG_RSTN_DFEDIG_GEN3, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_3B, CFG_MF_MAX_3_0, 0x5);
	wr_fld(SDPCIE_PMA, PMA_LANE_28, CFG_ISCAN_EXT_DAC_23_16, 0x20);
	/*erf_wr sdpcie_pma pma_lane_29 cfg_iscan_ext_dac_30_24 0x28 */
	wr_fld(SDPCIE_PMA, PMA_LANE_17, CFG_PI_EXT_DAC_30_24, 0x15);
	wr_fld(SDPCIE_PMA, PMA_LANE_36, CFG_PREDRV_SLEWRATE_GEN1_1_0, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_F0, CFG_PREDRV_SLEWRATE_GEN2_1_0, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_37, CFG_IP_PRE_BASE_GEN1_1_0, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_F5, CFG_IP_PRE_BASE_GEN2_1_0, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_F5, CFG_IP_PRE_BASE_GEN3_1_0, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_3A, CFG_MP_MAX_GEN1_3_0, 0x2);
	wr_fld(SDPCIE_PMA, PMA_LANE_F2, CFG_MP_MAX_GEN2_3_0, 0x6);
	wr_fld(SDPCIE_PMA, PMA_LANE_F2, CFG_MP_MAX_GEN3_3_0, 0xE);
	wr_fld(SDPCIE_PMA, PMA_LANE_F3, CFG_MP_MAX_GEN4_3_0, 0xC);
	wr_fld(SDPCIE_PMA, PMA_LANE_0A, CFG_SUM_SETCM_EN_GEN3, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_0A, CFG_SUM_SETCM_EN_GEN4, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_34, CFG_EN_DFEDIG_GEN2, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_34, CFG_EN_DFEDIG_GEN3, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_34, CFG_EN_DFEDIG_GEN4, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_26, CFG_ISCAN_EXT_DAC_7_0, 0x82);
	wr_fld(SDPCIE_PMA, PMA_LANE_3C, CFG_ISCAN_EXT_DAC_B7_GEN2, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_3C, CFG_ISCAN_EXT_DAC_B7_GEN3, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_3C, CFG_ISCAN_EXT_DAC_B7_GEN4, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_08, CFG_CTLE_NEGC, 0x2);
	wr_fld(SDPCIE_PMA, PMA_LANE_44, CFG_CTLE_NEGC_GEN2, 0x2);
	wr_fld(SDPCIE_PMA, PMA_LANE_44, CFG_CTLE_NEGC_GEN3, 0x2);
	wr_fld(SDPCIE_PMA, PMA_LANE_44, CFG_CTLE_NEGC_GEN4, 0x2);
	wr_fld(SDPCIE_PMA, PMA_LANE_09, CFG_IP_RX_LS_SEL_2_0, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_45, CFG_IP_RX_LS_SEL_GEN2, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_45, CFG_IP_RX_LS_SEL_GEN3, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_46, CFG_IP_RX_LS_SEL_GEN4, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_16, CFG_PI_EXT_DAC_23_16, 0x20);
	wr_fld(SDPCIE_PMA, PMA_LANE_47, CFG_PI_EXT_DAC_B23TOB22_GEN2, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_47, CFG_PI_EXT_DAC_B23TOB22_GEN3, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_47, CFG_PI_EXT_DAC_B23TOB22_GEN4, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_07, CFG_RX_REG_BYP, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_4A, CFG_RX_REG_BYP_GEN2, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_4A, CFG_RX_REG_BYP_GEN3, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_4A, CFG_RX_REG_BYP_GEN4, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_0E, CFG_EQC_FORCE_3_0, 0x8);
	wr_fld(SDPCIE_PMA, PMA_LANE_51, CFG_EQC_FORCE_GEN2, 0x8);
	wr_fld(SDPCIE_PMA, PMA_LANE_51, CFG_EQC_FORCE_GEN3, 0x8);
	wr_fld(SDPCIE_PMA, PMA_LANE_55, CFG_EQC_FORCE_GEN4, 0x8);
	wr_fld(SDPCIE_PMA, PMA_LANE_36, CFG_EN_PREDRV_EMPH, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_55, CFG_EN_PREDRV_EMPH_GEN2, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_55, CFG_EN_PREDRV_EMPH_GEN3, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_55, CFG_EN_PREDRV_EMPH_GEN4, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_2F, CFG_VGA_CTRL_3_0, 0x5);
	wr_fld(SDPCIE_PMA, PMA_LANE_56, CFG_VGA_CTRL_GEN2, 0x5);
	wr_fld(SDPCIE_PMA, PMA_LANE_56, CFG_VGA_CTRL_GEN3, 0x5);
	wr_fld(SDPCIE_PMA, PMA_LANE_57, CFG_VGA_CTRL_GEN4, 0x5);
	wr_fld(SDPCIE_PMA, PMA_LANE_3B, CFG_MF_MIN_3_0, 0x2);
	wr_fld(SDPCIE_PMA, PMA_LANE_6E, CFG_MF_MIN_GEN2, 0x2);
	wr_fld(SDPCIE_PMA, PMA_LANE_6E, CFG_MF_MIN_GEN3, 0x2);
	wr_fld(SDPCIE_PMA, PMA_LANE_6F, CFG_MF_MIN_GEN4, 0x2);
	wr_fld(SDPCIE_PMA, PMA_LANE_4A, CFG_RX_SP_CTLE_1_0, 0x3);
	wr_fld(SDPCIE_PMA, PMA_LANE_70, CFG_RX_SP_CTLE_GEN2, 0x3);
	wr_fld(SDPCIE_PMA, PMA_LANE_70, CFG_RX_SP_CTLE_GEN3, 0x3);
	wr_fld(SDPCIE_PMA, PMA_LANE_70, CFG_RX_SP_CTLE_GEN4, 0x3);
	wr_fld(SDPCIE_PMA, PMA_LANE_16, CFG_PI_EXT_DAC_23_16, 0x20);
	wr_fld(SDPCIE_PMA, PMA_LANE_71, CFG_PI_EXT_DAC_B20TOB18_GEN2, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_71, CFG_PI_EXT_DAC_B20TOB18_GEN3, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_72, CFG_PI_EXT_DAC_B20TOB18_GEN4, 0x0);
	/* Amplitude settings of 4 from configuration note caused link */
	/* failure on partner. Setting to 3 later for maximum amplitude */
	wr_fld(SDPCIE_PMA, PMA_LANE_33, CFG_ITX_IPDRIVER_BASE_2_0, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_73, CFG_ITX_IPDRIVER_BASE_GEN2, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_73, CFG_ITX_IPDRIVER_BASE_GEN3, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_AE, CFG_ITX_IPDRIVER_BASE_GEN4, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_2F, CFG_VGA_CP_2_0, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_AE, CFG_VGA_CAP_GEN2, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_AF, CFG_VGA_CAP_GEN3, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_AF, CFG_VGA_CAP_GEN4, 0x4);
	wr_fld(SDPCIE_PMA, PMA_LANE_03, CFG_TAP_ADV_4_0, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_F7, CFG_TAP_ADV_GEN2, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_F8, CFG_TAP_ADV_GEN3, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_F9, CFG_TAP_ADV_GEN4, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_04, CFG_TAP_DLY_4_0, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_FA, CFG_TAP_DLY_GEN2, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_FB, CFG_TAP_DLY_GEN3, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_FC, CFG_TAP_DLY_GEN4, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_0B, CFG_EQ_RES_3_0, 0x3);
	wr_fld(SDPCIE_PMA, PMA_LANE_FD, CFG_EQ_RES_GEN2, 0x3);
	wr_fld(SDPCIE_PMA, PMA_LANE_FD, CFG_EQ_RES_GEN3, 0x3);
	wr_fld(SDPCIE_PMA, PMA_LANE_FE, CFG_EQ_RES_GEN4, 0x3);
	/* Config application note Table 2.1-7 */
	wr_fld(SDPCIE_PMA, PMA_LANE_40, CFG_LANE_RESERVE_7_0, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_41, CFG_LANE_RESERVE_15_8, 0xE1);
	wr_fld(SDPCIE_PMA, PMA_LANE_2A, CFG_ISCAN_EXT_QRT_1_0, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_18, CFG_PI_EXT_QRT_1_0, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_05, CFG_TAP_DLY2_3_0, 0xA);
	/* ##  TX EQ settings for long PCIe connections - not from config app note! */
	wr_reg(SDPCIE_PMA, PMA_CMU_FF, 1);
	wr_fld(SDPCIE_PMA, PMA_LANE_02, CFG_EN_ADV, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_02, CFG_EN_MAIN, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_02, CFG_EN_DLY, 0x0);
	wr_fld(SDPCIE_PMA, PMA_LANE_02, CFG_EN_DLY2, 0x0);
	wr_fld(SDPCIE_PHY, PHY_LINK_60, R_TAP_ADV_ADJ_EN, 0x1);
	wr_fld(SDPCIE_PHY, PHY_LINK_60, R_TAP_ADV_ADJ_OFFSET, 0x6);
	wr_fld(SDPCIE_PMA, PMA_LANE_03, CFG_TAP_ADV_4_0, 0x6);
	wr_fld(SDPCIE_PMA, PMA_LANE_F7, CFG_TAP_ADV_GEN2, 0x6);
	wr_fld(SDPCIE_PMA, PMA_LANE_F8, CFG_TAP_ADV_GEN3, 0x6);
	wr_fld(SDPCIE_PMA, PMA_LANE_F9, CFG_TAP_ADV_GEN4, 0x6);
	wr_fld(SDPCIE_PHY, PHY_LINK_61, R_TAP_MAIN, 0x1);
	wr_fld(SDPCIE_PHY, PHY_LINK_60, R_TAP_DLY_ADJ_EN, 0x1);
	wr_fld(SDPCIE_PMA, PMA_LANE_04, CFG_TAP_DLY_4_0, 0xE);
	wr_fld(SDPCIE_PMA, PMA_LANE_FA, CFG_TAP_DLY_GEN2, 0xE);
	wr_fld(SDPCIE_PMA, PMA_LANE_FB, CFG_TAP_DLY_GEN3, 0xE);
	wr_fld(SDPCIE_PMA, PMA_LANE_FC, CFG_TAP_DLY_GEN4, 0xE);
	wr_fld(SDPCIE_PMA, PMA_LANE_05, CFG_TAP_DLY2_3_0, 0x0);
	wr_fld(SDPCIE_PHY, PHY_LINK_04, R_EN_PRE_EMPH_G1, 0x1);
	wr_fld(SDPCIE_PHY, PHY_LINK_04, R_EN_PRE_EMPH_G2, 0x1);
	wr_fld(SDPCIE_PHY, PHY_LINK_05, R_EN_PRE_EMPH_G3, 0x1);
	wr_fld(SDPCIE_PHY, PHY_LINK_05, R_EN_PRE_EMPH_G4, 0x1);
	/* Setting maximum amplitude */
	/* Amplitude settings of 4 from configuration note caused link */
	/* failure on partner. Setting to 3 for maximum amplitude */
	/* Must report issue to GUC */
	/* From datasheet: */
	/*   8-bit for TX amplitude adjustment {cfg_itx_ipdriver_base[1:0],cfg_ibias_tune_reserve[5:0]} */
	/*   from 0.4Vpp to 1.2Vpp. 1LSB could increase/decrease 3.125mV. */
	/*   cfg_itx_ipdriver_base[2] is reserved. */
	wr_fld(SDPCIE_PMA, PMA_LANE_33, CFG_ITX_IPDRIVER_BASE_2_0, 0x3);
	wr_fld(SDPCIE_PMA, PMA_LANE_73, CFG_ITX_IPDRIVER_BASE_GEN2, 0x3);
	wr_fld(SDPCIE_PMA, PMA_LANE_73, CFG_ITX_IPDRIVER_BASE_GEN3, 0x3);
	wr_fld(SDPCIE_PMA, PMA_LANE_AE, CFG_ITX_IPDRIVER_BASE_GEN4, 0x3);
	wr_fld(SDPCIE_PMA, PMA_LANE_52, CFG_IBIAS_TUNE_RESERVE_5_0, 0x3F);
	/* ibias_tune registers not present for gen2-4 modes */
	/* # Settings for RX DFE - Move to end? */
	/* erf_wr -u sdpcie_pma pma_cmu_ff 1; # Switch to pma_lane registers */
	/* erf_wr -u SDPCIE_PMA pma_lane_23 cfg_en_dfedig      0x1 */
	/* erf_wr -u SDPCIE_PMA pma_lane_34 cfg_en_dfedig_gen2 0x1 */
	/* erf_wr -u SDPCIE_PMA pma_lane_34 cfg_en_dfedig_gen3 0x1 */
	/* erf_wr -u SDPCIE_PMA pma_lane_34 cfg_en_dfedig_gen4 0x1 */
	/* erf_wr -u SDPCIE_PMA pma_lane_1b cfg_hold_dfe       0x0 */
	/* erf_wr -u SDPCIE_PMA pma_lane_23 cfg_dfeck_en       0x1 */
	/* erf_wr -u SDPCIE_PMA pma_lane_23 cfg_dfe_pd         0x0 */
	/* erf_wr -u SDPCIE_PMA pma_lane_22 cfg_dfetap_en_5_1  0x1f */
	/* erf_wr -u SDPCIE_PMA pma_lane_23 cfg_erramp_pd      0x0 */
	/* erf_wr -u SDPCIE_PMA pma_lane_1a cfg_pi_dfe_en      0x1 */
	/* erf_wr -u SDPCIE_PMA pma_lane_30 cfg_summer_en      0x1 */
	/* erf_wr -u SDPCIE_PMA pma_lane_31 cfg_rstn_dfedig_gen1    0x1 */
	/* erf_wr -u SDPCIE_PMA pma_lane_be cfg_rstn_dfedig_gen2    0x1 */
	/* erf_wr -u SDPCIE_PMA pma_lane_be cfg_rstn_dfedig_gen3    0x1 */
	/* erf_wr -u SDPCIE_PMA pma_lane_be cfg_rstn_dfedig_gen4    0x1 */
	/* Reset oscal after configuration */
	wr_reg(SDPCIE_PMA, PMA_CMU_FF, 1);
	wr_fld(SDPCIE_PMA, PMA_LANE_0B, CFG_RESETB_OSCAL_AFE, 0);
	wr_fld(SDPCIE_PMA, PMA_LANE_0B, CFG_RESETB_OSCAL_AFE, 1);
	/* Reset rx after configuration */
	wr_fld(SDPCIE_PMA, PMA_LANE_83, R_CDR_RSTN, 0);
	wr_fld(SDPCIE_PMA, PMA_LANE_83, R_CDR_RSTN, 1);
	/* Enable PCIe controller */
	printascii("Enable PCIe controller\n");
	/* Setup PCIe controller - script from Ioannis */
	/* Set PCIe controller to endpoint mode */
	wr_fld(CPU, PCIERST_CFG, POWERONRST_VAL, 0);
	wr_fld(CPU, PCIERST_CFG, POWERONRST_FORCE, 1);
	wr_fld(CPU, PCIE_SYS_CFG, PCIE_RC_EP_MODE, 0);
	expect_fld(CPU, PCIE_SYS_CFG, PCIE_RC_EP_MODE, 0);
	expect_fld(CPU, PCIERST_CFG, POWERONRST_FORCE, 1);
	wr_fld(CPU, PCIERST_CFG, POWERONRST_FORCE, 0);
	expect_fld(CPU, PCIERST_CFG, POWERONRST_FORCE, 0);
	/* Setting speed to PCIe Gen1 only - remove if all speeds  should be supported */
	wr_fld(PCIE_DM_EP, PF0_PCIE_CAP_LINK_CAPABILITIES_REG, LINK_CAPABILITIES_REG_PCIE_CAP_MAX_LINK_SPEED, 0x1);
	/* Disable link initialization and training - This step was not done in simulation. Instead the VIP initialization was invoked after the PCIe IP was configured. */
	wr_fld(CPU, PCIE_CFG, LTSSM_DIS, 1);
	/* Configure different subsystem device ID for the 2 PCIe functions */
	wr_fld(PCIE_DM_EP, PF0_TYPE0_HDR_SUBSYSTEM_ID_SUBSYSTEM_VENDOR_ID_REG, SUBSYS_DEV_ID, 0);
	wr_fld(PCIE_DM_EP, PF1_TYPE0_HDR_SUBSYSTEM_ID_SUBSYSTEM_VENDOR_ID_REG, SUBSYS_DEV_ID, 1);
	/* Modify BAR masks and mapping - Optional, not necessary for bringup */
	/*..... */
	/* Enable link initialization and training - This step was not done in simulation. Instead the VIP initialization was invoked after the PCIe IP was configured. */
	wr_fld(CPU, PCIE_CFG, LTSSM_DIS, 0);
	msleep(2000);
	printascii("Check PCIE CMU for lol\n");
	wr_reg(SDPCIE_PMA, PMA_CMU_FF, 0);
	expect_fld(SDPCIE_PMA, PMA_CMU_E0, PLL_LOL_UDL, 0);
	print_reg(SDPCIE_PMA, PMA_CMU_E0);
	printascii("Checking PCIe RX lol\n");
	wr_reg(SDPCIE_PMA, PMA_CMU_FF, 1);
	wr_fld(SDPCIE_PMA, PMA_LANE_7C, R_DLOL_EN, 1);
	/*erf_wr sdpcie_pma pma_lane_82 r_lol_reset 1 */
	wr_fld(SDPCIE_PMA, PMA_LANE_82, R_LOL_RESET, 0);
	wr_fld(SDPCIE_PMA, PMA_LANE_84, R_LOL_CLR, 1);
	wr_fld(SDPCIE_PMA, PMA_LANE_84, R_LOL_CLR, 0);
	msleep(1000);
	print_reg(SDPCIE_PMA, PMA_LANE_DF);
	msleep(2000);
	printascii("Checking PCIs link status\n");
	print_reg(CPU, PCIE_STAT);

	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(
	pcie,	3,	0,	do_pcie,
	"init pcie",
	"[-q] [write-delay-ms]"
);
