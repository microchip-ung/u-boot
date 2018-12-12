/*
 Copyright (c) 2004-2018 Microsemi Corporation "Microsemi".

 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all
 copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 SOFTWARE.
*/

#ifndef _MSCC_FA_REGS_COMMON_H_
#define _MSCC_FA_REGS_COMMON_H_

/* Main target address offsets */
#ifndef MSCC_IO_ORIGIN1_OFFSET
#define MSCC_IO_ORIGIN1_OFFSET PHYS_DEVICE_REG /*! amba_top region*/
#endif
#ifndef MSCC_IO_ORIGIN1_SIZE
#define MSCC_IO_ORIGIN1_SIZE 0x010000000
#endif
#ifndef MSCC_IO_OFFSET1
#define MSCC_IO_OFFSET1(offset) ((MSCC_IO_ORIGIN1_OFFSET + offset))
#endif
#define MSCC_TO_CPU             MSCC_IO_OFFSET1(0x00000000) /*!< Base offset for target CPU */
#define MSCC_TO_UART            MSCC_IO_OFFSET1(0x00100000) /*!< Base offset for target UART */
#define MSCC_TO_UART2           MSCC_IO_OFFSET1(0x00102000) /*!< Base offset for target UART2 */
#define MSCC_TO_TWI             MSCC_IO_OFFSET1(0x00101000) /*!< Base offset for target TWI */
#define MSCC_TO_TWI2            MSCC_IO_OFFSET1(0x00103000) /*!< Base offset for target TWI2 */
#define MSCC_TO_TIMERS          MSCC_IO_OFFSET1(0x00105000) /*!< Base offset for target TIMERS */
#define MSCC_TO_WDT             MSCC_IO_OFFSET1(0x00106000) /*!< Base offset for target WDT */
#define MSCC_TO_SIMC            MSCC_IO_OFFSET1(0x00104000) /*!< Base offset for target SIMC */
#define MSCC_TO_TRNG            MSCC_IO_OFFSET1(0x0010c000) /*!< Base offset for target TRNG */
#define MSCC_TO_MSHC            MSCC_IO_OFFSET1(0x00800000) /*!< Base offset for target MSHC */
#define MSCC_TO_FDMA            MSCC_IO_OFFSET1(0x00080000) /*!< Base offset for target FDMA */
#define MSCC_TO_DDR_UMCTL2      MSCC_IO_OFFSET1(0x00107000) /*!< Base offset for target DDR_UMCTL2 */
#define MSCC_TO_DDR_PHY         MSCC_IO_OFFSET1(0x00108000) /*!< Base offset for target DDR_PHY */
#define MSCC_TO_PCIE_DM_EP      MSCC_IO_OFFSET1(0x00400000) /*!< Base offset for target PCIE_DM_EP */
#define MSCC_TO_PCIE_DM_RC      MSCC_IO_OFFSET1(0x00400000) /*!< Base offset for target PCIE_DM_RC */
#define MSCC_TO_SDPCIE_PHY      MSCC_IO_OFFSET1(0x0010b000) /*!< Base offset for target SDPCIE_PHY */

/* IO address mapping macro - may be changed for platform */
#if !defined(MSCC_IOADDR)
#define MSCC_IOADDR(t,o)        ((t) + ((o) << 2))
#endif

/* IO register access macro - may be changed for platform */
#if !defined(MSCC_IOREG)
/**
 * @param t - target base offset
 * @param o - subtarget offset
 */
#define MSCC_IOREG(t,o)      ((void*) ( MSCC_IOADDR(t,o)))
#endif

/* IO indexed register access macro - may be changed for platform */
#if !defined(MSCC_IOREG_IX)
/**
 * @param t  - target base offset
 * @param o  - subtarget offset
 * @param g  - group instance,
 * @param gw - group width
 * @param ro - register offset,
 * @param r  - register (instance) number
 */
#define MSCC_IOREG_IX(t,o,g,gw,r,ro)   MSCC_IOREG(t,(o) + ((g) * (gw)) + (ro) + (r))
#endif

#ifdef MSCC_FA_WANT_TARGET_ENUMS
/*
 * This section is primarily for documentation purposes.
 */

/**
  * \brief Target I2C target offset(s)
  */
enum vtss_target_I2C_e {
    MSCC_TOE_TWI             = MSCC_TO_TWI,
    MSCC_TOE_TWI2            = MSCC_TO_TWI2,
};

/**
  * \brief Target UART target offset(s)
  */
enum vtss_target_UART_e {
    MSCC_TOE_UART            = MSCC_TO_UART,
    MSCC_TOE_UART2           = MSCC_TO_UART2,
};

#endif /* MSCC_FA_WANT_TARGET_ENUMS */


#endif /* _MSCC_FA_REGS_COMMON_H_ */
