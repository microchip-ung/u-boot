// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2018 Microsemi Corporation
 */

#ifndef __INCL_BOARD_MSCC_FIREANT_FA_HELPERS__
#define __INCL_BOARD_MSCC_FIREANT_FA_HELPERS__

void ddr_setup(void);

#if defined(CONFIG_ARMV8_PTE_ROM)
extern const u64 rom_pgtable[];
#endif

#endif	/* __INCL_BOARD_MSCC_FIREANT_FA_HELPERS__ */
