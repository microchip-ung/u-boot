// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2018 Microsemi Corporation
 */

#include <common.h>
#include <miiphy.h>
#include <asm/armv8/mmu.h>
#include <asm/io.h>
#include <linux/sizes.h>
#include <led.h>
#include <debug_uart.h>
#include <spi.h>
#include <asm/sections.h>

#include "mscc_fa_regs_devcpu_gcb.h"
#include "mscc_fa_regs_cpu.h"

#include "fa_helpers.h"

DECLARE_GLOBAL_DATA_PTR;

enum {
	BOARD_TYPE_PCB125 = 0xAABBEE00,
	BOARD_TYPE_PCB134,
	BOARD_TYPE_PCB135,
};

static struct mm_region fa_mem_map[] = {
	{
		.virt = VIRT_SDRAM_1,
		.phys = PHYS_SDRAM_1,
		.size = PHYS_SDRAM_1_SIZE,
		.attrs = PTE_BLOCK_MEMTYPE(MT_NORMAL) |
			 PTE_BLOCK_INNER_SHARE
	}, {
		.virt = PHYS_SPI,
		.phys = PHYS_SPI,
		.size = 1UL * SZ_1G,
		.attrs = PTE_BLOCK_MEMTYPE(MT_NORMAL) |
			 PTE_BLOCK_INNER_SHARE
	}, {
		.virt = PHYS_DEVICE_REG,
		.phys = PHYS_DEVICE_REG,
		.size = SZ_1G,
		.attrs = PTE_BLOCK_MEMTYPE(MT_DEVICE_NGNRNE) |
			 PTE_BLOCK_NON_SHARE |
			 PTE_BLOCK_PXN | PTE_BLOCK_UXN
	}, {
		/* List terminator */
		0,
	}
};

struct mm_region *mem_map = fa_mem_map;

void reset_cpu(ulong ignore)
{
	writel(MSCC_M_DEVCPU_GCB_SOFT_RST_SOFT_CHIP_RST, MSCC_DEVCPU_GCB_SOFT_RST);
}

int board_phy_config(struct phy_device *phydev)
{
	gd->board_type = BOARD_TYPE_PCB134; /* XXX */
	if (gd->board_type == BOARD_TYPE_PCB134 ||
	    gd->board_type == BOARD_TYPE_PCB135) {
		debug("board_phy_config: phy_write(SGMII/CAT5)\n");
		/* reg 23 - PHY Control Register #1 */
		/* Setup skew and RX idle clock, datasheet table 36. */
		/* 15:12 - AC/Media Interface Mode Select:
		 * SGMII CAT5:
		 * Modified Clause 37 auto-negotiation disabled,
		 * 625MHz SCLK Clock Disabled
		 */
		phy_write(phydev, 0, 23, 0xba20); /* Set SGMII mode */
		phy_write(phydev, 0,  0, 0x9040); /* Reset */
		phy_write(phydev, 0,  4, 0x0de1); /* Setup ANEG */
		phy_write(phydev, 0,  9, 0x0200); /* Setup ANEG */
		phy_write(phydev, 0,  0, 0x1240); /* Restart ANEG */
	}

	return 0;
}

static inline void mscc_gpio_set_alternate_0(int gpio, int mode)
{
	u32 mask = BIT(gpio);
	u32 val0, val1;

	val0 = readl(MSCC_DEVCPU_GCB_GPIO_ALT(0));
	val1 = readl(MSCC_DEVCPU_GCB_GPIO_ALT(1));
	if (mode == 1) {
		val0 |= mask;
		val1 &= ~mask;
	} else if (mode == 2) {
		val0 &= ~mask;
		val1 |= mask;
	} else if (mode == 3) {
		val0 |= mask;
		val1 |= mask;
	} else {
		val0 &= ~mask;
		val1 &= ~mask;
	}
	writel(val0, MSCC_DEVCPU_GCB_GPIO_ALT(0));
	writel(val1, MSCC_DEVCPU_GCB_GPIO_ALT(1));
}

static inline void mscc_gpio_set_alternate_1(int gpio, int mode)
{
	u32 mask = BIT(gpio);
	u32 val0, val1;

	val0 = readl(MSCC_DEVCPU_GCB_GPIO_ALT1(0));
	val1 = readl(MSCC_DEVCPU_GCB_GPIO_ALT1(1));
	if (mode == 1) {
		val0 |= mask;
		val1 &= ~mask;
	} else if (mode == 2) {
		val0 &= ~mask;
		val1 |= mask;
	} else if (mode == 3) {
		val0 |= mask;
		val1 |= mask;
	} else {
		val0 &= ~mask;
		val1 &= ~mask;
	}
	writel(val0, MSCC_DEVCPU_GCB_GPIO_ALT1(0));
	writel(val1, MSCC_DEVCPU_GCB_GPIO_ALT1(1));
}

static inline void mscc_gpio_set_alternate(int gpio, int mode)
{
	if (gpio < 32)
		mscc_gpio_set_alternate_0(gpio, mode);
	else
		mscc_gpio_set_alternate_1(gpio - 32, mode);
}

#ifdef CONFIG_DEBUG_UART_BOARD_INIT
void board_debug_uart_init(void)
{
	mscc_gpio_set_alternate(10, 1);
	mscc_gpio_set_alternate(11, 1);
}
#endif

int print_cpuinfo(void)
{
	printf("CPU:   ARM A53\n");
	return 0;
}

int dram_init(void)
{
	gd->ram_size = PHYS_SDRAM_1_SIZE;
	debug("gd: %08lx, Ram size %08llx\n", (unsigned long)gd, gd->ram_size);
	return 0;
}

#if defined(CONFIG_ARCH_MISC_INIT)
int arch_misc_init(void)
{
#if defined(CONFIG_ARMV8_MULTIENTRY)
	u64 r_start = (u64) _start;
	debug("Enable CPU1: Start at 0x%08llx\n", r_start);
	writel((u32) ((r_start >> 0) >> 2), MSCC_CPU_CPU1_RVBAR_LSB);
	writel((u32) ((r_start >> 32) >> 2), MSCC_CPU_CPU1_RVBAR_MSB);
	debug("Reset vector: 0x%08x:0x%08x\n",
	      readl(MSCC_CPU_CPU1_RVBAR_MSB),
	      readl(MSCC_CPU_CPU1_RVBAR_LSB));
	clrbits_le32(MSCC_CPU_RESET, MSCC_M_CPU_RESET_CPU_CORE_1_COLD_RST);
#endif
	return 0;
}
#endif

#if defined(CONFIG_DESIGNWARE_SPI)
void external_cs_manage(struct udevice *dev, bool nen)
{
	bool enable = !nen;
	u32 cs = spi_chip_select(dev);
	if (enable) {
		u32 mask = ~BIT(cs); /* Active low */
		/* SI owner - SIMC */
		clrsetbits_le32(MSCC_CPU_GENERAL_CTRL,
				MSCC_M_CPU_GENERAL_CTRL_IF_SI2_OWNER |
				MSCC_M_CPU_GENERAL_CTRL_IF_SI_OWNER,
				MSCC_F_CPU_GENERAL_CTRL_IF_SI2_OWNER(1) |
				MSCC_F_CPU_GENERAL_CTRL_IF_SI_OWNER(2));
		/* CS value */
		clrsetbits_le32(MSCC_CPU_SS_FORCE,
				MSCC_M_CPU_SS_FORCE_SS_FORCE,
				MSCC_F_CPU_SS_FORCE_SS_FORCE(mask));
	} else {
		/* SI owner = SIBM */
		clrsetbits_le32(MSCC_CPU_GENERAL_CTRL,
				MSCC_M_CPU_GENERAL_CTRL_IF_SI2_OWNER |
				MSCC_M_CPU_GENERAL_CTRL_IF_SI_OWNER,
				MSCC_F_CPU_GENERAL_CTRL_IF_SI2_OWNER(2) |
				MSCC_F_CPU_GENERAL_CTRL_IF_SI_OWNER(1));
		/* CS value */
		clrsetbits_le32(MSCC_CPU_SS_FORCE,
				MSCC_M_CPU_SS_FORCE_SS_FORCE,
				MSCC_F_CPU_SS_FORCE_SS_FORCE(0xffff));
	}
	/* CS override drive enable */
	clrsetbits_le32(MSCC_CPU_SS_FORCE_ENA,
			MSCC_M_CPU_SS_FORCE_ENA_SS_FORCE_ENA,
			MSCC_F_CPU_SS_FORCE_ENA_SS_FORCE_ENA(enable));
}
#endif

int board_init(void)
{
	debug("Board init\n");

	/* CS0 alone on boot master region 0 - SPI NOR flash */
	writel((u16) ~BIT(0), MSCC_DEVCPU_GCB_SPI_MASTER_SS0_MASK);

#if 0
        /* LED setup */
	if (IS_ENABLED(CONFIG_LED))
		led_default_state();
#endif

	return 0;
}

#if defined(CONFIG_MULTI_DTB_FIT)
int board_fit_config_name_match(const char *name)
{
	if (gd->board_type == BOARD_TYPE_PCB125 &&
	    strcmp(name, "fireant_pcb125") == 0)
		return 0;

	if (gd->board_type == BOARD_TYPE_PCB134 &&
	    strcmp(name, "fireant_pcb134") == 0)
		return 0;

	if (gd->board_type == BOARD_TYPE_PCB135 &&
	    strcmp(name, "fireant_pcb135") == 0)
		return 0;

	return -1;
}
#endif

#if defined(CONFIG_DTB_RESELECT)
static void do_board_detect(void)
{
#if defined (CONFIG_DDR_FIREANT_PCB125)
	gd->board_type = BOARD_TYPE_PCB125;
#elif defined (CONFIG_DDR_FIREANT_PCB134)
	gd->board_type = BOARD_TYPE_PCB134;
#elif defined (CONFIG_DDR_FIREANT_PCB135)
	gd->board_type = BOARD_TYPE_PCB135;
#endif
}

int embedded_dtb_select(void)
{
	do_board_detect();
	fdtdec_setup();

	return 0;
}
#endif

#define EARLY_CACHE
#if defined(EARLY_CACHE)
#define EARLY_PGTABLE_SIZE 0x5000
static inline void early_mmu_setup(void)
{
	unsigned int el = current_el();

	gd->arch.tlb_addr = PHYS_SRAM_ADDR;
	gd->arch.tlb_fillptr = gd->arch.tlb_addr;
	gd->arch.tlb_size = EARLY_PGTABLE_SIZE;

	/* Create early page tables */
	setup_pgtables();

	/* point TTBR to the new table */
	set_ttbr_tcr_mair(el, gd->arch.tlb_addr,
			  get_tcr(el, NULL, NULL) &
			  ~(TCR_ORGN_MASK | TCR_IRGN_MASK),
			  MEMORY_ATTRIBUTES);

	set_sctlr(get_sctlr() | CR_M);
}
#endif

int arch_cpu_init(void)
{
	/*
	 * This function is called before U-Boot relocates itself to speed up
	 * on system running. It is not necessary to run if performance is not
	 * critical. Skip if MMU is already enabled by SPL or other means.
	 */
	printch('C');
#if defined(EARLY_CACHE)
	if (get_sctlr() & CR_M)
		return 0;

	printch('I');
	icache_enable();
	__asm_invalidate_dcache_all();
	__asm_invalidate_tlb_all();
	early_mmu_setup();
	printch('i');
	set_sctlr(get_sctlr() | CR_C);
	printch('c');
#endif

	/* Mysterious CTX init...  */
	writel(0, 0x600109008);	/* Low */
	writel(0, 0x60010900C);	/* Hi */
	writel(1, 0x600109000);	/* Enable */
	printch('t');

	return 0;
}

#if defined(CONFIG_ENABLE_ARM_SOC_BOOT0_HOOK)
void boot0(void)
{
	/* Speed up Flash reads */
        clrsetbits_le32(MSCC_CPU_SPI_MST_CFG,
			MSCC_M_CPU_SPI_MST_CFG_CLK_DIV |
			MSCC_M_CPU_SPI_MST_CFG_FAST_READ_ENA,
			MSCC_F_CPU_SPI_MST_CFG_CLK_DIV(28) | /* 250Mhz/X */
			MSCC_F_CPU_SPI_MST_CFG_FAST_READ_ENA(1));

	/* Speed up instructions */
	icache_enable();

	debug_uart_init();

#define LCPLL_STATUS 0x6110f0018
	if (readl(LCPLL_STATUS) & BIT(13)) {
		printascii("WARNING: LCPLL Loss-Of-Lock: ");
		printhex8(readl(LCPLL_STATUS));
		printch('\n');
	}

	printch('*');
	ddr_setup();

	printch('#');
	printhex8(*(u32*)PHYS_DDR);
#if 0
	/* DISABLED: FDMA does not honour BOOT_MODE_ENA, causing cache
	 * coherency issues. No BOOT_MODE_ENA and 1:1 mapping used. */
	/* Clear bootmode - DDR maps to 0x00000000 */
	clrbits_le32(MSCC_CPU_GENERAL_CTRL, MSCC_M_CPU_GENERAL_CTRL_BOOT_MODE_ENA);
	(void) readl(MSCC_CPU_GENERAL_CTRL); /* Must read back register */
	printch(',');
	printhex8(*(u32*)PHYS_DDR);
#endif

	/* Reset directly to NOR */
	writel((u32)PHYS_SPI, MSCC_CPU_CPU0_RVBAR_LSB);
	writel((u32)(PHYS_SPI >> 32), MSCC_CPU_CPU0_RVBAR_MSB);

	/* Release GIC reset */
	clrbits_le32(MSCC_CPU_RESET, MSCC_M_CPU_RESET_GIC_RST);
}
#endif
