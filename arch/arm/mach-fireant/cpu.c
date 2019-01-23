// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2018 Microsemi Corporation
 */

#include <common.h>
#include <asm/armv8/mmu.h>

#include "fa_helpers.h"

#if defined(CONFIG_ARMV8_PTE_ROM)
void early_mmu_setup(int el, u64 tcr)
{
	/* point TTBR to the rom table */
	set_ttbr_tcr_mair(el, (u64) rom_pgtable,
			  tcr &
			  ~(TCR_ORGN_MASK | TCR_IRGN_MASK),
			  MEMORY_ATTRIBUTES);

	set_sctlr(get_sctlr() | CR_M);
}

int arch_cpu_init(void)
{
	/*
	 * This function is called before U-Boot relocates itself to speed up
	 * on system running. It is not necessary to run if performance is not
	 * critical.
	 */
	int el = current_el();

	icache_enable();
	__asm_invalidate_dcache_all();
	__asm_invalidate_tlb_all();
	early_mmu_setup(el, get_tcr(el, NULL, NULL));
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
