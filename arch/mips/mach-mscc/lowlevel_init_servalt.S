/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2023 Microsemi Corporation
 */

#include <asm/asm.h>
#include <asm/regdef.h>

#include <configs/vcoreiii.h>

#define VTSS_BIT(x)                   (1 << (x))
#define VTSS_BITMASK(x)               ((1 << (x)) - 1)

#define VTSS_ENCODE_BITFIELD(x,o,w)   (((x) & VTSS_BITMASK(w)) << (o))
#define VTSS_ENCODE_BITMASK(o,w)      (VTSS_BITMASK(w) << (o))

/*
 * Target offset base(s)
 */
#define VTSS_IO_ORIGIN1_OFFSET 0x70000000
#define VTSS_IO_ORIGIN1_SIZE   0x00200000
#define VTSS_IO_ORIGIN2_OFFSET 0x71000000
#define VTSS_IO_ORIGIN2_SIZE   0x01000000
#ifndef VTSS_IO_OFFSET1
#define VTSS_IO_OFFSET1(offset) (VTSS_IO_ORIGIN1_OFFSET + offset)
#endif
#ifndef VTSS_IO_OFFSET2
#define VTSS_IO_OFFSET2(offset) (VTSS_IO_ORIGIN2_OFFSET + offset)
#endif

#define VTSS_TO_HSIO		VTSS_IO_OFFSET2(0x00170000) /*!< Base offset for target HSIO */

#define VTSS_IOADDR(t,o)        ((t) + ((o) << 2))

/**
 * @param t - target base offset
 * @param o - subtarget offset
 */
#define VTSS_IOREG(t,o)      VTSS_IOADDR(t,o)

/**
 * @param t  - target base offset
 * @param o  - subtarget offset
 * @param g  - group instance,
 * @param gw - group width
 * @param ro - register offset,
 * @param r  - register (instance) number
 */
#define VTSS_IOREG_IX(t,o,g,gw,r,ro)   VTSS_IOREG(t,(o) + ((g) * (gw)) + (ro) + (r))

#define VTSS_HSIO_PLL5G_CFG_PLL5G_CFG0(gi)   VTSS_IOREG_IX(VTSS_TO_HSIO,0x0,gi,7,0,0)

#define  VTSS_F_HSIO_PLL5G_CFG_PLL5G_CFG0_CPU_CLK_DIV(x)  VTSS_ENCODE_BITFIELD(x,6,6)
#define  VTSS_M_HSIO_PLL5G_CFG_PLL5G_CFG0_CPU_CLK_DIV     VTSS_ENCODE_BITMASK(6,6)

#define MIPS_VCOREIII_CPU_MHZ(x) ((x + 1) * 1000000)

    .set noreorder

LEAF(pll_init)
        # Setup PLL CPU clock divider
1:      lw	v0, VTSS_HSIO_PLL5G_CFG_PLL5G_CFG0(0)
        # Keep reserved bits
        li	v1, ~VTSS_M_HSIO_PLL5G_CFG_PLL5G_CFG0_CPU_CLK_DIV
        and	v0, v0, v1
#if (CPU_CLOCK_RATE <= MIPS_VCOREIII_CPU_MHZ(250))
        # Set code 5 ~ 250 MHz
        ori	v0, v0, VTSS_F_HSIO_PLL5G_CFG_PLL5G_CFG0_CPU_CLK_DIV(5)
#elif (CPU_CLOCK_RATE <= MIPS_VCOREIII_CPU_MHZ(312))
        # Set code 14 ~ 312.5 MHz
        ori	v0, v0, VTSS_F_HSIO_PLL5G_CFG_PLL5G_CFG0_CPU_CLK_DIV(14)
#elif (CPU_CLOCK_RATE <= MIPS_VCOREIII_CPU_MHZ(416))
        # Set code 6 ~ 416.66 MHz
        ori	v0, v0, VTSS_F_HSIO_PLL5G_CFG_PLL5G_CFG0_CPU_CLK_DIV(6)
#elif (CPU_CLOCK_RATE <= MIPS_VCOREIII_CPU_MHZ(500))
        # Set code 2 ~ 500 MHz
        ori	v0, v0, VTSS_F_HSIO_PLL5G_CFG_PLL5G_CFG0_CPU_CLK_DIV(2)
#else
#error Illegal CPU clock setting - fix CPU_CLOCK_RATE
#endif
	# Control both PLL clocks!
        sw	v0, VTSS_HSIO_PLL5G_CFG_PLL5G_CFG0(0)
        sw	v0, VTSS_HSIO_PLL5G_CFG_PLL5G_CFG0(1)
	jr      ra
	nop
END(pll_init)
