// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Microchip's Sparx5 reference boards: the pcb134, the pcb135 and the EDS-X
 * evaluation system, told apart at boot so that one image serves all three.
 * What every Sparx5 board needs is in arch/arm/mach-sparx5/.
 *
 * Copyright (c) 2018 Microsemi Corporation
 */

#include <common.h>
#include <env.h>
#include <fdtdec.h>
#include <asm/global_data.h>
#include <asm/io.h>
#include <linux/delay.h>
#include <asm/arch/sparx5.h>

#include <sparx5_regs.h>

#include "mscc_sparx5_regs_devcpu_gcb.h"

DECLARE_GLOBAL_DATA_PTR;

enum {
	BOARD_TYPE_PCB134 = 134,
	BOARD_TYPE_PCB135,
	BOARD_TYPE_PCB135_REV3,
	BOARD_TYPE_EDSX,
};

#if defined(CONFIG_DTB_RESELECT)
static int _probe_gpio(uintptr_t gpio_cfg, uintptr_t gpio_in, u32 mask)
{
	u32 val;

	/* Enable pull-down */
	clrsetbits_le32(gpio_cfg,
			HSIO_WRAP_GPIO_CFG_G_PU(1),
			HSIO_WRAP_GPIO_CFG_G_PD(1));

	/* Settle delay */
	mdelay(1);

	val = readl(gpio_in);

	/* Reset to default - pull-up */
	clrsetbits_le32(gpio_cfg,
			HSIO_WRAP_GPIO_CFG_G_PD(1),
			HSIO_WRAP_GPIO_CFG_G_PU(1));

	return !!(val & mask);
}

static int probe_gpio(unsigned int gpio)
{
	assert(gpio < 64);
	if (gpio < 32)
		return _probe_gpio(HSIO_WRAP_GPIO_CFG(SPARX5_HSIO_WRAP_BASE, gpio),
				   GCB_GPIO_IN(SPARX5_GCB_BASE),
				   BIT(gpio));
	if (gpio < 64)
		return _probe_gpio(HSIO_WRAP_GPIO_CFG(SPARX5_HSIO_WRAP_BASE, gpio),
				   GCB_GPIO_IN1(SPARX5_GCB_BASE),
				   BIT(gpio - 32u));
	return 0;
}

static int board_miim_read(int addr, int reg)
{
	u32 val;
	int ret;

	writel(MSCC_M_DEVCPU_GCB_MII_CMD_MIIM_CMD_VLD |
	       MSCC_F_DEVCPU_GCB_MII_CMD_MIIM_CMD_PHYAD(addr) |
	       MSCC_F_DEVCPU_GCB_MII_CMD_MIIM_CMD_REGAD(reg) |
	       MSCC_F_DEVCPU_GCB_MII_CMD_MIIM_CMD_OPR_FIELD(2),
	       MSCC_DEVCPU_GCB_MII_CMD(0));

	udelay(100);

	val = readl(MSCC_DEVCPU_GCB_MII_DATA(0));
	if (val & MSCC_M_DEVCPU_GCB_MII_DATA_MIIM_DATA_SUCCESS) {
		ret = -EIO;
		goto out;
	}

	ret = val & 0xFFFF;
 out:
	return ret;
}

static void do_board_detect(void)
{
	int phyid;

	/*
	 * GPIO6 is held high on both reference boards and left undriven on the
	 * EDS-X, where the pull-down brings it low. Probed first, as the
	 * EDS-X's GPIO20 reads like a pcb135's.
	 *
	 * GPIO20 has extern pull-down, so will still be high.
	 */
	if (!probe_gpio(6)) {
		gd->board_type = BOARD_TYPE_EDSX;
	} else if (probe_gpio(20)) {
		gd->board_type = BOARD_TYPE_PCB134;
	} else {
		gd->board_type = BOARD_TYPE_PCB135;

		/* Determin the PCB revision. If the PHY at address 2 on the
		 * MDIO bus 0 is a lan8814 then it is revision 5 or 6. If the
		 * PHY is a VTSS then it is one of the previous revisions.
		 * We need to determin the revision because we need to know if
		 * we need or not to pull GPIO16 of sparx5. Because we need to
		 * release the coma mode for the lan8814 PHYs. We can't always
		 * do that regarding of the board because on the older revisions
		 * of board the GPIO 16 is used for the SPI chip select. Meaning
		 * that if pull high the GPIO16 then we lose access to the NOR
		 * flash on those revisions. So the fix here is to look what PHY
		 * it is on the board and based on pull high or not GPIO16.
		 */
		phyid = board_miim_read(0, 2);
		if (phyid == 0x7) {
			gd->board_type = BOARD_TYPE_PCB135_REV3;
		}
	}
}
#endif

#if defined(CONFIG_MULTI_DTB_FIT)
/*
 * The reference boards' devicetrees come in an _emmc and a _nand variant, and
 * an image carries one of them for each board. Match the board part of the
 * name and let the image's own OF_LIST settle the variant: the RAM image has
 * no SDHCI driver yet carries the _emmc devicetrees, so deriving the suffix
 * from CONFIG_MMC_SDHCI matched nothing there and fell back to the first.
 */
static bool sparx5_fit_name_is(const char *name, const char *board)
{
	size_t len = strlen(board);

	return !strncmp(name, board, len) &&
	       (!strcmp(name + len, "_emmc") || !strcmp(name + len, "_nand"));
}

int board_fit_config_name_match(const char *name)
{
	if (gd->board_type == BOARD_TYPE_PCB134 &&
	    sparx5_fit_name_is(name, "sparx5_pcb134"))
		return 0;

	if ((gd->board_type == BOARD_TYPE_PCB135 ||
	     gd->board_type == BOARD_TYPE_PCB135_REV3) &&
	    sparx5_fit_name_is(name, "sparx5_pcb135"))
		return 0;

	/* One devicetree, with both NOR and eMMC, serves every image */
	if (gd->board_type == BOARD_TYPE_EDSX &&
	    strcmp(name, "sparx5_edsx") == 0)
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

/*
 * The reference boards' PHY resets and serial GPIO setup. Run from board_init
 * and again when the switch starts, before its ports are configured.
 */
void sparx5_board_switch_init(void)
{
	int i;

	switch (gd->board_type) {
	case BOARD_TYPE_EDSX:
		/* Its LAN8044 PHYs and SFP cages need nothing here */
		break;
	case BOARD_TYPE_PCB135:
		// Reset the PHYs, then hold GPIO16 low to release coma mode
		writel(0x93000, MSCC_DEVCPU_GCB_GPIO_OE);
		writel(0x80000, MSCC_DEVCPU_GCB_GPIO_OUT_CLR);
		mdelay(10);
		writel(0x80000, MSCC_DEVCPU_GCB_GPIO_OUT_SET);
		mdelay(100);
		break;
	case BOARD_TYPE_PCB135_REV3:
		// Take pcb135 out of reset
		writel(0x83000, MSCC_DEVCPU_GCB_GPIO_OE);
		writel(0x83000, MSCC_DEVCPU_GCB_GPIO_OE);
		writel(0x80000, MSCC_DEVCPU_GCB_GPIO_OUT_CLR);
		writel(0x80000, MSCC_DEVCPU_GCB_GPIO_OUT_SET);
		break;
	case BOARD_TYPE_PCB134:
		writel(0x00060051, MSCC_DEVCPU_GCB_SIO_CFG(2));
		writel(0x00001410, MSCC_DEVCPU_GCB_SIO_CLOCK(2));
		writel(0xfffff000, MSCC_DEVCPU_GCB_SIO_PORT_ENA(2));
		writel(0x00000fff, MSCC_DEVCPU_GCB_SIO_INTR_POL(2, 0));
		writel(0xffffffff, MSCC_DEVCPU_GCB_SIO_INTR_POL(2, 1));
		writel(0x00000fff, MSCC_DEVCPU_GCB_SIO_INTR_POL(2, 2));
		writel(0xffffffff, MSCC_DEVCPU_GCB_SIO_INTR_POL(2, 3));
		for (i = 12; i < 32; i++)
			writel(0x00049000, MSCC_DEVCPU_GCB_SIO_PORT_CFG(2, i));

		break;
	}
}

int board_init(void)
{
	debug("Board init\n");

	sparx5_board_switch_init();

	return 0;
}

int board_late_init(void)
{
#if defined(CONFIG_MMC_SDHCI)
#define PCB_SUFFIX "_emmc"
#else
#define PCB_SUFFIX ""
#endif
	if (env_get("pcb"))
		return 0;	/* Overridden, it seems */
	switch (gd->board_type) {
	case BOARD_TYPE_PCB134:
		env_set("pcb", "pcb134" PCB_SUFFIX);
		break;
	case BOARD_TYPE_PCB135:
		env_set("pcb", "pcb135" PCB_SUFFIX);
		break;
	case BOARD_TYPE_PCB135_REV3:
		env_set("pcb", "pcb135_rev3" PCB_SUFFIX);
		break;
	case BOARD_TYPE_EDSX:
		/*
		 * The board's PCB number, and the FIT configuration name the
		 * Linux images carry for it, which ramboot selects with ${pcb}.
		 */
		env_set("pcb", "pcb8415");
		break;
	default:
		env_set("pcb", "unknown");
	}
	return 0;
#undef PCB_SUFFIX
}
