/* SPDX-License-Identifier: GPL-2.0+
 * Microchip Sparx5 SerDes driver
 *
 * Copyright (c) 2020 Microchip Technology Inc.
 */

#ifndef _SPARX5_SWITCH_H_
#define _SPARX5_SWITCH_H_

#include <asm/gpio.h>

#include "sparx5_serdes.h"

#include "mscc_xfer.h"
#include "mscc_miim.h"

enum {
	SPARX5_TARGET,
	LAN969X_TARGET,
};

struct sparx5_regs {
	const unsigned int *reggrp_addr;
	const unsigned int *reggrp_cnt;
	const unsigned int *reggrp_size;
	const unsigned int *reg_addr;
	const unsigned int *reg_cnt;
	const unsigned int *regfield_addr;
};

struct mscc_match_data {
	const char * const *reg_names;
	struct sparx5_regs regs;
	u8 num_regs;
	u8 num_ports;
	u8 num_bus;
	u8 cpu_port;
	u8 npi_port;
	u8 ifh_len;
	u8 num_cal_auto;
	u8 target;
};

struct sparx5_phy_port {
	bool active;
	/* The port node's label, e.g. a front-panel name; NULL without one */
	const char *label;
	struct mii_dev *bus;
	u8 phy_addr;
	struct phy_device *phy;
	u32 mac_type;
	bool inband_aneg;	/* port node has managed = "in-band-status" */
	u32 serdes_type;
	u32 serdes_index;
	u32 bandwidth;		/* Mbit/s, the port's current rate */
	u32 host_fec;		/* SPX5_FEC_*, the port's current host FEC */
	/* LAN8044 line side, -1 for the module's or the rate's; see sparx5_port_phy_setup() */
	int line_media;
	int line_fec;
	/*
	 * The devicetree's values: microchip,bandwidth, the host FEC it gives
	 * (microchip,host-fec or the default for that rate), and the PHY
	 * node's line media and FEC. They apply while the port runs at the
	 * devicetree's rate; sparx5_rate at another rate uses that rate's
	 * defaults instead.
	 */
	u32 dt_bandwidth;
	u32 dt_host_fec;
	int dt_line_media;
	int dt_line_fec;
	/*
	 * The module's rate has been checked against the port's, or the
	 * rate set by hand: see sparx5_ports_sfp_rate()
	 */
	bool sfp_rate_done;
	/*
	 * An SFP cage on the SerDes, from the port's "sfp" node: the module's
	 * transmitter disable and its presence (MOD_DEF0). Either may be
	 * missing; a cage behind a LAN8044 has them through the PHY instead.
	 */
	struct gpio_desc sfp_tx_disable;
	struct gpio_desc sfp_present;
	/*
	 * The I2C bus to the module's ID EEPROM, from the same node, and the
	 * SerDes preset the module takes at 10G and 25G, read from it at the
	 * first network start: PHY_MEDIA_DEFAULT until then, or for a module
	 * not recognised.
	 */
	ofnode sfp_i2c;
	enum phy_media sfp_media;
	/*
	 * The module is 1000BASE-T copper, whose host side is not the
	 * 1000BASE-X a clause-37 negotiation expects
	 */
	bool sfp_1000base_t;
	bool phy_configured;
	/*
	 * The line preset the PHY was configured with, and whether it is the
	 * devicetree's rather than the module's or the rate's default
	 */
	int phy_line_media;
	bool phy_line_media_dt;
	/* An SFI port's SerDes and device, configured once per boot */
	bool sfi_configured;
	/* phy_config() has run on the port's PHY, once per boot */
	bool phy_started;
	/*
	 * Clause-73 negotiation of the host link to a LAN8044, from
	 * microchip,host-aneg (default on); dt_host_aneg is the devicetree's
	 * value, host_aneg the one in force. host_an_done is set once the
	 * link has been negotiated or has fallen back for this boot, and
	 * host_an_fallback when it fell back.
	 */
	bool host_aneg;
	bool dt_host_aneg;
	bool host_an_done;
	bool host_an_fallback;
	/*
	 * Clause-72 training with the negotiation, respond-only (sparx5_aneg
	 * train), and whether the link in force was trained
	 */
	bool host_train;
	bool host_trained;
	/*
	 * Clause-73 negotiation of the LAN8044's line side, towards the cage,
	 * from microchip,line-aneg (default on), for a port with a DAC in its
	 * cage: line_dac is that, read once with the rest of the PHY setup.
	 * line_an_done and line_an_fallback as for the host link.
	 */
	bool line_aneg;
	bool dt_line_aneg;
	bool line_dac;
	bool line_an_done;
	bool line_an_fallback;

	/* This is the serdes that correspond to the port */
	struct sparx5_serdes_phy *serdes_phy;
};

struct sparx5_private {
	struct mscc_match_data *data;

	void __iomem **regs;
	struct mii_dev **bus;
	struct mscc_miim_dev *miim;
	struct sparx5_phy_port *ports;
	struct udevice *dev;

	/* This is a container for the entire serdes, which correspond to
	 * sparx5_serdes_private
	 */
	void *serdes;

	/* The ports are configured: the network has started at least once */
	bool started;
};

/* Shared with the switch command, sparx5_switch_cmd.c */
struct sparx5_private *sparx5_switch_priv(void);
int sparx5_parse_ports(const char *arg, int num_ports, u64 *mask);
const char *sparx5_port_label(struct sparx5_private *priv, int port);
void sparx5_port_dev_name(struct sparx5_private *priv, int port, char *buf,
			  size_t len);
const char *sparx5_port_if_name(u32 mac_type);
bool sparx5_port_has_link(struct sparx5_private *priv, int port, u32 *raw);
bool sparx5_port_phy_is_lan8044(struct sparx5_private *priv, int port);
bool sparx5_port_link_now(struct sparx5_private *priv, int port);
int sparx5_port_sfp_id(struct sparx5_phy_port *p, u8 *id, int len);
void sparx5_port_print_state(struct sparx5_private *priv, int port, bool live);

#endif /* _SPARX5_SWITCH_H_ */
