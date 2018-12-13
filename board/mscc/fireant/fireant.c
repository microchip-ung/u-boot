// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2018 Microsemi Corporation
 */

#include <common.h>
#include <asm/armv8/cpu.h>
#include <asm/armv8/mmu.h>

#include <linux/sizes.h>

#include "fa_helpers.h"

DECLARE_GLOBAL_DATA_PTR;

static struct mm_region fa_mem_map[] = {
	{
		.virt = 0x00000000UL, /* SPI/DDR mirror */
		.phys = 0x00000000UL,
		.size = SZ_4G,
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
#if defined(__FVP__)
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

#if defined(CONFIG_ARMV8_PTE_ROM)
static inline void early_mmu_setup(void)
{
	unsigned int el = current_el();

	/* point TTBR to the rom table */
	set_ttbr_tcr_mair(el, (u64) rom_pgtable,
			  get_tcr(el, NULL, NULL) &
			  ~(TCR_ORGN_MASK | TCR_IRGN_MASK),
			  MEMORY_ATTRIBUTES);

	set_sctlr(get_sctlr() | CR_M);
}

int arch_cpu_init(void)
{
	/*
	 * This function is called before U-Boot relocates itself to speed up
	 * on system running. It is not necessary to run if performance is not
	 * critical. Skip if MMU is already enabled by SPL or other means.
	 */
	if (get_sctlr() & CR_M)
		return 0;

	icache_enable();
	__asm_invalidate_dcache_all();
	__asm_invalidate_tlb_all();
	early_mmu_setup();
	set_sctlr(get_sctlr() | CR_C);
	return 0;
}

/* Note: This disables the cache first to force the dcache_enable() to
 * generate the "real" PTE table. If this is not done the early ROM
 * PTE table is left untouched (which is not desired).
 */
void enable_caches(void)
{
	dcache_disable();
	icache_enable();
	dcache_enable();
}
#endif

void reset_cpu(ulong ignore)
{
}

int print_cpuinfo(void)
{
	printf("CPU:   ARM A53\n");
	return 0;
}

int dram_init(void)
{
	gd->ram_size = PHYS_SDRAM_1_SIZE;
	ddr_setup();
	return 0;
}

int board_init(void)
{
	return 0;
}
