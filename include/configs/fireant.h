/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2018 Microsemi Corporation
 */

#ifndef __INCL_INCLUDE_CONFIGS_FIREANT__
#define __INCL_INCLUDE_CONFIGS_FIREANT__

#include <linux/sizes.h>

#define CONFIG_ENV_SIZE                 SZ_256K

#if defined(CONFIG_ENV_IS_IN_SPI_FLASH) && !defined(CONFIG_ENV_OFFSET)
#define CONFIG_ENV_OFFSET               SZ_1M
#define CONFIG_ENV_SECT_SIZE            SZ_256K
#endif

#if defined(CONFIG_TARGET_FIREANT_FVP)
#define __FVP__			/* ARM Fixed Virtual Platform */
#endif

#define PHYS_SPI			0x300000000
#define PHYS_NAND			0x400000000
#define PHYS_DEVICE_REG			0x600000000
#if defined(__FVP__)
#define PHYS_DDR			 0x06000000
#define PHYS_SDRAM_1_SIZE		 SZ_32M
#else
#define PHYS_DDR			0x700000000
#define PHYS_SDRAM_1_SIZE		SZ_2G
#endif
#define PHYS_PCIE_TARGET		0x900000000

#define CONFIG_VERY_BIG_RAM
#define PHYS_SDRAM_1                    PHYS_DDR
#define CONFIG_SYS_SDRAM_BASE		PHYS_DDR
#define CONFIG_SYS_LOAD_ADDR		CONFIG_SYS_SDRAM_BASE
#define CONFIG_MAX_MEM_MAPPED		PHYS_SDRAM_1_SIZE

#define PHYS_SRAM			0x04000000 /* NB - FVP-A53 */
#define CONFIG_SYS_INIT_SP_ADDR         (PHYS_SRAM + SZ_128K)

/* Size of malloc() pool */
#define CONFIG_SYS_MALLOC_LEN		(CONFIG_ENV_SIZE + SZ_8M)

#define CONFIG_GICV3
#ifdef CONFIG_GICV3
#if defined(__FVP__)
#define GICD_BASE                       (0x2f000000)
#define GICR_BASE                       (0x2f100000)
#else
#define GICD_BASE                       (0x600200000)
#define GICR_BASE                       (0x600240000)
#endif
#endif

#if defined(__FVP__)
#define V2M_PA_CS3			0x1c000000
#endif

#define CONFIG_BOARD_TYPES

#endif	/* __INCL_INCLUDE_CONFIGS_FIREANT__ */
