// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (C) 2022 Microchip Technology Inc. and its subsidiaries.
 */

#include <common.h>
#include <asm/io.h>
#include <linux/delay.h>
#include <asm/global_data.h>
#include <env.h>

#include <asm/arch/soc.h>
#include <asm/arch/lan969x_targets_a0.h>
#include <asm/arch/lan969x_regs_a0.h>

DECLARE_GLOBAL_DATA_PTR;

enum {
	BOARD_TYPE_SUNRISE,
	BOARD_TYPE_EV23X71A = 100, /* PCB8398 */
	BOARD_TYPE_PCB10001 = 200, /* SVB */
	BOARD_TYPE_EV09P11A = 300,
	BOARD_TYPE_EV89P81A = 400, /* UNG8422 */
};

/* The EV09P11A runs from SRAM only, without DDR */
bool lan969x_board_has_ddr(void)
{
	return gd->board_type != BOARD_TYPE_EV09P11A;
}

static void do_board_detect(void)
{
	u32 val;

	/* CPU_BUILDID != 0 on FPGA */
	if (in_le32(CPU_BUILDID(LAN969X_CPU_BASE)) != 0) {
		/* Sunrise FPGA board */
		gd->board_type = BOARD_TYPE_SUNRISE;
		return;
	}

	/* Probe TFA for board type */
	gd->board_type = tfa_get_board_number();

	/* If SVB, just take that for face value */
	if (gd->board_type == BOARD_TYPE_PCB10001)
		return;

#ifdef CONFIG_TARGET_LAN969X_SRAM
	gd->board_type = BOARD_TYPE_EV09P11A;
	return;
#endif

	/* As there are 2 EVB boards, it is required to distinguish between
	 * them. The logi is as following:
	 * set GPIO 62 as input and read the value of the GPIO:
	 * - if read a 0 it means that is BOARD_TYPE_EV23X71A
	 * - if read a 1 it means that is BOARD_TYPE_EV89P81A
	 */
	val = in_le32(GCB_GPIO_ALT1(LAN969X_GCB_BASE, 0));
	val &= ~BIT(62 - 32);
	out_le32(GCB_GPIO_ALT1(LAN969X_GCB_BASE, 0), val);

	val = in_le32(GCB_GPIO_ALT1(LAN969X_GCB_BASE, 1));
	val &= ~BIT(62 - 32);
	out_le32(GCB_GPIO_ALT1(LAN969X_GCB_BASE, 1), val);

	val = in_le32(GCB_GPIO_ALT1(LAN969X_GCB_BASE, 2));
	val &= ~BIT(62 - 32);
	out_le32(GCB_GPIO_ALT1(LAN969X_GCB_BASE, 2), val);

	val = in_le32(GCB_GPIO_OE1(LAN969X_GCB_BASE));
	val &= ~BIT(62 - 32);
	out_le32(GCB_GPIO_OE1(LAN969X_GCB_BASE), val);

	val = in_le32(GCB_GPIO_IN1(LAN969X_GCB_BASE));
	val &= BIT(62 - 32);

	if (val != 0)
	    gd->board_type = BOARD_TYPE_EV89P81A;
	else
	    gd->board_type = BOARD_TYPE_EV23X71A;

	return;
}

#if defined(CONFIG_MULTI_DTB_FIT)
int board_fit_config_name_match(const char *name)
{
	if (gd->board_type == 0)
		do_board_detect();

	if (gd->board_type == BOARD_TYPE_SUNRISE &&
	    strcmp(name, "lan969x_sr") == 0)
		return 0;

	if (gd->board_type == BOARD_TYPE_EV23X71A &&
	    strcmp(name, "lan969x_ev23x71a") == 0)
		return 0;

	if (gd->board_type == BOARD_TYPE_EV89P81A &&
	    strcmp(name, "lan969x_ev89p81a") == 0)
		return 0;

	if (gd->board_type == BOARD_TYPE_EV09P11A &&
	    strcmp(name, "lan969x_ev09p11a") == 0)
		return 0;

	if (gd->board_type == BOARD_TYPE_PCB10001 &&
	    strcmp(name, "lan969x_pcb10001") == 0)
		return 0;

	return -1;
}
#endif

#if defined(CONFIG_DTB_RESELECT)
int embedded_dtb_select(void)
{
	do_board_detect();
	fdtdec_setup();

	return 0;
}
#endif

static void lan969x_ev23x71a_phy_reset(void)
{
	u32 val;

	/* Release the reset of the PHYs, for the lan8814 PHYs.
	 * For the lan8840 PHY, it gets out of reset when chip gets out
	 * of reset
	 */
	val = in_le32(GCB_GPIO_ALT1(LAN969X_GCB_BASE, 0));
	val &= ~BIT(62 - 32);
	out_le32(GCB_GPIO_ALT1(LAN969X_GCB_BASE, 0), val);

	val = in_le32(GCB_GPIO_ALT1(LAN969X_GCB_BASE, 1));
	val &= ~BIT(62 - 32);
	out_le32(GCB_GPIO_ALT1(LAN969X_GCB_BASE, 1), val);

	val = in_le32(GCB_GPIO_ALT1(LAN969X_GCB_BASE, 2));
	val &= ~BIT(62 - 32);
	out_le32(GCB_GPIO_ALT1(LAN969X_GCB_BASE, 2), val);

	val = in_le32(GCB_GPIO_OE1(LAN969X_GCB_BASE));
	val |= BIT(62 - 32);
	out_le32(GCB_GPIO_OE1(LAN969X_GCB_BASE), val);

	val = in_le32(GCB_GPIO_OUT_SET1(LAN969X_GCB_BASE));
	val |= BIT(62 - 32);
	out_le32(GCB_GPIO_OUT_SET1(LAN969X_GCB_BASE), val);
}

#define rmw_le32(a, m, v)				\
{							\
	u32 val;					\
	val = in_le32(a);				\
	val &= ~(m);					\
	val |= (v);					\
	out_le32(a, val);				\
}

static void lan969x_ev09p11a_board_init(void)
{
	int poll_cnt = 0;
	u32 val;

	/* First we need to enable the DDR PLL */
	rmw_le32(CHIP_TOP_DDR_PLL_CFG(LAN969X_CHIP_TOP_BASE),
		 CHIP_TOP_DDR_PLL_CFG_ENA_CFG_M,
		 CHIP_TOP_DDR_PLL_CFG_ENA_CFG(0));
	rmw_le32(CHIP_TOP_DDR_PLL_FREQ_CFG(LAN969X_CHIP_TOP_BASE),
		 CHIP_TOP_DDR_PLL_FREQ_CFG_BYPASS_ENA_M,
		 CHIP_TOP_DDR_PLL_FREQ_CFG_BYPASS_ENA(1));
	rmw_le32(CHIP_TOP_DDR_PLL_CFG(LAN969X_CHIP_TOP_BASE),
		 CHIP_TOP_DDR_PLL_CFG_DIVQ_M | CHIP_TOP_DDR_PLL_CFG_DIVR_M,
		 CHIP_TOP_DDR_PLL_CFG_DIVQ(6) | CHIP_TOP_DDR_PLL_CFG_DIVR(6));

	rmw_le32(CHIP_TOP_DDR_PLL_FREQ_CFG(LAN969X_CHIP_TOP_BASE),
		 CHIP_TOP_DDR_PLL_FREQ_CFG_DIVFI_M | CHIP_TOP_DDR_PLL_FREQ_CFG_DIVFF_M,
		 CHIP_TOP_DDR_PLL_FREQ_CFG_DIVFI(52) | CHIP_TOP_DDR_PLL_FREQ_CFG_DIVFF(12750684));
	rmw_le32(CHIP_TOP_DDR_PLL_CFG(LAN969X_CHIP_TOP_BASE),
		 CHIP_TOP_DDR_PLL_CFG_ENA_CFG_M,
		 CHIP_TOP_DDR_PLL_CFG_ENA_CFG(1));
	rmw_le32(CHIP_TOP_DDR_PLL_FREQ_CFG(LAN969X_CHIP_TOP_BASE),
		 CHIP_TOP_DDR_PLL_FREQ_CFG_BYPASS_ENA_M,
		 CHIP_TOP_DDR_PLL_FREQ_CFG_BYPASS_ENA(0));

	while (true) {
		udelay(10);
		val = in_le32(CHIP_TOP_DDR_PLL_CFG(LAN969X_CHIP_TOP_BASE));
		if (CHIP_TOP_DDR_PLL_CFG_LOCK_STAT_X(val))
			break;

		poll_cnt++;
		if (poll_cnt > 100) {
			printf("DDR PLL could not get into lock");
			break;
		}
	}

	/* To get the output from the DDR PLL we need to set GPIO 10 in
	 * alternate mode 3
	 */
	val = in_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 0));
	val |= BIT(10);
	out_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 0), val);

	val = in_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 1));
	val |= BIT(10);
	out_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 1), val);

	val = in_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 2));
	val &= ~BIT(10);
	out_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 2), val);

	/* On top of this set GPIO 9 as input, in this way the MDIO bus 0 is
	 * disabled
	 */
	val = in_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 0));
	val &= ~BIT(9);
	out_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 0), val);

	val = in_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 1));
	val &= ~BIT(9);
	out_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 1), val);

	val = in_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 2));
	val &= ~BIT(9);
	out_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 2), val);

	val = in_le32(GCB_GPIO_OE(LAN969X_GCB_BASE));
	val &= ~BIT(9);
	out_le32(GCB_GPIO_OE(LAN969X_GCB_BASE), val);
}

static void lan969x_ev09p11a_phy_reset(void)
{
	u32 val;

	/* Release the reset of the PHYs, for the lan8870 PHYs.
	 * For the lan8840 PHY, it gets out of reset when chip gets out
	 * of reset
	 */
	val = in_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 0));
	val &= ~BIT(1);
	out_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 0), val);

	val = in_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 1));
	val &= ~BIT(1);
	out_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 1), val);

	val = in_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 2));
	val &= ~BIT(1);
	out_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 2), val);

	val = in_le32(GCB_GPIO_OE(LAN969X_GCB_BASE));
	val |= BIT(1);
	out_le32(GCB_GPIO_OE(LAN969X_GCB_BASE), val);

	val = in_le32(GCB_GPIO_OUT_SET(LAN969X_GCB_BASE));
	val |= BIT(1);
	out_le32(GCB_GPIO_OUT_SET(LAN969X_GCB_BASE), val);
}

/* The boards' PHYs out of reset, at board_init and again at switch start */
static void lan969x_phy_reset_release(void)
{
	if (gd->board_type == BOARD_TYPE_EV23X71A)
		lan969x_ev23x71a_phy_reset();

	if (gd->board_type == BOARD_TYPE_EV09P11A)
		lan969x_ev09p11a_phy_reset();
}

int board_init(void)
{
	if (gd->board_type == BOARD_TYPE_EV09P11A)
		lan969x_ev09p11a_board_init();

	lan969x_phy_reset_release();

	return 0;
}

/*
 * The switch driver's hook at switch start, before it configures any port:
 * the PHYs the ports reach, out of reset.
 */
void sparx5_board_switch_init(void)
{
	lan969x_phy_reset_release();
}

int board_late_init(void)
{
	lan969x_otp_init();

	switch (tfa_get_boot_source()) {
	case BOOT_SOURCE_EMMC:
		env_set("boot_source", "mmc");
		break;
	case BOOT_SOURCE_QSPI:
		env_set("boot_source", "nor");
		break;
	case BOOT_SOURCE_SDMMC:
		env_set("boot_source", "sd");
		break;
	default:
		env_set("boot_source", "");
	}

	if (!env_get("pcb")) {
		if (gd->board_type == BOARD_TYPE_EV23X71A)
			env_set("pcb", "lan9698_ev23x71a_0_at_lan969x");
		if (gd->board_type == BOARD_TYPE_EV89P81A)
			env_set("pcb", "lan9698_ev89p81a_0_at_lan969x");
		if (gd->board_type == BOARD_TYPE_SUNRISE)
			env_set("pcb", "lan9664_sunrise_0_at_lan969x");
		if (gd->board_type == BOARD_TYPE_PCB10001)
			env_set("pcb", "lan9668_pcb10001_0_at_lan969x");
		if (gd->board_type == BOARD_TYPE_EV09P11A)
			env_set("pcb", "lan9692_ev09p11a_0_at_lan969x");
	}

	if (!env_get("mac_count")) {
		char text[20];
		if (lan969x_otp_get_mac_count(text))
			env_set("mac_count", text);
	}

	if (!env_get("ethaddr")) {
		u8 mac[6];

		if (lan969x_otp_get_mac(mac)) {
			u8 ethaddr[10];
			u8 count = 0;
			u8 i;

			if (gd->board_type == BOARD_TYPE_EV23X71A)
				count = 30;

			if (gd->board_type == BOARD_TYPE_EV89P81A)
				count = 11;

			if (gd->board_type == BOARD_TYPE_EV09P11A)
				count = 11;

			for (i = 0; i < count; ++i) {
				mac[5] = i + 1;

				memset(ethaddr, 0, 10);
				if (i == 0)
					memcpy(ethaddr, "ethaddr", 7);
				else
					sprintf(ethaddr, "eth%daddr", i);

				eth_env_set_enetaddr(ethaddr, mac);
			}
		}
	}

	return 0;
}

