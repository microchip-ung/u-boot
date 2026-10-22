// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * LAN8044 (Malibu-25) bring-up commands: identify a PHY on a MIIM bus, bring a
 * channel up at a fixed speed, and report its status and its SFP cage. They
 * reach the PHYs over a raw MIIM bus of their own, so they work ahead of, and
 * apart from, the switch driver's configuration of the same channels.
 */

#include <command.h>
#include <errno.h>
#include <phy.h>
#include <linux/bitops.h>
#include <linux/delay.h>
#include <linux/mdio.h>
#include <linux/string.h>
#include <linux/io.h>
#include <miiphy.h>
#include "../../../drivers/net/mscc_eswitch/mscc_miim.h"
#include "../../../drivers/net/phy/malibu25.h"

#define MALIBU_PROBE_MAX_BUSES	4
#define MALIBU_PROBE_MIIM_SIZE	0x24
static struct mscc_miim_dev malibu_probe_miim[MALIBU_PROBE_MAX_BUSES];
static int malibu_probe_bus_count;

/* MSCC-internal Malibu-10 vendor identification register, per
 * fa_10g_malibu_detect() in meba/src/sparx5/meba.c. Different chip family
 * from Malibu-25, kept here only as a secondary, informational cross-check.
 */
#define MALIBU10_VENDOR_ID_DEVAD	4
#define MALIBU10_VENDOR_ID_REG		30

/* LAN8044 vendor-specific DEVICE_ID_REG (MCU_IO_MNGT_MISC:DEVICE_INFO),
 * per lan80xx_identify_phy() in sw-mesa's mepa/microchip/lan80xx driver and
 * regs_lan80xx_mcu_io_mngt_misc.h. This is the authoritative chip-ID check
 * (value matches the part number literally), unlike the generic IEEE
 * PMA/PMD identifier above.
 */
#define LAN8044_DEVICE_ID_DEVAD	0x1E
#define LAN8044_DEVICE_ID_REG		0x0
#define LAN8044_DEVICE_ID_EXPECTED	0x8044

/* Set up a raw MIIM bus for a base address the devicetree does not hand us,
 * and register it so the generic mdio command can reach the PHYs on it too.
 *
 * Deliberately not mscc_mdiobus_init(): that helper names buses from a
 * counter private to its caller, and the switch driver keeps a counter of its
 * own, so buses created here would compete for the same names and
 * mdio_register() would reject the duplicates. Naming them in a namespace of
 * our own keeps both callers working without touching the switch drivers.
 */
static struct mii_dev *malibu_probe_get_bus(phys_addr_t base)
{
	struct mscc_miim_dev *miim;
	struct mii_dev *bus;
	int i;

	for (i = 0; i < malibu_probe_bus_count; i++)
		if (malibu_probe_miim[i].miim_base == base)
			return malibu_probe_miim[i].bus;

	if (malibu_probe_bus_count >= MALIBU_PROBE_MAX_BUSES) {
		printf("malibu_probe: too many buses probed, max %d\n",
		       MALIBU_PROBE_MAX_BUSES);
		return NULL;
	}

	bus = mdio_alloc();
	if (!bus)
		return NULL;

	miim = &malibu_probe_miim[malibu_probe_bus_count];
	miim->regs = ioremap(base, MALIBU_PROBE_MIIM_SIZE);
	miim->miim_base = base;
	miim->miim_size = MALIBU_PROBE_MIIM_SIZE;

	bus->priv = miim;
	bus->read = mscc_miim_read;
	bus->write = mscc_miim_write;
	snprintf(bus->name, sizeof(bus->name), "malibu-miim%d",
		 malibu_probe_bus_count);

	if (mdio_register(bus)) {
		mdio_free(bus);
		return NULL;
	}

	miim->bus = bus;
	malibu_probe_bus_count++;

	return bus;
}

/*
 * Port lists. Every command that used to take one PHY address now takes a set,
 * written as a comma-separated list of addresses and inclusive ranges --
 * "26", "24,28", "24-27", "24-27,30-31". Addresses are decimal, matching what
 * these commands have always taken, and clause 45 allows 0-31, so the set fits
 * a u32 bitmask and iteration order is simply ascending address.
 *
 * Ranges are the common case on this hardware: a package is four consecutive
 * addresses, and much of the bring-up work needs the same operation applied to
 * every channel of a device, or to all of them at once.
 */
#define MALIBU_PORT_MAX		32

static int malibu_parse_ports(const char *arg, u32 *mask)
{
	const char *p = arg;
	u32 set = 0;

	if (!arg || !*arg)
		return -EINVAL;

	while (*p) {
		unsigned long first, last;
		char *end;

		first = simple_strtoul(p, &end, 10);
		if (end == p || first >= MALIBU_PORT_MAX)
			return -EINVAL;
		last = first;
		p = end;

		if (*p == '-') {
			p++;
			last = simple_strtoul(p, &end, 10);
			if (end == p || last >= MALIBU_PORT_MAX || last < first)
				return -EINVAL;
			p = end;
		}

		while (first <= last)
			set |= BIT(first++);

		if (*p == ',')
			p++;
		else if (*p)
			return -EINVAL;
	}

	if (!set)
		return -EINVAL;

	*mask = set;

	return 0;
}

/*
 * Walk a port list, handing out a connected phy_device per address. Keeps the
 * per-command boilerplate to a begin/next/end trio so that adding a port list
 * to a command does not mean reimplementing bus setup, parsing and error
 * accounting in each one.
 *
 * A failure on one port does not abandon the rest: it is recorded and the walk
 * continues, so a command given a range reports every port rather than
 * stopping at the first bad one. Set failed from the loop body to have the
 * command return failure at the end.
 */
struct malibu_port_iter {
	const char *cmd;
	struct mii_dev *bus;
	u32 mask;
	int addr;		/* address of the phy_device just returned */
	bool failed;
};

static int malibu_ports_begin(struct malibu_port_iter *it, const char *cmd,
			      const char *base_arg, const char *ports_arg)
{
	phys_addr_t base = simple_strtoull(base_arg, NULL, 16);

	memset(it, 0, sizeof(*it));
	it->cmd = cmd;
	it->addr = -1;

	if (malibu_parse_ports(ports_arg, &it->mask)) {
		printf("%s: bad port list \"%s\" -- expected addresses and ranges like 24,26 or 24-27\n",
		       cmd, ports_arg);
		return -EINVAL;
	}

	it->bus = malibu_probe_get_bus(base);
	if (!it->bus) {
		printf("%s: could not set up MIIM bus @ 0x%llx\n", cmd,
		       (unsigned long long)base);
		return -ENODEV;
	}

	return 0;
}

/*
 * Advance to the next address in the list without connecting a phy_device, for
 * the commands that talk to the raw MIIM bus instead. it->addr and it->bus are
 * what those need.
 */
static bool malibu_ports_advance(struct malibu_port_iter *it)
{
	while (++it->addr < MALIBU_PORT_MAX)
		if (it->mask & BIT(it->addr))
			return true;

	return false;
}

static struct phy_device *malibu_ports_next(struct malibu_port_iter *it)
{
	while (malibu_ports_advance(it)) {
		struct phy_device *phydev;

		phydev = phy_connect(it->bus, it->addr, NULL,
				     PHY_INTERFACE_MODE_NA);
		if (phydev)
			return phydev;

		printf("%s: addr %d: phy_connect failed\n", it->cmd, it->addr);
		it->failed = true;
	}

	return NULL;
}

static int malibu_ports_end(const struct malibu_port_iter *it)
{
	return it->failed ? CMD_RET_FAILURE : CMD_RET_SUCCESS;
}

static int do_malibu_probe(struct cmd_tbl *cmdtp, int flag, int argc,
			   char *const argv[])
{
	struct malibu_port_iter it;
	int val_hi, val_lo, vendor_id, device_id;

	if (argc != 3)
		return CMD_RET_USAGE;

	if (malibu_ports_begin(&it, "malibu_probe", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while (malibu_ports_advance(&it)) {
		printf("LAN8044 @ addr %d:\n", it.addr);
		val_hi = mscc_miim_read(it.bus, it.addr, MDIO_MMD_PMAPMD, MDIO_DEVID1);
		val_lo = mscc_miim_read(it.bus, it.addr, MDIO_MMD_PMAPMD, MDIO_DEVID2);
		if (val_hi < 0 || val_lo < 0) {
			printf("malibu_probe: clause-45 PMA/PMD device ID read failed (%d, %d)\n",
			       val_hi, val_lo);
			it.failed = true;
			continue;
		}
		printf("PMA/PMD device ID (MMD %d, reg %d.%d): 0x%04x%04x\n",
		       MDIO_MMD_PMAPMD, MDIO_DEVID1, MDIO_DEVID2, val_hi, val_lo);

		device_id = mscc_miim_read(it.bus, it.addr, LAN8044_DEVICE_ID_DEVAD,
					   LAN8044_DEVICE_ID_REG);
		if (device_id < 0) {
			printf("malibu_probe: LAN8044 DEVICE_ID_REG read failed (%d)\n",
			       device_id);
			it.failed = true;
			continue;
		}
		printf("LAN8044 DEVICE_ID_REG (devad %d, reg %d): 0x%04x (expected 0x%04x) -- %s\n",
		       LAN8044_DEVICE_ID_DEVAD, LAN8044_DEVICE_ID_REG, device_id,
		       LAN8044_DEVICE_ID_EXPECTED,
		       device_id == LAN8044_DEVICE_ID_EXPECTED ? "MATCH" : "MISMATCH");

		vendor_id = mscc_miim_read(it.bus, it.addr,
					   MALIBU10_VENDOR_ID_DEVAD,
					   MALIBU10_VENDOR_ID_REG);
		if (vendor_id >= 0)
			printf("Malibu-10 vendor ID check (informational, reg %d.%d): 0x%04x\n",
			       MALIBU10_VENDOR_ID_DEVAD, MALIBU10_VENDOR_ID_REG,
			       vendor_id);

		if (device_id != LAN8044_DEVICE_ID_EXPECTED)
			it.failed = true;
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_probe, 3, 0, do_malibu_probe,
	  "read a clause-45 PHY's PMA/PMD device ID and LAN8044 DEVICE_ID_REG",
	  "<miim-base-addr> <ports>\n"
	  "    - <miim-base-addr> is a MIIM controller base address (hex),\n"
	  "      e.g. one of mdio0..mdio3 from mscc,sparx5.dtsi\n"
	  "    - <phy-addr> is the PHY's address on that MIIM bus (decimal)\n"
	  "    Fails if the LAN8044 DEVICE_ID_REG (devad 0x1E, reg 0) does\n"
	  "    not read back 0x8044.\n"
	  "    <ports> is a list of PHY addresses: single values, inclusive\n"
	  "    ranges, or both, comma separated -- 26, or 24,28, or 24-27, or\n"
	  "    24-27,30-31. Addresses are decimal and clause 45 allows 0-31.\n"
	  "    Every command here taking <ports> uses the same syntax, and a\n"
	  "    failure on one port is reported while the rest still run.");

/* FEC argument: 0 none, 1 RS-FEC (unchanged meaning), 2 clause 74 */
static int malibu_link_fec(const char *arg)
{
	unsigned long v = simple_strtoul(arg, NULL, 10);

	switch (v) {
	case 0:		return MALIBU25_FEC_NONE;
	case 1:		return MALIBU25_FEC_RS;
	case 2:		return MALIBU25_FEC_BASE_R;
	default:
		printf("fec must be 0 (none), 1 (RS-FEC) or 2 (clause 74)\n");
		return -EINVAL;
	}
}

/* Speed argument of the link commands, along with the
 * equalisation preset that goes with it.
 *
 * The 10G and 25G defaults match how the channels are cabled on this board:
 * direct-attach copper on the line side, and the same on the host side since
 * it is an on-board trace of similar loss. 1G takes the SR entry instead,
 * which is the one the driver documents for that rate; a 1G link over a
 * copper loop can be given the DAC preset explicitly.
 */
static int malibu_parse_speed(struct cmd_tbl *cmdtp, const char *arg,
			      unsigned long *speed,
			      enum malibu25_media *media)
{
	*speed = simple_strtoul(arg, NULL, 10);

	switch (*speed) {
	case 25000:
		*media = MALIBU25_MEDIA_25G_DAC1M;
		return 0;
	case 10000:
		*media = MALIBU25_MEDIA_DAC;
		return 0;
	case 1000:
		*media = MALIBU25_MEDIA_SR;
		return 0;
	}

	printf("%s: speed must be 1000, 10000 or 25000\n", cmdtp->name);

	return -EINVAL;
}

/* Fixed-speed link bring-up over a line-side cable, ahead of devicetree
 * support. Both ends of a link must be configured before either can achieve
 * block lock -- comma alignment at 1G; on a board where two channels are
 * cabled together that means running this command once per channel.
 */
static int do_malibu_link(struct cmd_tbl *cmdtp, int flag, int argc,
			  char *const argv[])
{
	struct malibu_port_iter it;
	struct phy_device *phydev;
	enum malibu25_media media;
	unsigned long speed;
	int ret;
	int line_fec = MALIBU25_FEC_NONE;
	int host_fec = MALIBU25_FEC_NONE;

	if (argc < 4 || argc > 7)
		return CMD_RET_USAGE;

	if (malibu_parse_speed(cmdtp, argv[3], &speed, &media))
		return CMD_RET_USAGE;

	if (argc >= 5) {
		media = simple_strtoul(argv[4], NULL, 10);
		if (media >= MALIBU25_MEDIA_MAX) {
			printf("malibu_link: media must be 0..%d\n",
			       MALIBU25_MEDIA_MAX - 1);
			return CMD_RET_USAGE;
		}
	}

	/*
	 * FEC per side, line then host. 1 stays RS-FEC so every existing
	 * invocation and recorded result keeps its meaning; 2 selects clause
	 * 74. The host side defaults to clause 74 at 25G and none otherwise,
	 * because that is what the Sparx5 end of the host link runs by
	 * default and the two ends must agree.
	 */
	if (speed == SPEED_25000)
		host_fec = MALIBU25_FEC_BASE_R;

	if (argc >= 6) {
		line_fec = malibu_link_fec(argv[5]);
		if (line_fec < 0)
			return CMD_RET_USAGE;
	}
	if (argc == 7) {
		host_fec = malibu_link_fec(argv[6]);
		if (host_fec < 0)
			return CMD_RET_USAGE;
	}

	if (malibu_ports_begin(&it, "malibu_link", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while ((phydev = malibu_ports_next(&it))) {
		ret = malibu25_config_fixed(phydev, speed, media, media, false,
					    line_fec, host_fec);
		if (ret) {
			printf("malibu_link: configuration failed (%d)\n", ret);
			it.failed = true;
			continue;
		}

		printf("malibu_link: addr %d configured at %luG, fec line %s host %s\n",
		       it.addr, speed / 1000, malibu25_fec_name(line_fec),
		       malibu25_fec_name(host_fec));
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_link, 7, 0, do_malibu_link,
	  "configure a LAN8044 channel for a fixed-speed link",
	  "<miim-base-addr> <ports> <speed> [media] [line-fec] [host-fec]\n"
	  "    First two arguments as malibu_probe; <speed> is 1000, 10000 or\n"
	  "    25000. 1G runs the 8b/10b PCS1G block rather than PCS25G, so it\n"
	  "    reports comma alignment in place of block lock and has no FEC.\n"
	  "    [media] overrides the equalisation preset, which otherwise\n"
	  "    follows the speed: 0=SR 1=DAC 2=25G-SR 3=25G-DAC1M 4=25G-DAC2M\n"
	  "    5=1000BASE-T, a copper SFP at 1G, which runs the line PCS in\n"
	  "    SGMII with clause 37.\n"
	  "    [line-fec] and [host-fec] select that side's code: 0 none,\n"
	  "    1 Reed-Solomon, 2 clause 74. Line defaults to none; host\n"
	  "    defaults to clause 74 at 25G and none at 10G, to match the\n"
	  "    Sparx5 end of the host link. The sides are independent --\n"
	  "    the reference board runs clause 74 towards the backplane host\n"
	  "    and Reed-Solomon towards the optical line.\n"
	  "    Reed-Solomon is a 25G code and is what 25GBASE-CR requires; it\n"
	  "    silences block lock and HI_BER on that side, leaving the\n"
	  "    codeword counters as the only quality signal, which is why it\n"
	  "    defaults off. Clause 74 works at 10G and 25G. 1G has no FEC and\n"
	  "    either argument is rejected there.\n"
	  "    Configures both sides' PCS and SerDes with autonegotiation off,\n"
	  "    and sources idles into the line transmitter so the far end can\n"
	  "    lock without the host side being up. Run on both ends of a\n"
	  "    cable, then check with malibu_status.");

/* The line side alone, as a line whose negotiation failed is put back */
static int do_malibu_link_line(struct cmd_tbl *cmdtp, int flag, int argc,
			       char *const argv[])
{
	struct malibu_port_iter it;
	struct phy_device *phydev;
	enum malibu25_media media;
	unsigned long speed;
	int line_fec, ret;

	if (argc < 4 || argc > 6)
		return CMD_RET_USAGE;
	if (malibu_parse_speed(cmdtp, argv[3], &speed, &media))
		return CMD_RET_USAGE;
	if (argc >= 5) {
		media = simple_strtoul(argv[4], NULL, 10);
		if (media >= MALIBU25_MEDIA_MAX)
			return CMD_RET_USAGE;
	}
	line_fec = speed == SPEED_25000 ? MALIBU25_FEC_RS : MALIBU25_FEC_NONE;
	if (argc == 6) {
		line_fec = malibu_link_fec(argv[5]);
		if (line_fec < 0)
			return CMD_RET_USAGE;
	}

	if (malibu_ports_begin(&it, "malibu_link_line", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while ((phydev = malibu_ports_next(&it))) {
		ret = malibu25_config_line(phydev, speed, media, line_fec);
		if (ret) {
			printf("malibu_link_line: configuration failed (%d)\n",
			       ret);
			it.failed = true;
			continue;
		}
		printf("malibu_link_line: addr %d line configured at %luG, fec %s\n",
		       it.addr, speed / 1000, malibu25_fec_name(line_fec));
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_link_line, 6, 0, do_malibu_link_line,
	   "configure a LAN8044 channel's line side alone, at a fixed speed",
	   "<miim-base-addr> <ports> <speed> [media] [line-fec]\n"
	   "    Arguments as malibu_link; <speed> is 10000 or 25000, the speed\n"
	   "    the channel already runs. [line-fec] defaults to Reed-Solomon\n"
	   "    at 25G and none at 10G, as 25GBASE-CR needs. Only the line\n"
	   "    datapath is held in reset, so the host link stays up: it puts\n"
	   "    a line whose clause-73 negotiation did not complete back to a\n"
	   "    forced link. The channel must have been configured by\n"
	   "    malibu_link or a network start first.");

static int do_malibu_status(struct cmd_tbl *cmdtp, int flag, int argc,
			    char *const argv[])
{
	struct malibu_port_iter it;
	struct phy_device *phydev;

	if (argc != 3)
		return CMD_RET_USAGE;

	if (malibu_ports_begin(&it, "malibu_status", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while ((phydev = malibu_ports_next(&it)))
		malibu25_dump_status(phydev);

	return malibu_ports_end(&it);
}

/* Trailing spaces trimmed, unprintable bytes shown as '.' */
static void malibu_sfp_str(const char *what, const u8 *b, int len)
{
	int end = len;

	while (end > 0 && (b[end - 1] == ' ' || !b[end - 1]))
		end--;
	printf("  %-8s \"", what);
	for (int i = 0; i < end; i++)
		putc(b[i] >= 0x20 && b[i] < 0x7f ? b[i] : '.');
	printf("\"\n");
}

static const char * const malibu_media_names[] = {
	[MALIBU25_MEDIA_SR]		= "sr",
	[MALIBU25_MEDIA_DAC]		= "dac",
	[MALIBU25_MEDIA_25G_SR]		= "25g-sr",
	[MALIBU25_MEDIA_25G_DAC1M]	= "25g-dac1m",
	[MALIBU25_MEDIA_25G_DAC2M]	= "25g-dac2m",
	[MALIBU25_MEDIA_1000BASE_T]	= "1000base-t",
};

/* SFF-8472 base ID: just the fields that say what is fitted */
static void malibu_sfp_info(struct phy_device *phydev)
{
	static const int speeds[] = { SPEED_1000, SPEED_10000, SPEED_25000 };
	u8 id[96];
	int ret;

	ret = malibu25_sfp_read(phydev, MALIBU25_SFP_EEPROM, 0, id,
				sizeof(id));
	if (ret < 0) {
		printf("  EEPROM read failed (%d)\n", ret);
		return;
	}

	printf("  id 0x%02x  connector 0x%02x  rate %u Mb/s  copper length %u m\n",
	       id[0], id[2], id[12] * 100, id[18]);
	printf("  compliance %02x %02x %02x %02x %02x %02x %02x %02x  ext 0x%02x\n",
	       id[3], id[4], id[5], id[6], id[7], id[8], id[9], id[10], id[36]);
	malibu_sfp_str("vendor", &id[20], 16);
	malibu_sfp_str("part", &id[40], 16);
	malibu_sfp_str("rev", &id[56], 4);
	malibu_sfp_str("serial", &id[68], 16);

	/* What the switch would configure the line side for, at each rate */
	printf("  media   ");
	for (int i = 0; i < ARRAY_SIZE(speeds); i++) {
		ret = malibu25_sfp_media(phydev, speeds[i]);
		printf(" %uG %s", speeds[i] / 1000,
		       ret >= 0 ? malibu_media_names[ret] :
		       ret == -ENOENT ? "(not recognised)" : "(read failed)");
	}
	printf("\n");
}

static int do_malibu_sfp(struct cmd_tbl *cmdtp, int flag, int argc,
			 char *const argv[])
{
	struct malibu25_sfp_status st;
	struct malibu_port_iter it;
	struct phy_device *phydev;
	ulong dev, reg, val;
	u16 v16;
	u8 byte;
	int ret;

	if (argc < 3)
		return CMD_RET_USAGE;

	if (malibu_ports_begin(&it, "malibu_sfp", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while ((phydev = malibu_ports_next(&it))) {
		ret = malibu25_sfp_status(phydev, &st);
		if (ret < 0) {
			printf("malibu_sfp: addr %d: status read failed (%d)\n",
			       it.addr, ret);
			it.failed = true;
			continue;
		}
		printf("addr %d: %s  tx_disable=%d tx_fault=%d rx_los=%d\n",
		       it.addr, st.present ? "module present" : "cage empty",
		       st.tx_disable, st.tx_fault, st.rx_los);
		if (!st.present)
			continue;

		if (argc == 3) {
			malibu_sfp_info(phydev);
			continue;
		}

		if (!strcmp(argv[3], "tx") && argc == 5) {
			bool on = !strcmp(argv[4], "on");

			if (!on && strcmp(argv[4], "off"))
				return CMD_RET_USAGE;
			ret = malibu25_sfp_tx_enable(phydev, on);
			if (ret < 0) {
				printf("  tx %s failed (%d)\n", argv[4], ret);
				it.failed = true;
			}
			continue;
		}

		dev = simple_strtoul(argv[4], NULL, 16);
		reg = simple_strtoul(argv[5], NULL, 16);
		if (!strcmp(argv[3], "rd") && argc == 6) {
			ret = malibu25_sfp_read(phydev, dev, reg, &byte, 1);
			if (!ret)
				printf("  0x%02lx[0x%02lx] = 0x%02x\n", dev, reg,
				       byte);
		} else if (!strcmp(argv[3], "rd16") && argc == 6) {
			ret = malibu25_sfp_read16(phydev, dev, reg, &v16);
			if (!ret)
				printf("  0x%02lx[0x%02lx] = 0x%04x\n", dev, reg,
				       v16);
		} else if (!strcmp(argv[3], "bbrd") && argc == 7) {
			u8 seq[64];
			int n = simple_strtoul(argv[6], NULL, 10);

			if (n < 1 || n > sizeof(seq))
				return CMD_RET_USAGE;
			ret = malibu25_sfp_bitbang_read(phydev, dev, reg, seq,
							n);
			if (!ret) {
				printf("  0x%02lx[0x%02lx..]:", dev, reg);
				for (int i = 0; i < n; i++)
					printf(" %02x", seq[i]);
				printf("\n");
			}
		} else if (!strcmp(argv[3], "wr16") && argc == 7) {
			val = simple_strtoul(argv[6], NULL, 16);
			ret = malibu25_sfp_write16(phydev, dev, reg, val);
		} else {
			return CMD_RET_USAGE;
		}
		if (ret < 0) {
			printf("  %s failed (%d)\n", argv[3], ret);
			it.failed = true;
		}
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_sfp, 7, 0, do_malibu_sfp,
	   "read the SFP cage behind a LAN8044 channel",
	   "<miim-base-addr> <ports> [tx on|off | rd|rd16|wr16|bbrd <dev> <reg> [value|n]]\n"
	   "    First two arguments as malibu_probe. With nothing more, prints\n"
	   "    the cage's status pins -- presence, TX_DISABLE, TX_FAULT,\n"
	   "    RX_LOS -- and, for a fitted module, what its ID EEPROM says it\n"
	   "    is. tx on|off drives TX_DISABLE low or high, turning the\n"
	   "    module's transmitter on or off; the switch turns it on when it\n"
	   "    configures the PHY.\n"
	   "    rd reads one byte through the channel's TWI; rd16 and wr16\n"
	   "    access a 16-bit register, as a copper module's PHY at 56 has,\n"
	   "    by driving the same pins directly, which the TWI cannot do.\n"
	   "    bbrd reads n bytes (decimal) in one transaction that way.\n"
	   "    <dev>, <reg> and <value> are all hex, so register 27 is 1b.\n"
	   "    An empty cage is\n"
	   "    reported and skipped, since the TWI cannot tell a missing\n"
	   "    module from one reading 0xff.");

U_BOOT_CMD(malibu_status, 3, 0, do_malibu_status,
	  "dump LAN8044 SerDes and PCS status for one channel",
	  "<miim-base-addr> <ports>\n"
	  "    Same arguments as malibu_probe. Reports both sides in bring-up\n"
	  "    order -- lane reset, PLL and CDR lock, signal detect, then the\n"
	  "    PCS -- so the first failing line localises the problem. Which\n"
	  "    PCS is reported follows whichever the side has enabled: block\n"
	  "    lock and HI_BER at 10G and 25G, comma alignment and the link\n"
	  "    state at 1G.");
