/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Fixed-speed bring-up interface for the Microchip LAN8044 (Malibu-25) PHY.
 *
 * Exposed so board bring-up code can configure a channel before the PHY is
 * described in devicetree, which requires media and speed to be supplied
 * explicitly rather than probed.
 */

#ifndef _MALIBU25_H_
#define _MALIBU25_H_

struct phy_device;

/* Shared with malibu25_mcu.c: the MCU/mailbox MMD, also MCU_IO_MNGT_MISC */
#define M25_MMD_GLOBAL			0x1e
/* Shared with malibu25_mcu.c: line-side PMA/SLICE and PCS/MAC/FC_BUFFER */
#define M25_MMD_LINE_PMA		0x1	/* also LINE_SLICE, LINE_RSFEC */
#define M25_MMD_LINE_PCS		0x3	/* also LINE_PCS_CFG, LINE_MAC */
/* Shared with malibu25_mcu.c: the clause-73 KR blocks, one per side */
#define M25_MMD_LINE_KR			0x7
#define M25_MMD_HOST_KR			0xf

/*
 * Attached media. Selects transmit pre-emphasis and receive equalisation:
 * copper needs considerably more of both than optics, and 25G more than 10G.
 */
enum malibu25_media {
	MALIBU25_MEDIA_SR,		/* 10G/1G optics */
	MALIBU25_MEDIA_DAC,		/* 10G direct-attach copper */
	MALIBU25_MEDIA_25G_SR,		/* SFP28 25G optics */
	MALIBU25_MEDIA_25G_DAC1M,	/* SFP28 25G DAC, 1 m */
	MALIBU25_MEDIA_25G_DAC2M,	/* SFP28 25G DAC, 2 m */
	/*
	 * A copper SFP, line side only and 1G only. Equalised as SR, but its
	 * PHY talks SGMII to us rather than 1000BASE-X, so the line PCS runs
	 * SGMII with clause 37 to receive the module's link word.
	 */
	MALIBU25_MEDIA_1000BASE_T,
	MALIBU25_MEDIA_MAX,
};

/*
 * Forward error correction, selectable per side. The two codes are
 * alternatives, not layers: a side runs one or neither.
 *
 * BASE_R is clause 74, the 10G-era code, usable at 10G and 25G. RS is the
 * Reed-Solomon code, which the LAN8044 datasheet cites as clause 108 for
 * 25GBASE-R while the vendor register field is named FEC91 after the
 * 100GBASE-R clause; same register either way, and it is 25G only.
 *
 * 25GBASE-CR mandates RS, so it is the right default for a 25G DAC. Note
 * that enabling either code moves correction ahead of the PCS, which
 * retires block lock and HI_BER as quality signals on that side -- read
 * the codeword counters instead.
 */
enum malibu25_fec {
	MALIBU25_FEC_NONE = 0,
	MALIBU25_FEC_BASE_R,		/* clause 74, 10G and 25G */
	MALIBU25_FEC_RS,		/* clause 108 (register: FEC91), 25G only */
	MALIBU25_FEC_MAX,
};

const char *malibu25_fec_name(enum malibu25_fec fec);

int malibu25_config_fixed(struct phy_device *phydev, int speed,
			  enum malibu25_media line_media,
			  enum malibu25_media host_media, bool idle_source,
			  enum malibu25_fec line_fec,
			  enum malibu25_fec host_fec);
int malibu25_config_line(struct phy_device *phydev, int speed,
			 enum malibu25_media line_media,
			 enum malibu25_fec line_fec);

void malibu25_dump_status(struct phy_device *phydev);
#ifdef CONFIG_CMD_MALIBU_DEBUG
void malibu25_dump_eq(struct phy_device *phydev);
#endif

/*
 * Summary of one channel, enough to tabulate a whole device. Everything here
 * is read back from the hardware rather than remembered, so it reflects what
 * the channel is actually doing -- including after something other than this
 * driver configured it.
 */
struct malibu25_port_info {
	int speed;			/* 0 when the PCS is not enabled at all */
	bool line_up;			/* line side carrying a link */
	bool host_up;
	bool line_high_ber;		/* 10G/25G only; meaningless under FEC */
	enum malibu25_fec line_fec;	/* code active on the line side */
	enum malibu25_fec host_fec;
	bool line_sgmii;		/* 1G line side in SGMII: a copper SFP */
	bool aneg;			/* line-side clause-73 enabled */
	/*
	 * Negotiation outcome, meaningful only when aneg is set. Read from
	 * the KR status registers, which are plain clause-45 reads needing
	 * neither the mailbox nor running MCU firmware -- only starting a
	 * negotiation needs those. aneg_speed is 0 while unresolved, so a
	 * channel still negotiating is distinguishable from one that has
	 * settled.
	 *
	 * Treat aneg_complete as "a negotiation has succeeded" rather than
	 * "one is succeeding now": it has been observed to stay set after the
	 * link partner stopped transmitting, which is consistent with the
	 * latch-high behaviour of that register. line_up is the live signal.
	 */
	bool aneg_complete;
	int aneg_speed;
	u8 aneg_hcd;			/* raw highest-common-denominator code */
};

int malibu25_port_info(struct phy_device *phydev,
		       struct malibu25_port_info *info);

/*
 * Hold both datapaths in reset across a reconfiguration, and release them.
 * Exported so the MCU POST1 sequence (malibu25_mcu.c) can call the same
 * mechanism once per channel in a package.
 */
int malibu25_traffic_stop(struct phy_device *phydev);
int malibu25_traffic_resume(struct phy_device *phydev);

/*
 * Pulse one side's PCS and KR datapath resets, which clears the rate
 * adaptation FIFO hang that enabling RS-FEC can leave behind. Fixed-speed
 * configuration does this itself; a clause-73 negotiation that resolves to
 * RS-FEC has the firmware enable the code, so it needs this afterwards.
 */
int malibu25_rsfec_fifo_kick(struct phy_device *phydev, bool line);

#ifdef CONFIG_CMD_MALIBU_DEBUG
/*
 * Modes for the repeatability harness below. They differ only in how the link
 * is perturbed, so comparing their tallies tells which end of the link the
 * intermittent bad receive state originates in.
 */
enum malibu25_soak_mode {
	MALIBU25_SOAK_TX_RESTART,		/* restart the transmitter */
	MALIBU25_SOAK_TX_RESTART_RX_HELD,	/* ... receiver held in reset */
	MALIBU25_SOAK_MACRO_RESTART,		/* restart the analog macro */
	MALIBU25_SOAK_RECONFIGURE,		/* re-run the whole config */
	MALIBU25_SOAK_RECONFIGURE_RX_HELD,	/* ... receiver held in reset */
	MALIBU25_SOAK_SELFTEST,			/* grade it with the self test */
	MALIBU25_SOAK_MODE_MAX,
};

/*
 * Reset a channel's analog receive front end -- the continuous-time equaliser,
 * the phase interpolator and the deserialiser demux, alongside the digital DFE
 * and CDR -- leaving the far transmitter alone. The strongest recovery
 * available at the receiver, and the only one reaching the stages ahead of the
 * DFE. Two of the bits have no configured value in this driver or the
 * reference, so the values found are restored rather than assumed, and
 * reported in @pre_2b and @pre_2e when those are given.
 */
int malibu25_restart_rx_analog(struct phy_device *phydev, u16 *pre_2b,
			       u16 *pre_2e);

#endif
/*
 * Frame-level counts from the chip's own packet monitor, which sits in the
 * datapath and counts what passes rather than what the PCS thinks of the
 * channel. Independent of both the switch and the far end, so it says whether
 * frames reach the PHY at all and which side loses them.
 */
struct malibu25_pkt_counters {
	u32 good_crc;
	u32 bad_crc;
	u32 fragmented;
	u32 lfault;
	u32 ber;
};

int malibu25_pkt_mon_enable(struct phy_device *phydev, bool enable);
int malibu25_pkt_mon_clear(struct phy_device *phydev);
int malibu25_pkt_mon_read(struct phy_device *phydev,
			  struct malibu25_pkt_counters *c);
int malibu25_block_errors(struct phy_device *phydev, bool line,
			  u32 *errored, u32 *ber);

#ifdef CONFIG_CMD_MALIBU_DEBUG
int malibu25_soak(struct phy_device *tx, struct phy_device *rx,
		  unsigned int iters, enum malibu25_soak_mode mode,
		  unsigned int hold_ms, int speed,
		  enum malibu25_media media, enum malibu25_fec grade);

/*
 * SerDes built-in self test. Measures bit errors on a lane directly, without
 * needing a traffic source. Runs the serialiser free-running and so bypasses
 * the PCS: this and PCS block lock are alternative measurements on the same
 * lane, not simultaneous ones.
 */
int malibu25_prbs_start(struct phy_device *phydev, bool line, u8 pattern);

int malibu25_serdes_loopback(struct phy_device *phydev, bool line, bool enable);

int malibu25_prbs_rearm(struct phy_device *phydev, bool line);

/*
 * Transmit equalisation overrides for bench characterisation, so a soak run
 * can be repeated against a different transmit eye without a rebuild. Take
 * effect the next time a channel is configured, and apply to both sides.
 * A negative value restores the media table's own setting.
 */
int malibu25_tx_tune_set(const char *name, int val);

void malibu25_tx_tune_show(void);

long malibu25_prbs_status(struct phy_device *phydev, bool line);

#endif
/*
 * Send one packet to the on-die MCU's mailbox and return whatever comes
 * back. Bench probe primitive, not a feature on its own -- see
 * malibu25_mcu.c. resp must hold at least 1024 bytes.
 */
int malibu25_mcu_mbox_probe(struct phy_device *phydev, u8 cmd,
			    const u8 *payload, int len, u8 *resp,
			    int *resp_len);

/*
 * Reset the channel's package MCU into DFU mode. Exported so
 * malibu_mcu_mbox's [reset] option and malibu25_mcu_dfu_boot() share one
 * implementation -- see malibu25_mcu.c.
 */
int malibu25_mcu_reset_to_dfu_mode(struct phy_device *phydev);

/*
 * Stream the vendor firmware image to the on-die MCU, run POST1 (package-
 * wide RAM_INIT and MAC/MACsec datapath reset) and start it running. Runs on
 * every boot -- the MCU has no persistent store for it. package must be the
 * four channels of one package, in ascending channel order -- see
 * malibu25_mcu.c.
 */
int malibu25_mcu_dfu_boot(struct phy_device *package[4]);

/* Read back the running firmware's identity. Only meaningful after a
 * successful malibu25_mcu_dfu_boot().
 */
int malibu25_mcu_get_device_info(struct phy_device *phydev, u16 *part_id,
				 u16 *fw_version);

/* Whether the package's MCU is running application firmware, not boot ROM */
bool malibu25_mcu_running(struct phy_device *phydev);

/*
 * Which side's autonegotiation a request applies to. The two sides are
 * independent hardware instances and can resolve to different speeds, so
 * they are configured separately -- one call per side, or BOTH to give
 * them the same advertisement.
 */
enum malibu25_kr_side {
	MALIBU25_KR_LINE,
	MALIBU25_KR_HOST,
	MALIBU25_KR_BOTH,
};

/*
 * What to advertise in clause-73 autonegotiation. The next-page FEC bits
 * are only legal with next_page set; 1G/10G/25G are the only speeds this
 * PHY can negotiate.
 */
struct malibu25_kr_adv {
	bool speed_1g;
	bool speed_10g;
	bool speed_25g;			/* 25GBASE-KR */
	bool speed_25g_kr_s;		/* 25GBASE-KR-S, the short-reach variant */
	bool fec_10g;			/* clause 74 at 10G, requested and offered */
	bool fec_25g_r;			/* clause 74 at 25G */
	bool fec_25g_rs;		/* clause 91 at 25G */
	bool next_page;
	bool np_fec_r;			/* advertise clause 74 on the next page */
	bool np_fec_rs;			/* advertise clause 91 on the next page */
	bool bypass_training;		/* skip link training -- short DAC links */
	bool fw_hcd_resolve;		/* let the MCU resolve the speed */
	/*
	 * Bits the vendor's KR_PORT_CONF documents but its own driver never
	 * sends, so none of them is proven against this firmware. Grouped
	 * apart from the flags above so a bench sweep of them cannot be
	 * mistaken for supported configuration. See malibu25_mcu.h.
	 */
	bool serdes_64bit;		/* 64b/66b SerDes mode -- 25G needs it */
	bool aneg_enable;		/* the config word's own autoneg-enable */
	bool bypass_training_b16;	/* bypass training at its struct position */
	bool ber_enable;
};

/*
 * One side's negotiation and training state. Read straight out of the KR
 * registers, so all of it is only meaningful once autonegotiation has been
 * started -- and speed stays 0 until it completes.
 */
struct malibu25_kr_status {
	int speed;			/* 0 when nothing is negotiated yet */
	u8 hcd;				/* raw highest-common-denominator code */
	bool an_complete;
	bool page_received;		/* a link-partner base page arrived */
	bool link_status;
	bool rem_fault;
	/*
	 * Parallel detection failed to identify a non-autonegotiating link
	 * partner unambiguously. Says nothing about whether the partner
	 * answered -- page_received is that.
	 */
	bool par_det_fault;
	bool incompatible_link;
	bool kr_active;			/* training/aneg frames on the wire */
	bool nonce_match;		/* both ends drew the same nonce */
	bool rs_fec;			/* negotiated clause 91 */
	bool r_fec;			/* negotiated clause 74 */
	bool train_failed;
	bool train_in_progress;
	bool frame_lock;		/* training frame delineation */
	bool rcvr_ready;		/* receiver trained */
};

/*
 * Start clause-73 autonegotiation on one channel. The MCU runs the whole
 * negotiation and training state machine, so this only hands it the
 * advertisement and lets it go: it returns as soon as the MCU has accepted
 * the request, long before any link resolves. Follow it with
 * malibu25_mcu_kr_wait(), which also applies the RS-FEC FIFO pulse.
 *
 * Two things must already have happened, in either order:
 *  - the package's MCU must be running application firmware, so
 *    malibu25_mcu_dfu_boot() first;
 *  - the channel must have been brought up at a fixed speed with
 *    malibu25_config_fixed(). Autonegotiation configures neither the PCS
 *    nor the SerDes, and without that configuration it never starts -- see
 *    the implementation for the measurement.
 *
 * channel_id is the channel's index within its package, 0-3, which the
 * caller knows from how it connected. restart == false leaves an
 * already-running negotiation alone.
 */
int malibu25_mcu_kr_aneg_start(struct phy_device *phydev, int channel_id,
			       enum malibu25_kr_side side,
			       const struct malibu25_kr_adv *adv, bool restart);

/* Read one side's negotiation and training state. Plain register reads. */
int malibu25_mcu_kr_status(struct phy_device *phydev, bool line,
			   struct malibu25_kr_status *st);

/*
 * Wait up to @timeout_ms for each requested side's negotiation to complete,
 * and give a side that resolved to RS-FEC the rate adaptation FIFO pulse
 * that fixed-speed configuration applies. Returns 0 once every requested
 * side has completed, -ETIMEDOUT otherwise; @st receives the line side's
 * final state, or the host side's when only that side was requested.
 */
int malibu25_mcu_kr_wait(struct phy_device *phydev, enum malibu25_kr_side side,
			 unsigned int timeout_ms, struct malibu25_kr_status *st);

#ifdef CONFIG_CMD_MALIBU_DEBUG
/*
 * Ports in the MCU's clause-73 configuration table, indexed the same way
 * the log port mask is: line channels 0-3, then host channels 0-3.
 */
#define MALIBU25_KR_CFG_PORTS		8
#define MALIBU25_KR_CFG_HOST_BASE	4

/*
 * Read back the whole clause-73 configuration table the MCU holds -- one
 * word per port, whether or not that port was ever configured. This is the
 * only way to tell whether the firmware retained an advertisement the host
 * sent it: every register view shows what was resolved, not what was
 * stored.
 *
 * The words use the same bit assignments the advertisement is built from,
 * so a readback can be compared against what was set. Note the firmware
 * adds bit 17 of its own accord on every port it has been given a
 * configuration for; nothing the host sends sets it.
 */
int malibu25_mcu_kr_aneg_get(struct phy_device *phydev,
			     u32 cfg[MALIBU25_KR_CFG_PORTS]);

/*
 * The firmware's own KR/ANEG trace. It records, per event, a microsecond
 * timestamp, an IRQ vector, the state machine's state, and -- for
 * autonegotiation events -- the link partner's base and next pages as the
 * firmware received them. That last part is the point: nothing on the host
 * side shows what the firmware actually saw arrive, only what a register
 * reports afterwards.
 *
 * Reading it is: enable, reset the partition, run the negotiation, then walk
 * the partition with malibu25_mcu_mem_read(). Record layout, the IRQ vector
 * and the base-page fields are all in malibu25_mcu.h.
 */
int malibu25_mcu_kr_log_enable(struct phy_device *phydev, u8 port_mask);
int malibu25_mcu_kr_log_reset(struct phy_device *phydev, u32 addr, u32 len);
int malibu25_kr_log_partition(u8 port_mask, int channel_id,
			      enum malibu25_kr_side side, u32 *addr, u32 *len);

#endif
/* Read MCU data RAM. Bounded by the mailbox's maximum payload per call. */
int malibu25_mcu_mem_read(struct phy_device *phydev, u32 addr, u8 *buf,
			  int len);

/*
 * SFP cage behind a channel (malibu25_sfp.c). The status pins are read from
 * the package's GPIO block; the module's I2C bus is reached through the
 * channel's TWI for single bytes, and by driving the same pins directly for
 * the 16-bit registers of a copper module's PHY.
 */
struct malibu25_sfp_status {
	bool present;		/* MOD_ABS low */
	bool tx_disable;	/* TX_DISABLE as the pin reads */
	bool tx_fault;
	bool rx_los;
};

#define MALIBU25_SFP_EEPROM		0x50	/* SFF-8472 ID */
#define MALIBU25_SFP_DIAG		0x51	/* SFF-8472 diagnostics */
#define MALIBU25_SFP_PHY		0x56	/* copper module PHY */

int malibu25_sfp_status(struct phy_device *phydev,
			struct malibu25_sfp_status *st);
int malibu25_sfp_media(struct phy_device *phydev, int speed);
int malibu25_sfp_rate(struct phy_device *phydev);
int malibu25_sfp_tx_enable(struct phy_device *phydev, bool enable);
int malibu25_sfp_read(struct phy_device *phydev, u8 dev, u8 off, u8 *buf,
		      int len);
int malibu25_sfp_bitbang_read(struct phy_device *phydev, u8 dev, u8 off,
			      u8 *buf, int len);
int malibu25_sfp_read16(struct phy_device *phydev, u8 dev, u8 reg, u16 *val);
int malibu25_sfp_write16(struct phy_device *phydev, u8 dev, u8 reg, u16 val);

#endif /* _MALIBU25_H_ */
