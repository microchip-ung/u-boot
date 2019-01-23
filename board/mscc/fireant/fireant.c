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

#include "mscc_fa_regs_common.h"
#include "fa_helpers.h"

DECLARE_GLOBAL_DATA_PTR;	/* XXX */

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

#ifdef CONFIG_DEBUG_UART_BOARD_INIT
void board_debug_uart_init(void)
{
#define MSCC_TO_DEVCPU_GCB      MSCC_IO_OFFSET1(0x01010000) /*!< Base offset for target DEVCPU_GCB */
#define VTSS_DEVCPU_GCB_GPIO_GPIO_ALT(ri)    MSCC_IOREG(MSCC_TO_DEVCPU_GCB,0x88 + (ri))
	writel(0xFFFFFFFF, VTSS_DEVCPU_GCB_GPIO_GPIO_ALT(0));
	writel(0xfffff3ff, VTSS_DEVCPU_GCB_GPIO_GPIO_ALT(1));
}
#endif

int arch_early_init_r(void)
{
#ifdef CONFIG_DEBUG_UART
	debug_uart_init();
#endif
	return 0;
}


int print_cpuinfo(void)
{
	printf("CPU:   ARM A53\n");
	return 0;
}

int dram_init(void)
{
	debug("%s: gd %p, gd->ram_size = %p, 0x%08llux, gd->bd %p\n", __FUNCTION__,
	      gd, &gd->ram_size, gd->ram_size, gd->bd);
	gd->ram_size = PHYS_SDRAM_1_SIZE;
	debug("%s: gd %p, gd->ram_size = %p, 0x%08llux, gd->bd %p\n", __FUNCTION__,
	      gd, &gd->ram_size, gd->ram_size, gd->bd);
	if (gd->ram_size != PHYS_SDRAM_1_SIZE) {
		debug("*** %s: Unable to write at address %p\n", __FUNCTION__, &gd->ram_size);
	}
	ddr_setup();
	debug("%s: gd %p, gd->ram_size = %p, 0x%08llux, gd->bd %p\n", __FUNCTION__,
	      gd, &gd->ram_size, gd->ram_size, gd->bd);
	return 0;
}

int dram_init_banksize(void)
{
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
	/* For now */
	gd->board_type = BOARD_TYPE_PCB125;
}

int embedded_dtb_select(void)
{
	do_board_detect();
	fdtdec_setup();

	return 0;
}
#endif
