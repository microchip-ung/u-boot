// SPDX-License-Identifier: GPL-2.0+
/*
 * LAN969x SoC support shared by every board: the memory map, the TF-A
 * services, the environment's location by boot source, reset, the DRAM
 * banks and the debug UART.
 *
 * Copyright (C) 2022 Microchip Technology Inc. and its subsidiaries.
 */

#include <config.h>
#include <env.h>
#include <env_internal.h>
#include <asm/armv8/mmu.h>
#include <asm/global_data.h>
#include <asm/io.h>
#include <dm/uclass.h>
#include <dm/uclass-internal.h>
#include <linux/sizes.h>
#include <asm/arch/soc.h>
#include <asm/arch/lan969x_targets_a0.h>
#include <asm/arch/lan969x_regs_a0.h>
#include <linux/arm-smccc.h>

DECLARE_GLOBAL_DATA_PTR;

#define SIP_SVC_UID             0x8200ff01
#define SIP_SVC_VERSION         0x8200ff02
#define SIP_SVC_GET_BOOTSRC	0x8200ff09
#define SIP_SVC_GET_DDR_SIZE	0x8200ff0a
#define SIP_SVC_GET_BOARD_NO	0x8200ff0b
#define SIP_SVC_SRAM_INFO       0x8200ff0d

boot_source_type_t tfa_get_boot_source(void)
{
	struct arm_smccc_res res;

	arm_smccc_smc(SIP_SVC_GET_BOOTSRC, -1, 0, 0, 0, 0, 0, 0, &res);
	if (res.a0)
		return BOOT_SOURCE_NONE;

	return (boot_source_type_t) res.a1;
}

phys_size_t tfa_get_dram_size(void)
{
	struct arm_smccc_res res;

	arm_smccc_smc(SIP_SVC_GET_DDR_SIZE, -1, 0, 0, 0, 0, 0, 0, &res);
	if (res.a0)
		return 0;

	return res.a1;
}

int tfa_get_board_number(void)
{
	struct arm_smccc_res res;

	arm_smccc_smc(SIP_SVC_GET_BOARD_NO, -1, 0, 0, 0, 0, 0, 0, &res);
	if (res.a0)
		return 0;

	return res.a1;
}

phys_size_t tfa_get_sram_info(int ix, phys_addr_t *start)
{
	struct arm_smccc_res res;

	arm_smccc_smc(SIP_SVC_VERSION, 0, 0, 0, 0, 0, 0, 0, &res);
	if (res.a0 == 0 && res.a1 <= 1) {
		/* SRAM info supported > 0.1 */
		return 0;
	}

	arm_smccc_smc(SIP_SVC_SRAM_INFO, ix, 0, 0, 0, 0, 0, 0, &res);
	if (res.a0) {
		/* No SRAM segment 'ix' */
		return 0;
	}

	/* Have SRAM segment */
	*start = res.a1;
	return res.a2;
}

/* Whether the board has DDR; weak, for a board that runs from SRAM only */
__weak bool lan969x_board_has_ddr(void)
{
	return true;
}

static struct mm_region fa_mem_map[] = {
        {
                .virt = PHYS_SDRAM_1,
                .phys = PHYS_SDRAM_1,
                .size = PHYS_SDRAM_1_SIZE,
                .attrs = PTE_BLOCK_MEMTYPE(MT_NORMAL) |
                         PTE_BLOCK_INNER_SHARE
        }, {
                .virt = LAN969X_SRAM_BASE,
                .phys = LAN969X_SRAM_BASE,
                .size = LAN969X_SRAM_SIZE,
                .attrs = PTE_BLOCK_MEMTYPE(MT_NORMAL) |
                         PTE_BLOCK_INNER_SHARE
        }, {
                .virt = LAN969X_QSPI0_MMAP,
                .phys = LAN969X_QSPI0_MMAP,
                .size = LAN969X_QSPI0_RANGE,
                .attrs = PTE_BLOCK_MEMTYPE(MT_DEVICE_NGNRNE) |
                         PTE_BLOCK_NON_SHARE |
                         PTE_BLOCK_PXN | PTE_BLOCK_UXN
        }, {
                .virt = LAN969X_DEV_BASE,
                .phys = LAN969X_DEV_BASE,
                .size = LAN969X_DEV_SIZE,
                .attrs = PTE_BLOCK_MEMTYPE(MT_DEVICE_NGNRNE) |
                         PTE_BLOCK_NON_SHARE |
                         PTE_BLOCK_PXN | PTE_BLOCK_UXN
        }, {
                .virt = LAN969X_USB_BASE,
                .phys = LAN969X_USB_BASE,
                .size = LAN969X_USB_SIZE,
                .attrs = PTE_BLOCK_MEMTYPE(MT_DEVICE_NGNRNE) |
                         PTE_BLOCK_NON_SHARE |
                         PTE_BLOCK_PXN | PTE_BLOCK_UXN
        }, {
                /* List terminator */
                0,
        }
};
struct mm_region *mem_map = fa_mem_map;

enum env_location env_get_location(enum env_operation op, int prio)
{
	boot_source_type_t boot_source = tfa_get_boot_source();

	switch(boot_source) {
	case BOOT_SOURCE_EMMC:
		return prio == 0 ? ENVL_MMC : ENVL_UNKNOWN;
	case BOOT_SOURCE_QSPI:
		return prio == 0 ? ENVL_SPI_FLASH : ENVL_UNKNOWN;
	case BOOT_SOURCE_SDMMC:
		return prio == 0 ? ENVL_FAT : ENVL_UNKNOWN;
	default:
		return ENVL_UNKNOWN;
	}
}

__weak void reset_cpu(void)
{
	clrbits_le32(CPU_RESET_PROT_STAT(LAN969X_CPU_BASE),
		     CPU_RESET_PROT_STAT_SYS_RST_PROT_VCORE_M);

	out_le32(GCB_SOFT_RST(LAN969X_GCB_BASE), GCB_SOFT_RST_SOFT_CHIP_RST(1));
}

int print_cpuinfo(void)
{
	printf("CPU:   ARM A53\n");
	return 0;
}

int dram_init(void)
{
	gd->ram_size = tfa_get_dram_size();

	/* Fall-back to compile-time default */
	if (!gd->ram_size || !lan969x_board_has_ddr())
		gd->ram_size = LAN969X_DDR_SIZE_DEF;

	return 0;
}

static void add_memory_bank(int bankno, phys_addr_t start, phys_size_t size)
{
	gd->bd->bi_dram[bankno].start = start;
	gd->bd->bi_dram[bankno].size = size;
}

int dram_init_banksize(void)
{
	int bankno = 0;
	phys_addr_t start;
	phys_size_t size;

	/* Add DDR */
	if (lan969x_board_has_ddr())
		add_memory_bank(bankno++, PHYS_SDRAM_1, gd->ram_size);

	/* First the lower half of SRAM */
	size = tfa_get_sram_info(0, &start);
	if (size) {
		add_memory_bank(bankno++, start, size);
	}

	/* Upper half of SRAM has 1st 128K reserved for BL31 */
	size = tfa_get_sram_info(1, &start);
	if (size) {
		add_memory_bank(bankno++, start, size);
	}

	return 0;
}

void board_quiesce_devices(void)
{
	struct uclass *uc_dev;
	int ret;

	/* Removes all RVU PF devices */
	ret = uclass_get(UCLASS_ETH, &uc_dev);
	if (uc_dev)
		ret = uclass_destroy(uc_dev);
	if (ret)
		printf("couldn't remove ethernet devices\n");
}

#ifdef CONFIG_DEBUG_UART_BOARD_INIT
/* FC0 on GPIO 3 and 4; weak, for a board whose console is elsewhere */
__weak void board_debug_uart_init(void)
{
	u32 gpio;

	/* Set GPIO 3 and 4 for ALT 1 to be used by FC0 */
	gpio = in_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 0));
	gpio |= BIT(3) | BIT(4);
	out_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 0), gpio);

	gpio = in_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 1));
	gpio &= ~(BIT(3) | BIT(4));
	out_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 1), gpio);

	gpio = in_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 2));
	gpio &= ~(BIT(3) | BIT(4));
	out_le32(GCB_GPIO_ALT(LAN969X_GCB_BASE, 2), gpio);
}
#endif

int arch_cpu_init(void)
{
	return 0;
}

int mach_cpu_init(void)
{
	return 0;
}
