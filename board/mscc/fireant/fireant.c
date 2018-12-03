// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2018 Microsemi Corporation
 */

#include <common.h>
#include <asm/armv8/cpu.h>
#include <asm/armv8/mmu.h>

DECLARE_GLOBAL_DATA_PTR;

#define MAX_PTE_ENTRIES 512
#define MAX_MEM_MAP_REGIONS 16

static struct mm_region fa_mem_map[MAX_MEM_MAP_REGIONS];
struct mm_region *mem_map = fa_mem_map;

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
	gd->ram_size = SZ_512M;
	return 0;
}

int board_init(void)
{
	return 0;
}
