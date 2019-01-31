// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2018 Microsemi Corporation
 */

#define DEBUG

#include <common.h>
#include <asm/armv8/mmu.h>
#include <asm/io.h>
#include <fdtdec.h>
#include <linux/sizes.h>
#include <led.h>
#include <debug_uart.h>

#include "mscc_fa_regs_devcpu_gcb.h"

#include "fa_helpers.h"

DECLARE_GLOBAL_DATA_PTR;

enum {
	BOARD_TYPE_PCB125 = 0xAABBEE00,
	BOARD_TYPE_PCB134,
};

static struct mm_region fa_mem_map[] = {
	{
		.virt = 0x00000000UL, /* SPI/DDR mirror */
		.phys = 0x00000000UL,
		.size = 4UL * SZ_1G,
		.attrs = PTE_BLOCK_MEMTYPE(MT_NORMAL) |
			 PTE_BLOCK_INNER_SHARE
	}, {
		.virt = PHYS_DDR,
		.phys = PHYS_DDR,
		.size = PHYS_SDRAM_1_SIZE,
		.attrs = PTE_BLOCK_MEMTYPE(MT_NORMAL) |
			 PTE_BLOCK_INNER_SHARE
	}, {
		.virt = PHYS_DEVICE_REG,
		.phys = PHYS_DEVICE_REG,
		.size = SZ_1G,
		.attrs = PTE_BLOCK_MEMTYPE(MT_DEVICE_NGNRNE) |
			 PTE_BLOCK_NON_SHARE |
			 PTE_BLOCK_PXN | PTE_BLOCK_UXN
#if defined(CONFIG_TARGET_FIREANT_FVP)
	}, {
		.virt = V2M_PA_CS3,
		.phys = V2M_PA_CS3,
		.size = SZ_64M,
		.attrs = PTE_BLOCK_MEMTYPE(MT_DEVICE_NGNRNE) |
			 PTE_BLOCK_NON_SHARE |
			 PTE_BLOCK_PXN | PTE_BLOCK_UXN
#endif
	}, {
		/* List terminator */
		0,
	}
};

struct mm_region *mem_map = fa_mem_map;

void reset_cpu(ulong ignore)
{
}

static inline void mscc_gpio_set_alternate(int gpio, int mode)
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

#ifdef CONFIG_DEBUG_UART_BOARD_INIT
void board_debug_uart_init(void)
{
	mscc_gpio_set_alternate(10, 1);
	mscc_gpio_set_alternate(11, 1);
}
#endif

int print_cpuinfo(void)
{
	printch('!');
	printf("CPU:   ARM A53\n");
	return 0;
}

int dram_init(void)
{
	printch('%');
	debug("%s: gd %p, gd->ram_size = %p, 0x%08llux, gd->bd %p\n", __FUNCTION__,
	      gd, &gd->ram_size, gd->ram_size, gd->bd);
	gd->ram_size = PHYS_SDRAM_1_SIZE;
	debug("%s: gd %p, gd->ram_size = %p, 0x%08llux, gd->bd %p\n", __FUNCTION__,
	      gd, &gd->ram_size, gd->ram_size, gd->bd);
	if (gd->ram_size != PHYS_SDRAM_1_SIZE) {
		debug("*** %s: Unable to write at address %p\n", __FUNCTION__, &gd->ram_size);
	}
	debug("%s: gd %p, gd->ram_size = %p, 0x%08llux, gd->bd %p\n", __FUNCTION__,
	      gd, &gd->ram_size, gd->ram_size, gd->bd);
	return 0;
}

int dram_init_banksize(void)
{
	printch('+');
	debug("%s: gd->bd %p, bi_dram[0].start %p, bi_dram[0].size 0x%08llux\n", __FUNCTION__,
	      gd->bd, (void*) gd->bd->bi_dram[0].start, gd->bd->bi_dram[0].size);
	gd->bd->bi_dram[0].start = PHYS_SDRAM_1;
	gd->bd->bi_dram[0].size = PHYS_SDRAM_1_SIZE;
	if (gd->bd->bi_dram[0].size != PHYS_SDRAM_1_SIZE) {
		debug("*** %s: Unable to write at address %p\n", __FUNCTION__, &gd->bd->bi_dram[0].size);
	}
	debug("%s: gd->bd %p, bi_dram[0].start %p, bi_dram[0].size 0x%08llux\n", __FUNCTION__,
	      gd->bd, (void*) gd->bd->bi_dram[0].start, gd->bd->bi_dram[0].size);

	return 0;
}

int board_init(void)
{
	printch('/');
        /* LED setup */
	if (IS_ENABLED(CONFIG_LED))
		led_default_state();

	return 0;
}

#if defined(CONFIG_MULTI_DTB_FIT)
int board_fit_config_name_match(const char *name)
{
#if defined (CONFIG_TARGET_FIREANT_FVP)
	if (strcmp(name, "fireant_fvp") == 0)
		return 0;
#endif
	if (gd->board_type == BOARD_TYPE_PCB125 &&
	    strcmp(name, "fireant_pcb125") == 0)
		return 0;

	if (gd->board_type == BOARD_TYPE_PCB134 &&
	    strcmp(name, "fireant_pcb134") == 0)
		return 0;
	return -1;
}
#endif

#if defined(CONFIG_DTB_RESELECT)
static void do_board_detect(void)
{
	printch('&');
	/* For now */
	gd->board_type = BOARD_TYPE_PCB125;
}

int embedded_dtb_select(void)
{
	printch('~');
	do_board_detect();
	fdtdec_setup();

	return 0;
}
#endif

void boot0(void)
{
	debug_uart_init();
	printch('#');
	ddr_setup();
}
