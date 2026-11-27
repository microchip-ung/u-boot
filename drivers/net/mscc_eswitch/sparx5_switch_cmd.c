// SPDX-License-Identifier: GPL-2.0+
/*
 * The switch command: the Sparx5 switch's ports and how they are wired.
 *
 * Copyright (c) 2026 Microchip Technology Inc.
 */

#include <command.h>
#include <phy.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <sfp_id.h>
#include <dt-bindings/mscc/sparx5_data.h>

#include "sparx5_switch.h"
#include "../phy/malibu25.h"

/* A port column: its label, then its number */
static void switch_port_col(struct sparx5_private *priv, int port)
{
	printf("%-8s %4d  ", sparx5_port_label(priv, port), port);
}

/* The ports a command applies to: <ports> if given, else every active one */
static int switch_ports_arg(struct sparx5_private *priv, int argc,
			    char *const argv[], u64 *mask)
{
	int port;

	if (argc > 1)
		return sparx5_parse_ports(argv[1], priv->data->num_ports, mask);

	*mask = 0;
	for (port = 0; port < priv->data->num_ports; port++)
		if (priv->ports[port].active)
			*mask |= BIT_ULL(port);
	return 0;
}

static struct sparx5_private *switch_priv(void)
{
	struct sparx5_private *priv = sparx5_switch_priv();

	if (!priv)
		printf("switch: no switch probed\n");
	return priv;
}

static const char *switch_speed(int speed)
{
	switch (speed) {
	case SPEED_25000:	return "25G";
	case SPEED_10000:	return "10G";
	case SPEED_1000:	return "1G";
	default:		return "-";
	}
}

/*
 * A LAN8044 port's PHY as the PHY reports it. With @detailed, the details of
 * the port's physical connection: the rate its PCS runs, how its line came
 * up, and each side's link and FEC. Otherwise only what the port's status
 * line does not show -- a host link to the switch that is down, a line
 * locked at a high bit error rate, or the PHY running another rate than the
 * port -- and nothing when all is as the line implies.
 */
static void switch_lan8044_note(struct sparx5_private *priv, int port,
				bool detailed)
{
	struct malibu25_port_info info;
	char note[80] = "";

	if (malibu25_port_info(priv->ports[port].phy, &info) < 0) {
		printf("%15s PHY: state not readable\n", "");
		return;
	}

	if (detailed) {
		char cfg[16];

		if (!info.aneg)
			snprintf(cfg, sizeof(cfg), "forced");
		else if (info.aneg_complete && info.aneg_speed)
			snprintf(cfg, sizeof(cfg), "aneg %s",
				 switch_speed(info.aneg_speed));
		else
			snprintf(cfg, sizeof(cfg), "aneg ..");

		printf("%15s PHY: %s %s, line %s, host %s, fec %s/%s\n", "",
		       switch_speed(info.speed), cfg,
		       !info.speed ? "-" : info.line_up ?
		       (info.line_high_ber ? "up/HIBER" : "up") : "down",
		       !info.speed ? "-" : info.host_up ? "up" : "down",
		       malibu25_fec_name(info.line_fec),
		       malibu25_fec_name(info.host_fec));
		return;
	}

	if (!info.speed) {
		strlcpy(note, "PCS not enabled", sizeof(note));
	} else {
		if (!info.host_up)
			strlcat(note, "; host link down", sizeof(note));
		if (info.line_up && info.line_high_ber)
			strlcat(note, "; line high BER", sizeof(note));
		if (info.speed != priv->ports[port].bandwidth) {
			strlcat(note, "; PHY runs ", sizeof(note));
			strlcat(note, switch_speed(info.speed), sizeof(note));
		}
	}
	if (note[0])
		printf("%15s PHY: %s\n", "", note[0] == ';' ? note + 2 : note);
}

/*
 * Any other port's PHY, for -d: a clause-22 PHY's link and
 * negotiation state from its status register, read now; the link bit
 * latches low, so it is read twice.
 */
static void switch_phy_detail(struct sparx5_private *priv, int port)
{
	struct phy_device *phy = priv->ports[port].phy;
	int bmsr;

	if (!phy) {
		printf("%15s PHY: none\n", "");
		return;
	}
	if (phy->is_c45) {
		printf("%15s PHY: %s, clause 45\n", "",
		       phy->drv ? phy->drv->name : "unknown");
		return;
	}
	phy_read(phy, MDIO_DEVAD_NONE, MII_BMSR);
	bmsr = phy_read(phy, MDIO_DEVAD_NONE, MII_BMSR);
	if (bmsr < 0) {
		printf("%15s PHY: state not readable\n", "");
		return;
	}
	printf("%15s PHY: link %s, autoneg %s\n", "",
	       bmsr & BMSR_LSTATUS ? "up" : "down",
	       bmsr & BMSR_ANEGCOMPLETE ? "complete" : "not complete");
}

static int do_switch_ports(struct cmd_tbl *cmdtp, int flag, int argc,
			   char *const argv[])
{
	struct sparx5_private *priv = switch_priv();
	char *list[2] = { argv[0], NULL };
	bool detailed = false;
	u64 ports;
	int port, i;

	if (!priv)
		return CMD_RET_FAILURE;
	/* Options, starting with '-', and a port list, in any order */
	for (i = 1; i < argc; i++) {
		if (argv[i][0] == '-') {
			if (strcmp(argv[i], "-d"))
				return CMD_RET_USAGE;
			detailed = true;
		} else if (!list[1]) {
			list[1] = argv[i];
		} else {
			return CMD_RET_USAGE;
		}
	}
	if (switch_ports_arg(priv, list[1] ? 2 : 1, list, &ports))
		return CMD_RET_USAGE;

	printf("%-8s %4s  %-5s %3s %-6s %-11s %-11s %-11s %-11s %s\n",
	       "Label", "Port", "Link", "Rate", "Intf", "FEC", "Host", "Line",
	       "Media", "PHY");
	for (port = 0; port < priv->data->num_ports; port++) {
		if (!(ports & BIT_ULL(port)) || !priv->ports[port].active)
			continue;
		switch_port_col(priv, port);
		if (!priv->started) {
			printf("not started\n");
			continue;
		}
		sparx5_port_print_state(priv, port, true);
		if (IS_ENABLED(CONFIG_PHY_MICROCHIP_LAN80XX) &&
		    sparx5_port_phy_is_lan8044(priv, port))
			switch_lan8044_note(priv, port, detailed);
		else if (detailed)
			switch_phy_detail(priv, port);
	}
	if (!priv->started)
		printf("The ports are configured at the first network start\n");

	return CMD_RET_SUCCESS;
}

static const char *switch_serdes_type(u32 type)
{
	switch (type) {
	case FA_SERDES_TYPE_6G:		return "6G";
	case FA_SERDES_TYPE_10G:	return "10G";
	case FA_SERDES_TYPE_25G:	return "25G";
	default:			return "?";
	}
}

static int do_switch_map(struct cmd_tbl *cmdtp, int flag, int argc,
			 char *const argv[])
{
	struct sparx5_private *priv = switch_priv();
	u64 ports;
	int port;

	if (!priv)
		return CMD_RET_FAILURE;
	if (argc > 2)
		return CMD_RET_USAGE;
	if (switch_ports_arg(priv, argc, argv, &ports))
		return CMD_RET_USAGE;

	printf("%-8s %4s  %-9s %-8s %-6s %4s  %-26s %s\n", "Label", "Port",
	       "Device", "SerDes", "Intf", "Max", "PHY", "Negotiation");
	for (port = 0; port < priv->data->num_ports; port++) {
		struct sparx5_phy_port *p = &priv->ports[port];
		bool m25 = IS_ENABLED(CONFIG_PHY_MICROCHIP_LAN80XX) &&
			   sparx5_port_phy_is_lan8044(priv, port);
		char dev[16], serdes[12], phy[40], neg[24] = "";

		if (!(ports & BIT_ULL(port)) || !p->active)
			continue;

		sparx5_port_dev_name(priv, port, dev, sizeof(dev));
		if (p->serdes_phy)
			snprintf(serdes, sizeof(serdes), "%s #%u",
				 switch_serdes_type(p->serdes_type),
				 p->serdes_index);
		else
			snprintf(serdes, sizeof(serdes), "-");
		if (p->bus)
			snprintf(phy, sizeof(phy), "%s @%d %s", p->bus->name,
				 p->phy_addr,
				 m25 ? "LAN8044" : p->phy && p->phy->drv ?
				 p->phy->drv->name : "(none)");
		else
			snprintf(phy, sizeof(phy), "-");
		/* The devicetree's choice for each side that can negotiate */
		if (m25)
			snprintf(neg, sizeof(neg), "host:%s line:%s",
				 p->dt_host_aneg ? "on" : "off",
				 p->dt_line_aneg ? "on" : "off");
		/* A cage on the SerDes negotiates clause 37 at 1G */
		else if (!p->phy && p->mac_type == IF_SFI)
			snprintf(neg, sizeof(neg), "line:%s",
				 p->dt_line_aneg ? "on" : "off");

		switch_port_col(priv, port);
		printf("%-9s %-8s %-6s %4s  %-26s %s\n", dev, serdes,
		       sparx5_port_if_name(p->mac_type),
		       switch_speed(p->dt_bandwidth), phy, neg);
	}
	printf("CPU port %d\n", priv->data->cpu_port);

	return CMD_RET_SUCCESS;
}

/* The module, from its ID EEPROM @id, or why that could not be read (@ret) */
static void switch_sfp_id(int ret, const u8 *id)
{
	if (!ret)
		sfp_id_print(id);
	else if (ret == -ENOENT)
		printf("  no I2C bus to the module's EEPROM\n");
	else
		printf("  EEPROM read failed (%d)\n", ret);
}

/*
 * A LAN8044 port's cage, through the PHY: its status pins, then the module,
 * read over the PHY's I2C bridge.
 */
static void switch_sfp_lan8044(struct sparx5_private *priv, int port)
{
	struct phy_device *phy = priv->ports[port].phy;
	struct malibu25_sfp_status st;
	u8 id[SFP_ID_INFO_LEN];
	int ret;

	switch_port_col(priv, port);
	ret = malibu25_sfp_status(phy, &st);
	if (ret < 0) {
		printf("status not readable (%d)\n", ret);
		return;
	}
	printf("%s, transmitter %s, tx_fault %d, rx_los %d\n",
	       st.present ? "module present" : "cage empty",
	       st.tx_disable ? "off" : "on", st.tx_fault, st.rx_los);
	if (!st.present)
		return;

	ret = malibu25_sfp_read(phy, MALIBU25_SFP_EEPROM, 0, id, sizeof(id));
	switch_sfp_id(ret < 0 ? ret : 0, id);
}

/*
 * A cage on the SerDes: the signals its "sfp" node gives, presence and the
 * transmitter disable, then the module, read over the cage's I2C bus.
 */
static void switch_sfp_serdes(struct sparx5_private *priv, int port)
{
	struct sparx5_phy_port *p = &priv->ports[port];
	bool known = dm_gpio_is_valid(&p->sfp_present);
	bool present = known && dm_gpio_get_value(&p->sfp_present) > 0;
	u8 id[SFP_ID_INFO_LEN];

	switch_port_col(priv, port);
	printf("%s", !known ? "presence not wired" :
	       present ? "module present" : "cage empty");
	if (dm_gpio_is_valid(&p->sfp_tx_disable))
		printf(", transmitter %s",
		       dm_gpio_get_value(&p->sfp_tx_disable) > 0 ? "off" : "on");
	printf("\n");
	if (known && !present)
		return;

	switch_sfp_id(sparx5_port_sfp_id(p, id, sizeof(id)), id);
}

/* The port has an SFP cage: a LAN8044's, or one on the SerDes with an sfp node */
static bool switch_has_cage(struct sparx5_private *priv, int port)
{
	struct sparx5_phy_port *p = &priv->ports[port];

	if (IS_ENABLED(CONFIG_PHY_MICROCHIP_LAN80XX) &&
	    sparx5_port_phy_is_lan8044(priv, port))
		return true;

	return !p->phy && (dm_gpio_is_valid(&p->sfp_present) ||
			   dm_gpio_is_valid(&p->sfp_tx_disable) ||
			   ofnode_valid(p->sfp_i2c));
}

static int do_switch_sfp(struct cmd_tbl *cmdtp, int flag, int argc,
			 char *const argv[])
{
	struct sparx5_private *priv = switch_priv();
	bool listed = argc > 1;
	u64 ports;
	int port;

	if (!priv)
		return CMD_RET_FAILURE;
	if (argc > 2)
		return CMD_RET_USAGE;
	if (switch_ports_arg(priv, argc, argv, &ports))
		return CMD_RET_USAGE;

	printf("%-8s %4s  %s\n", "Label", "Port", "Cage");
	for (port = 0; port < priv->data->num_ports; port++) {
		if (!(ports & BIT_ULL(port)) || !priv->ports[port].active)
			continue;
		if (!switch_has_cage(priv, port)) {
			/* Only a port asked for by name is worth a line */
			if (listed) {
				switch_port_col(priv, port);
				printf("no SFP cage\n");
			}
			continue;
		}
		if (IS_ENABLED(CONFIG_PHY_MICROCHIP_LAN80XX) &&
		    sparx5_port_phy_is_lan8044(priv, port))
			switch_sfp_lan8044(priv, port);
		else
			switch_sfp_serdes(priv, port);
	}

	return CMD_RET_SUCCESS;
}

static struct cmd_tbl switch_subcmds[] = {
	U_BOOT_CMD_MKENT(ports, 3, 1, do_switch_ports, "", ""),
	U_BOOT_CMD_MKENT(map, 2, 1, do_switch_map, "", ""),
	U_BOOT_CMD_MKENT(sfp, 2, 1, do_switch_sfp, "", ""),
};

static int do_switch(struct cmd_tbl *cmdtp, int flag, int argc,
		     char *const argv[])
{
	struct cmd_tbl *cp;
	u64 mask;

	/* No subcommand, or only options or a port list: the ports */
	if (argc < 2 || argv[1][0] == '-')
		return do_switch_ports(cmdtp, flag, argc, argv);
	if (sparx5_switch_priv() &&
	    !sparx5_parse_ports(argv[1],
				sparx5_switch_priv()->data->num_ports, &mask))
		return do_switch_ports(cmdtp, flag, argc, argv);

	cp = find_cmd_tbl(argv[1], switch_subcmds, ARRAY_SIZE(switch_subcmds));
	if (!cp || argc > cp->maxargs + 1)
		return CMD_RET_USAGE;

	return cp->cmd(cmdtp, flag, argc - 1, argv + 1);
}

U_BOOT_CMD(switch, 4, 1, do_switch,
	   "show the switch's ports and their wiring",
	   "[ports] [-d] [<ports>]\n"
	   "    Each port's state, one line each as at network start, under\n"
	   "    its label: link, read now from the PHY rather than as the\n"
	   "    network start found it, rate, interface, the FEC each side\n"
	   "    of a LAN8044 runs or the one a cage on the SerDes runs, how\n"
	   "    a LAN8044's host and line links came up, its\n"
	   "    line preset and its PHY. A LAN8044 port gets a second line\n"
	   "    when its PHY reports what that line does not show: its host\n"
	   "    link down, a high bit error rate on the line, or another\n"
	   "    rate than the port's. With -d (detailed) every port gets the\n"
	   "    second line, whatever its state, with the details of its\n"
	   "    physical connection as its PHY reports them. ports is the\n"
	   "    default subcommand.\n"
	   "switch map [<ports>]\n"
	   "    How each port is wired, from the devicetree: its switch\n"
	   "    device, SerDes, interface, highest rate, PHY (MIIM bus and\n"
	   "    address, as mdio takes them) and, for a LAN8044, whether its\n"
	   "    host and line links are to negotiate.\n"
	   "switch sfp [<ports>]\n"
	   "    Each SFP cage, a LAN8044's or one on the SerDes: whether it\n"
	   "    holds a module, its transmitter, and for a LAN8044 its fault\n"
	   "    and loss-of-signal pins; then what the module's ID EEPROM\n"
	   "    says it is: its rate and kind, codes and names. Without\n"
	   "    <ports>, every port with a cage.\n"
	   "<ports> is \"56\", \"56-59\" or \"56,58,60-63\". A port's label is\n"
	   "its devicetree node's \"label\" property, such as a front-panel\n"
	   "name; a port without one has none.");
