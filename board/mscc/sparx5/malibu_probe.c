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
#ifdef CONFIG_CMD_MALIBU_DEBUG
#include "../../../drivers/net/phy/malibu25_mcu.h"
#endif /* CONFIG_CMD_MALIBU_DEBUG */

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

#ifdef CONFIG_CMD_MALIBU_DEBUG
/* Read-only MCU/strap state dump, used to tell "the MCU never booted" apart
 * from "the host is reading the wrong register".
 *
 * The vendor driver reaches its 32-bit CSR-ring registers through an address
 * translation (lan80xx_csr_rd() with is32 set): the logical address is split
 * into a target base plus an offset, and the real MDIO register number is
 * base | (offset << 1), read as two consecutive 16-bit registers holding the
 * low and high halves. Registers declared with is32 clear (DEVICE_ID_REG,
 * DEVICE_SILICON_REVISION_REG) are plain 16-bit passthrough reads instead.
 * Both forms of the mailbox flag address are printed so the translation can
 * be checked against hardware rather than assumed.
 */
#define LAN8044_SILICON_REV_REG		0x2
#define LAN8044_REV_A0			0xA0
#define LAN8044_REV_A1			0xA1

/* MCU_IO_MNGT_MISC:MCU_BOOT_INFO:MCU_BOOT_STATUS_REG, a plain 16-bit read.
 * Reports what the on-die MCU boot ROM did.
 */
#define LAN8044_MCU_BOOT_STATUS_REG	0x1E0
#define LAN8044_BOOT_STS_DFU_MODE	0x12

/* STRAP_INFO, per sw-mesa's lan80xx_mcu.h. Translates to itself: the
 * containing address range does not override the target base, so the offset
 * is zero.
 */
#define LAN8044_STRAP_READ_REG		0x200
#define LAN8044_STRAP_DFU		BIT(0)
#define LAN8044_STRAP_SERDES_INIT	BIT(1)

/* MAILBOX_FLAG_REGISTER: logical 0xDA00 within the mailbox range based at
 * 0xD800, so offset 0x200 and real address 0xD800 | (0x200 << 1) = 0xDC00.
 */
#define LAN8044_MAILBOX_FLAG_LOGICAL	0xDA00
#define LAN8044_MAILBOX_FLAG_XLATED	0xDC00
#define LAN8044_MAILBOX_MCU_READY	BIT(2)
#define LAN8044_MAILBOX_DFU_FIRST_PKT	BIT(6)

static void malibu_dump_pair(struct mii_dev *bus, int addr, const char *label,
			     int reg)
{
	int lo, hi;

	lo = mscc_miim_read(bus, addr, LAN8044_DEVICE_ID_DEVAD, reg);
	hi = mscc_miim_read(bus, addr, LAN8044_DEVICE_ID_DEVAD, reg + 1);
	if (lo < 0 || hi < 0) {
		printf("  %-28s (reg 0x%04x): read failed (%d, %d)\n", label,
		       reg, lo, hi);
		return;
	}

	printf("  %-28s (reg 0x%04x): 0x%04x%04x  [lo 0x%04x hi 0x%04x]\n",
	       label, reg, hi, lo, lo, hi);
}

static int do_malibu_mcu(struct cmd_tbl *cmdtp, int flag, int argc,
			 char *const argv[])
{
	struct malibu_port_iter it;
	int rev, strap, mcu_flag, boot_sts;

	if (argc != 3)
		return CMD_RET_USAGE;

	if (malibu_ports_begin(&it, "malibu_mcu", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while (malibu_ports_advance(&it)) {
		rev = mscc_miim_read(it.bus, it.addr, LAN8044_DEVICE_ID_DEVAD,
				     LAN8044_SILICON_REV_REG);
		if (rev < 0) {
			printf("malibu_mcu: silicon revision read failed (%d)\n", rev);
			it.failed = true;
			continue;
		}
		printf("LAN8044 @ addr %d:\n", it.addr);
		printf("  %-28s (reg 0x%04x): 0x%02x%s\n", "silicon revision",
		       LAN8044_SILICON_REV_REG, rev & 0xff,
		       ((rev & 0xff) == LAN8044_REV_A0 ||
			(rev & 0xff) == LAN8044_REV_A1) ?
				 "  [A0/A1: boot ROM needs SERDES_INIT strap high]" :
				 "");

		boot_sts = mscc_miim_read(it.bus, it.addr, LAN8044_DEVICE_ID_DEVAD,
					  LAN8044_MCU_BOOT_STATUS_REG);
		if (boot_sts >= 0)
			printf("  %-28s (reg 0x%04x): 0x%04x%s\n", "MCU_BOOT_STATUS",
			       LAN8044_MCU_BOOT_STATUS_REG, boot_sts,
			       boot_sts == LAN8044_BOOT_STS_DFU_MODE ?
					 "  [DFU mode: awaiting firmware download]" : "");

		malibu_dump_pair(it.bus, it.addr, "STRAP_READ_REG",
				 LAN8044_STRAP_READ_REG);
		strap = mscc_miim_read(it.bus, it.addr, LAN8044_DEVICE_ID_DEVAD,
				       LAN8044_STRAP_READ_REG);
		if (strap >= 0)
			printf("  %-28s            : DFU=%d SERDES_INIT=%d\n", "straps",
			       !!(strap & LAN8044_STRAP_DFU),
			       !!(strap & LAN8044_STRAP_SERDES_INIT));

		malibu_dump_pair(it.bus, it.addr, "MAILBOX_FLAG (translated)",
				 LAN8044_MAILBOX_FLAG_XLATED);
		malibu_dump_pair(it.bus, it.addr, "MAILBOX_FLAG (logical)",
				 LAN8044_MAILBOX_FLAG_LOGICAL);

		mcu_flag = mscc_miim_read(it.bus, it.addr, LAN8044_DEVICE_ID_DEVAD,
					  LAN8044_MAILBOX_FLAG_XLATED);
		if (mcu_flag >= 0)
			printf("  %-28s            : %s (bit 2 of translated flag)\n",
			       "MCU ready",
			       (mcu_flag & LAN8044_MAILBOX_MCU_READY) ? "YES" : "no");
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_mcu, 3, 0, do_malibu_mcu,
	  "dump LAN8044 silicon revision, straps and MCU mailbox flag",
	  "<miim-base-addr> <ports>\n"
	  "    Same arguments as malibu_probe. Reads only -- issues no reset,\n"
	  "    so on a fresh boot this shows the power-on MCU state.");

/* Attempt to boot the on-die MCU using register writes only, no mailbox and
 * no firmware download.
 *
 * The vendor driver's A0/A1 workaround forces the SERDES_INIT strap high
 * because the default boot ROM code fails on those revisions, but it applies
 * the strap override *after* the chip-wide reset that restarts the MCU, and
 * nothing later in its PRE path resets the MCU again -- so the override only
 * takes effect on a subsequent MCU reset. This sets the override first and
 * then issues the register-level MCU reset that lan80xx_fw_update_priv()
 * uses (BLOCK_LVL_SOFT_RESET2 = SW_RESET_MCU), then polls for progress.
 *
 * STRAP_OVERRIDE_REG and BLOCK_LVL_SOFT_RESET2 are declared 32-bit, but they
 * sit in an address range that lan80xx_get_base_adr() leaves untranslated
 * (offset zero, no shift), and both are odd addresses, so the vendor code's
 * "write upper half at reg|1, then lower half at reg" collapses to a single
 * 16-bit write of the low half at the logical address.
 */
#define LAN8044_STRAP_OVERRIDE_REG	0x201
#define LAN8044_BLOCK_LVL_SOFT_RESET2	0x203
#define LAN8044_SW_RESET_MCU		0x02

#define LAN8044_MCU_BOOT_POLL_MS	20
#define LAN8044_MCU_BOOT_TIMEOUT_MS	3000

static int do_malibu_mcu_start(struct cmd_tbl *cmdtp, int flag, int argc,
			       char *const argv[])
{
	struct malibu_port_iter it;
	unsigned long start;
	int strap, want_strap, boot_sts, mcu_flag, ret;

	if (argc < 3 || argc > 4)
		return CMD_RET_USAGE;

	if (malibu_ports_begin(&it, "malibu_mcu_start", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while (malibu_ports_advance(&it)) {
		strap = mscc_miim_read(it.bus, it.addr, LAN8044_DEVICE_ID_DEVAD,
				       LAN8044_STRAP_OVERRIDE_REG);
		if (strap < 0) {
			printf("malibu_mcu_start: STRAP_OVERRIDE_REG read failed (%d)\n",
			       strap);
			it.failed = true;
			continue;
		}

		if (argc == 4)
			want_strap = simple_strtoul(argv[3], NULL, 16);
		else
			want_strap = strap | LAN8044_STRAP_SERDES_INIT;

		printf("STRAP_OVERRIDE_REG (reg 0x%04x): 0x%04x -> 0x%04x\n",
		       LAN8044_STRAP_OVERRIDE_REG, strap, want_strap);

		ret = mscc_miim_write(it.bus, it.addr, LAN8044_DEVICE_ID_DEVAD,
				      LAN8044_STRAP_OVERRIDE_REG, want_strap);
		if (ret < 0) {
			printf("malibu_mcu_start: STRAP_OVERRIDE_REG write failed (%d)\n",
			       ret);
			it.failed = true;
			continue;
		}

		strap = mscc_miim_read(it.bus, it.addr, LAN8044_DEVICE_ID_DEVAD,
				       LAN8044_STRAP_OVERRIDE_REG);
		printf("STRAP_OVERRIDE_REG readback         : 0x%04x  SERDES_INIT=%d\n",
		       strap, !!(strap & LAN8044_STRAP_SERDES_INIT));

		printf("resetting MCU (reg 0x%04x = 0x%02x)\n",
		       LAN8044_BLOCK_LVL_SOFT_RESET2, LAN8044_SW_RESET_MCU);
		ret = mscc_miim_write(it.bus, it.addr, LAN8044_DEVICE_ID_DEVAD,
				      LAN8044_BLOCK_LVL_SOFT_RESET2,
				      LAN8044_SW_RESET_MCU);
		if (ret < 0) {
			printf("malibu_mcu_start: MCU reset write failed (%d)\n", ret);
			it.failed = true;
			continue;
		}

		start = get_timer(0);
		do {
			boot_sts = mscc_miim_read(it.bus, it.addr, LAN8044_DEVICE_ID_DEVAD,
						  LAN8044_MCU_BOOT_STATUS_REG);
			mcu_flag = mscc_miim_read(it.bus, it.addr, LAN8044_DEVICE_ID_DEVAD,
						  LAN8044_MAILBOX_FLAG_XLATED);
			if (boot_sts < 0 || mcu_flag < 0) {
				printf("malibu_mcu_start: poll read failed (%d, %d)\n",
				       boot_sts, mcu_flag);
				it.failed = true;
			continue;
			}
			if (mcu_flag & LAN8044_MAILBOX_MCU_READY) {
				printf("MCU ready after %lu ms (BOOT_STATUS 0x%04x, flag 0x%04x)\n",
				       get_timer(start), boot_sts, mcu_flag);
				return CMD_RET_SUCCESS;
			}
			mdelay(LAN8044_MCU_BOOT_POLL_MS);
		} while (get_timer(start) < LAN8044_MCU_BOOT_TIMEOUT_MS);

		printf("MCU still not ready after %u ms: BOOT_STATUS 0x%04x, flag 0x%04x\n",
		       LAN8044_MCU_BOOT_TIMEOUT_MS, boot_sts, mcu_flag);

		it.failed = true;
			continue;
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_mcu_start, 4, 0, do_malibu_mcu_start,
	  "set the LAN8044 strap override and reset its MCU, then poll",
	  "<miim-base-addr> <ports> [strap-override]\n"
	  "    First two arguments as malibu_probe. WRITES: sets\n"
	  "    STRAP_OVERRIDE_REG, then resets the MCU. Recoverable by a power\n"
	  "    cycle. Without [strap-override], sets SERDES_INIT (bit 1) on top\n"
	  "    of the current value; otherwise writes that hex value verbatim,\n"
	  "    e.g. 0x2 to keep SERDES_INIT but clear the DFU strap (bit 0).\n"
	  "    Polls MCU_BOOT_STATUS and the mailbox ready flag afterwards.");

#ifdef CONFIG_PHY_MICROCHIP_LAN80XX_MCU_DFU
/* Bench probe for the mailbox transport itself (drivers/net/phy/
 * malibu25_mcu.c), independent of whether a real firmware image has been
 * loaded -- the DFU-mode bootloader answers DFU_UPDATE (cmd 0xb) even
 * before any application firmware runs.
 *
 * [reset], if given, resets the MCU into DFU mode immediately before
 * sending, skipping malibu_mcu_start's own poll for MCU_READY (which can
 * never succeed here and just burns the DFU window sitting in a loop).
 * Needed because that window is short: MCU_BOOT_STATUS has been measured
 * reverting from DFU mode (0x12) back to its stalled boot-ROM value (0xe)
 * within a few seconds of reset if nothing claims the mailbox, which two
 * separate console commands reliably miss.
 */
static int do_malibu_mcu_mbox(struct cmd_tbl *cmdtp, int flag, int argc,
			      char *const argv[])
{
	struct malibu_port_iter it;
	struct phy_device *phydev;
	u8 payload[256];
	u8 resp[1024];
	int cmd, resp_len = 0, ret, i, payload_len = 0;

	if (argc < 4 || argc > 6)
		return CMD_RET_USAGE;

	cmd = simple_strtoul(argv[3], NULL, 16);

	if (argc >= 5) {
		int hexlen = strlen(argv[4]);

		if (hexlen % 2 || hexlen / 2 > (int)sizeof(payload)) {
			printf("malibu_mcu_mbox: payload must be an even-length hex string, max %d bytes\n",
			       (int)sizeof(payload));
			return CMD_RET_USAGE;
		}
		payload_len = hexlen / 2;
		for (i = 0; i < payload_len; i++) {
			char byte_str[3] = { argv[4][i * 2],
					      argv[4][i * 2 + 1], 0 };

			payload[i] = simple_strtoul(byte_str, NULL, 16);
		}
	}

	if (malibu_ports_begin(&it, "malibu_mcu_mbox", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while ((phydev = malibu_ports_next(&it))) {
		if (argc == 6) {
			ret = malibu25_mcu_reset_to_dfu_mode(phydev);
			if (ret < 0) {
				printf("malibu_mcu_mbox: reset to DFU mode failed (%d)\n",
				       ret);
				it.failed = true;
			continue;
			}
		}

		ret = malibu25_mcu_mbox_probe(phydev, cmd,
					      payload_len ? payload : NULL,
					      payload_len, resp, &resp_len);
		if (ret < 0) {
			printf("malibu_mcu_mbox: probe failed (%d)\n", ret);
			it.failed = true;
			continue;
		}

		printf("malibu_mcu_mbox: response id 0x%02x, %d bytes:\n", resp[0],
		       resp_len);
		for (i = 0; i < resp_len; i++)
			printf("%02x%s", resp[i], (i % 16 == 15) ? "\n" : " ");
		if (resp_len % 16)
			printf("\n");
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_mcu_mbox, 6, 0, do_malibu_mcu_mbox,
	  "send one raw packet to the LAN8044 MCU mailbox",
	  "<miim-base-addr> <ports> <cmd> [payload] [reset]\n"
	  "    First two arguments as malibu_probe; <cmd> is the mailbox\n"
	  "    command ID in hex (e.g. b for DFU_UPDATE). [payload] is an\n"
	  "    even-length hex string, sent as the command's data; omit for\n"
	  "    none, or pass an empty string to give [reset] with no payload.\n"
	  "    [reset], any non-empty value, resets the MCU into DFU mode\n"
	  "    immediately before sending, in this same command -- the DFU\n"
	  "    window is too short to catch with malibu_mcu_start followed by\n"
	  "    this command separately. Dumps whatever response comes back,\n"
	  "    or reports a timeout. The DFU-mode bootloader answers\n"
	  "    DFU_UPDATE only -- other commands need real application\n"
	  "    firmware running.");

/* Stream the real vendor firmware image, run POST1 and start it running
 * (drivers/net/phy/malibu25_mcu.c). The MCU has no persistent store for
 * it, so this runs the whole sequence on every boot: SHA check, reset into
 * DFU mode, chunked streaming, package-wide POST1, then a poll for the MCU
 * to switch to running it.
 *
 * The MCU and POST1 are both package-wide, so this connects all four
 * channels of the given address's package (a fixed, board-wiring fact:
 * four consecutive addresses, aligned to a multiple of four) and passes
 * them to malibu25_mcu_dfu_boot() together, not just the one given.
 */
static int do_malibu_mcu_dfu(struct cmd_tbl *cmdtp, int flag, int argc,
			     char *const argv[])
{
	struct phy_device *package[4];
	struct malibu_port_iter it;
	u16 part_id, fw_version;
	u32 done = 0;
	int pkg_base, i, ret;

	if (argc != 3)
		return CMD_RET_USAGE;

	if (malibu_ports_begin(&it, "malibu_mcu_dfu", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	/*
	 * The firmware download is per package, not per channel, so collapse
	 * the port list onto the packages it names and download once each.
	 * Without that, a range covering a whole device would re-download the
	 * same image to the same MCU four times.
	 */
	while (malibu_ports_advance(&it)) {
		pkg_base = it.addr & ~3;
		if (done & BIT(pkg_base))
			continue;
		done |= BIT(pkg_base);

		for (i = 0; i < 4; i++) {
			package[i] = phy_connect(it.bus, pkg_base + i, NULL,
						 PHY_INTERFACE_MODE_NA);
			if (!package[i]) {
				printf("malibu_mcu_dfu: phy_connect failed for addr %d\n",
				       pkg_base + i);
				it.failed = true;
				break;
			}
		}
		if (i < 4)
			continue;

		ret = malibu25_mcu_dfu_boot(package);
		if (ret < 0) {
			printf("malibu_mcu_dfu: boot failed (%d)\n", ret);
			it.failed = true;
				continue;
		}

		ret = malibu25_mcu_get_device_info(package[0], &part_id, &fw_version);
		if (ret < 0) {
			printf("malibu_mcu_dfu: booted, but device info read failed (%d)\n",
			       ret);
			it.failed = true;
				continue;
		}

		printf("malibu_mcu_dfu: running, part ID 0x%04x, firmware version %d.%d\n",
		       part_id, fw_version >> 8, fw_version & 0xff);
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_mcu_dfu, 3, 0, do_malibu_mcu_dfu,
	  "stream the LAN8044 MCU firmware image and start it",
	  "<miim-base-addr> <ports>\n"
	  "    Same arguments as malibu_probe, but operates on the whole\n"
	  "    quad package <phy-addr> belongs to (its package's four\n"
	  "    consecutive addresses), since the MCU and POST1 are both\n"
	  "    package-wide. WRITES: resets the MCU and streams the\n"
	  "    compiled-in firmware image over the mailbox -- recoverable\n"
	  "    by a power cycle. On success, prints the running firmware's\n"
	  "    part ID and version, read back to confirm real application\n"
	  "    code is running, not just that streaming completed.");

/* Start clause-73 autonegotiation on one channel (drivers/net/phy/
 * malibu25_mcu.c). The MCU firmware runs the negotiation and any link
 * training, so this hands it an advertisement and returns immediately --
 * malibu_kr_status reads the outcome. Needs the package MCU running, i.e.
 * malibu_mcu_dfu first.
 */
/*
 * Long enough for a negotiation that trains: against the external partner a
 * 25G negotiation completes within about 5 s.
 */
#define MALIBU_KR_WAIT_MS	10000

static int do_malibu_kr(struct cmd_tbl *cmdtp, int flag, int argc,
			char *const argv[])
{
	struct malibu25_kr_adv adv = { 0 };
	enum malibu25_kr_side side = MALIBU25_KR_LINE;
	struct malibu25_kr_status st;
	struct malibu_port_iter it;
	struct phy_device *phydev;
	unsigned long speeds, fec, xbits = 0;
	int ret;

	if (argc < 4 || argc > 8)
		return CMD_RET_USAGE;

	speeds = simple_strtoul(argv[3], NULL, 0);

	adv.speed_1g = !!(speeds & BIT(0));
	adv.speed_10g = !!(speeds & BIT(1));
	adv.speed_25g = !!(speeds & BIT(2));
	adv.speed_25g_kr_s = !!(speeds & BIT(3));

	/*
	 * Default the FEC advertisement to what the advertised speeds
	 * require rather than to nothing: clause 91 RS-FEC is mandatory for
	 * 25GBASE-CR, which is what a 25G DAC in the line-side cage
	 * negotiates as, so advertising 25G without it cannot resolve.
	 */
	if (argc >= 5) {
		fec = simple_strtoul(argv[4], NULL, 0);
		adv.fec_10g = !!(fec & BIT(0));
		adv.fec_25g_r = !!(fec & BIT(1));
		adv.fec_25g_rs = !!(fec & BIT(2));
	} else {
		adv.fec_25g_rs = adv.speed_25g || adv.speed_25g_kr_s;
	}

	if (argc >= 6) {
		side = simple_strtoul(argv[5], NULL, 10);
		if (side > MALIBU25_KR_BOTH) {
			printf("malibu_kr: side must be 0 (line), 1 (host) or 2 (both)\n");
			return CMD_RET_USAGE;
		}
	}

	if (argc >= 7)
		adv.bypass_training = !!simple_strtoul(argv[6], NULL, 10);

	/*
	 * The bits the vendor's own driver never sends, given in their own
	 * config-word positions so there is one numbering here rather than
	 * two -- these match the M25_MCU_KR_ADV_* defines and the vendor's
	 * KR_PORT_CONF struct. None of them is proven on this firmware.
	 */
	if (argc == 8) {
		xbits = simple_strtoul(argv[7], NULL, 0);
		if (xbits & ~GENMASK(17, 14)) {
			printf("malibu_kr: xbits: only bits 14-17 are settable (0x%lx given)\n",
			       xbits);
			return CMD_RET_USAGE;
		}
		adv.serdes_64bit = !!(xbits & M25_MCU_KR_ADV_SERDES_64BIT);
		adv.aneg_enable = !!(xbits & M25_MCU_KR_ADV_ANEG_ENABLE);
		adv.bypass_training_b16 =
			!!(xbits & M25_MCU_KR_ADV_BYPASS_TRAIN_B16);
		adv.ber_enable = !!(xbits & M25_MCU_KR_ADV_BER_ENABLE);
	}

	if (malibu_ports_begin(&it, "malibu_kr", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while ((phydev = malibu_ports_next(&it))) {
		ret = malibu25_mcu_kr_aneg_start(phydev, it.addr & 3, side, &adv, true);
		if (ret < 0) {
			printf("malibu_kr: could not start autonegotiation (%d)\n", ret);
			it.failed = true;
			continue;
		}

		printf("malibu_kr: addr %d: autonegotiation started, rs-fec %s, training %s\n",
		       it.addr, adv.fec_25g_rs ? "requested" : "off",
		       adv.bypass_training ? "bypassed" : "enabled");
		if (xbits)
			printf("          unproven config bits set: 0x%05lx\n", xbits);

		ret = malibu25_mcu_kr_wait(phydev, side, MALIBU_KR_WAIT_MS, &st);
		if (ret == -ETIMEDOUT) {
			printf("malibu_kr: addr %d: not complete after %d ms, left running\n",
			       it.addr, MALIBU_KR_WAIT_MS);
			continue;
		}
		if (ret < 0) {
			printf("malibu_kr: addr %d: status read failed (%d)\n",
			       it.addr, ret);
			it.failed = true;
			continue;
		}
		printf("malibu_kr: addr %d: complete at %dG, fec %s\n", it.addr,
		       st.speed / 1000,
		       st.rs_fec ? "rs" : st.r_fec ? "cl74" : "none");
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_kr, 8, 0, do_malibu_kr,
	  "start clause-73 autonegotiation on a LAN8044 channel",
	  "<miim-base-addr> <ports> <speeds> [fec] [side] [notrain] [xbits]\n"
	  "    First two arguments as malibu_probe. <speeds> is a bitmask of\n"
	  "    what to advertise: 1=1G 2=10G 4=25G-KR 8=25G-KR-S, so 4 is\n"
	  "    25G alone and 6 is 10G or 25G. [fec] is a bitmask of the FEC\n"
	  "    modes to request: 1=clause 74 at 10G, 2=clause 74 at 25G,\n"
	  "    4=clause 91 RS-FEC at 25G. It defaults to RS-FEC whenever a\n"
	  "    25G speed is advertised, because a 25G DAC in the line cage\n"
	  "    negotiates as 25GBASE-CR and clause 91 mandates RS-FEC for it\n"
	  "    -- advertising 25G without RS-FEC cannot resolve. Pass 0 to\n"
	  "    advertise no FEC deliberately. [side] 0=line (default) 1=host\n"
	  "    2=both -- the two sides negotiate independently and can resolve\n"
	  "    differently, so configure them separately unless they are to\n"
	  "    advertise the same thing. [notrain] 1 asks the MCU to skip link\n"
	  "    training, which short DAC links may not need.\n"
	  "    [xbits] sets configuration-word bits that the vendor's own\n"
	  "    driver never sends, so none of them is proven: 0x4000 the\n"
	  "    64b/66b SerDes mode 25G needs, 0x8000 the word's own\n"
	  "    autoneg-enable, 0x10000 bypass-training at the position the\n"
	  "    vendor struct names (as against [notrain], which uses the\n"
	  "    position their code writes -- and which is measured to have\n"
	  "    no effect), 0x20000 BER enable. Bits are given in their own\n"
	  "    config-word positions, so combine them by OR: 0x14000 is\n"
	  "    64b/66b plus that other bypass-training bit.\n"
	  "    Requires the package MCU to be running firmware: run\n"
	  "    malibu_mcu_dfu on this address first. Waits up to 10 s for\n"
	  "    the negotiation to complete, and pulses the PCS and KR\n"
	  "    datapath resets on a side that resolved to RS-FEC, as\n"
	  "    malibu_link does after enabling it: otherwise the rate\n"
	  "    adaptation FIFO can come up hung and carry one direction\n"
	  "    only. A negotiation still running at the timeout is left\n"
	  "    to finish without that pulse. Read the details with\n"
	  "    malibu_kr_status, and run this on both ends of a cable.");

static void malibu_kr_print(const char *what,
			    const struct malibu25_kr_status *st)
{
	printf("  %s: an_complete=%d speed=%d hcd=%u kr_active=%d\n",
	       what, st->an_complete, st->speed, st->hcd, st->kr_active);
	printf("        page_received=%d link_status=%d\n",
	       st->page_received, st->link_status);
	printf("        rs_fec=%d r_fec=%d nonce_match=%d incompatible=%d\n",
	       st->rs_fec, st->r_fec, st->nonce_match, st->incompatible_link);
	printf("        rem_fault=%d par_det_fault=%d\n",
	       st->rem_fault, st->par_det_fault);
	printf("        training: in_progress=%d frame_lock=%d rcvr_ready=%d failed=%d\n",
	       st->train_in_progress, st->frame_lock, st->rcvr_ready,
	       st->train_failed);
}

/* Raw registers behind the decoded status, for when a negotiation does not
 * complete. AN_SM is the arbitration state machine's current state, which
 * says directly where it is stuck; LD_ADV is what we transmit and LP_BP is
 * the link partner's base page, so an all-zero LP_BP means nothing was
 * received from the far end at all.
 */
static void malibu_kr_dump_raw(struct mii_dev *bus, int addr, int devad,
			       const char *what)
{
	static const struct {
		u16 reg;
		const char *name;
	} regs[] = {
		{ 0x0000, "AN_CFG0" },
		{ 0x8031, "AN_SM" },
		{ 0x8030, "AN_HIST" },
		{ 0x0010, "LD_ADV0" },
		{ 0x0011, "LD_ADV1" },
		{ 0x0012, "LD_ADV2" },
		{ 0x0013, "LP_BP0" },
		{ 0x0014, "LP_BP1" },
		{ 0x0015, "LP_BP2" },
		{ 0x0096, "PMD_CTRL" },
		{ 0x0097, "PMD_STS" },
		{ 0x8000, "AN_CFG1" },
		{ 0x8002, "AN_CFG2" },
	};
	int i, val;

	printf("  %s raw (mmd 0x%x):", what, devad);
	for (i = 0; i < ARRAY_SIZE(regs); i++) {
		val = mscc_miim_read(bus, addr, devad, regs[i].reg);
		if (val < 0)
			printf(" %s=err", regs[i].name);
		else
			printf(" %s=0x%04x", regs[i].name, val);
	}
	printf("\n");
}

static int do_malibu_kr_status(struct cmd_tbl *cmdtp, int flag, int argc,
			       char *const argv[])
{
	struct malibu25_kr_status st;
	struct malibu_port_iter it;
	struct phy_device *phydev;
	int ret;

	if (argc != 3)
		return CMD_RET_USAGE;

	if (malibu_ports_begin(&it, "malibu_kr_status", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while ((phydev = malibu_ports_next(&it))) {
		printf("LAN8044 @ addr %d clause-73 status:\n", it.addr);

		ret = malibu25_mcu_kr_status(phydev, true, &st);
		if (ret < 0) {
			it.failed = true;
			continue;
		}
		malibu_kr_print("line", &st);

		ret = malibu25_mcu_kr_status(phydev, false, &st);
		if (ret < 0) {
			it.failed = true;
			continue;
		}
		malibu_kr_print("host", &st);

		malibu_kr_dump_raw(it.bus, it.addr, 0x7, "line");
		malibu_kr_dump_raw(it.bus, it.addr, 0xf, "host");
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_kr_status, 3, 0, do_malibu_kr_status,
	  "read LAN8044 clause-73 autonegotiation and training state",
	  "<miim-base-addr> <ports>\n"
	  "    Same arguments as malibu_probe. Prints both sides. Only\n"
	  "    meaningful after malibu_kr; speed stays 0 and hcd stays 0\n"
	  "    until a negotiation completes. page_received is the bit that\n"
	  "    says whether the link partner answered at all -- read that\n"
	  "    before concluding anything from an empty LP_BP. par_det_fault\n"
	  "    is not that: it means parallel detection could not identify a\n"
	  "    non-autonegotiating partner unambiguously, which is a symptom\n"
	  "    of a negotiation that is not converging rather than a cause.\n"
	  "    The training line shows whether link training then ran and\n"
	  "    whether it succeeded.");

/*
 * Default MIIM base when the caller does not name one: mdio0, which is where
 * both PHY boards sit on this bench and the only bus the LAN8044 commands
 * have ever been used on. mscc,sparx5.dtsi declares the same address.
 */
#define MALIBU_PORTS_DEFAULT_BASE	0x6110102b0ULL

static const char *malibu_ports_speed(int speed)
{
	switch (speed) {
	case SPEED_1000:	return "1G";
	case SPEED_10000:	return "10G";
	case SPEED_25000:	return "25G";
	case 0:			return "-";
	default:		return "?";
	}
}

static int do_malibu_ports(struct cmd_tbl *cmdtp, int flag, int argc,
			   char *const argv[])
{
	phys_addr_t base = MALIBU_PORTS_DEFAULT_BASE;
	struct mii_dev *bus;
	int addr, found = 0;

	if (argc > 2)
		return CMD_RET_USAGE;
	if (argc == 2)
		base = simple_strtoull(argv[1], NULL, 16);

	bus = malibu_probe_get_bus(base);
	if (!bus) {
		printf("malibu_ports: could not set up MIIM bus @ 0x%llx\n",
		       (unsigned long long)base);
		return CMD_RET_FAILURE;
	}

	printf("LAN8044 channels on MIIM base 0x%llx\n",
	       (unsigned long long)base);
	printf("  addr  pkg  ch  mode   config      fec        line   host\n");

	/*
	 * Scan the whole clause-45 address space rather than assume where the
	 * parts sit, and identify a channel by its LAN8044 device ID rather
	 * than by a reply, since an absent address can read back stale data
	 * latched on the internal CSR bridge.
	 */
	for (addr = 0; addr < 32; addr++) {
		struct malibu25_port_info info;
		struct phy_device *phydev;
		int id, ret;
		char cfg[16], fec[12];

		id = bus->read(bus, addr, LAN8044_DEVICE_ID_DEVAD,
			       LAN8044_DEVICE_ID_REG);
		if (id != LAN8044_DEVICE_ID_EXPECTED)
			continue;

		phydev = phy_connect(bus, addr, NULL, PHY_INTERFACE_MODE_NA);
		if (!phydev) {
			printf("  %4d  phy_connect failed\n", addr);
			continue;
		}

		ret = malibu25_port_info(phydev, &info);
		if (ret < 0) {
			printf("  %4d  could not read state (%d)\n", addr, ret);
			continue;
		}

		found++;
		/*
		 * The config column reports what the channel was told to do and,
		 * for autonegotiation, what came of it: "aneg .." means enabled
		 * but not yet resolved, which is a different state from a settled
		 * link and is worth telling apart at a glance.
		 */
		if (!info.aneg)
			snprintf(cfg, sizeof(cfg), "forced");
		else if (info.aneg_complete && info.aneg_speed)
			snprintf(cfg, sizeof(cfg), "aneg %s",
				 malibu_ports_speed(info.aneg_speed));
		else if (info.aneg_complete)
			snprintf(cfg, sizeof(cfg), "aneg hcd%u", info.aneg_hcd);
		else
			snprintf(cfg, sizeof(cfg), "aneg ..");

		snprintf(fec, sizeof(fec), "%s/%s",
			 malibu25_fec_name(info.line_fec),
			 malibu25_fec_name(info.host_fec));

		printf("  %4d  %3d  %2d  %-7s%-12s%-10s%-7s%s\n",
		       addr, addr & ~3, addr & 3,
		       malibu_ports_speed(info.speed), cfg, fec,
		       !info.speed ? "-" :
		       info.line_up ? (info.line_high_ber ?
				       "up/HIBER" : "up") : "down",
		       !info.speed ? "-" : info.host_up ? "up" : "down");
	}

	if (!found) {
		printf("  none found -- no address answered with device ID 0x%04x\n",
		       LAN8044_DEVICE_ID_EXPECTED);
		return CMD_RET_FAILURE;
	}

	printf("  %d channel%s\n", found, found == 1 ? "" : "s");

	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(malibu_ports, 2, 0, do_malibu_ports,
	  "list every LAN8044 channel with its configured mode and link state",
	  "[miim-base-addr]\n"
	  "    Base defaults to 0x6110102b0 (mdio0), where both PHY boards sit\n"
	  "    on this bench. Scans all 32 clause-45 addresses and lists each\n"
	  "    one whose LAN8044 device ID reads 0x8044, so it needs no port\n"
	  "    map and reports whatever is actually fitted.\n"
	  "    Every field is read back from the hardware, not remembered, so\n"
	  "    it is valid for channels this driver did not configure. mode is\n"
	  "    the rate the PCS is actually running, taken from the PCS1G\n"
	  "    enable and otherwise the PLL feedback divider, with \"-\" for a\n"
	  "    channel whose PCS is not enabled at all. config is what the\n"
	  "    channel was told to do: \"forced\", or \"aneg <rate>\" with the\n"
	  "    negotiated result once clause 73 has completed, or \"aneg ..\"\n"
	  "    while it is enabled but unresolved -- so a settled negotiation\n"
	  "    is distinguishable from one still running or stuck. The\n"
	  "    negotiated rate is read from the KR status registers, which\n"
	  "    need no mailbox and no MCU firmware, so no separate\n"
	  "    malibu_kr_status call is needed for it.\n"
	  "    Read \"aneg <rate>\" as the last negotiated result rather than a\n"
	  "    live one: AN_STS0's completion bit has been seen to stay set\n"
	  "    after the link partner stopped transmitting, so it reports that\n"
	  "    a negotiation succeeded, not that one is succeeding now. Use\n"
	  "    the line column for whether the link is currently up.\n"
	  "    line and host are that side's link: block lock at 10G/25G,\n"
	  "    comma alignment plus a data transmit state at 1G. up/HIBER\n"
	  "    means locked but reporting a high bit error rate.\n"
	  "    fec shows the code active on each side as line/host: off, rs\n"
	  "    (Reed-Solomon, 25G only) or cl74 (clause 74). The two sides\n"
	  "    are independent.\n"
	  "    With RS-FEC on, the Reed-Solomon decoder corrects ahead of the\n"
	  "    PCS, so block\n"
	  "    lock and HI_BER stop reporting the channel -- the line link is\n"
	  "    then taken from codeword alignment instead, and HI_BER is not\n"
	  "    shown. For error rates under FEC read the codeword counters\n"
	  "    with malibu_status.\n"
	  "    Beware that block lock alone does not prove a peer is present:\n"
	  "    an SFP cage with nothing valid arriving can self-lock at 25G.\n"
	  "    At 1G the link state is trustworthy.");

/*
 * Decode one port's stored configuration word. The bit assignments are the
 * same ones the advertisement is built from, so a readback that decodes into
 * what was asked for is evidence the firmware kept it.
 */
static void malibu_kr_decode_cfg_word(u32 word)
{
	printf("      speeds    :%s%s%s%s%s\n",
	       word & M25_MCU_KR_ADV_1G ? " 1G" : "",
	       word & M25_MCU_KR_ADV_10G ? " 10G" : "",
	       word & M25_MCU_KR_ADV_25G_KR_S ? " 25G-KR-S" : "",
	       word & M25_MCU_KR_ADV_25G_KR ? " 25G-KR" : "",
	       word & GENMASK(7, 4) ? "" : " none");
	printf("      fec       :%s%s%s%s%s\n",
	       word & M25_MCU_KR_ADV_10G_FEC_REQ ? " req-r-fec-10G" : "",
	       word & M25_MCU_KR_ADV_10G_FEC_ABIL ? " able-r-fec-10G" : "",
	       word & M25_MCU_KR_ADV_25G_RFEC_REQ ? " req-r-fec-25G" : "",
	       word & M25_MCU_KR_ADV_25G_RSFEC_REQ ? " req-rs-fec-25G" : "",
	       word & GENMASK(3, 0) ? "" : " none");
	if (word & GENMASK(12, 8))
		printf("      next page :%s%s%s%s%s\n",
		       word & M25_MCU_KR_ADV_NP_ENABLE ? " enabled" : "",
		       word & M25_MCU_KR_ADV_NP_25G_KR ? " 25G-KR" : "",
		       word & M25_MCU_KR_ADV_NP_25G_CR ? " 25G-CR" : "",
		       word & M25_MCU_KR_ADV_NP_RS_FEC ? " rs-fec" : "",
		       word & M25_MCU_KR_ADV_NP_R_FEC ? " r-fec" : "");
	if (word & (GENMASK(18, 13)))
		printf("      other     :%s%s%s%s%s%s\n",
		       word & M25_MCU_KR_ADV_FW_HCD_RES ? " fw-hcd-resolve" : "",
		       word & M25_MCU_KR_ADV_SERDES_64BIT ? " serdes-64bit" : "",
		       word & M25_MCU_KR_ADV_ANEG_ENABLE ? " aneg-enable" : "",
		       word & M25_MCU_KR_ADV_BYPASS_TRAIN_B16 ? " bypass-train-b16" : "",
		       /*
			* Bit 17 comes back set on every port the firmware has
			* a configuration for, and nothing the host sends sets
			* it. The vendor's struct calls that position BER
			* enable; whether that is what it means here is not
			* established, so report the position, not a meaning.
			*/
		       word & M25_MCU_KR_ADV_BER_ENABLE ? " bit17(firmware-set)" : "",
		       word & M25_MCU_KR_ADV_BYPASS_TRAIN ? " bypass-train-b18" : "");
}

static int do_malibu_kr_cfg(struct cmd_tbl *cmdtp, int flag, int argc,
			    char *const argv[])
{
	u32 cfg[MALIBU25_KR_CFG_PORTS];
	struct phy_device *phydev;
	struct mii_dev *bus;
	phys_addr_t base;
	int addr, i, ret;

	if (argc != 3)
		return CMD_RET_USAGE;

	base = simple_strtoull(argv[1], NULL, 16);
	addr = simple_strtoul(argv[2], NULL, 10);

	bus = malibu_probe_get_bus(base);
	if (!bus) {
		printf("malibu_kr_cfg: could not set up MIIM bus @ 0x%llx\n",
		       (unsigned long long)base);
		return CMD_RET_FAILURE;
	}

	phydev = phy_connect(bus, addr, NULL, PHY_INTERFACE_MODE_NA);
	if (!phydev) {
		printf("malibu_kr_cfg: phy_connect failed\n");
		return CMD_RET_FAILURE;
	}

	ret = malibu25_mcu_kr_aneg_get(phydev, cfg);
	if (ret < 0) {
		printf("malibu_kr_cfg: could not read the table (%d)\n", ret);
		return CMD_RET_FAILURE;
	}

	printf("malibu_kr_cfg: addr %d: clause-73 configuration held by this package's MCU\n",
	       addr);

	for (i = 0; i < MALIBU25_KR_CFG_PORTS; i++) {
		bool host = i >= MALIBU25_KR_CFG_HOST_BASE;

		printf("  channel %d %s: 0x%08x%s\n",
		       i % MALIBU25_KR_CFG_HOST_BASE, host ? "host" : "line",
		       cfg[i], cfg[i] ? "" : "  (never configured)");
		if (cfg[i])
			malibu_kr_decode_cfg_word(cfg[i]);
	}

	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(malibu_kr_cfg, 3, 0, do_malibu_kr_cfg,
	  "read back the clause-73 configuration a LAN8044 MCU is holding",
	  "<miim-base-addr> <phy-addr>\n"
	  "    Same arguments as malibu_probe. Requires the package MCU to be\n"
	  "    running firmware: run malibu_mcu_dfu on this address first.\n"
	  "    Prints all eight ports of the package -- there is no per-port\n"
	  "    request, the MCU returns the whole table at once. This is the\n"
	  "    counterpart of the command malibu_kr sends, and the only way to\n"
	  "    see what the firmware actually stored rather than what was sent\n"
	  "    to it, which matters when a negotiation resolves a speed that\n"
	  "    was never advertised. Ports never configured read as zero.\n"
	  "    Bit 17 comes back set on every configured port without the host\n"
	  "    ever sending it.");

/*
 * IRQ vector names. Bits 3:0 are a single 4-bit rate field rather than four
 * flags, so this table's entry 0 covers that field and every later entry n
 * names bit n + 3.
 */
static const char * const malibu_kr_irq_names[] = {
	"AN_RATE", "GEN1_DONE", "GEN0_DONE", "INCP_LINK", "NP_RX", "NP_FAIL",
	"ACK_FAIL", "ABD_FAIL", "LINK_FAIL", "AN_GOOD", "CMPL_ACK",
	"AN_RATE_DET", "AN_TRAIN", "AN_XMIT_DISABLE", "DME_VIOL_1",
	"DME_VIOL_0", "FRLOCK_1", "FRLOCK_0", "REM_RDY_1", "REM_RDY_0",
	"BER_BUSY_1", "BER_BUSY_0", "MW_DONE", "WT_DONE", "LPCVALID",
	"LPSVALID", "KR_ACTV", "ACK_FIN", "NP_REQ",
};

/*
 * Arbitration state machine states. Two codes are unused by the firmware
 * and have no name in the vendor's table either; they are shown as numbers
 * rather than silently blank.
 */
static const char * const malibu_kr_state_names[] = {
	"AN_ENABLE", "XMT_DISABLE", "ABILITY_DET", "ACK_DET", "COMPLETE_ACK",
	"TRAIN", "AN_GOOD_CHK", "AN_GOOD", "RATE_DET", NULL, NULL,
	"LINK_STAT_CHK", "PARLL_DET_FAULT", "WAIT_RATE_DONE", "NXTPG_WAIT",
	"WAIT_FW_RES",
};

/* Records are little endian, as written by the MCU's own core */
static u32 malibu_kr_le32(const u8 *p)
{
	return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24;
}

static u16 malibu_kr_le16(const u8 *p)
{
	return p[0] | p[1] << 8;
}

static void malibu_kr_print_irq(u32 irq)
{
	int bit;

	if (irq & M25_KR_LOG_IRQ_RATE)
		printf(" rate=%u", (unsigned int)(irq & M25_KR_LOG_IRQ_RATE));

	for (bit = 4; bit < 32; bit++) {
		if (!(irq & BIT(bit)))
			continue;
		if (bit - 3 < (int)ARRAY_SIZE(malibu_kr_irq_names))
			printf(" %s", malibu_kr_irq_names[bit - 3]);
		else
			printf(" bit%d", bit);
	}
}

/*
 * The link partner's base page as the firmware received it. The ability bits
 * are the whole reason for reading this log: they say what actually arrived,
 * as against what a host register reports having resolved.
 */
static void malibu_kr_print_page(const u8 *rec)
{
	u16 bp0 = malibu_kr_le16(rec + M25_KR_LOG_ANEG_BP0);
	u16 bp1 = malibu_kr_le16(rec + M25_KR_LOG_ANEG_BP0 + 2);
	u16 bp2 = malibu_kr_le16(rec + M25_KR_LOG_ANEG_BP0 + 4);
	u16 np0 = malibu_kr_le16(rec + M25_KR_LOG_ANEG_NP0);
	u16 np1 = malibu_kr_le16(rec + M25_KR_LOG_ANEG_NP0 + 2);
	u16 np2 = malibu_kr_le16(rec + M25_KR_LOG_ANEG_NP0 + 4);

	printf("      BP=%04x.%04x.%04x NP=%04x.%04x.%04x", bp0, bp1, bp2,
	       np0, np1, np2);
	printf(" sel=%u tn=%02x en=%02x ack=%u np=%u rf=%u\n",
	       (unsigned int)(bp0 & M25_KR_LOG_BP0_SELECTOR),
	       (unsigned int)((bp0 & M25_KR_LOG_BP0_ECHO_NONCE) >> 5),
	       (unsigned int)(bp1 & M25_KR_LOG_BP1_TX_NONCE),
	       !!(bp0 & M25_KR_LOG_BP0_ACK), !!(bp0 & M25_KR_LOG_BP0_NP),
	       !!(bp0 & M25_KR_LOG_BP0_RF));
	printf("      abilities:%s%s%s%s  fec=0x%x\n",
	       bp1 & M25_KR_LOG_BP1_A0_1G_KX ? " 1G-KX" : "",
	       bp1 & M25_KR_LOG_BP1_A2_10G_KR ? " 10G-KR" : "",
	       bp1 & M25_KR_LOG_BP1_A9_25G_KR_S ? " 25G-KR-S" : "",
	       bp1 & M25_KR_LOG_BP1_A10_25G_KR ? " 25G-KR" : "",
	       (unsigned int)((bp2 & M25_KR_LOG_BP2_FEC) >> 12));
	if (!(bp1 & (M25_KR_LOG_BP1_A0_1G_KX | M25_KR_LOG_BP1_A2_10G_KR |
		     M25_KR_LOG_BP1_A9_25G_KR_S | M25_KR_LOG_BP1_A10_25G_KR)))
		printf("      (no technology ability bits set in this page)\n");
}

/*
 * Walk the record stream. Type and therefore length come only from the IRQ
 * vector, so a record matching neither mask is stepped over as the shorter
 * of the two -- flagged, because if that guess is wrong every record after
 * it is misaligned and the walk is worthless from that point on.
 */
#define MALIBU_KR_LOG_CHUNK	1012
#define MALIBU_KR_LOG_WINDOW	(3 * MALIBU_KR_LOG_CHUNK)
#define MALIBU_KR_LOG_MAX_REC	64
#define MALIBU_KR_LOG_MAX_EMPTY	8

static u8 malibu_kr_log_buf[MALIBU_KR_LOG_WINDOW];

static void malibu_kr_walk(const u8 *buf, u32 avail)
{
	u32 prev_ts = 0, off = 0;
	int records = 0, empty = 0, unknown = 0;
	bool first = true;

	printf("    # time(us)     delta  state / IRQ\n");

	while (off + M25_KR_LOG_TRAIN_LEN <= avail &&
	       records < MALIBU_KR_LOG_MAX_REC) {
		const u8 *rec = buf + off;
		u32 ts = malibu_kr_le32(rec + M25_KR_LOG_REC_TS);
		u32 irq = malibu_kr_le32(rec + M25_KR_LOG_REC_IRQ);
		bool is_aneg = !!(irq & M25_KR_LOG_ANEG_MASK);
		u32 delta;

		if (!ts && !irq) {
			if (++empty >= MALIBU_KR_LOG_MAX_EMPTY)
				break;
			off += M25_KR_LOG_TRAIN_LEN;
			continue;
		}
		empty = 0;

		delta = first ? 0 : ts - prev_ts;
		prev_ts = ts;
		first = false;

		if (is_aneg) {
			u32 state;

			if (off + M25_KR_LOG_ANEG_LEN > avail)
				break;

			state = malibu_kr_le32(rec + M25_KR_LOG_ANEG_STATE) &
				GENMASK(3, 0);
			printf("  %3d %9u %+9d  %-16s irq=%08x", records, ts,
			       (int)delta,
			       malibu_kr_state_names[state] ?: "?",
			       irq);
			malibu_kr_print_irq(irq);
			printf("\n");
			malibu_kr_print_page(rec);
			off += M25_KR_LOG_ANEG_LEN;
		} else {
			printf("  %3d %9u %+9d  %-16s irq=%08x", records, ts,
			       (int)delta,
			       irq & M25_KR_LOG_TRAIN_MASK ? "[training]" :
							     "[unknown]",
			       irq);
			malibu_kr_print_irq(irq);
			printf("\n");
			if (!(irq & M25_KR_LOG_TRAIN_MASK))
				unknown++;
			off += M25_KR_LOG_TRAIN_LEN;
		}

		records++;

		if (irq & M25_KR_LOG_IRQ_AN_GOOD) {
			printf("  AN_GOOD at record %d -- negotiation completed here\n",
			       records - 1);
			break;
		}
	}

	printf("  %d record%s in %u bytes", records, records == 1 ? "" : "s",
	       avail);
	if (records == MALIBU_KR_LOG_MAX_REC)
		printf(", stopped at the %d-record cap", MALIBU_KR_LOG_MAX_REC);
	printf("\n");

	if (!records)
		printf("  log is empty -- enable tracing before the negotiation, not after\n");
	if (unknown)
		printf("  %d record%s matched neither type mask: lengths after the first are a guess\n",
		       unknown, unknown == 1 ? "" : "s");
}

static int do_malibu_kr_log(struct cmd_tbl *cmdtp, int flag, int argc,
			    char *const argv[])
{
	enum malibu25_kr_side side = MALIBU25_KR_LINE;
	struct phy_device *phydev;
	struct mii_dev *bus;
	phys_addr_t base;
	const char *op;
	u32 paddr, plen, got;
	unsigned long mask;
	int addr, ch, ret, i;
	u8 bits;

	if (argc < 4 || argc > 6)
		return CMD_RET_USAGE;

	base = simple_strtoull(argv[1], NULL, 16);
	addr = simple_strtoul(argv[2], NULL, 10);
	op = argv[3];
	ch = addr & 3;

	if (argc >= 5) {
		side = simple_strtoul(argv[4], NULL, 10);
		if (side > MALIBU25_KR_BOTH) {
			printf("malibu_kr_log: side must be 0 (line), 1 (host) or 2 (both)\n");
			return CMD_RET_USAGE;
		}
	}

	bits = 0;
	if (side == MALIBU25_KR_LINE || side == MALIBU25_KR_BOTH)
		bits |= BIT(ch + M25_MCU_KR_SIDE_LINE_SHIFT);
	if (side == MALIBU25_KR_HOST || side == MALIBU25_KR_BOTH)
		bits |= BIT(ch + M25_MCU_KR_SIDE_HOST_SHIFT);

	/*
	 * The partition map depends on the whole tracing set, not just this
	 * port, so every operation needs the same mask that was enabled. It
	 * defaults to this port alone -- the common case, and the one that
	 * gives the largest partition.
	 */
	mask = bits;
	if (argc == 6) {
		mask = simple_strtoul(argv[5], NULL, 0);
		if (!mask || mask > 0xff) {
			printf("malibu_kr_log: mask must be 1-0xff (line channels in bits 0-3, host in 4-7)\n");
			return CMD_RET_USAGE;
		}
		if ((mask & bits) != bits) {
			printf("malibu_kr_log: mask 0x%02lx does not include this channel/side (0x%02x)\n",
			       mask, bits);
			return CMD_RET_FAILURE;
		}
	}

	bus = malibu_probe_get_bus(base);
	if (!bus) {
		printf("malibu_kr_log: could not set up MIIM bus @ 0x%llx\n",
		       (unsigned long long)base);
		return CMD_RET_FAILURE;
	}

	phydev = phy_connect(bus, addr, NULL, PHY_INTERFACE_MODE_NA);
	if (!phydev) {
		printf("malibu_kr_log: phy_connect failed\n");
		return CMD_RET_FAILURE;
	}

	if (!strcmp(op, "on") || !strcmp(op, "off")) {
		u8 new_mask = !strcmp(op, "on") ? mask : mask & ~bits;

		ret = malibu25_mcu_kr_log_enable(phydev, new_mask);
		if (ret < 0) {
			printf("malibu_kr_log: %s failed (%d)%s\n", op, ret,
			       new_mask ? "" :
			       " -- the firmware may refuse an empty trace set");
			return CMD_RET_FAILURE;
		}

		printf("malibu_kr_log: tracing mask now 0x%02x\n", new_mask);
		for (i = 0; i < 8; i++) {
			if (!(new_mask & BIT(i)))
				continue;
			if (malibu25_kr_log_partition(new_mask, i & 3,
						      i < 4 ?
						      MALIBU25_KR_LINE :
						      MALIBU25_KR_HOST,
						      &paddr, &plen))
				continue;
			printf("  channel %d %s: 0x%08x len 0x%x\n", i & 3,
			       i < 4 ? "line" : "host", paddr, plen);
		}
		return CMD_RET_SUCCESS;
	}

	if (side == MALIBU25_KR_BOTH) {
		printf("malibu_kr_log: %s needs one side -- each side is its own partition\n",
		       op);
		return CMD_RET_USAGE;
	}

	ret = malibu25_kr_log_partition(mask, ch, side, &paddr, &plen);
	if (ret < 0) {
		printf("malibu_kr_log: no partition for channel %d %s in mask 0x%02lx (%d)\n",
		       ch, side == MALIBU25_KR_LINE ? "line" : "host", mask,
		       ret);
		return CMD_RET_FAILURE;
	}

	printf("malibu_kr_log: addr %d %s: partition 0x%08x len 0x%x, mask 0x%02lx\n",
	       addr, side == MALIBU25_KR_LINE ? "line" : "host", paddr, plen,
	       mask);

	if (!strcmp(op, "clr")) {
		ret = malibu25_mcu_kr_log_reset(phydev, paddr, plen);
		if (ret < 0) {
			printf("malibu_kr_log: clear failed (%d)\n", ret);
			return CMD_RET_FAILURE;
		}
		printf("  cleared\n");
		return CMD_RET_SUCCESS;
	}

	if (strcmp(op, "aneg") && strcmp(op, "raw"))
		return CMD_RET_USAGE;

	/*
	 * Only the head of the partition is read: records are appended from
	 * the start, and the record cap below is reached well inside this
	 * window, so pulling all 36 KB over the mailbox would be dozens of
	 * round trips for data that is never looked at.
	 */
	got = plen < MALIBU_KR_LOG_WINDOW ? plen : MALIBU_KR_LOG_WINDOW;
	for (i = 0; i < (int)got; i += MALIBU_KR_LOG_CHUNK) {
		int chunk = (int)got - i;

		if (chunk > MALIBU_KR_LOG_CHUNK)
			chunk = MALIBU_KR_LOG_CHUNK;

		ret = malibu25_mcu_mem_read(phydev, paddr + i,
					    malibu_kr_log_buf + i, chunk);
		if (ret < 0) {
			printf("  read at 0x%08x failed (%d)\n", paddr + i,
			       ret);
			return CMD_RET_FAILURE;
		}
	}

	if (!strcmp(op, "raw")) {
		u32 n = got < 256 ? got : 256;

		for (i = 0; i < (int)n; i += 16) {
			int j;

			printf("  %08x:", paddr + i);
			for (j = 0; j < 16 && i + j < (int)n; j++)
				printf(" %02x", malibu_kr_log_buf[i + j]);
			printf("\n");
		}
		printf("  %u of %u bytes shown\n", n, plen);
		return CMD_RET_SUCCESS;
	}

	malibu_kr_walk(malibu_kr_log_buf, got);

	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(malibu_kr_log, 6, 0, do_malibu_kr_log,
	  "read the LAN8044 firmware's own clause-73 negotiation trace",
	  "<miim-base-addr> <phy-addr> <on|off|clr|aneg|raw> [side] [mask]\n"
	  "    First two arguments as malibu_probe. [side] 0=line (default)\n"
	  "    1=host, 2=both for on/off only. Requires the package MCU to be\n"
	  "    running firmware: run malibu_mcu_dfu on this address first.\n"
	  "    The firmware traces its own negotiation and training state\n"
	  "    machines into MCU RAM, recording per event a timestamp, an IRQ\n"
	  "    vector, the state machine state, and for negotiation events the\n"
	  "    link partner's base and next pages as it received them. Those\n"
	  "    pages are the point: no host register shows what arrived, only\n"
	  "    what was resolved from it afterwards.\n"
	  "    Usual order: on, clr, then malibu_kr on both ends, then aneg.\n"
	  "    Tracing must be enabled before the negotiation runs. aneg also\n"
	  "    shows training records as single lines, so AN_TRAIN and any\n"
	  "    coefficient exchange are visible without a second view; raw\n"
	  "    hexdumps the head of the partition when a decode looks wrong.\n"
	  "    [mask] is the complete tracing set (line channels in bits 0-3,\n"
	  "    host in 4-7) and defaults to this channel and side alone. The\n"
	  "    log region is split evenly between the traced ports, so every\n"
	  "    operation must be given the same mask that was enabled -- pass\n"
	  "    it explicitly whenever more than one port is traced. The\n"
	  "    partition in use is printed every time.");
#endif /* CONFIG_PHY_MICROCHIP_LAN80XX_MCU_DFU */

#endif /* CONFIG_CMD_MALIBU_DEBUG */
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

#ifdef CONFIG_CMD_MALIBU_DEBUG
/* Statistical version of a link cycle: perturbs one end many times over and
 * reports how often the other end ends up in HI_BER. The event is only a few
 * percent per restart, so a tally over hundreds of iterations is the only way
 * to tell two candidate mechanisms apart.
 */
static int do_malibu_soak(struct cmd_tbl *cmdtp, int flag, int argc,
			  char *const argv[])
{
	struct phy_device *tx, *rx;
	enum malibu25_media media;
	unsigned int iters, mode, hold_ms;
	unsigned long speed;
	int tx_addr, rx_addr, ret;
	enum malibu25_fec grade = MALIBU25_FEC_NONE;
	struct mii_dev *bus;
	phys_addr_t base;

	if (argc < 7 || argc > 9)
		return CMD_RET_USAGE;

	base = simple_strtoull(argv[1], NULL, 16);
	tx_addr = simple_strtoul(argv[2], NULL, 10);
	rx_addr = simple_strtoul(argv[3], NULL, 10);
	iters = simple_strtoul(argv[4], NULL, 10);
	mode = simple_strtoul(argv[5], NULL, 10);
	hold_ms = simple_strtoul(argv[6], NULL, 10);
	if (argc == 9) {
		int g = malibu_link_fec(argv[8]);

		if (g < 0)
			return CMD_RET_USAGE;
		grade = g;
	}

	if (mode >= MALIBU25_SOAK_MODE_MAX) {
		printf("malibu_soak: mode must be 0 to %d\n",
		       MALIBU25_SOAK_MODE_MAX - 1);
		return CMD_RET_USAGE;
	}

	if (malibu_parse_speed(cmdtp, argc >= 8 ? argv[7] : "10000", &speed,
			       &media))
		return CMD_RET_USAGE;

	bus = malibu_probe_get_bus(base);
	if (!bus) {
		printf("malibu_soak: could not set up MIIM bus @ 0x%llx\n",
		       (unsigned long long)base);
		return CMD_RET_FAILURE;
	}

	tx = phy_connect(bus, tx_addr, NULL, PHY_INTERFACE_MODE_NA);
	rx = phy_connect(bus, rx_addr, NULL, PHY_INTERFACE_MODE_NA);
	if (!tx || !rx) {
		printf("malibu_soak: phy_connect failed\n");
		return CMD_RET_FAILURE;
	}

	ret = malibu25_soak(tx, rx, iters, mode, hold_ms, speed, media, grade);
	if (ret) {
		printf("malibu_soak: failed (%d)\n", ret);
		return CMD_RET_FAILURE;
	}

	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(malibu_soak, 9, 0, do_malibu_soak,
	  "measure how often restarting one end spoils the other",
	  "<miim-base-addr> <tx-addr> <rx-addr> <iters> <mode> <hold-ms>"
	  " [speed] [fec]\n"
	  "    Perturbs <tx-addr> repeatedly and classifies <rx-addr>'s line\n"
	  "    PCS after each round, reporting how many rounds it spoiled, how\n"
	  "    many of those never came up at all, and how many crossed\n"
	  "    between good and bad. What spoiled means follows the speed: at\n"
	  "    10G and 25G, HI_BER or a loss of block lock; at 1G, the PCS1G\n"
	  "    sticky bits for a link that went down or lost comma alignment.\n"
	  "    Both channels must already be linked with malibu_link, and\n"
	  "    [speed] must match.\n"
	  "    <mode> 0=restart the transmitter, 1=the same with the receiver\n"
	  "    held in reset across the outage, 2=restart the analog macro\n"
	  "    without reprogramming it, 3=re-run the full configuration,\n"
	  "    4=the same with the receiver held in reset, 5=run the local\n"
	  "    self test over a loopback and compare its verdict with the far\n"
	  "    end. <hold-ms> is how long the far end sees no signal, 0 for\n"
	  "    the 100 us minimum, and applies to modes 0 and 1 only.\n"
	  "    [fec] selects how each round is graded and must match how both\n"
	  "    ends were linked: 0 HI_BER or loss of block lock, 1 RS-FEC\n"
	  "    codeword counters (25G only, since RS-FEC silences HI_BER),\n"
	  "    2 the same as 0 plus clause 74's uncorrected-block counter,\n"
	  "    which makes it a strictly more sensitive superset of 0.\n"
	  "    Ctrl-C stops early.");

/* SerDes bit-error measurement. Both ends of a cable must be generating
 * before either side's error count means anything, so run this on each end,
 * let it accumulate, then read the counts.
 */
static int do_malibu_prbs(struct cmd_tbl *cmdtp, int flag, int argc,
			  char *const argv[])
{
	struct malibu_port_iter it;
	struct phy_device *phydev;
	unsigned long pattern = 5;	/* PRBS31 */
	int ret;
	bool line;

	if (argc < 4 || argc > 5)
		return CMD_RET_USAGE;

	if (!strcmp(argv[3], "line")) {
		line = true;
	} else if (!strcmp(argv[3], "host")) {
		line = false;
	} else {
		printf("malibu_prbs: side must be \"line\" or \"host\"\n");
		return CMD_RET_USAGE;
	}

	if (argc == 5)
		pattern = simple_strtoul(argv[4], NULL, 10);

	if (malibu_ports_begin(&it, "malibu_prbs", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while ((phydev = malibu_ports_next(&it))) {
		ret = malibu25_prbs_start(phydev, line, pattern);
		if (ret) {
			printf("malibu_prbs: failed to start (%d)\n", ret);
			it.failed = true;
			continue;
		}

		printf("malibu_prbs: addr %d %s side generating and checking pattern %lu\n",
		       it.addr, line ? "line" : "host", pattern);
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_prbs, 5, 0, do_malibu_prbs,
	  "start the LAN8044 SerDes bit-error self test on one side",
	  "<miim-base-addr> <ports> <line|host> [pattern]\n"
	  "    Enables the SerDes pattern generator and checker. [pattern] is\n"
	  "    0=PRBS7 1=PRBS9 2=PRBS11 3=PRBS15 4=PRBS23 5=PRBS31 (default)\n"
	  "    6=clock. Run on both ends of a cable, then read the counts with\n"
	  "    malibu_prbs_stat. This bypasses the PCS, so it drops block lock;\n"
	  "    re-run malibu_link to restore a normal link.");

static int do_malibu_pktmon(struct cmd_tbl *cmdtp, int flag, int argc,
			    char *const argv[])
{
	struct malibu25_pkt_counters c;
	struct malibu_port_iter it;
	struct phy_device *phydev;
	const char *action = "read";
	int ret;

	if (argc < 3 || argc > 4)
		return CMD_RET_USAGE;
	if (argc == 4)
		action = argv[3];

	if (strcmp(action, "read") && strcmp(action, "on") &&
	    strcmp(action, "off") && strcmp(action, "clr")) {
		printf("malibu_pktmon: action must be on, off, clr or read\n");
		return CMD_RET_USAGE;
	}

	if (malibu_ports_begin(&it, "malibu_pktmon", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while ((phydev = malibu_ports_next(&it))) {
		if (!strcmp(action, "on") || !strcmp(action, "off")) {
			ret = malibu25_pkt_mon_enable(phydev,
						      !strcmp(action, "on"));
			if (ret < 0)
				goto failed;
			printf("malibu_pktmon: addr %d monitor %s\n",
			       it.addr, action);
			continue;
		}

		if (!strcmp(action, "clr")) {
			ret = malibu25_pkt_mon_clear(phydev);
			if (ret < 0)
				goto failed;
			printf("malibu_pktmon: addr %d counters cleared\n",
			       it.addr);
			continue;
		}

		ret = malibu25_pkt_mon_read(phydev, &c);
		if (ret < 0)
			goto failed;

		printf("malibu_pktmon: addr %d good %u bad_crc %u fragmented %u lfault %u ber %u\n",
		       it.addr, c.good_crc, c.bad_crc, c.fragmented, c.lfault,
		       c.ber);
		continue;
failed:
		printf("malibu_pktmon: addr %d failed (%d)\n", it.addr, ret);
		it.failed = true;
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_pktmon, 4, 0, do_malibu_pktmon,
	   "read the LAN8044 packet monitor's frame counters",
	   "<miim-base-addr> <ports> [on|off|clr|read]\n"
	   "    First two arguments as malibu_probe; the action defaults to\n"
	   "    read. The monitor sits in the datapath and counts frames that\n"
	   "    pass through the chip -- good CRC, bad CRC, fragmented, local\n"
	   "    fault and BER events -- rather than judging the channel the\n"
	   "    way the PCS does. It needs nothing outside the chip, so it\n"
	   "    says whether frames arrive at all, independently of the\n"
	   "    switch and of the far end.\n"
	   "    Enable it with \"on\" before expecting counts, and clear\n"
	   "    before a measurement: the counters are frozen for the\n"
	   "    readback but not reset by it.\n");

static int do_malibu_fifo_kick(struct cmd_tbl *cmdtp, int flag, int argc,
			       char *const argv[])
{
	struct malibu_port_iter it;
	struct phy_device *phydev;
	bool line = true;
	int ret;

	if (argc < 3 || argc > 4)
		return CMD_RET_USAGE;
	if (argc == 4) {
		if (strcmp(argv[3], "line") && strcmp(argv[3], "host"))
			return CMD_RET_USAGE;
		line = !strcmp(argv[3], "line");
	}

	if (malibu_ports_begin(&it, "malibu_fifo_kick", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while ((phydev = malibu_ports_next(&it))) {
		ret = malibu25_rsfec_fifo_kick(phydev, line);
		if (ret < 0) {
			printf("malibu_fifo_kick: addr %d failed (%d)\n",
			       it.addr, ret);
			it.failed = true;
			continue;
		}
		printf("malibu_fifo_kick: addr %d %s datapath reset pulsed\n",
		       it.addr, line ? "line" : "host");
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_fifo_kick, 4, 0, do_malibu_fifo_kick,
	   "pulse a LAN8044 side's PCS and KR datapath resets",
	   "<miim-base-addr> <ports> [line|host]\n"
	   "    First two arguments as malibu_probe; the side defaults to\n"
	   "    line. Asserts and releases the side's PCS/KR transmit and\n"
	   "    receive datapath resets, the pulse that clears the rate\n"
	   "    adaptation FIFO hang RS-FEC can leave behind, and the one that\n"
	   "    recovers a line which negotiated but passes no frames from the\n"
	   "    host. Nothing is reconfigured. The link on that side drops\n"
	   "    briefly while it relocks.");

static int do_malibu_rxrst(struct cmd_tbl *cmdtp, int flag, int argc,
			   char *const argv[])
{
	struct malibu_port_iter it;
	struct phy_device *phydev;
	u16 pre_2b, pre_2e;
	int ret;

	if (argc != 3)
		return CMD_RET_USAGE;

	if (malibu_ports_begin(&it, "malibu_rxrst", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while ((phydev = malibu_ports_next(&it))) {
		ret = malibu25_restart_rx_analog(phydev, &pre_2b, &pre_2e);
		if (ret < 0) {
			printf("malibu_rxrst: addr %d failed (%d)\n",
			       it.addr, ret);
			it.failed = true;
			continue;
		}

		printf("malibu_rxrst: addr %d analog receive front end pulsed, from LANE_2B 0x%04x LANE_2E 0x%04x\n",
		       it.addr, pre_2b, pre_2e);
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_rxrst, 3, 0, do_malibu_rxrst,
	   "reset a LAN8044 channel's analog receive front end",
	   "<miim-base-addr> <ports>\n"
	   "    Same arguments as malibu_probe. Pulses the line-side\n"
	   "    continuous-time equaliser, phase interpolator and\n"
	   "    deserialiser demux together with the digital DFE and CDR, so\n"
	   "    the receiver acquires the incoming signal from scratch. The\n"
	   "    far transmitter is untouched, and nothing is reconfigured --\n"
	   "    the bits are pulsed back to the values found, because two of\n"
	   "    them have no configured value in this driver or the reference.\n"
	   "    Use it on a link that is up but erroring: it clears a receiver\n"
	   "    that adapted badly, and cannot help one whose incoming signal\n"
	   "    is genuinely degraded.\n");

static int do_malibu_lpbk(struct cmd_tbl *cmdtp, int flag, int argc,
			  char *const argv[])
{
	struct malibu_port_iter it;
	struct phy_device *phydev;
	int ret;
	bool line, enable;

	if (argc != 5)
		return CMD_RET_USAGE;

	if (!strcmp(argv[3], "line")) {
		line = true;
	} else if (!strcmp(argv[3], "host")) {
		line = false;
	} else {
		printf("malibu_lpbk: side must be \"line\" or \"host\"\n");
		return CMD_RET_USAGE;
	}

	if (!strcmp(argv[4], "on")) {
		enable = true;
	} else if (!strcmp(argv[4], "off")) {
		enable = false;
	} else {
		printf("malibu_lpbk: state must be \"on\" or \"off\"\n");
		return CMD_RET_USAGE;
	}

	if (malibu_ports_begin(&it, "malibu_lpbk", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while ((phydev = malibu_ports_next(&it))) {
		ret = malibu25_serdes_loopback(phydev, line, enable);
		if (ret) {
			printf("malibu_lpbk: failed (%d)\n", ret);
			it.failed = true;
			continue;
		}

		printf("malibu_lpbk: addr %d %s SerDes loopback %s\n", it.addr,
		       line ? "line" : "host", enable ? "on" : "off");
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_lpbk, 5, 0, do_malibu_lpbk,
	  "loop a LAN8044 SerDes back into itself, inside the chip",
	  "<miim-base-addr> <ports> <line|host> <on|off>\n"
	  "    Needs nothing plugged in, and isolates the SerDes from the cable\n"
	  "    and the far end. Required for the self-test checker to lock,\n"
	  "    since it compares against the local generator. Apply after\n"
	  "    malibu_link, which clears the loopback controls.");

static int do_malibu_prbs_arm(struct cmd_tbl *cmdtp, int flag, int argc,
			      char *const argv[])
{
	struct malibu_port_iter it;
	struct phy_device *phydev;
	int ret;
	bool line;

	if (argc != 4)
		return CMD_RET_USAGE;

	if (!strcmp(argv[3], "line")) {
		line = true;
	} else if (!strcmp(argv[3], "host")) {
		line = false;
	} else {
		printf("malibu_prbs_arm: side must be \"line\" or \"host\"\n");
		return CMD_RET_USAGE;
	}

	if (malibu_ports_begin(&it, "malibu_prbs_arm", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while ((phydev = malibu_ports_next(&it))) {
		ret = malibu25_prbs_rearm(phydev, line);
		if (ret) {
			printf("malibu_prbs_arm: failed (%d)\n", ret);
			it.failed = true;
			continue;
		}

		printf("malibu_prbs_arm: addr %d %s checker restarted\n", it.addr,
		       line ? "line" : "host");
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_prbs_arm, 4, 0, do_malibu_prbs_arm,
	  "restart the LAN8044 SerDes self-test checker and clear its count",
	  "<miim-base-addr> <ports> <line|host>\n"
	  "    Leaves the pattern generator running. Use this after both ends\n"
	  "    of a cable are generating, since the checker can only lock to a\n"
	  "    pattern that is already arriving.");

static int do_malibu_prbs_stat(struct cmd_tbl *cmdtp, int flag, int argc,
			       char *const argv[])
{
	struct malibu_port_iter it;
	struct phy_device *phydev;

	if (argc != 3)
		return CMD_RET_USAGE;

	if (malibu_ports_begin(&it, "malibu_prbs_stat", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while ((phydev = malibu_ports_next(&it))) {
		printf("LAN8044 @ addr %d:\n", it.addr);
		malibu25_prbs_status(phydev, true);
		malibu25_prbs_status(phydev, false);
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_prbs_stat, 3, 0, do_malibu_prbs_stat,
	  "read LAN8044 SerDes self-test state and error counts",
	  "<miim-base-addr> <ports>\n"
	  "    Same arguments as malibu_probe. Reports both sides. The error\n"
	  "    counter saturates at 0xffffffff rather than wrapping.");

#endif /* CONFIG_CMD_MALIBU_DEBUG */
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
#ifdef CONFIG_CMD_MALIBU_DEBUG

static int do_malibu_eq(struct cmd_tbl *cmdtp, int flag, int argc,
			char *const argv[])
{
	struct malibu_port_iter it;
	struct phy_device *phydev;

	if (argc != 3)
		return CMD_RET_USAGE;

	if (malibu_ports_begin(&it, "malibu_eq", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while ((phydev = malibu_ports_next(&it)))
		malibu25_dump_eq(phydev);

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_eq, 3, 0, do_malibu_eq,
	  "dump LAN8044 transmit taps and receive equaliser state",
	  "<miim-base-addr> <ports>\n"
	  "    Same arguments as malibu_probe. Read only. Per side: the\n"
	  "    transmit tap weights, which clause-72 training updates, and the\n"
	  "    receiver's adapted DFE taps H1-H5, data level, VGA and CTLE\n"
	  "    codes, beside the values forced by configuration.");

/* Bring-up test harness for the malibu25 PHY driver (drivers/net/phy/
 * malibu25.c), ahead of devicetree/&switch port wiring: drives the
 * standard phy_connect()/phy_config()/phy_startup() path directly against
 * a raw mii_dev bus, the same way sparx5_switch.c will eventually connect
 * a real switch port's PHY.
 */
static int do_malibu_phy_test(struct cmd_tbl *cmdtp, int flag, int argc,
			      char *const argv[])
{
	struct malibu_port_iter it;
	struct phy_device *phydev;

	if (argc != 3)
		return CMD_RET_USAGE;

	if (malibu_ports_begin(&it, "malibu_phy_test", argv[1], argv[2]))
		return CMD_RET_FAILURE;

	while ((phydev = malibu_ports_next(&it))) {
		printf("malibu_phy_test: matched driver \"%s\"\n", phydev->drv->name);

		if (phy_config(phydev)) {
			printf("malibu_phy_test: phy_config failed\n");
			it.failed = true;
			continue;
		}

		if (phy_startup(phydev)) {
			printf("malibu_phy_test: phy_startup failed\n");
			it.failed = true;
			continue;
		}

		printf("malibu_phy_test: link=%d speed=%d duplex=%d\n", phydev->link,
		       phydev->speed, phydev->duplex);
	}

	return malibu_ports_end(&it);
}

U_BOOT_CMD(malibu_phy_test, 3, 0, do_malibu_phy_test,
	  "connect/config/startup the malibu25 PHY driver against a live PHY",
	  "<miim-base-addr> <ports>\n"
	  "    Same arguments as malibu_probe. Confirms the standard uid/mask\n"
	  "    PHY-ID match selects the \"Microchip LAN8044\" driver (not the\n"
	  "    generic C45 fallback) and exercises its config/startup path.");

static int do_malibu_txtune(struct cmd_tbl *cmdtp, int flag, int argc,
			    char *const argv[])
{
	int val;

	if (argc == 1) {
		printf("malibu_txtune: transmit equalisation overrides\n");
		malibu25_tx_tune_show();
		return CMD_RET_SUCCESS;
	}

	if (argc != 3)
		return CMD_RET_USAGE;

	val = strcmp(argv[2], "media") ? (int)simple_strtoul(argv[2], NULL, 0)
				       : -1;

	switch (malibu25_tx_tune_set(argv[1], val)) {
	case 0:
		malibu25_tx_tune_show();
		return CMD_RET_SUCCESS;
	case -EINVAL:
		printf("malibu_txtune: %s: value out of range\n", argv[2]);
		return CMD_RET_FAILURE;
	default:
		printf("malibu_txtune: %s: no such field\n", argv[1]);
		return CMD_RET_FAILURE;
	}
}

U_BOOT_CMD(malibu_txtune, 3, 0, do_malibu_txtune,
	  "override LAN8044 transmit equalisation for a bring-up experiment",
	  "\n"
	  "    Show the current overrides.\n"
	  "malibu_txtune <field> <value>|media\n"
	  "    Force one transmit field, or return it to the media table's\n"
	  "    value. Takes effect at the next malibu_link, and applies to\n"
	  "    both sides of every channel configured after it -- so soak\n"
	  "    modes that only restart the macro keep whatever was set when\n"
	  "    the channel was last configured.\n"
	  "\n"
	  "    tap_dly2  LANE_05[3:0]  second tap delay, 0-15\n"
	  "    tap_dly   LANE_03[4:0]  post-cursor tap weight, 0-31\n"
	  "    tap_adv   LANE_06[7:4]  pre-cursor tap weight, 0-15\n"
	  "    tap_main  LANE_04[5]    main cursor weight, 0-1\n"
	  "    en_adv    LANE_07[0]    pre-cursor tap enable, 0-1\n"
	  "    en_dly    LANE_07[2]    post-cursor tap enable, 0-1\n"
	  "    en_main   LANE_06[0]    main cursor enable, 0-1\n"
	  "\n"
	  "    tap_dly2 is the field the reference driver corrupts with a\n"
	  "    misplaced field macro, leaving 3 where reset leaves 0. Forcing\n"
	  "    3 reproduces the transmit setting the silicon was\n"
	  "    characterised with.");
#endif /* CONFIG_CMD_MALIBU_DEBUG */
