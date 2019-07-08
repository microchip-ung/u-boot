/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2018 Microsemi Corporation
 */

#ifndef __INCL_INCLUDE_CONFIGS_FIREANT__
#define __INCL_INCLUDE_CONFIGS_FIREANT__

#include <linux/sizes.h>

#if defined(CONFIG_ARMV8_MULTIENTRY)
#define CONFIG_ARCH_MISC_INIT	/* Enabling 2nd core */
#endif

//#define CONFIG_ARMV8_SWITCH_TO_EL1

/* 32-bit register interface */
#define CONFIG_SYS_NS16550_MEM32

#define CONFIG_SYS_CBSIZE               SZ_1K
#define CONFIG_ENV_SIZE                 SZ_8K

#if defined(CONFIG_ENV_IS_IN_SPI_FLASH) && !defined(CONFIG_ENV_OFFSET)
#define CONFIG_ENV_OFFSET               SZ_1M
#define CONFIG_ENV_SECT_SIZE		    SZ_256K

#define CONFIG_SYS_REDUNDAND_ENVIRONMENT
#define CONFIG_ENV_SIZE_REDUND		    CONFIG_ENV_SIZE
#define CONFIG_ENV_OFFSET_REDUND        (CONFIG_ENV_OFFSET + CONFIG_ENV_SECT_SIZE)
#endif

#define PHYS_SPI			0x300000000
#define PHYS_NAND			0x400000000
#define PHYS_DEVICE_REG			0x600000000
#if defined(CONFIG_TARGET_FIREANT_FVP)
#define PHYS_DDR			 0x80000000
#define PHYS_SDRAM_1_SIZE		 SZ_2G
#else
#define PHYS_DDR			 0x00000000
// NB: Veloce has more memory, but starts thrashing > ??? Mb
// Real target has 2/4 GiB
#define PHYS_SDRAM_1_SIZE		SZ_2G
#endif
#define PHYS_PCIE_TARGET		0x900000000

#define PHYS_SDRAM_1                    PHYS_DDR
#define CONFIG_SYS_SDRAM_BASE		PHYS_DDR
#define CONFIG_SYS_LOAD_ADDR		CONFIG_SYS_SDRAM_BASE

#define CONFIG_SYS_INIT_SP_ADDR         (PHYS_DDR + SZ_128M)

/* Size of malloc() pool */
#define CONFIG_SYS_MALLOC_LEN		(CONFIG_ENV_SIZE + SZ_8M)

#if defined(CONFIG_CMD_MEMTEST)
/* Allow first 128M for memory test */
#define CONFIG_SYS_MEMTEST_START	PHYS_DDR
#define CONFIG_SYS_MEMTEST_END		(PHYS_DDR + PHYS_SDRAM_1_SIZE - SZ_16M)
#define CONFIG_SYS_MEMTEST_SCRATCH	(CONFIG_SYS_MEMTEST_END + 64)
#endif

#define CONFIG_GICV3
#ifdef CONFIG_GICV3
#if defined(CONFIG_TARGET_FIREANT_FVP)
#define GICD_BASE                       (0x2f000000)
#define GICR_BASE                       (0x2f100000)
#else
#define GICD_BASE                       (0x600300000)
#define GICR_BASE                       (0x600340000)
#endif
#endif

#if defined(CONFIG_TARGET_FIREANT_FVP)
#define COUNTER_FREQUENCY		(0x1800000)	/* 24MHz */
#else
#define COUNTER_FREQUENCY		(0xFA00000)	/* 250MHz */
#endif

#if defined(CONFIG_TARGET_FIREANT_FVP)
#define V2M_PA_CS3			0x1c000000
#endif

#define CONFIG_BOARD_TYPES

#if defined(CONFIG_TARGET_FIREANT_FVP)
#define PHYS_SRAM_ADDR			0x004000000
#define PHYS_SRAM_SIZE			SZ_256K
#else
#define PHYS_SRAM_ADDR			0x630000000
#define PHYS_SRAM_SIZE			SZ_64K
#define CONFIG_ENABLE_ARM_SOC_BOOT0_HOOK
#define BOOT0_SP_ADDR			(PHYS_SRAM_ADDR + PHYS_SRAM_SIZE)
#endif

#if defined(CONFIG_TARGET_FIREANT_FVP)

#define CONFIG_EXTRA_ENV_SETTINGS					\
	"bootargs=console=ttyAMA0,115200 earlycon=pl011,0x1C090000,115200n8 " \
	"root=/dev/ram0 rw rootfstype=squashfs loglevel=9\0"		\
	"bootcmd=bootm 0x90000000\0"					\
	"bootdelay=3\0"
#else

#if defined(CONFIG_MTDIDS_DEFAULT) && defined(CONFIG_MTDPARTS_DEFAULT)
#define FIREANT_DEFAULT_MTD_ENV			      \
	"mtdparts="CONFIG_MTDPARTS_DEFAULT"\0"	      \
	"mtdids="CONFIG_MTDIDS_DEFAULT"\0"
#else
#define FIREANT_DEFAULT_MTD_ENV    /* Go away */
#endif

#if defined (CONFIG_DDR_FIREANT_PCB125)
#define FIREANT_PCB "pcb125"
#elif defined (CONFIG_DDR_FIREANT_PCB134)
#define FIREANT_PCB "pcb134"
#else
#define FIREANT_PCB "pcbxxx"
#endif

#define CONFIG_EXTRA_ENV_SETTINGS					\
	FIREANT_DEFAULT_MTD_ENV						\
	"pcb=" FIREANT_PCB "\0"						\
	"console=ttyS0,115200n8\0"					\
	"rootargs=root=/dev/mtdblock4 rw rootfstype=squashfs\0"		\
	"bootargs_extra=earlycon=ns16550a,mmio32,0x600100000 uio_pdrv_genirq.of_id=generic-uio loglevel=9\0" \
	"setup=setenv bootargs console=${console} ${mtdparts} ${rootargs} ${bootargs_extra}\0" \
	"loadaddr=0x00000000\0"						\
	"spi_image_off=0x300180000\0"					\
	"spi_image_len=0x000800000\0"					\
	"spiboot=run setup; sf probe; mtdparts; bootm ${spi_image_off}#${pcb}\0" \
	"ubupdate=sf probe; sf update 0x10000000 0 0x80000\0"		\
	"bootdelay=3\0"

#endif

#endif	/* __INCL_INCLUDE_CONFIGS_FIREANT__ */
