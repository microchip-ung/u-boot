// SPDX-License-Identifier: GPL-2.0+
/*
 * Microchip LAN8044 (Malibu-25) quad-port 1G/10G/25G PHY driver.
 *
 * Fixed-speed operation only: forced 10G or 25G, no auto-negotiation and no
 * clause-73 KR training. Those two are the only features that require the
 * chip's on-die MCU, which runs firmware the host must download over a
 * mailbox protocol. Everything here -- SerDes bring-up, PCS configuration,
 * FEC and status -- is plain clause-45 register access and needs no running
 * MCU.
 *
 * The chip is a retimer: each channel has an independent SerDes and PCS on a
 * line side (facing the optics or cable) and a host side (facing the switch),
 * configured identically but through different MMDs.
 */

#include <console.h>
#include <errno.h>
#include <phy.h>
#include <linux/bitfield.h>
#include <linux/bitops.h>
#include <linux/delay.h>
#include <linux/kernel.h>
#include <linux/mdio.h>
#include <linux/string.h>

#include "malibu25.h"
/*
 * For the KR status register layout only. Reading AN_STS0/AN_STS1 needs no
 * mailbox and no MCU firmware, so it does not pull in malibu25_mcu.c or its
 * Kconfig symbol -- these are plain clause-45 registers on the KR MMDs.
 */
#include "malibu25_mcu.h"
#include "malibu25_serdes.h"

/*
 * MMD assignments. Each functional block appears at its own MMD, and the line
 * and host instances of a block use different MMDs. Register numbers within a
 * block are identical between the two sides for the PMA, so one routine can
 * program either side by taking the MMD as a parameter.
 *
 * The MMDs malibu25_mcu.c also needs are in malibu25.h: the line-side PMA and
 * PCS for POST1's SLICE/RAM_INIT and MAC/FC_BUFFER work, and both KR MMDs for
 * the clause-73 status registers.
 */
#define M25_MMD_HOST_PMA		0x9	/* also HOST_SLICE */
#define M25_MMD_HOST_PCS		0xb	/* also HOST_PCS_CFG */

/* MCU_IO_MNGT_MISC:DEVICE_INFO */
#define M25_DEVICE_ID_REG		0x0
#define M25_DEVICE_ID_EXPECTED		0x8044
#define M25_DEVICE_REV_REG		0x2
#define M25_DEVICE_REV			GENMASK(7, 0)
#define M25_DEVICE_REV_A0		0xa0
#define M25_DEVICE_REV_A1		0xa1

/* MCU mailbox strap registers, next to the override malibu25_mcu.h names */
#define M25_STRAP_READ_REG		0x200

/* PMA, per side. Identical offsets on both sides. */
/*
 * Datapath resets. Despite sitting in the PMA block, each of these registers
 * holds a single bit that resets the PCS25G, PCS1G and KR transmit or receive
 * function and explicitly leaves the PMA and SerDes running: the analog macro,
 * the CDR and the receive equaliser all keep their state across a pulse. They
 * stop and resume traffic; they cannot restart either end's analog startup or
 * force a receiver to re-adapt.
 */
#define M25_PMA_SD_SER_RST		0x8000
#define M25_PMA_SD_SER_RST_KR_TX	BIT(0)
#define M25_PMA_SD_DES_RST		0x8001
#define M25_PMA_SD_DES_RST_KR_RX	BIT(0)
#define M25_PMA_SD_LANE_CFG_0		0x8002
#define M25_PMA_SD_LANE_CFG_0_EXT_RST	BIT(1)
#define M25_PMA_SD_LANE_STAT_0		0x8006
#define M25_PMA_SD_LANE_STAT_PMA_DONE	BIT(0)
#define M25_PMA_SD_LANE_STAT_LANE_DONE	BIT(1)

/*
 * The 8-bit PMA register file is paged: one window is mapped at a time and
 * CMU_FF selects which. Both pages must be selected explicitly before any
 * access to them, and the sequence below re-pages several times.
 */
#define M25_CMU(x)			(0xf000 | (x))
#define M25_LANE(x)			(0xf100 | (x))
#define M25_CMU_FF			M25_CMU(0xff)
#define M25_PAGE_CMU			0xff
#define M25_PAGE_LANE			0x00

/* Receive acquisition resets, in the LANE page and active low */
#define M25_LANE_1C			M25_LANE(0x1c)
#define M25_LANE_1C_CDR_RSTN		BIT(0)
#define M25_LANE_2E			M25_LANE(0x2e)
#define M25_LANE_2E_RSTN_DFEDIG		BIT(5)

/* SLICE, per side. Unlike the PMA, the two sides differ in layout. */
#define M25_SLICE_SD25G_RESET		0x8100	/* same offset both sides */
#define M25_SLICE_SD25G_BASECK_RST	BIT(0)
#define M25_SLICE_SD25G_MACRO_RST	BIT(2)
#define M25_SLICE_PCS1G_RESET		0x8102	/* same offset both sides */
#define M25_SLICE_PCS1G_INGR_RST	BIT(0)
#define M25_SLICE_PCS1G_EGR_RST		BIT(1)
#define M25_HOST_SLICE_SERDES_LOS	0x8108
#define M25_LINE_SLICE_SERDES_LOS	0x8112
#define M25_SLICE_SERDES_SD25G_LOS_EN	BIT(4)
#define M25_SLICE_SERDES_SD25G_LOS_INV	BIT(5)

/*
 * LINE_SLICE:H3P_LPBK -- a near-end loopback, and not something a traffic path
 * wants. The register's own description: H3P_LPBK "loops Line PCS Tx XGMII
 * arrival data back toward the core", and FW_SEL then chooses what the line PCS
 * is fed -- 0 forwards the looped data, 1 sends XGMII idles.
 *
 * So a channel configured with both bits transmits idles instead of host
 * traffic, and its line receive is diverted away from the host, which is wrong
 * for anything carrying traffic.
 *
 * The reference writes H3P only from its loopback API, never writes FW_SEL at
 * all, and its status poll skips the line-side link check while H3P is on --
 * "Line side Rx Link Goes down... so traffic can be forwarded from HOST" --
 * which is the same fact from the other direction.
 */
#define M25_LINE_SLICE_H3P_LPBK		0x8111
#define M25_H3P_LPBK_ENA		BIT(0)
#define M25_H3P_LPBK_FW_SEL		BIT(4)

/*
 * SLICE:SPARE_RW_0, per side, at a different offset on each. The reference
 * sets both to 3 on every channel as a vendor workaround and says nothing more
 * about what the bits do.
 */
#define M25_HOST_SLICE_SPARE_RW_0	0x8110
#define M25_LINE_SLICE_SPARE_RW_0	0x8150
#define M25_SLICE_SPARE_RW_0_WRKRD	0x3

/*
 * CROSS_CONNECT, one block per package, reached through any of its channels.
 * Its registers are 32-bit, and a 32-bit register at index N of a block sits
 * at clause-45 address base + 2 * N: the block base is 0xf100, so the register
 * the vendor headers call 0xf118 (WPS0_CFG) is at 0xf130 on the wire. Reading
 * 0xf118 directly lands on H2_SRC_SEL instead, which is how the local clock
 * selects below looked unset for so long.
 *
 * Lx_LOCAL_CLK picks which host lane clocks line lane x. The reset value
 * clocks all four line lanes from H0, so a line lane only runs cleanly while
 * channel 0's host SerDes happens to be up. The reference sets each lane to
 * its own host lane, which is the only setting that lets a channel work on
 * its own.
 */
#define M25_XCONN(n)			(0xf100 + 2 * (n))
#define M25_XCONN_WPS0_CFG		M25_XCONN(0x18)
#define M25_XCONN_WPS1_CFG		M25_XCONN(0x20)
#define M25_XCONN_LOCAL_CLK_LO		GENMASK(5, 4)	/* L0 in WPS0, L2 in WPS1 */
#define M25_XCONN_LOCAL_CLK_HI		GENMASK(7, 6)	/* L1 in WPS0, L3 in WPS1 */

/*
 * GLOBAL:IO_PAD_CTRL, one per GPIO pad. The reference overrides every pad to
 * pull-up at package start-up.
 */
#define M25_IO_PAD_CTRL(n)		(0x280 + (n))
#define M25_IO_PAD_COUNT		40
#define M25_IO_PAD_CTRL_PUPD_EN		GENMASK(1, 0)
#define M25_IO_PAD_CTRL_PUPD_OVR	BIT(2)
#define M25_IO_PAD_PUPD_UP		1

/* PCS25G, per side (IEEE clause-45 numbering plus vendor extensions) */
#define M25_PCS25G_CONTROL1		0x0
#define M25_PCS25G_CONTROL1_RESET	BIT(15)
#define M25_PCS25G_CONTROL1_SPEED_MASK	GENMASK(5, 2)
#define M25_PCS25G_CONTROL1_SPEED_SHIFT	2
#define M25_PCS25G_SPEED_SEL_10G	0
#define M25_PCS25G_SPEED_SEL_25G	5
#define M25_PCS25G_STATUS1		0x1
#define M25_PCS25G_STATUS1_RX_LINK	BIT(2)
#define M25_PCS25G_BASER_STATUS1	0x20
#define M25_BASER_STATUS1_BLOCK_LOCK	BIT(0)
#define M25_BASER_STATUS1_HIGH_BER	BIT(1)
#define M25_BASER_STATUS1_RX_LINK	BIT(12)
#define M25_PCS25G_BASER_STATUS2	0x21
#define M25_BASER_STATUS2_ERR_CNT_MASK	GENMASK(7, 0)
#define M25_BASER_STATUS2_BER_CNT_MASK	GENMASK(13, 8)
#define M25_PCS25G_VENDOR_PCS_MODE	0x8010
#define M25_VENDOR_PCS_MODE_HI_BER25	BIT(2)
#define M25_VENDOR_PCS_MODE_HI_BER5	BIT(3)

/* PCS_CFG, per side */
#define M25_PCS_CFG_PCS1G_CFG		0xe002
#define M25_PCS1G_CFG_PCS_ENA		BIT(0)
#define M25_PCS_CFG_PCS1G_MODE_CFG	0xe003
#define M25_PCS1G_MODE_SAVE_PREAMBLE	BIT(1)
#define M25_PCS1G_MODE_SGMII_ENA	BIT(0)
#define M25_PCS_CFG_PCS1G_SD_CFG	0xe004
#define M25_PCS1G_SD_CFG_SD_SEL		BIT(8)
#define M25_PCS1G_SD_CFG_SD_POL		BIT(4)
#define M25_PCS1G_SD_CFG_SD_ENA		BIT(0)
#define M25_PCS_CFG_PCS1G_ANEG_CFG_0	0xe005
#define M25_PCS1G_ANEG_SW_RESOLVE_ENA	BIT(8)
#define M25_PCS1G_ANEG_RESTART_ONE_SHOT	BIT(1)
#define M25_PCS1G_ANEG_ENA		BIT(0)
#define M25_PCS_CFG_PCS1G_ANEG_CFG_1	0xe006	/* advertised ability */
#define M25_PCS1G_ADV_SGMII		BIT(0)	/* the MAC side's SGMII word */
#define M25_PCS_CFG_PCS1G_ANEG_STATUS_1	0xe00d	/* partner's ability word */
#define M25_PCS1G_SGMII_LINK_UP		BIT(15)	/* SGMII: the PHY's media link */
#define M25_PCS_CFG_PCS1G_LINK_STATUS	0xe00f
#define M25_PCS1G_STATUS_SIGNAL_DET	BIT(8)
#define M25_PCS1G_STATUS_XMIT_MASK	GENMASK(7, 6)
#define M25_PCS1G_STATUS_XMIT_SHIFT	6
#define M25_PCS1G_XMIT_MODE_DATA	3
#define M25_PCS1G_STATUS_LINK_UP	BIT(4)
#define M25_PCS1G_STATUS_SYNC		BIT(0)
#define M25_PCS_CFG_PCS1G_LINK_DOWN_CNT	0xe010
#define M25_PCS1G_LINK_DOWN_CNT_MASK	GENMASK(7, 0)
#define M25_PCS_CFG_PCS1G_STICKY	0xe011
#define M25_PCS1G_STICKY_LINK_DOWN	BIT(1)
#define M25_PCS1G_STICKY_OUT_OF_SYNC	BIT(0)
#define M25_PCS_CFG_PCS25G_CFG		0xe019
#define M25_PCS25G_CFG_PCS25G_ENA	BIT(0)
#define M25_PCS_CFG_PCS25G_SD_CFG	0xe01a
#define M25_PCS25G_SD_CFG_SD_SEL	BIT(8)
#define M25_PCS25G_SD_CFG_SD_POL	BIT(4)
#define M25_PCS25G_SD_CFG_SD_ENA	BIT(0)
#define M25_PCS_CFG_PCS25G_STATUS	0xe01b
#define M25_PCS25G_STATUS_ALIGN_DONE	BIT(0)
#define M25_PCS25G_STATUS_BLOCK_LOCK	BIT(1)
#define M25_PCS25G_STATUS_HI_BER	BIT(2)

/*
 * FEC controls and RS-FEC counters live in the RSFEC MMD, which is the PMA MMD
 * for each side. The rate-adaptation FIFO that RS-FEC feeds is configured from
 * the PCS MMD instead.
 */
#define M25_BASE_R_FEC_CONTROL		0xab
#define M25_FEC74_ENA_RX		BIT(0)
#define M25_FEC74_ENA_TX		BIT(1)
#define M25_FEC74_ERR_ENA		BIT(2)
#define M25_BASE_R_FEC_ABILITY		0xaa
#define M25_FEC74_ABILITY		BIT(0)
#define M25_FEC74_ERR_ABILITY		BIT(1)
/*
 * Clause 74's block counters. The vendor register list names only the ability
 * and control registers above, but the IEEE addresses are implemented and the
 * device reports both abilities: measured 0xaa = 0x0003, zero counts on a
 * quiet link, and six-figure counts under a degraded transmitter. Both
 * counters are 32 bit and clear on read.
 */
#define M25_BASE_R_FEC_CCW_LO		0xac	/* corrected blocks */
#define M25_BASE_R_FEC_CCW_HI		0xad
#define M25_BASE_R_FEC_NCCW_LO		0xae	/* uncorrected blocks */
#define M25_BASE_R_FEC_NCCW_HI		0xaf
#define M25_RSFEC_CFG			0xe022
#define M25_FEC91_ENA			BIT(0)
#define M25_FEC91_RADAPT_ENA		BIT(1)

/*
 * RS-FEC status and counters, receive side. Each counter is 32 bits split
 * across two registers; reading the low half latches the high half and resets
 * the whole counter, so read low first and treat every pair as a delta since
 * the previous read.
 */
#define M25_RSFEC_STATUS		0xc9
#define M25_RSFEC_STATUS_HIGH_SER	BIT(2)
#define M25_RSFEC_STATUS_AMPS_LOCK	GENMASK(11, 8)
#define M25_RSFEC_STATUS_FEC_ALIGN	BIT(14)
#define M25_RSFEC_CCW_LO		0xca	/* corrected codewords */
#define M25_RSFEC_CCW_HI		0xcb
#define M25_RSFEC_NCCW_LO		0xcc	/* uncorrected codewords */
#define M25_RSFEC_NCCW_HI		0xcd
#define M25_RSFEC_SYMBLERR0_LO		0xd2	/* corrected symbol errors */
#define M25_RSFEC_SYMBLERR0_HI		0xd3

/* CWM rate adaptation, per side, in the PCS MMD */
#define M25_PCS_CFG_CWM_RADAPT_CFG	0xe023
#define M25_CWM_RADAPT_MIN_IFG_MASK	GENMASK(13, 12)
#define M25_CWM_RADAPT_MIN_IFG_SHIFT	12
#define M25_CWM_RADAPT_ADD_LVL_MASK	GENMASK(7, 4)
#define M25_CWM_RADAPT_ADD_LVL_SHIFT	4
#define M25_CWM_RADAPT_DROP_LVL_MASK	GENMASK(3, 0)
#define M25_CWM_RADAPT_DROP_LVL_SHIFT	0

/* KR autonegotiation, per side. Only used here to force it off. */
#define M25_KR_AN_CFG0			0x0
#define M25_KR_AN_CFG0_AN_ENABLE	BIT(12)

/*
 * Lane reset completion. The reference driver polls for at most 50 us and
 * then continues regardless; we treat a timeout as an error because a lane
 * that has not come out of reset will not carry traffic and silently
 * proceeding just moves the failure somewhere less diagnosable.
 */
#define M25_LANE_RST_TIMEOUT_US		200
#define M25_LANE_RST_POLL_US		1

/* Extra status registers, read only for diagnostics */
#define M25_LANE_C0			M25_LANE(0xc0)
#define M25_LANE_C0_TX_CAL_ERR		BIT(2)
#define M25_LANE_C9			M25_LANE(0xc9)
#define M25_LANE_C9_ALOS		BIT(0)
#define M25_LANE_DE			M25_LANE(0xde)
#define M25_LANE_DE_LOL			BIT(1)
#define M25_CMU_C0			M25_CMU(0xc0)
#define M25_CMU_C0_PLL_LOL_UDL		BIT(4)
#define M25_CMU_2A			M25_CMU(0x2a)
#define M25_CMU_2A_DBG_LOL_STATUS	BIT(5)

static int m25_field(u16 val, u16 mask, u8 shift)
{
	return (val << shift) & mask;
}

/*
 * Program one side's SerDes. The CMU block sets up the PLL and clock
 * dividers for the line rate; the LANE block sets up the transmit driver,
 * receive equaliser and CDR. Register offsets are the same on both sides, so
 * this runs twice with a different MMD.
 *
 * The media-dependent values only affect transmit pre-emphasis and receive
 * equalisation -- copper needs markedly more of both than optics.
 */
static int m25_serdes_config_side(struct phy_device *phydev, int mmd,
				  int slice_mmd, u16 slice_los_reg,
				  const struct malibu25_serdes_conf *sd,
				  const struct malibu25_media_conf *mv,
				  bool pol_tx_inv, bool pol_rx_inv)
{
	int ret, val;
	u32 waited;

	/* Toggle the external configuration reset */
	ret = phy_modify_mmd(phydev, mmd, M25_PMA_SD_LANE_CFG_0,
			     M25_PMA_SD_LANE_CFG_0_EXT_RST,
			     M25_PMA_SD_LANE_CFG_0_EXT_RST);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_PMA_SD_LANE_CFG_0,
			     M25_PMA_SD_LANE_CFG_0_EXT_RST, 0);
	if (ret < 0)
		return ret;

	/* Hold the SerDes macro and its base clock in reset while configuring */
	ret = phy_modify_mmd(phydev, slice_mmd, M25_SLICE_SD25G_RESET,
			     M25_SLICE_SD25G_BASECK_RST |
			     M25_SLICE_SD25G_MACRO_RST,
			     M25_SLICE_SD25G_BASECK_RST |
			     M25_SLICE_SD25G_MACRO_RST);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, slice_mmd, M25_SLICE_SD25G_RESET,
			     M25_SLICE_SD25G_BASECK_RST, 0);
	if (ret < 0)
		return ret;

	/* --- CMU page: PLL, VCO and dividers --- */
	ret = phy_write_mmd(phydev, mmd, M25_CMU_FF, M25_PAGE_CMU);
	if (ret < 0)
		return ret;

	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x1a), BIT(4),
			     m25_field(sd->r_dwidthctrl_from_hwt, BIT(4), 4));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x1a), BIT(6),
			     m25_field(sd->r_reg_manual, BIT(6), 6));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x31), GENMASK(7, 0),
			     m25_field(sd->cfg_common_reserve, GENMASK(7, 0),
				       0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x09), BIT(1),
			     m25_field(sd->cfg_en_dummy, BIT(1), 1));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x13), GENMASK(3, 0),
			     m25_field(sd->cfg_pll_reserve_3_0, GENMASK(3, 0),
				       0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x40), BIT(3),
			     m25_field(sd->l0_cfg_txcal_en, BIT(3), 3));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x46), GENMASK(7, 0),
			     m25_field(sd->l0_cfg_tx_reserve_15_8,
				       GENMASK(7, 0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x45), GENMASK(7, 0),
			     m25_field(sd->l0_cfg_tx_reserve_7_0, GENMASK(7, 0),
				       0));
	if (ret < 0)
		return ret;

	/* Release the VCO calibration, clock and PLL resets in turn */
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x0b), BIT(3), 0);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x0b), BIT(3), BIT(3));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x19), BIT(0), 0);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x19), BIT(0), BIT(0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x18), BIT(0), 0);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x18), BIT(0), BIT(0));
	if (ret < 0)
		return ret;

	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x0c), BIT(0),
			     m25_field(sd->cfg_pll_lol_set, BIT(0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x12), GENMASK(3, 0),
			     m25_field(sd->cfg_i_vco_3_0, GENMASK(3, 0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x0f), GENMASK(7, 4),
			     m25_field(sd->cfg_icp_base_sel_3_0, GENMASK(7, 4),
				       4));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x11), GENMASK(2, 0),
			     m25_field(sd->cfg_icp_sel_2_0, GENMASK(2, 0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x0f), GENMASK(2, 0),
			     m25_field(sd->cfg_rsel_2_0, GENMASK(2, 0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x1a), GENMASK(2, 0),
			     m25_field(sd->r_dwidthctrl_2_0, GENMASK(2, 0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x30),
			     GENMASK(2, 0) | GENMASK(6, 4),
			     m25_field(sd->r_txfifo_ck_div_pmad_2_0,
				       GENMASK(2, 0), 0) |
			     m25_field(sd->r_rxfifo_ck_div_pmad_2_0,
				       GENMASK(6, 4), 4));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x0c), GENMASK(5, 4),
			     m25_field(sd->cfg_vco_div_mode_1_0, GENMASK(5, 4),
				       4));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x0d), GENMASK(5, 4),
			     m25_field(sd->cfg_pre_divsel_1_0, GENMASK(5, 4),
				       4));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x0e), GENMASK(3, 0),
			     m25_field(sd->cfg_sel_div_3_0, GENMASK(3, 0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x1f), BIT(4),
			     m25_field(sd->r_multi_lane_mode, BIT(4), 4));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU(0x17), BIT(1), 0);
	if (ret < 0)
		return ret;

	/* --- LANE page: transmit driver, equaliser, CDR --- */
	ret = phy_write_mmd(phydev, mmd, M25_CMU_FF, M25_PAGE_LANE);
	if (ret < 0)
		return ret;

	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x0c), GENMASK(2, 0),
			     m25_field(sd->ln_cfg_pma_tx_ck_bitwidth_2_0,
				       GENMASK(2, 0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x01), GENMASK(5, 4),
			     m25_field(sd->ln_cfg_tx_prediv_1_0, GENMASK(5, 4),
				       4));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x18), GENMASK(6, 4),
			     m25_field(sd->ln_cfg_rxdiv_sel_2_0, GENMASK(6, 4),
				       4));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x2c), GENMASK(2, 0),
			     m25_field(sd->ln_cfg_tx_subrate_2_0, GENMASK(2, 0),
				       0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x28), GENMASK(6, 4),
			     m25_field(sd->ln_cfg_rx_subrate_2_0, GENMASK(6, 4),
				       4));
	if (ret < 0)
		return ret;

	/* Decision feedback equaliser: only worthwhile on lossy media */
	ret = phy_write_mmd(phydev, mmd, M25_LANE(0x0f),
			    mv->dfe_enable ? GENMASK(4, 0) : 0);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x18), BIT(3),
			     m25_field(sd->ln_cfg_erramp_pd, BIT(3), 3));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x1d), BIT(5),
			     m25_field(mv->dfe_enable, BIT(5), 5));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x19), BIT(1),
			     m25_field(sd->ln_cfg_ecdr_pd, BIT(1), 1));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x01), GENMASK(2, 0),
			     m25_field(sd->ln_cfg_itx_ipdriver_base_2_0,
				       GENMASK(2, 0), 0));
	if (ret < 0)
		return ret;

	/* Transmit tap weights (pre-emphasis) */
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x03), GENMASK(4, 0),
			     m25_field(mv->ln_cfg_tap_dly_4_0, GENMASK(4, 0),
				       0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x06), GENMASK(7, 4),
			     m25_field(mv->ln_cfg_tap_adv_3_0, GENMASK(7, 4),
				       4));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x07), BIT(0) | BIT(2),
			     m25_field(mv->ln_cfg_en_adv, BIT(0), 0) |
			     m25_field(mv->ln_cfg_en_dly, BIT(2), 2));
	if (ret < 0)
		return ret;

	/* Analog block power-up */
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x0d), BIT(6),
			     m25_field(sd->ln_cfg_dmux_pd, BIT(6), 6));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x04), BIT(2),
			     m25_field(sd->ln_cfg_pd_cml, BIT(2), 2));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x04), BIT(4),
			     m25_field(sd->ln_cfg_pd_driver, BIT(4), 4));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x19), BIT(4) | BIT(6),
			     m25_field(sd->ln_cfg_rx_reg_pu, BIT(4), 4) |
			     m25_field(sd->ln_cfg_pd_rms_det, BIT(6), 6));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x19), BIT(0),
			     m25_field(sd->ln_cfg_dcdr_pd, BIT(0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x2e), BIT(2),
			     m25_field(sd->ln_cfg_pd_sq, BIT(2), 2));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x04), BIT(5),
			     m25_field(mv->ln_cfg_tap_main, BIT(5), 5));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x06), BIT(0),
			     m25_field(mv->ln_cfg_en_main, BIT(0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x0e), BIT(0),
			     m25_field(sd->ln_cfg_iscan_en, BIT(0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x2e), BIT(0),
			     m25_field(sd->ln_cfg_en_fast_iscan, BIT(0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x0d), BIT(7),
			     m25_field(mv->dfe_enable, BIT(7), 7));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x1c), BIT(1),
			     m25_field(mv->dfe_enable ? 0 : 1, BIT(1), 1));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x0e), BIT(1),
			     m25_field(sd->ln_cfg_dmux_clk_pd, BIT(1), 1));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x23), BIT(0),
			     m25_field(sd->ln_cfg_pi_en, BIT(0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x19), BIT(7),
			     m25_field(sd->ln_cfg_pd_ctle, BIT(7), 7));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x0d), BIT(5),
			     m25_field(sd->ln_cfg_summer_en, BIT(5), 5));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x1e), BIT(7),
			     m25_field(sd->ln_cfg_pmad_ck_pd, BIT(7), 7));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x04), BIT(3),
			     m25_field(sd->ln_cfg_pd_clk, BIT(3), 3));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x29), GENMASK(6, 0),
			     m25_field(sd->ln_cfg_filter2nd_yz_6_0,
				       GENMASK(6, 0), 0));
	if (ret < 0)
		return ret;

	ret = phy_write_mmd(phydev, mmd, M25_LANE(0x43),
			    sd->ln_cfg_tx_reserve_15_8);
	if (ret < 0)
		return ret;
	ret = phy_write_mmd(phydev, mmd, M25_LANE(0x42),
			    sd->ln_cfg_tx_reserve_7_0);
	if (ret < 0)
		return ret;

	/*
	 * Loop bandwidth occupies bits 5:4 of LANE_05; bits 3:0 are a separate
	 * tap-delay field. The reference driver writes this value through a
	 * field macro belonging to a different register, landing it at bits
	 * 1:0 -- which leaves the bandwidth at its reset value and corrupts
	 * the tap delay. Written to the documented position here.
	 */
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x05), GENMASK(5, 4),
			     m25_field(sd->ln_cfg_bw_1_0, GENMASK(5, 4), 4));
	if (ret < 0)
		return ret;

	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x0b), BIT(0),
			     m25_field(sd->ln_cfg_txcal_man_en, BIT(0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x0a), GENMASK(5, 0),
			     m25_field(sd->ln_cfg_txcal_shift_code_5_0,
				       GENMASK(5, 0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x09), GENMASK(3, 0),
			     m25_field(sd->ln_cfg_txcal_valid_sel_3_0,
				       GENMASK(3, 0), 0));
	if (ret < 0)
		return ret;

	/* Clock and data recovery loop */
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x1a), GENMASK(6, 4),
			     m25_field(sd->ln_cfg_cdr_kf_2_0, GENMASK(6, 4),
				       4));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x1b), GENMASK(7, 0),
			     m25_field(sd->ln_cfg_cdr_m_7_0, GENMASK(7, 0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x2b), GENMASK(3, 0),
			     m25_field(sd->ln_cfg_pi_bw_3_0, GENMASK(3, 0), 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x2c), BIT(4),
			     m25_field(sd->ln_cfg_dis_2ndorder, BIT(4), 4));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x2e), BIT(7),
			     m25_field(sd->ln_cfg_ctle_rstn, BIT(7), 7));
	if (ret < 0)
		return ret;

	ret = phy_write_mmd(phydev, mmd, M25_LANE(0x44),
			    sd->ln_cfg_rx_reserve_7_0);
	if (ret < 0)
		return ret;
	ret = phy_write_mmd(phydev, mmd, M25_LANE(0x45),
			    sd->ln_cfg_rx_reserve_15_8);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x0d), GENMASK(2, 0),
			     m25_field(sd->ln_cfg_rxterm_2_0, GENMASK(2, 0),
				       0));
	if (ret < 0)
		return ret;

	/* Receive equalisation: VGA gain and CTLE R/C */
	ret = phy_write_mmd(phydev, mmd, M25_LANE(0x21),
			    mv->cfg_vga_ctrl_bypass_4_0 & GENMASK(4, 0));
	if (ret < 0)
		return ret;
	ret = phy_write_mmd(phydev, mmd, M25_LANE(0x22),
			    mv->cfg_eqr_force & GENMASK(3, 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x1c), GENMASK(7, 4),
			     m25_field(mv->cfg_eqc_force_3_0, GENMASK(7, 4),
				       4));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x1e), BIT(5),
			     m25_field(sd->ln_cfg_sum_setcm_en, BIT(5), 5));
	if (ret < 0)
		return ret;
	ret = phy_write_mmd(phydev, mmd, M25_LANE(0x25),
			    sd->ln_cfg_init_pos_iscan_6_0 & GENMASK(6, 0));
	if (ret < 0)
		return ret;
	ret = phy_write_mmd(phydev, mmd, M25_LANE(0x26),
			    sd->ln_cfg_init_pos_ipi_6_0 & GENMASK(6, 0));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x0e),
			     BIT(2) | GENMASK(6, 4),
			     m25_field(mv->dfe_enable, BIT(2), 2) |
			     m25_field(sd->ln_cfg_dfedig_m_2_0, GENMASK(6, 4),
				       4));
	if (ret < 0)
		return ret;

	/* Release the digital DFE reset */
	ret = phy_modify_mmd(phydev, mmd, M25_LANE_2E, M25_LANE_2E_RSTN_DFEDIG,
			     0);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE_2E, M25_LANE_2E_RSTN_DFEDIG,
			     M25_LANE_2E_RSTN_DFEDIG);
	if (ret < 0)
		return ret;

	/* Release the macro, then the CDR */
	ret = phy_modify_mmd(phydev, slice_mmd, M25_SLICE_SD25G_RESET,
			     M25_SLICE_SD25G_MACRO_RST, 0);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE_1C, M25_LANE_1C_CDR_RSTN, 0);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE_1C, M25_LANE_1C_CDR_RSTN,
			     M25_LANE_1C_CDR_RSTN);
	if (ret < 0)
		return ret;

	/* Wait for the lane to leave reset before releasing the datapath */
	for (waited = 0; waited < M25_LANE_RST_TIMEOUT_US;
	     waited += M25_LANE_RST_POLL_US) {
		val = phy_read_mmd(phydev, mmd, M25_PMA_SD_LANE_STAT_0);
		if (val < 0)
			return val;
		if (val & M25_PMA_SD_LANE_STAT_LANE_DONE)
			break;
		udelay(M25_LANE_RST_POLL_US);
	}
	if (!(val & M25_PMA_SD_LANE_STAT_LANE_DONE)) {
		printf("%s: addr %d: MMD %d: SerDes lane reset did not complete (STAT_0 0x%04x)\n",
		       phydev->bus->name, phydev->addr, mmd, val);
		return -ETIMEDOUT;
	}

	/* Route loss-of-lock into the debug status register, then check it */
	ret = phy_write_mmd(phydev, mmd, M25_CMU_FF, M25_PAGE_CMU);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_CMU_2A, M25_CMU_2A_DBG_LOL_STATUS,
			     M25_CMU_2A_DBG_LOL_STATUS);
	if (ret < 0)
		return ret;
	val = phy_read_mmd(phydev, mmd, M25_CMU_C0);
	if (val < 0)
		return val;
	if (val & M25_CMU_C0_PLL_LOL_UDL) {
		printf("%s: addr %d: MMD %d: SerDes PLL not locked (CMU_C0 0x%04x)\n",
		       phydev->bus->name, phydev->addr, mmd, val);
		return -EIO;
	}

	ret = phy_write_mmd(phydev, mmd, M25_CMU_FF, M25_PAGE_LANE);
	if (ret < 0)
		return ret;

	/* Release the serialiser and deserialiser */
	ret = phy_modify_mmd(phydev, mmd, M25_PMA_SD_SER_RST,
			     M25_PMA_SD_SER_RST_KR_TX, 0);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_PMA_SD_DES_RST,
			     M25_PMA_SD_DES_RST_KR_RX, 0);
	if (ret < 0)
		return ret;

	/*
	 * Receive polarity is inverted inside the package, so the register bit
	 * is the inverse of the board-level polarity.
	 */
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x40), BIT(1),
			     pol_tx_inv ? BIT(1) : 0);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x40), BIT(3),
			     pol_rx_inv ? 0 : BIT(3));
	if (ret < 0)
		return ret;

	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x18), BIT(0),
			     m25_field(sd->ln_cfg_cdrck_en, BIT(0), 0));
	if (ret < 0)
		return ret;

	/* Clear any loopback left over from a previous configuration */
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x04), BIT(0) | BIT(1), 0);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x1e), BIT(4), 0);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x19), BIT(3), 0);
	if (ret < 0)
		return ret;

	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x2d), GENMASK(2, 0),
			     m25_field(mv->ln_cfg_alos_thr_2_0, GENMASK(2, 0),
				       0));
	if (ret < 0)
		return ret;

	/* Enable analog loss-of-signal detection and route it to the slice */
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x3f), BIT(4), BIT(4));
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, mmd, M25_LANE(0x2e), BIT(1), 0);
	if (ret < 0)
		return ret;

	return phy_modify_mmd(phydev, slice_mmd, slice_los_reg,
			      M25_SLICE_SERDES_SD25G_LOS_EN |
			      M25_SLICE_SERDES_SD25G_LOS_INV,
			      M25_SLICE_SERDES_SD25G_LOS_EN);
}

static const struct malibu25_serdes_conf *m25_serdes_conf(int speed)
{
	switch (speed) {
	case SPEED_25000:
		return &malibu25_serdes_25g;
	case SPEED_10000:
		return &malibu25_serdes_10g;
	case SPEED_1000:
		return &malibu25_serdes_1g;
	default:
		return NULL;
	}
}

/*
 * Hold both datapaths in reset across a reconfiguration. Exported: the MCU
 * POST1 sequence (malibu25_mcu.c) also calls these, once per channel in the
 * package -- the same mechanism, not a different one.
 */
int malibu25_traffic_stop(struct phy_device *phydev)
{
	int ret;

	ret = phy_modify_mmd(phydev, M25_MMD_HOST_PMA, M25_PMA_SD_DES_RST,
			     M25_PMA_SD_DES_RST_KR_RX,
			     M25_PMA_SD_DES_RST_KR_RX);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, M25_MMD_LINE_PMA, M25_PMA_SD_DES_RST,
			     M25_PMA_SD_DES_RST_KR_RX,
			     M25_PMA_SD_DES_RST_KR_RX);
	if (ret < 0)
		return ret;

	mdelay(10);

	ret = phy_modify_mmd(phydev, M25_MMD_HOST_PMA, M25_PMA_SD_SER_RST,
			     M25_PMA_SD_SER_RST_KR_TX,
			     M25_PMA_SD_SER_RST_KR_TX);
	if (ret < 0)
		return ret;

	return phy_modify_mmd(phydev, M25_MMD_LINE_PMA, M25_PMA_SD_SER_RST,
			      M25_PMA_SD_SER_RST_KR_TX,
			      M25_PMA_SD_SER_RST_KR_TX);
}

int malibu25_traffic_resume(struct phy_device *phydev)
{
	int ret;

	ret = phy_modify_mmd(phydev, M25_MMD_HOST_PMA, M25_PMA_SD_SER_RST,
			     M25_PMA_SD_SER_RST_KR_TX, 0);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, M25_MMD_LINE_PMA, M25_PMA_SD_SER_RST,
			     M25_PMA_SD_SER_RST_KR_TX, 0);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, M25_MMD_HOST_PMA, M25_PMA_SD_DES_RST,
			     M25_PMA_SD_DES_RST_KR_RX, 0);
	if (ret < 0)
		return ret;

	return phy_modify_mmd(phydev, M25_MMD_LINE_PMA, M25_PMA_SD_DES_RST,
			      M25_PMA_SD_DES_RST_KR_RX, 0);
}

/*
 * Select the FEC code for one side, or none. The two codes are alternatives
 * and are programmed through different registers: clause 74 through
 * BASE_R_FEC_CONTROL, and the Reed-Solomon code through RSFEC_CFG, whose bit
 * the vendor names FEC91 though the datasheet cites clause 108 for 25GBASE-R.
 *
 * With no FEC, block lock and HI_BER report the raw channel. With either code
 * on, correction happens ahead of the PCS, so those stop being quality
 * signals on that side and the codeword counters take over.
 *
 * The vendor sequence also programs the MACs' deficit idle counters at this
 * point. That is skipped: those are 32-bit registers needing an address
 * translation this driver does not implement, and in the retimer mode we run
 * neither MAC is in the datapath, which is the case the vendor's own code
 * documents as don't-care.
 */
/* Which FEC code a side has enabled, read back from the two control bits */
static int m25_read_fec(struct phy_device *phydev, int pma_mmd,
			enum malibu25_fec *fec)
{
	int val;

	val = phy_read_mmd(phydev, pma_mmd, M25_RSFEC_CFG);
	if (val < 0)
		return val;
	if (val & M25_FEC91_ENA) {
		*fec = MALIBU25_FEC_RS;
		return 0;
	}

	val = phy_read_mmd(phydev, pma_mmd, M25_BASE_R_FEC_CONTROL);
	if (val < 0)
		return val;
	*fec = (val & (M25_FEC74_ENA_RX | M25_FEC74_ENA_TX)) ?
		MALIBU25_FEC_BASE_R : MALIBU25_FEC_NONE;

	return 0;
}

/**
 * malibu25_fec_name() - short name for a FEC code, for status output
 * @fec: the code
 *
 * "cl74" rather than "base-r" because the datasheet, the reference driver and
 * the IEEE clause number all disagree on the name -- the clause number is the
 * one nobody is confused by.
 */
const char *malibu25_fec_name(enum malibu25_fec fec)
{
	switch (fec) {
	case MALIBU25_FEC_RS:		return "rs";
	case MALIBU25_FEC_BASE_R:	return "cl74";
	default:			return "off";
	}
}

static int m25_fec_config(struct phy_device *phydev, int pma_mmd, int pcs_mmd,
			  enum malibu25_fec fec)
{
	bool rs_fec = fec == MALIBU25_FEC_RS;
	bool base_r = fec == MALIBU25_FEC_BASE_R;
	int ret;

	/*
	 * Clause 74 wants receive and transmit enabled together, and the
	 * error-indication bit with them so an uncorrectable block is marked
	 * rather than passed on silently.
	 */
	ret = phy_modify_mmd(phydev, pma_mmd, M25_BASE_R_FEC_CONTROL,
			     M25_FEC74_ENA_RX | M25_FEC74_ENA_TX |
			     M25_FEC74_ERR_ENA,
			     base_r ? M25_FEC74_ENA_RX | M25_FEC74_ENA_TX |
			     M25_FEC74_ERR_ENA : 0);
	if (ret < 0)
		return ret;

	ret = phy_modify_mmd(phydev, pma_mmd, M25_RSFEC_CFG,
			     M25_FEC91_ENA | M25_FEC91_RADAPT_ENA,
			     rs_fec ? M25_FEC91_ENA | M25_FEC91_RADAPT_ENA : 0);
	if (ret < 0)
		return ret;

	/*
	 * Rate adaptation runs whenever RS-FEC does, because the code's parity
	 * overhead means the receive datapath sees more transactions than the
	 * transmit side can accept; the FIFO reclaims the difference by
	 * dropping idle, down to the minimum interframe gap set here.
	 */
	ret = phy_modify_mmd(phydev, pcs_mmd, M25_PCS_CFG_CWM_RADAPT_CFG,
			     M25_CWM_RADAPT_MIN_IFG_MASK |
			     M25_CWM_RADAPT_ADD_LVL_MASK |
			     M25_CWM_RADAPT_DROP_LVL_MASK,
			     m25_field(0x1, M25_CWM_RADAPT_MIN_IFG_MASK,
				       M25_CWM_RADAPT_MIN_IFG_SHIFT) |
			     m25_field(0x3, M25_CWM_RADAPT_ADD_LVL_MASK,
				       M25_CWM_RADAPT_ADD_LVL_SHIFT) |
			     m25_field(0x8, M25_CWM_RADAPT_DROP_LVL_MASK,
				       M25_CWM_RADAPT_DROP_LVL_SHIFT));
	if (ret < 0)
		return ret;

	if (!rs_fec)
		return 0;

	return malibu25_rsfec_fifo_kick(phydev, pma_mmd == M25_MMD_LINE_PMA);
}

/*
 * Enabling RS-FEC leaves the rate adaptation FIFO able to hang, so the PCS and
 * KR datapath resets have to be pulsed once afterwards to clear it. Required,
 * not defensive. A hung FIFO carries one direction only, behind an RS-FEC
 * decoder that reports a clean stream.
 */
int malibu25_rsfec_fifo_kick(struct phy_device *phydev, bool line)
{
	int pma_mmd = line ? M25_MMD_LINE_PMA : M25_MMD_HOST_PMA;
	int ret;

	ret = phy_modify_mmd(phydev, pma_mmd, M25_PMA_SD_SER_RST,
			     M25_PMA_SD_SER_RST_KR_TX,
			     M25_PMA_SD_SER_RST_KR_TX);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, pma_mmd, M25_PMA_SD_DES_RST,
			     M25_PMA_SD_DES_RST_KR_RX,
			     M25_PMA_SD_DES_RST_KR_RX);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, pma_mmd, M25_PMA_SD_SER_RST,
			     M25_PMA_SD_SER_RST_KR_TX, 0);
	if (ret < 0)
		return ret;

	return phy_modify_mmd(phydev, pma_mmd, M25_PMA_SD_DES_RST,
			      M25_PMA_SD_DES_RST_KR_RX, 0);
}

/*
 * Read and clear one side's RS-FEC receive counters. Every counter is a delta
 * since the last call, so a caller sampling once per trial gets that trial's
 * errors in isolation.
 */
struct m25_fec_counters {
	u16 status;
	u32 corrected;		/* codewords the code repaired */
	u32 uncorrected;	/* codewords beyond its reach -- real errors */
	u32 symbol_errors;
};

static int m25_fec_counters(struct phy_device *phydev, int pma_mmd,
			    struct m25_fec_counters *c)
{
	static const struct {
		u16 lo;
		u16 hi;
		size_t off;
	} counters[] = {
		{ M25_RSFEC_CCW_LO, M25_RSFEC_CCW_HI,
		  offsetof(struct m25_fec_counters, corrected) },
		{ M25_RSFEC_NCCW_LO, M25_RSFEC_NCCW_HI,
		  offsetof(struct m25_fec_counters, uncorrected) },
		{ M25_RSFEC_SYMBLERR0_LO, M25_RSFEC_SYMBLERR0_HI,
		  offsetof(struct m25_fec_counters, symbol_errors) },
	};
	unsigned int i;
	int val;

	val = phy_read_mmd(phydev, pma_mmd, M25_RSFEC_STATUS);
	if (val < 0)
		return val;
	c->status = val;

	for (i = 0; i < ARRAY_SIZE(counters); i++) {
		int lo, hi;

		lo = phy_read_mmd(phydev, pma_mmd, counters[i].lo);
		if (lo < 0)
			return lo;
		hi = phy_read_mmd(phydev, pma_mmd, counters[i].hi);
		if (hi < 0)
			return hi;

		*(u32 *)((char *)c + counters[i].off) =
			((u32)(hi & 0xffff) << 16) | (lo & 0xffff);
	}

	return 0;
}

/*
 * 1G runs the 8b/10b PCS1G block. The two PCS enables are mutually exclusive,
 * and none of the 25G controls carry over: there is no rate selector, no BER
 * monitor and no RS-FEC at this rate.
 */
static int m25_pcs1g_config_side(struct phy_device *phydev, int pcs_mmd,
				 int slice_mmd, bool sgmii)
{
	u16 aneg, adv;
	int ret;

	ret = phy_modify_mmd(phydev, pcs_mmd, M25_PCS_CFG_PCS25G_CFG,
			     M25_PCS25G_CFG_PCS25G_ENA, 0);
	if (ret < 0)
		return ret;

	/*
	 * 1000BASE-X unless the line side holds a copper SFP, whose PHY talks
	 * SGMII: with 1000BASE-X against one, both ends reach sync and link
	 * but no frame passes in either direction.
	 */
	ret = phy_modify_mmd(phydev, pcs_mmd, M25_PCS_CFG_PCS1G_MODE_CFG,
			     M25_PCS1G_MODE_SGMII_ENA,
			     sgmii ? M25_PCS1G_MODE_SGMII_ENA : 0);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, pcs_mmd, M25_PCS_CFG_PCS1G_CFG,
			     M25_PCS1G_CFG_PCS_ENA, M25_PCS1G_CFG_PCS_ENA);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, pcs_mmd, M25_PCS_CFG_PCS1G_MODE_CFG,
			     M25_PCS1G_MODE_SAVE_PREAMBLE,
			     M25_PCS1G_MODE_SAVE_PREAMBLE);
	if (ret < 0)
		return ret;

	/*
	 * In 1000BASE-X, clause-37 autonegotiation stays off, as at the other
	 * speeds: advertise nothing, then restart the state machine with the
	 * enable clear so it settles in AN_DISABLE_LINK_OK instead of halfway
	 * through an exchange. Link status is reported in that state too.
	 *
	 * SGMII needs it on, since the module only enters data mode once its
	 * link word has been acknowledged. That word's ability bits are not
	 * 1000BASE-X abilities, so the PCS must not resolve them itself:
	 * without SW_RESOLVE it finds no common duplex and holds the link in
	 * configuration. This is the reference's 1000BASE-T line sequence.
	 */
	adv = sgmii ? M25_PCS1G_ADV_SGMII : 0;
	aneg = M25_PCS1G_ANEG_RESTART_ONE_SHOT;
	if (sgmii)
		aneg |= M25_PCS1G_ANEG_ENA | M25_PCS1G_ANEG_SW_RESOLVE_ENA;

	ret = phy_write_mmd(phydev, pcs_mmd, M25_PCS_CFG_PCS1G_ANEG_CFG_1, adv);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, pcs_mmd, M25_PCS_CFG_PCS1G_ANEG_CFG_0,
			     M25_PCS1G_ANEG_RESTART_ONE_SHOT |
			     M25_PCS1G_ANEG_ENA | M25_PCS1G_ANEG_SW_RESOLVE_ENA,
			     aneg);
	if (ret < 0)
		return ret;

	/* Take the block just enabled through its own datapath reset */
	ret = phy_modify_mmd(phydev, slice_mmd, M25_SLICE_PCS1G_RESET,
			     M25_SLICE_PCS1G_INGR_RST | M25_SLICE_PCS1G_EGR_RST,
			     M25_SLICE_PCS1G_INGR_RST |
			     M25_SLICE_PCS1G_EGR_RST);
	if (ret < 0)
		return ret;

	return phy_modify_mmd(phydev, slice_mmd, M25_SLICE_PCS1G_RESET,
			      M25_SLICE_PCS1G_INGR_RST |
			      M25_SLICE_PCS1G_EGR_RST, 0);
}

static int m25_pcs25g_config_side(struct phy_device *phydev, int pcs_mmd,
				  u8 speed_sel)
{
	int ret;

	ret = phy_modify_mmd(phydev, pcs_mmd, M25_PCS_CFG_PCS1G_CFG,
			     M25_PCS1G_CFG_PCS_ENA, 0);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, pcs_mmd, M25_PCS25G_CONTROL1,
			     M25_PCS25G_CONTROL1_RESET,
			     M25_PCS25G_CONTROL1_RESET);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, pcs_mmd, M25_PCS_CFG_PCS25G_CFG,
			     M25_PCS25G_CFG_PCS25G_ENA,
			     M25_PCS25G_CFG_PCS25G_ENA);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, pcs_mmd, M25_PCS25G_CONTROL1,
			     M25_PCS25G_CONTROL1_SPEED_MASK,
			     m25_field(speed_sel,
				       M25_PCS25G_CONTROL1_SPEED_MASK,
				       M25_PCS25G_CONTROL1_SPEED_SHIFT));
	if (ret < 0)
		return ret;

	return phy_modify_mmd(phydev, pcs_mmd, M25_PCS25G_VENDOR_PCS_MODE,
			      M25_VENDOR_PCS_MODE_HI_BER25 |
			      M25_VENDOR_PCS_MODE_HI_BER5, 0);
}

static int m25_pcs_config_side(struct phy_device *phydev, int pcs_mmd,
			       int kr_mmd, int slice_mmd, int speed, bool sgmii)
{
	int ret;

	/* Autonegotiation is an MCU feature; make sure it is off */
	ret = phy_modify_mmd(phydev, kr_mmd, M25_KR_AN_CFG0,
			     M25_KR_AN_CFG0_AN_ENABLE, 0);
	if (ret < 0)
		return ret;

	switch (speed) {
	case SPEED_1000:
		return m25_pcs1g_config_side(phydev, pcs_mmd, slice_mmd, sgmii);
	case SPEED_10000:
		return m25_pcs25g_config_side(phydev, pcs_mmd,
					      M25_PCS25G_SPEED_SEL_10G);
	case SPEED_25000:
		return m25_pcs25g_config_side(phydev, pcs_mmd,
					      M25_PCS25G_SPEED_SEL_25G);
	default:
		return -EINVAL;
	}
}

/*
 * Signal detect. Both blocks take the same input -- the SerDes loss-of-signal
 * output, routed in by m25_serdes_config_side() -- and, with that wiring,
 * both want the polarity bit set. The vendor's own 1G sequence leaves SD_POL
 * clear, which assumes a different signal-detect source than this LOS
 * wiring provides: with it clear, PCS1G_LINK_STATUS.SIGNAL_DETECT still read
 * set, but SYNC_STATUS never did -- not over a cable, not in a near-end
 * SerDes loop, not in a loop confined to the PMA-PCS digital interface.
 * Setting it, matching the 10G/25G polarity, was confirmed on the bench to
 * fix comma alignment.
 */
static int m25_sd_enable(struct phy_device *phydev, int pcs_mmd, int speed)
{
	if (speed == SPEED_1000)
		return phy_write_mmd(phydev, pcs_mmd,
				     M25_PCS_CFG_PCS1G_SD_CFG,
				     M25_PCS1G_SD_CFG_SD_SEL |
				     M25_PCS1G_SD_CFG_SD_POL |
				     M25_PCS1G_SD_CFG_SD_ENA);

	return phy_write_mmd(phydev, pcs_mmd, M25_PCS_CFG_PCS25G_SD_CFG,
			     M25_PCS25G_SD_CFG_SD_SEL |
			     M25_PCS25G_SD_CFG_SD_POL |
			     M25_PCS25G_SD_CFG_SD_ENA);
}

/*
 * MACsec, the MACs and the flow-control buffer, all reached through MMD 3 and
 * the 32-bit access below. None of these blocks carries traffic in PCS retimer
 * mode, and all three have to be told so: a block left at its reset value with
 * no clock and no bypass sits in the datapath rather than out of it.
 *
 * Addresses are the 32-bit form: each block's base, plus twice the offset from
 * that base, read and written as two 16-bit words with the upper half first.
 */
#define M25_MMD_MAC			0x3
#define M25_MMD_MACSEC_INGR		0x8
#define M25_MMD_MACSEC_EGR		0x1f

#define M25_MACSEC_ENA_CFG		0x1880	/* 0xc40, base 0 */
#define M25_MACSEC_ENA_CFG_CLK_ENA	BIT(0)
#define M25_MACSEC_ENA_CFG_SW_RST	BIT(1)
#define M25_MACSEC_ENA_CFG_BYPASS_ENA	BIT(8)
#define M25_MACSEC_ENA_CFG_MACSEC_ENA	BIT(9)

#define M25_LINE_MAC_ENA_CFG		0xf300
#define M25_HOST_MAC_ENA_CFG		0xf100
#define M25_MAC_ENA_CFG_RX_CLK_ENA	BIT(0)
#define M25_MAC_ENA_CFG_TX_CLK_ENA	BIT(4)
#define M25_MAC_ENA_CFG_RX_SW_RST	BIT(8)
#define M25_MAC_ENA_CFG_TX_SW_RST	BIT(12)
#define M25_MAC_ENA_CFG_RX_ENA		BIT(16)
#define M25_MAC_ENA_CFG_TX_ENA		BIT(20)

#define M25_FC_ENA_CFG			0xf000
#define M25_FC_ENA_CFG_TX_ENA		BIT(0)
#define M25_FC_ENA_CFG_RX_ENA		BIT(4)

/* A 32-bit register over clause-45: upper half first on write, either order on
 * read, at reg and reg+1.
 */
static int m25_wr32(struct phy_device *phydev, int mmd, u16 reg, u32 val)
{
	int ret;

	ret = phy_write_mmd(phydev, mmd, reg | 1, val >> 16);
	if (ret < 0)
		return ret;

	return phy_write_mmd(phydev, mmd, reg, val & 0xffff);
}

static int m25_rd32(struct phy_device *phydev, int mmd, u16 reg, u32 *val)
{
	int lo, hi;

	lo = phy_read_mmd(phydev, mmd, reg);
	if (lo < 0)
		return lo;
	hi = phy_read_mmd(phydev, mmd, reg | 1);
	if (hi < 0)
		return hi;

	*val = ((u32)hi << 16) | lo;
	return 0;
}

static int m25_rmw32(struct phy_device *phydev, int mmd, u16 reg, u32 mask,
		     u32 set)
{
	u32 cur;
	int ret;

	ret = m25_rd32(phydev, mmd, reg, &cur);
	if (ret < 0)
		return ret;

	return m25_wr32(phydev, mmd, reg, (cur & ~mask) | set);
}

/*
 * The package-wide part of the reference's start-up, which it runs once on a
 * package's first channel: each line lane clocked from its own host lane, and
 * the GPIO pads pulled up. Every write is idempotent, so running it from each
 * channel's bring-up is the same as running it once, and needs no knowledge
 * of which channel came first.
 *
 * The reference also fast-resets the whole package at that point. That is
 * left out: here channels are configured one at a time, and a package reset
 * on the second channel would undo the first.
 */
static int m25_package_config(struct phy_device *phydev)
{
	int ret, i, rev, strap;

	/*
	 * A0 and A1 silicon need the SerDes-init strap high, and the reference
	 * forces it through the override when the board ties it low. It is set
	 * before anything touches the SerDes, which is the order the reference
	 * uses.
	 */
	rev = phy_read_mmd(phydev, M25_MMD_GLOBAL, M25_DEVICE_REV_REG);
	if (rev < 0)
		return rev;
	rev = FIELD_GET(M25_DEVICE_REV, rev);
	if (rev == M25_DEVICE_REV_A0 || rev == M25_DEVICE_REV_A1) {
		strap = phy_read_mmd(phydev, M25_MMD_GLOBAL, M25_STRAP_READ_REG);
		if (strap < 0)
			return strap;
		if (!(strap & M25_MCU_STRAP_SERDES_INIT)) {
			ret = phy_modify_mmd(phydev, M25_MMD_GLOBAL,
					     M25_MCU_STRAP_OVERRIDE_REG,
					     M25_MCU_STRAP_SERDES_INIT,
					     M25_MCU_STRAP_SERDES_INIT);
			if (ret < 0)
				return ret;
		}
	}

	ret = m25_rmw32(phydev, M25_MMD_GLOBAL, M25_XCONN_WPS0_CFG,
			M25_XCONN_LOCAL_CLK_LO | M25_XCONN_LOCAL_CLK_HI,
			FIELD_PREP(M25_XCONN_LOCAL_CLK_LO, 0) |
			FIELD_PREP(M25_XCONN_LOCAL_CLK_HI, 1));
	if (ret < 0)
		return ret;
	ret = m25_rmw32(phydev, M25_MMD_GLOBAL, M25_XCONN_WPS1_CFG,
			M25_XCONN_LOCAL_CLK_LO | M25_XCONN_LOCAL_CLK_HI,
			FIELD_PREP(M25_XCONN_LOCAL_CLK_LO, 2) |
			FIELD_PREP(M25_XCONN_LOCAL_CLK_HI, 3));
	if (ret < 0)
		return ret;

	for (i = 0; i < M25_IO_PAD_COUNT; i++) {
		ret = phy_modify_mmd(phydev, M25_MMD_GLOBAL, M25_IO_PAD_CTRL(i),
				     M25_IO_PAD_CTRL_PUPD_OVR |
				     M25_IO_PAD_CTRL_PUPD_EN,
				     M25_IO_PAD_CTRL_PUPD_OVR |
				     FIELD_PREP(M25_IO_PAD_CTRL_PUPD_EN,
						M25_IO_PAD_PUPD_UP));
		if (ret < 0)
			return ret;
	}

	return 0;
}

/* The reference's per-channel start-up workaround, on both sides */
static int m25_channel_config(struct phy_device *phydev)
{
	int ret;

	ret = phy_write_mmd(phydev, M25_MMD_HOST_PMA, M25_HOST_SLICE_SPARE_RW_0,
			    M25_SLICE_SPARE_RW_0_WRKRD);
	if (ret < 0)
		return ret;

	return phy_write_mmd(phydev, M25_MMD_LINE_PMA,
			     M25_LINE_SLICE_SPARE_RW_0,
			     M25_SLICE_SPARE_RW_0_WRKRD);
}

/*
 * Take MACsec, both MACs and the flow-control buffer out of the datapath, which
 * is what PCS retimer mode wants and what the reference does for it.
 *
 * MACsec gets its clock and its bypass together: the reference writes
 * CLK_ENA | SW_RST | BYPASS_ENA for the disabled case, and a block without a
 * clock cannot bypass anything.
 *
 * The MACs and the FC buffer are stopped in the reference's order -- receive
 * off first, then the buffer drained, then transmit, then the resets asserted
 * -- so nothing is left holding a partial frame.
 */
static int m25_datapath_bypass(struct phy_device *phydev)
{
	static const u16 macsec_mmd[] = {
		M25_MMD_MACSEC_INGR, M25_MMD_MACSEC_EGR,
	};
	u32 macs = M25_MAC_ENA_CFG_RX_CLK_ENA | M25_MAC_ENA_CFG_TX_CLK_ENA;
	int ret, i;

	for (i = 0; i < ARRAY_SIZE(macsec_mmd); i++) {
		ret = m25_wr32(phydev, macsec_mmd[i], M25_MACSEC_ENA_CFG,
			       M25_MACSEC_ENA_CFG_CLK_ENA |
			       M25_MACSEC_ENA_CFG_SW_RST |
			       M25_MACSEC_ENA_CFG_BYPASS_ENA);
		if (ret < 0)
			return ret;
	}

	/* Receive off on both MACs, transmit still running */
	ret = m25_wr32(phydev, M25_MMD_MAC, M25_LINE_MAC_ENA_CFG,
		       macs | M25_MAC_ENA_CFG_TX_ENA);
	if (ret < 0)
		return ret;
	ret = m25_wr32(phydev, M25_MMD_MAC, M25_HOST_MAC_ENA_CFG,
		       macs | M25_MAC_ENA_CFG_TX_ENA);
	if (ret < 0)
		return ret;

	/* Buffer receive off, drain, then buffer transmit off */
	ret = m25_wr32(phydev, M25_MMD_MAC, M25_FC_ENA_CFG,
		       M25_FC_ENA_CFG_TX_ENA);
	if (ret < 0)
		return ret;
	mdelay(2);
	ret = m25_wr32(phydev, M25_MMD_MAC, M25_FC_ENA_CFG, 0);
	if (ret < 0)
		return ret;

	/* Transmit off, then hold both MACs in reset */
	ret = m25_wr32(phydev, M25_MMD_MAC, M25_LINE_MAC_ENA_CFG, macs);
	if (ret < 0)
		return ret;
	ret = m25_wr32(phydev, M25_MMD_MAC, M25_HOST_MAC_ENA_CFG, macs);
	if (ret < 0)
		return ret;

	ret = m25_wr32(phydev, M25_MMD_MAC, M25_LINE_MAC_ENA_CFG,
		       macs | M25_MAC_ENA_CFG_RX_SW_RST |
		       M25_MAC_ENA_CFG_TX_SW_RST);
	if (ret < 0)
		return ret;

	return m25_wr32(phydev, M25_MMD_MAC, M25_HOST_MAC_ENA_CFG,
			macs | M25_MAC_ENA_CFG_RX_SW_RST |
			M25_MAC_ENA_CFG_TX_SW_RST);
}

/**
 * malibu25_config_fixed() - bring a channel up at a forced speed
 * @phydev: the channel
 * @speed: SPEED_1000, SPEED_10000 or SPEED_25000
 * @line_media: media attached to the line side
 * @host_media: media attached to the host side
 * @idle_source: make the line transmitter emit idles sourced inside the PHY,
 *	so a link partner can achieve block lock while the host side is
 *	unconfigured
 * @line_fec: enable clause 91 RS-FEC on the line side. 25GBASE-CR mandates it,
 *	but it also hides the raw channel from block lock and HI_BER, so it is
 *	opt-in while those remain the bring-up signals.
 *
 * Configures both sides' PCS and SerDes. Does not touch autonegotiation or
 * KR training, and needs no MCU.
 */
int malibu25_config_fixed(struct phy_device *phydev, int speed,
			  enum malibu25_media line_media,
			  enum malibu25_media host_media, bool idle_source,
			  enum malibu25_fec line_fec,
			  enum malibu25_fec host_fec)
{
	const struct malibu25_serdes_conf *sd = m25_serdes_conf(speed);
	int ret;

	if (!sd) {
		printf("%s: addr %d: unsupported speed %d, expected 1000, 10000 or 25000\n",
		       phydev->bus->name, phydev->addr, speed);
		return -EINVAL;
	}
	if (line_media >= MALIBU25_MEDIA_MAX ||
	    host_media >= MALIBU25_MEDIA_MAX)
		return -EINVAL;
	if (line_fec >= MALIBU25_FEC_MAX || host_fec >= MALIBU25_FEC_MAX)
		return -EINVAL;
	/* A copper SFP is a line-side module, and a gigabit one */
	if (host_media == MALIBU25_MEDIA_1000BASE_T ||
	    (line_media == MALIBU25_MEDIA_1000BASE_T && speed != SPEED_1000)) {
		printf("%s: addr %d: 1000BASE-T media is line side and 1G only\n",
		       phydev->bus->name, phydev->addr);
		return -EINVAL;
	}
	/*
	 * 1G runs the 8b/10b PCS1G block, which has no FEC at all, and the
	 * Reed-Solomon code is defined only for 25G. Both checks sit here
	 * with the other input validation so a rejected request cannot
	 * leave traffic stopped part-way through the sequence.
	 */
	if ((line_fec || host_fec) && speed == SPEED_1000) {
		printf("%s: addr %d: 1G has no FEC\n",
		       phydev->bus->name, phydev->addr);
		return -EINVAL;
	}
	if ((line_fec == MALIBU25_FEC_RS || host_fec == MALIBU25_FEC_RS) &&
	    speed != SPEED_25000) {
		printf("%s: addr %d: RS-FEC is a 25G code, not applicable at %dG\n",
		       phydev->bus->name, phydev->addr, speed / 1000);
		return -EINVAL;
	}

	ret = m25_package_config(phydev);
	if (ret < 0)
		return ret;

	ret = malibu25_traffic_stop(phydev);
	if (ret < 0)
		return ret;

	ret = m25_channel_config(phydev);
	if (ret < 0)
		return ret;

	ret = m25_pcs_config_side(phydev, M25_MMD_HOST_PCS, M25_MMD_HOST_KR,
				  M25_MMD_HOST_PMA, speed, false);
	if (ret < 0)
		return ret;
	ret = m25_pcs_config_side(phydev, M25_MMD_LINE_PCS, M25_MMD_LINE_KR,
				  M25_MMD_LINE_PMA, speed,
				  line_media == MALIBU25_MEDIA_1000BASE_T);
	if (ret < 0)
		return ret;

	/* SerDes must be configured after the PCS: it clears the loopback
	 * controls, so anything set before this point would be lost.
	 */
	ret = m25_serdes_config_side(phydev, M25_MMD_HOST_PMA,
				     M25_MMD_HOST_PMA,
				     M25_HOST_SLICE_SERDES_LOS, sd,
				     &malibu25_media[host_media], false, false);
	if (ret < 0)
		return ret;
	ret = m25_serdes_config_side(phydev, M25_MMD_LINE_PMA,
				     M25_MMD_LINE_PMA,
				     M25_LINE_SLICE_SERDES_LOS, sd,
				     &malibu25_media[line_media], false, false);
	if (ret < 0)
		return ret;

	/*
	 * The two sides are independent, which is the point: the reference
	 * board's example runs clause 74 towards the backplane host and the
	 * Reed-Solomon code towards the optical line.
	 */
	ret = m25_fec_config(phydev, M25_MMD_HOST_PMA, M25_MMD_HOST_PCS,
			     host_fec);
	if (ret < 0)
		return ret;
	ret = m25_fec_config(phydev, M25_MMD_LINE_PMA, M25_MMD_LINE_PCS,
			     line_fec);
	if (ret < 0)
		return ret;

	ret = m25_datapath_bypass(phydev);
	if (ret < 0)
		return ret;

	ret = m25_sd_enable(phydev, M25_MMD_LINE_PCS, speed);
	if (ret < 0)
		return ret;
	ret = m25_sd_enable(phydev, M25_MMD_HOST_PCS, speed);
	if (ret < 0)
		return ret;

	if (idle_source) {
		ret = phy_modify_mmd(phydev, M25_MMD_LINE_PMA,
				     M25_LINE_SLICE_H3P_LPBK,
				     M25_H3P_LPBK_ENA | M25_H3P_LPBK_FW_SEL,
				     M25_H3P_LPBK_ENA | M25_H3P_LPBK_FW_SEL);
		if (ret < 0)
			return ret;
	}

	return malibu25_traffic_resume(phydev);
}

/**
 * malibu25_config_line() - bring the line side back up at a forced speed
 * @phydev: the channel, configured before by malibu25_config_fixed()
 * @speed: SPEED_10000 or SPEED_25000, the speed the channel already runs
 * @line_media: media attached to the line side
 * @line_fec: the line side's FEC
 *
 * The line half of malibu25_config_fixed(), for a line whose negotiation did
 * not complete: the firmware has taken the line's FEC over by then, and its
 * negotiation is still enabled. Only the line datapath is held in reset, so a
 * host link running meanwhile stays up; malibu25_config_fixed() would take it
 * down with the line. The steps and their order are config_fixed()'s for the
 * line side; what it sets up once per channel is not repeated.
 */
int malibu25_config_line(struct phy_device *phydev, int speed,
			 enum malibu25_media line_media,
			 enum malibu25_fec line_fec)
{
	const struct malibu25_serdes_conf *sd = m25_serdes_conf(speed);
	int ret;

	if (!sd || speed == SPEED_1000 || line_media >= MALIBU25_MEDIA_MAX ||
	    line_media == MALIBU25_MEDIA_1000BASE_T ||
	    line_fec >= MALIBU25_FEC_MAX ||
	    (line_fec == MALIBU25_FEC_RS && speed != SPEED_25000))
		return -EINVAL;

	ret = phy_modify_mmd(phydev, M25_MMD_LINE_PMA, M25_PMA_SD_DES_RST,
			     M25_PMA_SD_DES_RST_KR_RX,
			     M25_PMA_SD_DES_RST_KR_RX);
	if (ret < 0)
		return ret;
	mdelay(10);
	ret = phy_modify_mmd(phydev, M25_MMD_LINE_PMA, M25_PMA_SD_SER_RST,
			     M25_PMA_SD_SER_RST_KR_TX,
			     M25_PMA_SD_SER_RST_KR_TX);
	if (ret < 0)
		return ret;

	ret = m25_pcs_config_side(phydev, M25_MMD_LINE_PCS, M25_MMD_LINE_KR,
				  M25_MMD_LINE_PMA, speed, false);
	if (ret < 0)
		return ret;
	ret = m25_serdes_config_side(phydev, M25_MMD_LINE_PMA,
				     M25_MMD_LINE_PMA,
				     M25_LINE_SLICE_SERDES_LOS, sd,
				     &malibu25_media[line_media], false, false);
	if (ret < 0)
		return ret;
	ret = m25_fec_config(phydev, M25_MMD_LINE_PMA, M25_MMD_LINE_PCS,
			     line_fec);
	if (ret < 0)
		return ret;
	ret = m25_sd_enable(phydev, M25_MMD_LINE_PCS, speed);
	if (ret < 0)
		return ret;

	ret = phy_modify_mmd(phydev, M25_MMD_LINE_PMA, M25_PMA_SD_SER_RST,
			     M25_PMA_SD_SER_RST_KR_TX, 0);
	if (ret < 0)
		return ret;
	return phy_modify_mmd(phydev, M25_MMD_LINE_PMA, M25_PMA_SD_DES_RST,
			      M25_PMA_SD_DES_RST_KR_RX, 0);
}

/*
 * The 1G equivalent of the block lock line below. Comma alignment stands in
 * for block lock, and the transmit state matters as much as the link bit: the
 * state machine raises link while still exchanging configuration ordered
 * sets. The sticky bits and the link-down count cover the interval since they
 * were last cleared, so they say whether the link has been up throughout
 * rather than just now.
 */
static void m25_dump_pcs1g(struct phy_device *phydev, int pcs_mmd,
			   const char *side)
{
	int lstat, sticky, downs;

	lstat = phy_read_mmd(phydev, pcs_mmd, M25_PCS_CFG_PCS1G_LINK_STATUS);
	sticky = phy_read_mmd(phydev, pcs_mmd, M25_PCS_CFG_PCS1G_STICKY);
	downs = phy_read_mmd(phydev, pcs_mmd, M25_PCS_CFG_PCS1G_LINK_DOWN_CNT);

	printf("  %s PCS1G : sync=%d link=%d xmit_data=%d signal_detect=%d out_of_sync=%d went_down=%d link_downs=%d  (status 0x%04x sticky 0x%04x)\n",
	       side,
	       lstat < 0 ? -1 : !!(lstat & M25_PCS1G_STATUS_SYNC),
	       lstat < 0 ? -1 : !!(lstat & M25_PCS1G_STATUS_LINK_UP),
	       lstat < 0 ? -1 : (((lstat & M25_PCS1G_STATUS_XMIT_MASK) >>
				  M25_PCS1G_STATUS_XMIT_SHIFT) ==
				 M25_PCS1G_XMIT_MODE_DATA),
	       lstat < 0 ? -1 : !!(lstat & M25_PCS1G_STATUS_SIGNAL_DET),
	       sticky < 0 ? -1 : !!(sticky & M25_PCS1G_STICKY_OUT_OF_SYNC),
	       sticky < 0 ? -1 : !!(sticky & M25_PCS1G_STICKY_LINK_DOWN),
	       downs < 0 ? -1 : (int)(downs & M25_PCS1G_LINK_DOWN_CNT_MASK),
	       lstat, sticky);
}

/**
 * malibu25_dump_status() - print SerDes and PCS state for one channel
 *
 * Reports the layers in the order they must come up, so the first failing
 * line localises the problem: lane reset, then PLL and CDR lock, then signal
 * detect, then the PCS. Which PCS is reported follows whichever one the side
 * has enabled, since the two are mutually exclusive and report differently.
 */
void malibu25_dump_status(struct phy_device *phydev)
{
	static const struct {
		const char *name;
		int pma_mmd;
		int pcs_mmd;
	} sides[] = {
		{ "line", M25_MMD_LINE_PMA, M25_MMD_LINE_PCS },
		{ "host", M25_MMD_HOST_PMA, M25_MMD_HOST_PCS },
	};
	int i, stat, cmu_c0, lane_de, lane_c9, lane_c0;
	int baser1, baser2, pcs_stat, stat1, fec_cfg, pcs1g;

	printf("LAN8044 @ addr %d:\n", phydev->addr);

	for (i = 0; i < ARRAY_SIZE(sides); i++) {
		int pma = sides[i].pma_mmd;
		int pcs = sides[i].pcs_mmd;

		stat = phy_read_mmd(phydev, pma, M25_PMA_SD_LANE_STAT_0);

		phy_write_mmd(phydev, pma, M25_CMU_FF, M25_PAGE_CMU);
		cmu_c0 = phy_read_mmd(phydev, pma, M25_CMU_C0);
		phy_write_mmd(phydev, pma, M25_CMU_FF, M25_PAGE_LANE);
		lane_de = phy_read_mmd(phydev, pma, M25_LANE_DE);
		lane_c9 = phy_read_mmd(phydev, pma, M25_LANE_C9);
		lane_c0 = phy_read_mmd(phydev, pma, M25_LANE_C0);

		printf("  %s SerDes: lane_rst_done=%d pma_rst_done=%d pll_locked=%d cdr_locked=%d alos=%d tx_cal_err=%d\n",
		       sides[i].name,
		       stat < 0 ? -1 : !!(stat & M25_PMA_SD_LANE_STAT_LANE_DONE),
		       stat < 0 ? -1 : !!(stat & M25_PMA_SD_LANE_STAT_PMA_DONE),
		       cmu_c0 < 0 ? -1 : !(cmu_c0 & M25_CMU_C0_PLL_LOL_UDL),
		       lane_de < 0 ? -1 : !(lane_de & M25_LANE_DE_LOL),
		       lane_c9 < 0 ? -1 : !!(lane_c9 & M25_LANE_C9_ALOS),
		       lane_c0 < 0 ? -1 : !!(lane_c0 & M25_LANE_C0_TX_CAL_ERR));

		pcs1g = phy_read_mmd(phydev, pcs, M25_PCS_CFG_PCS1G_CFG);
		if (pcs1g > 0 && pcs1g & M25_PCS1G_CFG_PCS_ENA) {
			m25_dump_pcs1g(phydev, pcs, sides[i].name);
			continue;
		}

		baser1 = phy_read_mmd(phydev, pcs, M25_PCS25G_BASER_STATUS1);
		baser2 = phy_read_mmd(phydev, pcs, M25_PCS25G_BASER_STATUS2);
		pcs_stat = phy_read_mmd(phydev, pcs, M25_PCS_CFG_PCS25G_STATUS);
		stat1 = phy_read_mmd(phydev, pcs, M25_PCS25G_STATUS1);

		printf("  %s PCS   : block_lock=%d high_ber=%d rx_link=%d align_done=%d  (baser1 0x%04x status 0x%04x stat1 0x%04x)\n",
		       sides[i].name,
		       baser1 < 0 ? -1 : !!(baser1 & M25_BASER_STATUS1_BLOCK_LOCK),
		       baser1 < 0 ? -1 : !!(baser1 & M25_BASER_STATUS1_HIGH_BER),
		       stat1 < 0 ? -1 : !!(stat1 & M25_PCS25G_STATUS1_RX_LINK),
		       pcs_stat < 0 ? -1 : !!(pcs_stat & M25_PCS25G_STATUS_ALIGN_DONE),
		       baser1, pcs_stat, stat1);

		if (baser2 >= 0)
			printf("  %s errors: errored_blocks=%lu ber_count=%lu\n",
			       sides[i].name,
			       (unsigned long)(baser2 & M25_BASER_STATUS2_ERR_CNT_MASK),
			       (unsigned long)((baser2 & M25_BASER_STATUS2_BER_CNT_MASK) >> 8));

		/*
		 * Only worth printing where RS-FEC is running, since with it
		 * off the counters are meaningless and the PCS lines above
		 * already say everything. Reading them clears them, so each
		 * figure covers the interval since the previous read.
		 */
		fec_cfg = phy_read_mmd(phydev, pma, M25_RSFEC_CFG);
		if (fec_cfg > 0 && fec_cfg & M25_FEC91_ENA) {
			struct m25_fec_counters c;

			if (!m25_fec_counters(phydev, pma, &c))
				printf("  %s rs-fec: fec_align=%d high_ser=%d amps_lock=0x%x corrected=%lu uncorrected=%lu symbol_errors=%lu\n",
				       sides[i].name,
				       !!(c.status & M25_RSFEC_STATUS_FEC_ALIGN),
				       !!(c.status & M25_RSFEC_STATUS_HIGH_SER),
				       (unsigned int)((c.status &
					M25_RSFEC_STATUS_AMPS_LOCK) >> 8),
				       (unsigned long)c.corrected,
				       (unsigned long)c.uncorrected,
				       (unsigned long)c.symbol_errors);
		}
	}
}

/*
 * The chip's packet BIST monitor. Its registers live in MMD 9 at 0xe9xx, a
 * block of their own rather than part of the host PMA that shares the MMD.
 */
#define M25_PKT_MON_CFG			0xe914
#define M25_PKT_MON_CFG_ENABLE		BIT(0)
#define M25_PKT_MON_RST			0xe915
#define M25_PKT_MON_RST_ALL		BIT(0)
#define M25_PKT_MON_UPDATE		0xe901
#define M25_PKT_MON_UPDATE_CNTR		BIT(0)
#define M25_PKT_MON_GOOD_LSW		0xe916
#define M25_PKT_MON_BAD_LSW		0xe918
#define M25_PKT_MON_FRAG_LSW		0xe91a
#define M25_PKT_MON_LFAULT_LSW		0xe91c
#define M25_PKT_MON_BER_LSW		0xe91e
#define M25_MMD_PKT_BIST		0x9

int malibu25_pkt_mon_enable(struct phy_device *phydev, bool enable)
{
	return phy_modify_mmd(phydev, M25_MMD_PKT_BIST, M25_PKT_MON_CFG,
			      M25_PKT_MON_CFG_ENABLE,
			      enable ? M25_PKT_MON_CFG_ENABLE : 0);
}

/*
 * One side's 64b/66b error counters: errored blocks (8-bit) and the BER
 * counter (6-bit). Both clear on read and saturate, so the first read after an
 * event gives the count since the previous read, capped -- which is what a
 * before/after bracket around a burst wants.
 */
int malibu25_block_errors(struct phy_device *phydev, bool line,
			  u32 *errored, u32 *ber)
{
	int val;

	val = phy_read_mmd(phydev, line ? M25_MMD_LINE_PCS : M25_MMD_HOST_PCS,
			   M25_PCS25G_BASER_STATUS2);
	if (val < 0)
		return val;

	*errored = val & M25_BASER_STATUS2_ERR_CNT_MASK;
	*ber = (val & M25_BASER_STATUS2_BER_CNT_MASK) >> 8;

	return 0;
}

int malibu25_pkt_mon_clear(struct phy_device *phydev)
{
	int ret;

	ret = phy_modify_mmd(phydev, M25_MMD_PKT_BIST, M25_PKT_MON_RST,
			     M25_PKT_MON_RST_ALL, M25_PKT_MON_RST_ALL);
	if (ret < 0)
		return ret;

	return phy_modify_mmd(phydev, M25_MMD_PKT_BIST, M25_PKT_MON_RST,
			      M25_PKT_MON_RST_ALL, 0);
}

/* Each count is a 16-bit pair, low word first. */
static int m25_pkt_mon_cnt(struct phy_device *phydev, u16 lsw, u32 *out)
{
	int lo, hi;

	lo = phy_read_mmd(phydev, M25_MMD_PKT_BIST, lsw);
	if (lo < 0)
		return lo;
	hi = phy_read_mmd(phydev, M25_MMD_PKT_BIST, lsw + 1);
	if (hi < 0)
		return hi;

	*out = ((u32)hi << 16) | (u16)lo;

	return 0;
}

int malibu25_pkt_mon_read(struct phy_device *phydev,
			  struct malibu25_pkt_counters *c)
{
	static const struct {
		u16 lsw;
		size_t off;
	} regs[] = {
		{ M25_PKT_MON_GOOD_LSW,   offsetof(struct malibu25_pkt_counters, good_crc) },
		{ M25_PKT_MON_BAD_LSW,    offsetof(struct malibu25_pkt_counters, bad_crc) },
		{ M25_PKT_MON_FRAG_LSW,   offsetof(struct malibu25_pkt_counters, fragmented) },
		{ M25_PKT_MON_LFAULT_LSW, offsetof(struct malibu25_pkt_counters, lfault) },
		{ M25_PKT_MON_BER_LSW,    offsetof(struct malibu25_pkt_counters, ber) },
	};
	int ret, i;

	/*
	 * Freeze the counters for the readback, as the reference does: without
	 * it the two halves of a count can come from either side of an update.
	 */
	ret = phy_modify_mmd(phydev, M25_MMD_PKT_BIST, M25_PKT_MON_UPDATE,
			     M25_PKT_MON_UPDATE_CNTR, M25_PKT_MON_UPDATE_CNTR);
	if (ret < 0)
		return ret;

	for (i = 0; i < ARRAY_SIZE(regs); i++) {
		ret = m25_pkt_mon_cnt(phydev, regs[i].lsw,
				      (u32 *)((u8 *)c + regs[i].off));
		if (ret < 0)
			break;
	}

	phy_modify_mmd(phydev, M25_MMD_PKT_BIST, M25_PKT_MON_UPDATE,
		       M25_PKT_MON_UPDATE_CNTR, 0);

	return ret < 0 ? ret : 0;
}

static int lan8044_probe(struct phy_device *phydev)
{
	int val;

	val = phy_read_mmd(phydev, M25_MMD_GLOBAL, M25_DEVICE_ID_REG);
	if (val < 0)
		return val;

	if (val != M25_DEVICE_ID_EXPECTED)
		printf("%s: addr %d: LAN8044 DEVICE_ID_REG mismatch: 0x%04x (expected 0x%04x)\n",
		       phydev->bus->name, phydev->addr, val,
		       M25_DEVICE_ID_EXPECTED);

	return 0;
}

/*
 * The rate and the host side's FEC belong to the switch port, which has to
 * match them, so the switch driver calls malibu25_config_fixed() itself with
 * those and the line side's media and FEC from this PHY's devicetree node.
 * .config therefore does nothing; it runs on every network start, where a
 * reconfiguration would restart both SerDes each time.
 */
static int lan8044_config(struct phy_device *phydev)
{
	return 0;
}

/*
 * Which speed the channel was configured for is not recorded anywhere -- there
 * is no private state and .config does not set it -- so read it back out of
 * the hardware. The two PCS enables are mutually exclusive by construction and
 * PCS_ENA is a plain enable bit, so PCS1G_CFG settles 1G reliably. Above that,
 * PCS25G_CONTROL1.SPEED_SELECTION cannot be used: the register is documented
 * as a status mirror of VENDOR_PCS_MODE.HI_BER25/FEC91, not of what was
 * written, and m25_pcs25g_config_side() clears HI_BER25 at both 10G and 25G
 * whenever FEC is off, so it always reads back as 10G. The PLL feedback
 * divider has a distinct value at each speed instead. Returns 0 if neither
 * PCS is enabled, which is the state before malibu25_config_fixed() has run.
 */
static int m25_active_speed(struct phy_device *phydev)
{
	int val, div;

	val = phy_read_mmd(phydev, M25_MMD_LINE_PCS, M25_PCS_CFG_PCS1G_CFG);
	if (val < 0)
		return val;
	if (val & M25_PCS1G_CFG_PCS_ENA)
		return SPEED_1000;

	val = phy_read_mmd(phydev, M25_MMD_LINE_PCS, M25_PCS_CFG_PCS25G_CFG);
	if (val < 0)
		return val;
	if (!(val & M25_PCS25G_CFG_PCS25G_ENA))
		return 0;

	val = phy_write_mmd(phydev, M25_MMD_LINE_PMA, M25_CMU_FF, M25_PAGE_CMU);
	if (val < 0)
		return val;
	div = phy_read_mmd(phydev, M25_MMD_LINE_PMA, M25_CMU(0x0e));
	val = phy_write_mmd(phydev, M25_MMD_LINE_PMA, M25_CMU_FF, M25_PAGE_LANE);
	if (val < 0)
		return val;
	if (div < 0)
		return div;

	if ((div & GENMASK(3, 0)) == 0x0f)
		return SPEED_25000;

	return SPEED_10000;
}

/*
 * Link up on one side at 1G. Reporting link up is not enough on its own: the
 * state machine raises it while still exchanging configuration ordered sets,
 * so the transmit state has to say data as well.
 *
 * In SGMII that is still only the link to the copper SFP's PHY, which is up
 * whenever the module has power, cable or not. The cable's state arrives in
 * the PHY's SGMII word, so it is read from there too.
 */
static int m25_pcs1g_link(struct phy_device *phydev, int pcs_mmd)
{
	int val;

	val = phy_read_mmd(phydev, pcs_mmd, M25_PCS_CFG_PCS1G_LINK_STATUS);
	if (val < 0)
		return val;

	if (!(val & M25_PCS1G_STATUS_LINK_UP))
		return 0;
	if (((val & M25_PCS1G_STATUS_XMIT_MASK) >>
	     M25_PCS1G_STATUS_XMIT_SHIFT) != M25_PCS1G_XMIT_MODE_DATA)
		return 0;

	val = phy_read_mmd(phydev, pcs_mmd, M25_PCS_CFG_PCS1G_MODE_CFG);
	if (val < 0)
		return val;
	if (!(val & M25_PCS1G_MODE_SGMII_ENA))
		return 1;

	val = phy_read_mmd(phydev, pcs_mmd, M25_PCS_CFG_PCS1G_ANEG_STATUS_1);
	if (val < 0)
		return val;

	return !!(val & M25_PCS1G_SGMII_LINK_UP);
}

/* Block lock on one side at 10G/25G */
static int m25_pcs25g_link(struct phy_device *phydev, int pcs_mmd)
{
	int val;

	val = phy_read_mmd(phydev, pcs_mmd, M25_PCS_CFG_PCS25G_STATUS);
	if (val < 0)
		return val;

	return !!(val & M25_PCS25G_STATUS_BLOCK_LOCK);
}

/*
 * One side's link at 10G or 25G, reading whichever indicator that side's FEC
 * leaves meaningful.
 *
 * With the Reed-Solomon code on, clause 91 corrects ahead of the PCS and block
 * lock stops reporting the channel -- a working FEC link reads block_lock 0 --
 * so codeword alignment is the signal instead. Clause 74 decodes below the PCS
 * and block lock still applies.
 */
static int m25_side_link(struct phy_device *phydev, int pma_mmd, int pcs_mmd)
{
	enum malibu25_fec fec;
	int ret, val;

	ret = m25_read_fec(phydev, pma_mmd, &fec);
	if (ret < 0)
		return ret;

	if (fec != MALIBU25_FEC_RS)
		return m25_pcs25g_link(phydev, pcs_mmd);

	val = phy_read_mmd(phydev, pma_mmd, M25_RSFEC_STATUS);
	if (val < 0)
		return val;

	return !!(val & M25_RSFEC_STATUS_FEC_ALIGN);
}

/**
 * malibu25_port_info() - summarise one channel's mode and link state
 * @phydev: the channel
 * @info: filled in on success
 *
 * Reads everything back from the hardware, so it is valid for a channel this
 * driver did not configure. speed comes out 0 when neither PCS is enabled,
 * which is how an untouched channel reads.
 *
 * With RS-FEC enabled on the line side, clause 91 corrects ahead of the PCS,
 * so block lock and HI_BER stop reporting the channel: line_up then comes
 * from codeword alignment instead, and line_high_ber is left clear rather
 * than reporting a bit that no longer means anything. Without FEC, line_up
 * is block lock and line_high_ber is live.
 */
int malibu25_port_info(struct phy_device *phydev,
		       struct malibu25_port_info *info)
{
	int val, ret;

	memset(info, 0, sizeof(*info));

	info->speed = m25_active_speed(phydev);
	if (info->speed < 0)
		return info->speed;

	ret = m25_read_fec(phydev, M25_MMD_LINE_PMA, &info->line_fec);
	if (ret < 0)
		return ret;
	ret = m25_read_fec(phydev, M25_MMD_HOST_PMA, &info->host_fec);
	if (ret < 0)
		return ret;

	if (info->speed == SPEED_1000) {
		val = phy_read_mmd(phydev, M25_MMD_LINE_PCS,
				   M25_PCS_CFG_PCS1G_MODE_CFG);
		if (val < 0)
			return val;
		info->line_sgmii = !!(val & M25_PCS1G_MODE_SGMII_ENA);
	}

	val = phy_read_mmd(phydev, M25_MMD_LINE_KR, M25_KR_AN_CFG0);
	if (val < 0)
		return val;
	info->aneg = !!(val & M25_KR_AN_CFG0_AN_ENABLE);

	if (info->aneg) {
		val = phy_read_mmd(phydev, M25_MMD_LINE_KR, M25_KR_AN_STS0);
		if (val < 0)
			return val;
		info->aneg_complete = !!(val & M25_KR_AN_STS0_AN_COMPLETE);

		val = phy_read_mmd(phydev, M25_MMD_LINE_KR, M25_KR_AN_STS1);
		if (val < 0)
			return val;
		info->aneg_hcd = val & M25_KR_AN_STS1_HCD_MASK;

		switch (info->aneg_hcd) {
		case M25_KR_HCD_25G_KR:
		case M25_KR_HCD_25G_KR_S:
			info->aneg_speed = SPEED_25000;
			break;
		case M25_KR_HCD_10G_KR:
			info->aneg_speed = SPEED_10000;
			break;
		case M25_KR_HCD_1G_KX:
			info->aneg_speed = SPEED_1000;
			break;
		default:
			info->aneg_speed = 0;
			break;
		}
	}

	if (!info->speed)
		return 0;

	if (info->speed == SPEED_1000) {
		val = m25_pcs1g_link(phydev, M25_MMD_LINE_PCS);
		if (val < 0)
			return val;
		info->line_up = !!val;

		val = m25_pcs1g_link(phydev, M25_MMD_HOST_PCS);
		if (val < 0)
			return val;
		info->host_up = !!val;

		return 0;
	}

	/*
	 * With the Reed-Solomon code on, block lock stops being a link signal
	 * -- a perfectly good FEC link reads block_lock 0 -- so take the link
	 * from codeword alignment instead and leave HI_BER clear, because the
	 * PCS no longer sees the raw channel.
	 *
	 * Clause 74 is not treated that way: it decodes below the PCS and
	 * block lock still applies. That is reasoning from where the sublayer
	 * sits rather than a bench measurement, so if a clause-74 link ever
	 * reports down while carrying traffic, this is the first place to
	 * look.
	 */
	if (info->line_fec == MALIBU25_FEC_RS) {
		val = phy_read_mmd(phydev, M25_MMD_LINE_PMA, M25_RSFEC_STATUS);
		if (val < 0)
			return val;
		info->line_up = !!(val & M25_RSFEC_STATUS_FEC_ALIGN);
	} else {
		val = m25_pcs25g_link(phydev, M25_MMD_LINE_PCS);
		if (val < 0)
			return val;
		info->line_up = !!val;

		val = phy_read_mmd(phydev, M25_MMD_LINE_PCS,
				   M25_PCS_CFG_PCS25G_STATUS);
		if (val < 0)
			return val;
		info->line_high_ber = !!(val & M25_PCS25G_STATUS_HI_BER);
	}

	val = m25_pcs25g_link(phydev, M25_MMD_HOST_PCS);
	if (val < 0)
		return val;
	info->host_up = !!val;

	return 0;
}

static int lan8044_startup(struct phy_device *phydev)
{
	int speed, line, host;

	speed = m25_active_speed(phydev);
	if (speed < 0)
		return speed;

	if (speed == SPEED_1000) {
		line = m25_pcs1g_link(phydev, M25_MMD_LINE_PCS);
		host = m25_pcs1g_link(phydev, M25_MMD_HOST_PCS);
	} else {
		line = m25_side_link(phydev, M25_MMD_LINE_PMA,
				     M25_MMD_LINE_PCS);
		host = m25_side_link(phydev, M25_MMD_HOST_PMA,
				     M25_MMD_HOST_PCS);
	}
	if (line < 0 || host < 0)
		return -EIO;

	phydev->link = speed && line && host;
	phydev->speed = speed;
	phydev->duplex = DUPLEX_FULL;

	return 0;
}

U_BOOT_PHY_DRIVER(lan8044) = {
	.name		= "Microchip LAN8044",
	.uid		= 0x00221680,
	.mask		= 0x00fffff0,
	.features	= PHY_10G_FEATURES,
	.probe		= lan8044_probe,
	.config		= lan8044_config,
	.startup	= lan8044_startup,
};
