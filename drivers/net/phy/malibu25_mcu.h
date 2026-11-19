/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Mailbox register and packet-format definitions for the LAN8044's on-die
 * MCU. Layout and constants come from Microchip's own mailbox header
 * (lan80xx_mcu.h) and DOS-05247 section 8.3.1 ("Request Packet Format").
 *
 * The vendor driver's registers here are 32-bit ("is32"), reached over
 * clause-45 MDIO as two consecutive 16-bit registers, translated from their
 * logical address as physical = 0xd800 | ((logical - 0xd800) << 1) -- read
 * directly out of the vendor's own address-mapping function
 * (lan80xx_get_base_adr(), lan80xx_private.c), not inferred. Applied to each
 * register's own logical address (MAILBOX_CMD_ADDR 0xd800, MAILBOX_RESP_ADDR
 * 0xd900, MAILBOX_FLAG_REGISTER 0xda00, MAILBOX_MCU_INTR_MASK_REGISTER
 * 0xda01, MAILBOX_HOST_INTR_MASK_REGISTER 0xda02), this gives the physical
 * pairs below; CMD_BASE and RESP_BASE hold sequential 32-bit words rather
 * than a single register, so each word gets its own pair two addresses on
 * from the last. Confirmed live end to end: a full send/receive round trip
 * against the DFU-mode bootloader.
 *
 * Each 32-bit register commits atomically on the low-half write, using
 * whatever high half was most recently staged -- write high before low, or
 * every word's committed high half ends up one word behind what was written
 * for it (see m25_mcu_write32() in malibu25_mcu.c).
 */

#ifndef _MALIBU25_MCU_H_
#define _MALIBU25_MCU_H_

/* Sequential 32-bit words: word W is at BASE + 2*W (lo), + 2*W + 1 (hi) */
#define M25_MCU_MAILBOX_CMD_BASE	0xd800
#define M25_MCU_MAILBOX_RESP_BASE	0xda00

#define M25_MCU_MAILBOX_FLAG_LO		0xdc00
#define M25_MCU_MAILBOX_FLAG_HI		0xdc01
#define M25_MCU_MAILBOX_MCU_MASK_LO	0xdc02
#define M25_MCU_MAILBOX_MCU_MASK_HI	0xdc03
#define M25_MCU_MAILBOX_HOST_MASK_LO	0xdc04
#define M25_MCU_MAILBOX_HOST_MASK_HI	0xdc05

/* Write side: set/clear specific bits, not a plain read-modify-write */
#define M25_MCU_FLAG_SET_REQUEST	0x00010000UL	/* host request pending */
#define M25_MCU_FLAG_SET_LAST_PKT	0x00800000UL	/* last DFU packet sent */
#define M25_MCU_FLAG_CLEAR_REQUEST	0x01000000UL
#define M25_MCU_FLAG_CLEAR_RESPONSE	0x02000000UL
#define M25_MCU_FLAG_CLEAR_FIRST_PKT	0x40000000UL

/* Read side: live MCU-driven status, all in the low half */
#define M25_MCU_FLAG_HOST_INTR		0x00000002UL	/* response ready */
#define M25_MCU_FLAG_MCU_READY		0x00000004UL	/* app firmware up */
#define M25_MCU_FLAG_DFU_FIRST_PKT	0x00000040UL
#define M25_MCU_FLAG_DFU_LAST_PKT	0x00000080UL

#define M25_MCU_MASK_INTR_ENABLE	0x00000001UL

/* Request Packet Format, DOS-05247 8.3.1 */
#define M25_MCU_PKT_HDR_LEN		4
#define M25_MCU_PKT_CRC_LEN		2
#define M25_MCU_PKT_MAX_PAYLOAD		1018
#define M25_MCU_PKT_MAX_LEN		(M25_MCU_PKT_HDR_LEN + \
					 M25_MCU_PKT_MAX_PAYLOAD + \
					 M25_MCU_PKT_CRC_LEN)
#define M25_MCU_PKT_RESERVED		0xff

#define M25_MCU_CRC_INIT		0xffff

/* Response packet ID is the request ID plus one of these */
#define M25_MCU_RESP_ACK		0x80
#define M25_MCU_RESP_NACK		0x81

/*
 * Commands this driver issues. The DFU-mode bootloader answers only
 * DFU_UPDATE and MEM_READ; GET_DEVICE_INFO and the KR commands only make
 * sense once application firmware is running.
 *
 * The vendor declares these as an enum with only two explicit anchors, so
 * the KR values below were resolved by compiling that enum rather than
 * counting its members; the same computation reproduces MEM_READ and
 * DFU_UPDATE, which this driver has already proven on hardware.
 */
#define M25_MCU_CMD_GET_DEVICE_INFO	0x00
#define M25_MCU_CMD_MEM_READ		0x06
#define M25_MCU_CMD_DFU_UPDATE		0x0b
#define M25_MCU_CMD_RESTART_ANEG	0x12
#define M25_MCU_CMD_SET_ANEGKR_CFG	0x13
/*
 * The counterpart of the above, and the one KR command the vendor's own
 * driver never issues -- it appears in their mailbox command enum and
 * nowhere else in their tree. Request and response shapes were therefore
 * established on hardware rather than read off a header:
 *
 * It takes NO request payload, unlike every other KR command. Sending
 * any payload at all is refused with error 0x12, including the one-byte
 * channel/side select the SET, ENABLE and RESTART commands all take. A
 * command ID that exists in no enum is refused with 0x10 instead, which
 * is how 0x12 is known to be a complaint about the request rather than
 * an unimplemented command.
 *
 * The response is a fixed 32-byte table: eight little-endian
 * configuration words, one per port, indexed exactly as the port mask
 * is -- line channels 0-3 then host channels 0-3. Confirmed by setting
 * one port at a time and watching the corresponding word appear.
 */
#define M25_MCU_CMD_GET_ANEGKR_CFG	0x14
#define M25_MCU_CMD_ANEGKR_ENABLE	0x18
#define M25_MCU_CMD_ENABLE_KR_LOG	0x16
#define M25_MCU_CMD_RESET_KR_LOG	0x17

/*
 * Strap/reset registers, a second copy of malibu25_cmd.c's
 * LAN8044_STRAP_OVERRIDE_REG and friends under this driver's own naming --
 * deliberately not shared. malibu_mcu/malibu_mcu_start stay raw,
 * dependency-free diagnostics; this is the real driver path, and the two
 * are meant to stay decoupled.
 */
#define M25_MCU_STRAP_OVERRIDE_REG	0x201
#define M25_MCU_STRAP_DFU		BIT(0)
#define M25_MCU_STRAP_SERDES_INIT	BIT(1)
#define M25_MCU_BLOCK_LVL_SOFT_RESET2	0x203
#define M25_MCU_SW_RESET_MCU		0x02
#define M25_MCU_BOOT_STATUS_REG		0x1e0
#define M25_MCU_BOOT_STS_DFU_MODE	0x12

/*
 * Four speculative reads before streaming starts, results unused --
 * erratum UNG_MALIBU_25G-2476. Unexplained in the vendor source beyond a
 * one-line comment; ported anyway, since it is cheap and the vendor does
 * it unconditionally.
 */
#define M25_MCU_UNG_2476_ADDR_0		0x00040000
#define M25_MCU_UNG_2476_ADDR_1		0x00050000
#define M25_MCU_UNG_2476_ADDR_2		0x00060000
#define M25_MCU_UNG_2476_ADDR_3		0x00070000

/* Signature-verify result of the just-streamed image */
#define M25_MCU_DFU_STATUS_ADDR		0x00080004
#define M25_MCU_DFU_SIGN_FAIL		BIT(3)

/*
 * POST1: the vendor's post-streaming init the MCU will not switch to
 * running firmware without. Confirmed no mailbox interaction -- plain and
 * is32 CSR access throughout, same as the rest of this file. This board is
 * confirmed A1 silicon, which always takes the plain RAM_INIT sub-path
 * (never the BIST self-test), so that is the only path ported.
 *
 * MMDs this driver has not needed before -- MACsec ingress/egress:
 */
#define M25_MMD_MACSEC_INGR		0x8
#define M25_MMD_MACSEC_EGR		0x1f

/* LINE_SLICE:SLICE_CONFIG, MMD 1 (M25_MMD_LINE_PMA), plain */
#define M25_MCU_SLICE_CONFIG		0x8120
#define M25_MCU_SLICE_CONFIG_MAC_RETIME	BIT(7)
#define M25_MCU_SLICE_CONFIG_BIST_CLK	BIT(8)

/* LINE_SLICE:LINE_RAM_INIT / _BUSY, MMD 1, plain */
#define M25_MCU_LINE_RAM_INIT		0x8170
#define M25_MCU_LINE_RAM_INIT_BUSY	0x8171

/*
 * MAC_ENA_CFG, is32 -- MMD 3 (M25_MMD_LINE_PCS), also used for HOST_MAC/
 * LINE_MAC/MAC_FC_BUFFER at these addresses, distinct from the PCS25G/
 * PCS_CFG registers this driver already has on the same MMD.
 */
#define M25_MCU_HOST_MAC_ENA_LO		0xf100
#define M25_MCU_LINE_MAC_ENA_LO		0xf300
#define M25_MCU_MAC_ENA_RX_RST		BIT(8)
#define M25_MCU_MAC_ENA_TX_RST		BIT(12)

/* MACSEC_ENA_CFG, is32, same offset on both the ingress and egress MMD */
#define M25_MCU_MACSEC_ENA_LO		0x1880
#define M25_MCU_MACSEC_SW_RST		BIT(1)

/* MAC_FC_BUFFER ingress/egress ECC_CTL, is32, MMD 3 */
#define M25_MCU_FC_INGR_ECC_LO		0xf040
#define M25_MCU_FC_EGR_ECC_LO		0xf080
#define M25_MCU_FC_ECC_SWRST		BIT(2)

/*
 * Package-level and per-channel POST1 status, MMD 0x1e (M25_MMD_GLOBAL),
 * plain. The per-channel registers are this base plus channel_id -- 0-3,
 * caller-supplied (see malibu25_mcu_dfu_boot()), not hardware-readable:
 * the vendor's own channel_id comes from board/config data its own
 * framework wrote into a scratch register earlier, which this driver has
 * no equivalent of and does not need -- the caller already knows which
 * channel is which from how it connected.
 */
#define M25_MCU_P1_STATUS		0x80
#define M25_MCU_P1_DONE			BIT(0)
#define M25_MCU_P1_SLICE0_PASS		BIT(1)	/* shift left by channel_id */
#define M25_MCU_P1_BIST_BYPASS		BIT(15)
#define M25_MCU_P1_INIT_STATUS_BASE	0x89
#define M25_MCU_P1_TRIGGER		0x7ff

/*
 * Clause-73 KR autonegotiation. The MCU firmware runs the whole
 * clause-72/73 state machine, so the host's part is one config packet, an
 * enable and a restart -- there is no state machine here.
 *
 * SET_ANEGKR_CFG carries five bytes: byte 0 selects which channels and
 * sides the config applies to, bytes 1-4 are the advertisement word below,
 * little endian. ANEGKR_ENABLE and RESTART_ANEG take byte 0 alone.
 */
#define M25_MCU_KR_SIDE_LINE_SHIFT	0	/* + channel, bits 0-3 */
#define M25_MCU_KR_SIDE_HOST_SHIFT	4	/* + channel, bits 4-7 */
#define M25_MCU_KR_CFG_LEN		5
#define M25_MCU_KR_SEL_LEN		1

#define M25_MCU_KR_ADV_10G_FEC_REQ	BIT(0)
#define M25_MCU_KR_ADV_10G_FEC_ABIL	BIT(1)
#define M25_MCU_KR_ADV_25G_RFEC_REQ	BIT(2)
#define M25_MCU_KR_ADV_25G_RSFEC_REQ	BIT(3)
#define M25_MCU_KR_ADV_1G		BIT(4)
#define M25_MCU_KR_ADV_10G		BIT(5)
#define M25_MCU_KR_ADV_25G_KR_S		BIT(6)
#define M25_MCU_KR_ADV_25G_KR		BIT(7)
#define M25_MCU_KR_ADV_NP_ENABLE	BIT(8)
#define M25_MCU_KR_ADV_NP_25G_KR	BIT(9)
#define M25_MCU_KR_ADV_NP_25G_CR	BIT(10)
/*
 * Clause 91 is RS-FEC and clause 74 is BASE-R, so these two match the
 * vendor's own KR_PORT_CONF struct (bNP_f1_91_fec at 11, bNP_f2_74_fec at
 * 12) and its code. Only its comment block has the two swapped.
 */
#define M25_MCU_KR_ADV_NP_RS_FEC	BIT(11)
#define M25_MCU_KR_ADV_NP_R_FEC		BIT(12)
/*
 * Hand highest-common-denominator resolution to the MCU instead of letting
 * the hardware do it. The vendor's KR_PORT_CONF struct calls this
 * bFWhcd_resolve and its API documents a matching fw_resolve config flag,
 * but lan80xx_kr_aneg_enable() never packs it into the payload -- so their
 * own CLI's "fw-res" option does nothing. The arbitration state machine has
 * a WAIT_FW_RES state that is unreachable without it.
 */
#define M25_MCU_KR_ADV_FW_HCD_RES	BIT(13)
/*
 * Four bits the vendor's KR_PORT_CONF struct documents but which no
 * vendor code ever sets -- grepping their whole tree for each field name
 * finds only the struct definition itself. All four are therefore
 * unproven against this firmware, and are here so they can be tried.
 * bSerdes_64bit_mode is the interesting one for 25G, which needs 64b/66b
 * coding: AN_CFG1 reads SYNC10G_SEL = External, i.e. the firmware expects
 * that sync from the PCS, and nothing on the autonegotiation path
 * configures the PCS.
 */
#define M25_MCU_KR_ADV_SERDES_64BIT	BIT(14)
#define M25_MCU_KR_ADV_ANEG_ENABLE	BIT(15)
/*
 * Bypass training at the position the vendor's struct names, as against
 * BIT(18) below, which is the position their shipping code writes. Setting
 * BIT(18) has since been measured not to affect training in either
 * direction -- exactly what the struct predicts if the code carries a
 * two-bit offset -- so this is the position worth testing.
 */
#define M25_MCU_KR_ADV_BYPASS_TRAIN_B16	BIT(16)
#define M25_MCU_KR_ADV_BER_ENABLE	BIT(17)
/*
 * Bit position taken from the vendor's shipping code, which is what has
 * actually run against this firmware. Its own KR_PORT_CONF struct instead
 * puts bypass-training at bit 16 and eye-height-enable here at 18 --
 * verified by compiling the struct. Bench measurement has since shown
 * this bit does not affect training either way, which is the struct's
 * prediction rather than the code's, so BIT(16) above is the more likely
 * control of the two. Kept because it is what the vendor ships and the
 * conflict is still open with Microchip.
 */
#define M25_MCU_KR_ADV_BYPASS_TRAIN	BIT(18)

/*
 * KR status, plain 16-bit registers on the KR MMDs (M25_MMD_LINE_KR,
 * M25_MMD_HOST_KR) -- no mailbox round trip, and host and line are
 * independent hardware instances of the same register set.
 */
#define M25_KR_AN_STS0			0x1
#define M25_KR_AN_STS0_PARDETFLT	BIT(9)
#define M25_KR_AN_STS0_PG_RCVD		BIT(6)
#define M25_KR_AN_STS0_AN_COMPLETE	BIT(5)
#define M25_KR_AN_STS0_REM_FLT		BIT(4)
#define M25_KR_AN_STS0_LINKSTAT		BIT(2)

#define M25_KR_BP_ETH_STS		0x30
#define M25_KR_BP_STS_NEG_25G_KR	BIT(13)
#define M25_KR_BP_STS_NEG_25G_KR_S	BIT(12)
#define M25_KR_BP_STS_NEG_RS_FEC	BIT(7)
#define M25_KR_BP_STS_NEG_R_FEC		BIT(4)
#define M25_KR_BP_STS_NEG_10G_KR	BIT(3)
#define M25_KR_BP_STS_NEG_1G_KX		BIT(1)

/*
 * Negotiated highest common denominator, plus the two bits that explain a
 * failure. The vendor's own CLI demo polls this rather than BP_ETH_STS.
 */
#define M25_KR_AN_STS1			0x8032
#define M25_KR_AN_STS1_KR_ACTV		BIT(8)
#define M25_KR_AN_STS1_NONCE_MATCH	BIT(5)
#define M25_KR_AN_STS1_INCP_LINK	BIT(4)
#define M25_KR_AN_STS1_HCD_MASK		GENMASK(3, 0)
#define M25_KR_HCD_25G_KR		7
#define M25_KR_HCD_25G_KR_S		8
#define M25_KR_HCD_10G_KR		9
#define M25_KR_HCD_1G_KX		13

/*
 * Link-training status. The vendor driver never reads this -- its firmware
 * drives training internally and the host only sees AN_COMPLETE -- but it
 * is what separates "training never started" from "training ran and
 * failed", so it is worth having when a negotiation does not complete.
 */
#define M25_KR_PMD_STS			0x97
#define M25_KR_PMD_STS_TR_FAIL		BIT(3)
#define M25_KR_PMD_STS_STPROT		BIT(2)	/* start-up in progress */
#define M25_KR_PMD_STS_FRLOCK		BIT(1)	/* training frame lock */
#define M25_KR_PMD_STS_RCVR_RDY		BIT(0)

/*
 * KR/ANEG logging. The firmware keeps its own timestamped trace of the
 * negotiation and training state machines in MCU data RAM: one region,
 * split evenly between however many channel/side pairs have logging
 * enabled. It is read with plain MEM_READ, so it needs no new transport --
 * only the enable command and a record walk.
 *
 * The region runs to exactly the top of MCU data RAM (0x87000 + 0x9000 =
 * 0x90000), which is what bounds it. Partitions are handed out in ascending
 * order of the enabled-port mask: line channels 0-3 in bits 0-3, then host
 * channels 0-3 in bits 4-7.
 */
#define M25_KR_LOG_BASE			0x00087000
#define M25_KR_LOG_REGION_LEN		0x9000
#define M25_KR_LOG_MAX_PORTS		4

/*
 * The region holds one mixed stream of two record types. Both start with a
 * 32-bit microsecond timestamp then a 32-bit IRQ vector, and that vector is
 * the only thing saying which type a record is, and so how far to advance --
 * there is no length or tag field. A record matching neither mask is walked
 * over as the shorter of the two, which is what the vendor's own reader
 * does and what keeps an all-zero region terminating.
 */
#define M25_KR_LOG_REC_TS		0	/* u32, microseconds */
#define M25_KR_LOG_REC_IRQ		4	/* u32, the vector below */
#define M25_KR_LOG_ANEG_LEN		24
#define M25_KR_LOG_TRAIN_LEN		16
#define M25_KR_LOG_ANEG_MASK		0xc0017fcf
#define M25_KR_LOG_TRAIN_MASK		0x18e00000

/*
 * The autonegotiation record, and the reason this log is worth reading: it
 * carries the link partner's 48-bit base page and next page as the firmware
 * received them, which no host register exposes.
 */
#define M25_KR_LOG_ANEG_BP0		8	/* u16 each: BP0, BP1, BP2 */
#define M25_KR_LOG_ANEG_NP0		14	/* u16 each: NP0, NP1, NP2 */
#define M25_KR_LOG_ANEG_STATE		20	/* u32, state in bits 3:0 */

/*
 * IRQ vector. Bits 3:0 are a 4-bit rate field rather than four flags, so
 * every other event sits at bit (table index + 3) -- see the name table in
 * the bench command. Named here only where the name carries weight for
 * reading a negotiation that did not resolve.
 */
#define M25_KR_LOG_IRQ_RATE		GENMASK(3, 0)
#define M25_KR_LOG_IRQ_INCP_LINK	BIT(6)	/* incompatible link */
#define M25_KR_LOG_IRQ_AN_GOOD		BIT(12)
#define M25_KR_LOG_IRQ_AN_TRAIN		BIT(15)	/* training was asked for */

/*
 * Base-page fields, clause 73: BP0 is D[15:0], BP1 D[31:16], BP2 D[47:32].
 * The technology abilities start at A0 = D[21] = BP1 bit 5, so the
 * transmitted nonce above them is D[20:16] = BP1 bits 4:0. The vendor's own
 * demo masks that nonce as bits 3:0, which would overlap A0 by a bit; the
 * five-bit field is what clause 73 defines and what the ability positions
 * require.
 */
#define M25_KR_LOG_BP0_SELECTOR		GENMASK(4, 0)
#define M25_KR_LOG_BP0_ECHO_NONCE	GENMASK(9, 5)
#define M25_KR_LOG_BP0_PAUSE		GENMASK(11, 10)
#define M25_KR_LOG_BP0_RF		BIT(13)
#define M25_KR_LOG_BP0_ACK		BIT(14)
#define M25_KR_LOG_BP0_NP		BIT(15)
#define M25_KR_LOG_BP1_TX_NONCE		GENMASK(4, 0)
#define M25_KR_LOG_BP1_A0_1G_KX		BIT(5)
#define M25_KR_LOG_BP1_A2_10G_KR	BIT(7)
#define M25_KR_LOG_BP1_A9_25G_KR_S	BIT(14)
#define M25_KR_LOG_BP1_A10_25G_KR	BIT(15)
#define M25_KR_LOG_BP2_FEC		GENMASK(15, 12)

struct m25_mcu_pkt_hdr {
	u8 cmd;
	u8 reserved;
	u16 len;
} __packed;

#endif /* _MALIBU25_MCU_H_ */
