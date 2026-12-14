// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Microsemi Corporation
 */

//#define DEBUG

#include <clk.h>
#include <common.h>
#include <config.h>
#include <dm.h>
#include <dm/devres.h>
#include <dm/of_access.h>
#include <dm/of_addr.h>
#include <dm/of_extra.h>
#include <fdt_support.h>
#include <i2c.h>
#include <linux/io.h>
#include <linux/ioport.h>
#include <malloc.h>
#include <miiphy.h>
#include <net.h>
#include <sfp_id.h>
#include <wait_bit.h>
#include <command.h>
/* The board hooks; this driver also serves LAN969x, which has no such header */
#if IS_ENABLED(CONFIG_ARCH_SPARX5)
#include <asm/arch/sparx5.h>
#endif

#include "sparx5_switch.h"

#include "sparx5_regs.h"
#include "sparx5_reg_offset.h"
#include "sparx5_kr.h"
#include "../phy/malibu25.h"

#include <dt-bindings/mscc/sparx5_data.h>

static struct sparx5_private *dev_priv;

/* The probed switch, for the switch command */
struct sparx5_private *sparx5_switch_priv(void)
{
	return dev_priv;
}

#define MAC_VID			1 /* Also = FID 1 */
#define ETH_ALEN		6

#define PGID_L2_UC(priv)		(priv->data->num_ports + 0)
#define PGID_L2_MC(priv)		(priv->data->num_ports + 1)
#define PGID_BROADCAST(priv)		(priv->data->num_ports + 2)
#define PGID_HOST(priv)			(priv->data->num_ports + 3)

#define CONFIG_IFH_FMT_NONE	0

#define DSM_CAL_MAX_DEVS_PER_TAXI	10
#define DSM_CAL_TAXIS			5
#define DSM_CAL_LEN			64

/*
 * The code a BaseR port's host side runs, from microchip,host-fec. Absent means
 * none, which is what every port did before this was configurable.
 */
#define SPX5_FEC_NONE			0
#define SPX5_FEC_KR			1	/* clause 74 */

#define SPX5_RGMII_TX_CLK_125MHZ	1   /* 1000Mbps */
#define SPX5_RGMII_TX_CLK_25MHZ		2   /* 100Mbps */
#define SPX5_RGMII_TX_CLK_2M5MHZ	3   /* 10Mbps */

static const char * const sparx5_reg_names[] = {
	"ana_ac", "ana_cl", "ana_l2", "ana_l3",
	"asm", "lrn", "qfwd", "qs",
	"qsys", "rew", "vop", "dsm", "eacl",
	"vcap_super", "hsch", "port_conf", "xqs", "hsio", "gcb", "cpu", "ptp",
	"port0", "port1", "port2", "port3", "port4", "port5", "port6",
	"port7", "port8", "port9", "port10", "port11", "port12", "port13",
	"port14", "port15", "port16", "port17", "port18", "port19", "port20",
	"port21", "port22", "port23", "port24", "port25", "port26", "port27",
	"port28", "port29", "port30", "port31", "port32", "port33", "port34",
	"port35", "port36", "port37", "port38", "port39", "port40", "port41",
	"port42", "port43", "port44", "port45", "port46", "port47", "port48",
	"port49", "port50", "port51", "port52", "port53", "port54", "port55",
	"port56", "port57", "port58", "port59", "port60", "port61", "port62",
	"port63", "port64",
	"dev10g0", "dev10g1", "dev10g2", "dev10g3", "dev10g4", "dev10g5",
	"dev10g6", "dev10g7", "dev10g8", "dev10g9", "dev10g10", "dev10g11",
	"dev25g0", "dev25g1", "dev25g2", "dev25g3", "dev25g4", "dev25g5",
	"dev25g6", "dev25g7", "pcs10g_br0", "pcs10g_br1", "pcs10g_br2",
	"pcs10g_br3", "pcs10g_br4", "pcs10g_br5", "pcs10g_br6", "pcs10g_br7",
	"pcs10g_br8", "pcs10g_br9", "pcs10g_br10", "pcs10g_br11",
	"pcs25g_br0", "pcs25g_br1", "pcs25g_br2", "pcs25g_br3", "pcs25g_br4",
	"pcs25g_br5", "pcs25g_br6", "pcs25g_br7",
};

static const char * const lan969x_reg_names[] = {
	"ana_ac", "ana_cl", "ana_l2", "ana_l3",
	"asm", "lrn", "qfwd", "qs",
	"qsys", "rew", "vop", "dsm", "eacl",
	"vcap_super", "hsch", "port_conf", "xqs", "hsio", "gcb", "cpu", "ptp",
	"port0", "port1", "port2", "port3", "port4", "port5", "port6",
	"port7", "port8", "port9", "port10", "port11", "port12", "port13",
	"port14", "port15", "port16", "port17", "port18", "port19", "port20",
	"port21", "port22", "port23", "port24", "port25", "port26", "port27",
	"port28", "port29",
};

enum sparx5_ctrl_regs {
	TARGET_ANA_AC,
	TARGET_ANA_CL,
	TARGET_ANA_L2,
	TARGET_ANA_L3,
	TARGET_ASM,
	TARGET_LRN,
	TARGET_QFWD,
	TARGET_QS,
	TARGET_QSYS,
	TARGET_REW,
	TARGET_VOP,
	TARGET_DSM,
	TARGET_EACL,
	TARGET_VCAP_SUPER,
	TARGET_HSCH,
	TARGET_PORT_CONF,
	TARGET_XQS,
	TARGET_HSIO,
	TARGET_GCB,
	TARGET_CPU,
	TARGET_PTP,
	__REG_MAX,
	/* This is used for all the ports even if it a 2.5G or RGMII */
	TARGET_DEV2G5 = __REG_MAX,
	/*
	 * The high-speed devices follow the 65 DEV2G5 regions. Each instance
	 * is its own address region rather than an offset inside the port's
	 * region, so each needs a devicetree entry. A 25G port drives
	 * DEV10G's register layout at the DEV25G base -- only PCS25G_CFG and
	 * PCS25G_SD_CFG are specific to 25G.
	 *
	 * These must stay ahead of the unnamed SERDES region, which the
	 * SerDes driver maps by index as num_regs.
	 */
	TARGET_DEV10G = TARGET_DEV2G5 + 65,
	TARGET_DEV25G = TARGET_DEV10G + 12,
	TARGET_PCS10G_BR = TARGET_DEV25G + 8,
	TARGET_PCS25G_BR = TARGET_PCS10G_BR + 12,
};

static const unsigned long sparx5_regs_qs[] = {
	[MSCC_QS_XTR_RD] = 0x8,
	[MSCC_QS_XTR_FLUSH] = 0x18,
	[MSCC_QS_XTR_DATA_PRESENT] = 0x1c,
	[MSCC_QS_INJ_WR] = 0x2c,
	[MSCC_QS_INJ_CTRL] = 0x34,
};

enum {
	SERDES_ARG_MAC_TYPE,
	SERDES_ARG_SERDES,
	SERDES_ARG_SER_IDX,
	SERDES_ARG_MAX,
};

static struct mscc_match_data mscc_sparx5_data = {
	.reg_names = sparx5_reg_names,
	.regs = {
		.reggrp_addr = sparx5_reggrp_addr,
		.reggrp_cnt = sparx5_reggrp_cnt,
		.reggrp_size = sparx5_reggrp_sz,
		.reg_addr = sparx5_reg_addr,
		.reg_cnt = sparx5_reg_cnt,
		.regfield_addr = sparx5_regfield_addr,
	},
	.num_regs = 126,
	.num_ports = 65,
	.num_bus = 4,
	.cpu_port = 65,
	.npi_port = 64,
	.ifh_len = 9,
	.num_cal_auto = 7,
	.target = SPARX5_TARGET,
};

static struct mscc_match_data mscc_lan969x_data = {
	.reg_names = lan969x_reg_names,
	.regs = {
		.reggrp_addr = lan969x_reggrp_addr,
		.reggrp_cnt = lan969x_reggrp_cnt,
		.reggrp_size = lan969x_reggrp_sz,
		.reg_addr = lan969x_reg_addr,
		.reg_cnt = lan969x_reg_cnt,
		.regfield_addr = lan969x_regfield_addr,
	},
	.num_regs = 51,
	.num_ports = 30,
	.num_bus = 2,
	.cpu_port = 30,
	.npi_port = 24,
	.ifh_len = 9,
	.num_cal_auto = 4,
	.target = LAN969X_TARGET,
};

/* Keep the id, tinst and tcnt just to be able to use the same macros
 * as in the linux kernel
 */
static u32 spx5_rd(struct sparx5_private *priv,
		   int id, int tinst, int tcnt,
		   u32 gbase, u32 ginst, u32 gcnt, u32 gwidth,
		   u32 raddr, u32 rinst, u32 rcnt, u32 rwidth)
{
	return readl(priv->regs[id + tinst] +
		     gbase + ((ginst) * gwidth) +
		     raddr + ((rinst) * rwidth));
}

static void spx5_wr(u32 val, struct sparx5_private *priv,
		    int id, int tinst, int tcnt,
		    u32 gbase, u32 ginst, u32 gcnt, u32 gwidth,
		    u32 raddr, u32 rinst, u32 rcnt, u32 rwidth)
{
	writel(val,
	       priv->regs[id + tinst] + gbase + ((ginst) * gwidth) + raddr + ((rinst) * rwidth));
}

static void spx5_rmw(u32 val, u32 mask, struct sparx5_private *priv,
		     int id, int tinst, int tcnt,
		     u32 gbase, u32 ginst, u32 gcnt, u32 gwidth,
		     u32 raddr, u32 rinst, u32 rcnt, u32 rwidth)
{
	u32 nval;

	nval = readl(priv->regs[id + tinst] + gbase + ((ginst) * gwidth) + raddr + ((rinst) * rwidth));
	nval = (nval & ~mask) | (val & mask);
	writel(nval, priv->regs[id + tinst] + gbase + ((ginst) * gwidth) + raddr + ((rinst) * rwidth));
}

/*
 * The same three accessors, but with the target and instance supplied by the
 * caller instead of taken from the register macro. Several blocks share one
 * register layout across different targets -- a 25G port drives DEV10G's
 * registers at the DEV25G base, and PCS25G_BR mirrors PCS10G_BR -- and this is
 * how both MESA and Linux express that: one register definition, the base
 * chosen at the call site. MESA's macros take the target directly
 * (VTSS_DEV10G_MAC_ENA_CFG(VTSS_TO_DEV25G_0)); Linux passes a resolved
 * instance pointer. Keeping the macros Linux-shaped means this register block
 * stays a straight copy of the upstream header, which is deliberate.
 *
 * The macro's own target and instance are therefore ignored, which is why call
 * sites pass instance 0 -- read DEV10G_MAC_ENA_CFG(0) as "that register's
 * offsets", not as instance zero.
 */
static u32 spx5_inst_rd(struct sparx5_private *priv, int target, u32 tinst,
			int id_unused, int tinst_unused, int tcnt,
			u32 gbase, u32 ginst, u32 gcnt, u32 gwidth,
			u32 raddr, u32 rinst, u32 rcnt, u32 rwidth)
{
	return readl(priv->regs[target + tinst] + gbase + ((ginst) * gwidth) +
		     raddr + ((rinst) * rwidth));
}

static void spx5_inst_wr(u32 val, struct sparx5_private *priv,
			 int target, u32 tinst,
			 int id_unused, int tinst_unused, int tcnt,
			 u32 gbase, u32 ginst, u32 gcnt, u32 gwidth,
			 u32 raddr, u32 rinst, u32 rcnt, u32 rwidth)
{
	writel(val, priv->regs[target + tinst] + gbase + ((ginst) * gwidth) +
	       raddr + ((rinst) * rwidth));
}

static void spx5_inst_rmw(u32 val, u32 mask, struct sparx5_private *priv,
			  int target, u32 tinst,
			  int id_unused, int tinst_unused, int tcnt,
			  u32 gbase, u32 ginst, u32 gcnt, u32 gwidth,
			  u32 raddr, u32 rinst, u32 rcnt, u32 rwidth)
{
	void __iomem *addr = priv->regs[target + tinst] +
			     gbase + ((ginst) * gwidth) +
			     raddr + ((rinst) * rwidth);
	u32 nval;

	nval = readl(addr);
	nval = (nval & ~mask) | (val & mask);
	writel(nval, addr);
}

static void __iomem *spx5_offset(struct sparx5_private *priv,
				 u32 id, u32 tinst, u32 tcnt,
				 u32 gbase, u32 ginst, u32 gcnt, u32 gwidth,
				 u32 raddr, u32 rinst, u32 rcnt, u32 rwidth)
{
	return priv->regs[id + tinst] + gbase + ((ginst) * gwidth) + raddr + ((rinst) * rwidth);
}

static int ram_init(void __iomem *addr)
{
	writel(BIT(1), addr);

	if (wait_for_bit_le32(addr, BIT(1), false, 2000, false)) {
		printf("Timeout in memory reset, addr: %p = 0x%08x\n", addr, readl(addr));
		return 1;
	}

	return 0;
}

/*
 * The core clock rate for a Sparx5 part, in Hz, or 0 for a part not known
 * here. The table is the reference's: the 64 Gbps part runs at 250 MHz, the
 * mid-range parts at 500 MHz, the 200 Gbps part and every industrial part at
 * 625 MHz. Some early parts report a part ID other than their name, and are
 * mapped to the part they are.
 */
static ulong sparx5_core_clock_rate(u32 part)
{
	switch (part) {
	case 0x7546:
	case 0x052e:
		return 250000000;
	case 0x7549:
	case 0x7552:
	case 0x7556:
	case 0x0531:
	case 0x0534:
	case 0x0538:
		return 500000000;
	case 0x7558:
	case 0x053a:
	case 0x0546:
	case 0x0549:
	case 0x0552:
	case 0x0556:
	case 0x0558:
		return 625000000;
	default:
		return 0;
	}
}

/*
 * Run the switch core at the rate the part is built for. Nothing earlier in
 * the boot does it, and the reset rate is the 64 Gbps part's 250 MHz: on a
 * larger part that cannot feed a 25G device at line rate, and it gives out
 * part way through every frame longer than a few hundred bytes.
 *
 * Done before the core-running check, since a core an earlier instance left
 * running at the wrong rate needs it just as much, and writing the rate it
 * already has is harmless.
 */
static void sparx5_core_clock_init(struct sparx5_private *priv)
{
	u32 part;
	struct clk clk;
	ulong rate;

	if (priv->data->target != SPARX5_TARGET)
		return;

	part = GCB_CHIP_ID_PART_ID_GET(spx5_rd(priv, GCB_CHIP_ID));
	rate = sparx5_core_clock_rate(part);
	if (!rate) {
		printf("sparx5: part %#x unknown, core clock left alone\n",
		       part);
		return;
	}

	if (clk_get_by_name(priv->dev, "core", &clk)) {
		printf("sparx5: no core clock, left alone\n");
		return;
	}

	if (clk_set_rate(&clk, rate) != rate)
		printf("sparx5: could not set core clock to %lu\n", rate);
}

static int sparx5_switch_init(struct sparx5_private *priv)
{
	sparx5_core_clock_init(priv);

	/*
	 * Leave a running switch core alone, as the reference does: it guards
	 * this same list on this same bit, with the comment "initialize
	 * memories, if not done already". CORE_ENA reads back the enable
	 * written at the end of this driver's own configuration, so a set bit
	 * means an earlier instance -- the image in flash that boots first on
	 * this board, or a previous debugger load -- already brought the queue
	 * system up, and its memories do not want re-initialising underneath
	 * it.
	 *
	 * Initialising them anyway wedges frame extraction while injection
	 * keeps working: the port reports link and transmits but never
	 * receives, and only a power cycle clears it.
	 *
	 * The cost of skipping is that a load onto a core an earlier instance
	 * had already wedged stays wedged until a power cycle. That is a
	 * debugger-workflow annoyance rather than a defect in a booted system,
	 * which is the right way round.
	 */
	if (spx5_rd(priv, HSCH_RESET_CFG) & HSCH_RESET_CFG_CORE_ENA)
		return 0;

	/* Initialize memories */
	ram_init(spx5_offset(priv, QSYS_RAM_INIT));
	ram_init(spx5_offset(priv, ASM_RAM_INIT));
	ram_init(spx5_offset(priv, ANA_AC_RAM_INIT));
	ram_init(spx5_offset(priv, REW_RAM_INIT));
	ram_init(spx5_offset(priv, DSM_RAM_INIT));
	ram_init(spx5_offset(priv, EACL_RAM_INIT));
	ram_init(spx5_offset(priv, VCAP_SUPER_RAM_INIT));
	ram_init(spx5_offset(priv, VOP_RAM_INIT));

	/* Reset counters */
	spx5_wr(0x1, priv, ANA_AC_STAT_RESET);
	spx5_wr(0x1, priv, ASM_STAT_CFG);

	return 0;
}

static void sparx5_taxi2ports(u32 taxi, u32 *port_ptr) {
	u32 taxi_ports[DSM_CAL_TAXIS][DSM_CAL_MAX_DEVS_PER_TAXI] = {
		{0,4,1,2,3,5,6,7,28,29},
		{8,12,9,13,10,11,14,15,99,99},
		{16,20,17,21,18,19,22,23,99,99},
		{24,25,99,99,99,99,99,99,99,99},
		{26,27,99,99,99,99,99,99,99,99}};

	memcpy(port_ptr, &taxi_ports[taxi],
	       sizeof(u32) * DSM_CAL_MAX_DEVS_PER_TAXI);
}

static int sparx5_dsm_calc_calendar(u32 *speeds, u32 ports, u32 freq_mhz,
				    u32 *cal, u32 *cal_len) {
	int bw = freq_mhz * 128 / 1.05;
	int grps = 3;
	int grp[ports];
	int cnt[30];
	int grpspd = 10000;
	int bwavail[3], s_values[] = {5000, 2500, 1000};
	int i, j, p, sp, win, grplen, lcs, s, found;

	if (bw < 30000) {
		for (i = 0; i < ports && speeds[i] != 10000; i++);
		if (i == ports)
		    grpspd = 5000;
		else
		    grps = 2;
	}

	lcs = grpspd;
	for (i = 0; i < 3; i++) {
		s = s_values[i];
		found = 0;
		for (j = 0; j < ports; j++) {
			if (speeds[j] == s) {
				found = 1;
				break;
			}
		}

		if (found) {
			if (lcs == 2500) {
				lcs = 500;
			} else {
				lcs = s;
			}
		}
	}
	grplen = grpspd / lcs;

	for (i = 0; i < grps; bwavail[i++] = grpspd);

	for (i = 0; i < ports; i++) {
		if (!speeds[i]) {
			continue;
		}
		for (j = 0; j < grps && bwavail[j] < speeds[i]; j++);
		if (j == grps) {
			printf("Could not generate calendar at taxibw %d\n", bw);
			return -1;
		}
		grp[i] = j;
		bwavail[j] -= speeds[i];
	}

	memset(cnt, 0, sizeof(cnt));
	for (i = 0; i < grplen; i++) {
		for (j = 0; j < grps; j++) {
			sp = 1;
			win = ports;
			for (p = 0; p < ports; p++) {
				if (grp[p] != j) {
					continue;
				}
				cnt[p] -= (cnt[p] > 0);
				if (speeds[p] > sp && !cnt[p]) {
					win = p;
					sp = speeds[p];
				}
			}
			if (win == ports) {
				win = 10;
			}

			cnt[win] = grpspd/sp;
			cal[i * grps + j] = win;
		}
	}

	*cal_len = (cal[0] >= ports) ? 1 : (grps * grplen);
	return 0;
}

static void sparx5_dsm_set_calendar(struct sparx5_private *priv,
				    u32 taxi, u32 *calendar, u32 len)
{
	u32 active_calendar;
	u32 val;
	u32 i;

	val = spx5_rd(priv, DSM_TAXI_CAL_CFG(taxi));
	active_calendar = DSM_TAXI_CAL_CFG_CAL_SEL_STAT_GET(val);

	spx5_rmw(DSM_TAXI_CAL_CFG_CAL_PGM_SEL_SET(!active_calendar),
		 DSM_TAXI_CAL_CFG_CAL_PGM_SEL,
		 priv, DSM_TAXI_CAL_CFG(taxi));

	spx5_rmw(DSM_TAXI_CAL_CFG_CAL_PGM_ENA_SET(1),
		 DSM_TAXI_CAL_CFG_CAL_PGM_ENA,
		 priv, DSM_TAXI_CAL_CFG(taxi));

	for (i = 0; i < len; i++) {
		spx5_rmw(DSM_TAXI_CAL_CFG_CAL_IDX_SET(i),
			 DSM_TAXI_CAL_CFG_CAL_IDX,
			 priv, DSM_TAXI_CAL_CFG(taxi));

		spx5_rmw(DSM_TAXI_CAL_CFG_CAL_PGM_VAL_SET(calendar[i]),
			 DSM_TAXI_CAL_CFG_CAL_PGM_VAL,
			 priv, DSM_TAXI_CAL_CFG(taxi));
	}

	spx5_rmw(DSM_TAXI_CAL_CFG_CAL_PGM_ENA_SET(0),
		 DSM_TAXI_CAL_CFG_CAL_PGM_ENA,
		 priv, DSM_TAXI_CAL_CFG(taxi));

	val = spx5_rd(priv, DSM_TAXI_CAL_CFG(taxi));
	val = DSM_TAXI_CAL_CFG_CAL_CUR_LEN_GET(val);
	if (val != len - 1) {
		printf("Calendar length is not correct (%d) %d\n", val, len);
	}

	spx5_rmw(DSM_TAXI_CAL_CFG_CAL_SWITCH_SET(1),
		 DSM_TAXI_CAL_CFG_CAL_SWITCH,
		 priv, DSM_TAXI_CAL_CFG(taxi));
}

static void sparx5_lan969x_cal_cfg(struct sparx5_private *priv)
{
	u32 taxi_speeds[DSM_CAL_MAX_DEVS_PER_TAXI] = {};
	u32 taxi_ports[DSM_CAL_MAX_DEVS_PER_TAXI] = {0};
	u32 calendar[DSM_CAL_LEN], taxi;
	u32 freq_mhz = 328;
	u32 *dev_speeds;
	u32 cal_len, p;

	dev_speeds = devm_kzalloc(priv->dev,
				  priv->data->num_ports * sizeof(u32),
				  GFP_KERNEL);
	if (!dev_speeds)
		return;

	for (p = 0; p < priv->data->num_ports; p++) {
		dev_speeds[p] = 1000;
	}

	for (taxi = 0; taxi < DSM_CAL_TAXIS; taxi++) {
		sparx5_taxi2ports(taxi, taxi_ports);
		for (p = 0; p < DSM_CAL_MAX_DEVS_PER_TAXI; p++) {
			if (taxi_ports[p] < priv->data->num_ports) {
				taxi_speeds[p] = dev_speeds[taxi_ports[p]];
			} else {
				break;
			}
		}
		sparx5_dsm_calc_calendar(taxi_speeds, p, freq_mhz,
					 calendar, &cal_len);
		sparx5_dsm_set_calendar(priv, taxi, calendar, cal_len);
	}

	devm_kfree(priv->dev, dev_speeds);
}

/* QSYS auto-calendar speed codes, three bits per chip port, ten per register */
#define SPX5_CAL_SPEED_1G		1
#define SPX5_CAL_SPEED_2G5		2
#define SPX5_CAL_SPEED_10G		4
#define SPX5_CAL_SPEED_25G		5
#define SPX5_CAL_PORTS_PER_REG		10
#define SPX5_CAL_SPEED_BITS		3

static u32 sparx5_cal_speed(u32 bandwidth)
{
	switch (bandwidth) {
	case SPEED_25000:
		return SPX5_CAL_SPEED_25G;
	case SPEED_10000:
		return SPX5_CAL_SPEED_10G;
	case SPEED_2500:
		return SPX5_CAL_SPEED_2G5;
	default:
		return SPX5_CAL_SPEED_1G;
	}
}

/*
 * Build the QSYS calendar from every active port's rate. Run at switch
 * configuration, and again whenever a port's rate changes, on its own: the
 * rest of the switch configuration must not be repeated on a live switch.
 */
static void sparx5_cal_update(struct sparx5_private *priv)
{
	u32 cal[7];
	int i;

	/* Halt the calendar while changing it */
	spx5_rmw(QSYS_CAL_CTRL_CAL_MODE_SET(10),
		 QSYS_CAL_CTRL_CAL_MODE,
		 priv, QSYS_CAL_CTRL);

	/*
	 * Every slot starts at 1G, the rate every port had until the BaseR
	 * ports existed, and a port with a faster configured rate then gets
	 * the matching slot, as the reference builds its calendar. A 25G
	 * device fed from a 1G slot cannot keep up with a long frame: it runs
	 * dry part way through, the MAC aborts, and the far end sees the frame
	 * split in two with a bad block between the halves.
	 *
	 * The CPU port gets 2.5G, the reference's value for it. At 1G, frames
	 * injected towards a 25G port go missing in a band of sizes around
	 * 340-360 bytes, which is where DHCP's requests fall.
	 */
	for (i = 0; i < priv->data->num_cal_auto; i++)
		cal[i] = 0x09249249;

	for (i = 0; i < priv->data->num_ports; i++) {
		int reg = i / SPX5_CAL_PORTS_PER_REG;
		int shift = (i % SPX5_CAL_PORTS_PER_REG) * SPX5_CAL_SPEED_BITS;

		if (!priv->ports[i].active || reg >= priv->data->num_cal_auto)
			continue;

		cal[reg] &= ~(GENMASK(SPX5_CAL_SPEED_BITS - 1, 0) << shift);
		cal[reg] |= sparx5_cal_speed(priv->ports[i].bandwidth) << shift;
	}

	if (priv->data->target == SPARX5_TARGET) {
		int cpu = priv->data->cpu_port;
		int reg = cpu / SPX5_CAL_PORTS_PER_REG;
		int shift = (cpu % SPX5_CAL_PORTS_PER_REG) * SPX5_CAL_SPEED_BITS;

		cal[reg] &= ~(GENMASK(SPX5_CAL_SPEED_BITS - 1, 0) << shift);
		cal[reg] |= SPX5_CAL_SPEED_2G5 << shift;
	}

	for (i = 0; i < priv->data->num_cal_auto; i++)
		spx5_wr(cal[i], priv, QSYS_CAL_AUTO(i));

	/* Enable Auto mode */
	spx5_rmw(QSYS_CAL_CTRL_CAL_MODE_SET(8),
		 QSYS_CAL_CTRL_CAL_MODE,
		 priv, QSYS_CAL_CTRL);
}

static void sparx5_switch_config(struct sparx5_private *priv)
{
	int i;

	sparx5_cal_update(priv);

	if (priv->data->target == LAN969X_TARGET) {
		sparx5_lan969x_cal_cfg(priv);

		spx5_wr(0x18624dd2, priv, PTP_CLK_PER_CFG(0, 1));
		spx5_rmw(PTP_PTP_DOM_CFG_PTP_ENA_SET(1),
			 PTP_PTP_DOM_CFG_PTP_ENA,
			 priv, PTP_PTP_DOM_CFG);
	}

	/* Configure NPI port */
	switch (priv->ports[priv->data->npi_port].mac_type) {
	case IF_SGMII:
		if (priv->data->target == SPARX5_TARGET) {
			spx5_rmw(PORT_CONF_DEV5G_MODES_DEV5G_D64_MODE_SET(1),
				 PORT_CONF_DEV5G_MODES_DEV5G_D64_MODE,
				 priv, PORT_CONF_DEV5G_MODES);
		}
		break;
	case IF_RGMII:
	case IF_SGMII_CISCO:
		/* Nothing to do here */
		break;
	default:
		spx5_rmw(PORT_CONF_DEV5G_MODES_DEV5G_D64_MODE_SET(0),
			 PORT_CONF_DEV5G_MODES_DEV5G_D64_MODE,
			 priv, PORT_CONF_DEV5G_MODES);
		break;
	}

	/* Enable all 5G, 10G and 25G ports to behave as 2.5G port */
	if (priv->data->target == SPARX5_TARGET) {
		spx5_wr(0x1fff, priv, PORT_CONF_DEV5G_MODES);
		spx5_wr(0xfff, priv, PORT_CONF_DEV10G_MODES);
		spx5_wr(0xff, priv, PORT_CONF_DEV25G_MODES);
	}

	/* As we currently support speeds of 1G or less, then it is OK to set
	 * all the ports that we support lower speeds than 2.5G.
	 */
	if (priv->data->target == LAN969X_TARGET) {
		spx5_wr(0xf117001, priv, PORT_CONF_DEV10G_MODES);
		spx5_wr(0x222200, priv, PORT_CONF_DEV5G_MODES);
	}

	for (i = 0; i < priv->data->num_ports; i++) {
		struct sparx5_phy_port *p = &priv->ports[i];

		if (p->active) {
			/* Enable 10G shadow interfaces */
			spx5_rmw(DSM_DEV_TX_STOP_WM_CFG_DEV10G_SHADOW_ENA_SET(1),
				 DSM_DEV_TX_STOP_WM_CFG_DEV10G_SHADOW_ENA,
				 priv, DSM_DEV_TX_STOP_WM_CFG(i));
		}

		if (p->mac_type == IF_QSGMII) {
			/* Enable the QSGMII interface */
			u32 val = spx5_rd(priv, PORT_CONF_QSGMII_ENA);
			val |= BIT(i / 4);
			spx5_wr(val, priv, PORT_CONF_QSGMII_ENA);

			/* Must take the PCS out of reset for all 4 QSGMII instances,
			 */
			for (u32 cnt = 0; cnt < 4; ++cnt) {
				u32 base = (i / 4) * 4;
				spx5_rmw(DEV2G5_DEV_RST_CTRL_PCS_TX_RST_SET(0),
					 DEV2G5_DEV_RST_CTRL_PCS_TX_RST,
					 priv, DEV2G5_DEV_RST_CTRL(base + cnt));
			}

			if (priv->data->target == SPARX5_TARGET) {
				if (i < 12)
					spx5_rmw(BIT(i), BIT(i),
						 priv, PORT_CONF_DEV5G_MODES);
				if (i >= 12 && i <= 15)
					spx5_rmw(BIT(i - 12), BIT(i - 12),
						 priv, PORT_CONF_DEV10G_MODES);

				if ((i / 4 % 2) == 0)
					/* Affects d0-d3,d8-d11..d40-d43 */
					spx5_wr(0x332, priv, PORT_CONF_USGMII_CFG(i / 8));
			}
		}
	}

	/* BCAST/CPU pgid */
	if (priv->data->target == SPARX5_TARGET) {
		spx5_wr(0xffffffff, priv, ANA_AC_PGID_CFG(PGID_BROADCAST(priv)));
		spx5_wr(0xffffffff, priv, ANA_AC_PGID_CFG1(PGID_BROADCAST(priv)));
		spx5_wr(0x00000001, priv, ANA_AC_PGID_CFG2(PGID_BROADCAST(priv)));
		spx5_wr(0x00000000, priv, ANA_AC_PGID_CFG(PGID_HOST(priv)));
		spx5_wr(0x00000000, priv, ANA_AC_PGID_CFG1(PGID_HOST(priv)));
		spx5_wr(0x00000000, priv, ANA_AC_PGID_CFG2(PGID_HOST(priv)));
	}

	if (priv->data->target == LAN969X_TARGET) {
		spx5_wr(0xffffffff, priv, ANA_AC_PGID_CFG(PGID_BROADCAST(priv)));
		spx5_wr(0x00000000, priv, ANA_AC_PGID_CFG(PGID_HOST(priv)));
	}

	/* Disable port-to-port by switching
	 * Put front ports in "port isolation modes" - i.e. they can't send
	 * to other ports - via the PGID sorce masks.
	 */
	for (i = 0; i < priv->data->num_ports; i++) {
		if (priv->data->target == SPARX5_TARGET) {
			spx5_wr(0, priv, ANA_AC_SRC_CFG(i));
			spx5_wr(0, priv, ANA_AC_SRC_CFG1(i));
			spx5_wr(0, priv, ANA_AC_SRC_CFG2(i));
		}

		if (priv->data->target == LAN969X_TARGET) {
			spx5_wr(0, priv, ANA_AC_SRC_CFG(i));
		}
	}

	spx5_wr(priv->data->cpu_port << 5, priv, XQS_STAT_CFG);

	/* VLAN aware CPU port */
	spx5_wr(ANA_CL_VLAN_CTRL_VLAN_AWARE_ENA_SET(1) |
		ANA_CL_VLAN_CTRL_VLAN_POP_CNT_SET(1) |
		ANA_CL_VLAN_CTRL_PORT_VID_SET(MAC_VID),
		priv, ANA_CL_VLAN_CTRL(priv->data->cpu_port));

	/* Map PVID = FID, DISABLE LEARNING  */
	spx5_wr(ANA_L3_VLAN_CFG_VLAN_FID_SET(MAC_VID) |
		ANA_L3_VLAN_CFG_VLAN_LRN_DIS_SET(1),
		priv, ANA_L3_VLAN_CFG(MAC_VID));

	/* Enable VLANs */
	spx5_wr(ANA_L3_VLAN_CTRL_VLAN_ENA_SET(1),
		priv, ANA_L3_VLAN_CTRL);

	/* Enable switch-core and queue system */
	spx5_wr(HSCH_RESET_CFG_CORE_ENA_SET(1),
		priv, HSCH_RESET_CFG);

	/* Flush queues */
	mscc_flush(priv->regs[TARGET_QS], sparx5_regs_qs);
}

static void sparx5_cpu_capture_setup(struct sparx5_private *priv)
{
	/* ASM CPU port: No preamble/IFH, enable padding */
	spx5_wr(ASM_PORT_CFG_NO_PREAMBLE_ENA_SET(1) |
		ASM_PORT_CFG_PAD_ENA_SET(1) |
		ASM_PORT_CFG_INJ_FORMAT_CFG_SET(CONFIG_IFH_FMT_NONE),
		priv, ASM_PORT_CFG(priv->data->cpu_port));

	/* Set Manual injection via DEVCPU_QS registers for CPU queue 0 */
	spx5_wr(QS_INJ_GRP_CFG_MODE_SET(1) |
		QS_INJ_GRP_CFG_BYTE_SWAP_SET(1),
		priv, QS_INJ_GRP_CFG(0));

	/* Set Manual extraction via DEVCPU_QS registers for CPU queue 0 */
	spx5_wr(QS_XTR_GRP_CFG_MODE_SET(1) |
		QS_XTR_GRP_CFG_STATUS_WORD_POS_SET(1) |
		QS_XTR_GRP_CFG_BYTE_SWAP_SET(1),
		priv, QS_XTR_GRP_CFG(0));

	/* Enable CPU port for any frame transfer */
	spx5_rmw(QFWD_SWITCH_PORT_MODE_PORT_ENA_SET(1),
		 QFWD_SWITCH_PORT_MODE_PORT_ENA,
		 priv, QFWD_SWITCH_PORT_MODE(priv->data->cpu_port));

	/* Recalc injected frame FCS */
	spx5_rmw(ANA_CL_FILTER_CTRL_FORCE_FCS_UPDATE_ENA_SET(1),
		 ANA_CL_FILTER_CTRL_FORCE_FCS_UPDATE_ENA,
		 priv, ANA_CL_FILTER_CTRL(priv->data->cpu_port));

	/* Send a copy to CPU when found as forwarding entry */
	spx5_rmw(ANA_L2_FWD_CFG_CPU_DMAC_COPY_ENA_SET(1),
		 ANA_L2_FWD_CFG_CPU_DMAC_COPY_ENA,
		 priv, ANA_L2_FWD_CFG);
}

/* The eight 25G ports, and the device instance each high-speed port drives */
static bool sparx5_port_is_25g(int port)
{
	return port >= 56 && port <= 63;
}

static bool sparx5_port_is_10g(int port)
{
	return (port >= 12 && port <= 15) || (port >= 48 && port <= 55);
}

static u32 sparx5_port_dev_index(int port)
{
	if (sparx5_port_is_25g(port))
		return port - 56;
	return (port >= 12 && port <= 15) ? port - 12 : port - 44;
}

/*
 * Point a port at its high-speed device or back at DEV2G5. Every high-speed
 * port is left on DEV2G5 by the blanket write in sparx5_switch_config(), so
 * only a port actually configured for BaseR clears its bit here -- which
 * leaves every other port, including the gigabit management port, untouched.
 */
static void sparx5_dev_switch(struct sparx5_private *priv, int port, bool hsd)
{
	u32 bit = BIT(sparx5_port_dev_index(port));

	/*
	 * The disassembler has to be told which device the port's egress feeds,
	 * or it keeps filling the 2G5 shadow device while the port runs on the
	 * high-speed one -- the port links, reports up, and transmits nothing.
	 * Its reset value selects the shadow, so this must be cleared for every
	 * port moved to its primary device. The reference writes it alongside
	 * the mode select below, for the same reason.
	 */
	spx5_rmw(DSM_DEV_TX_STOP_WM_CFG_DEV10G_SHADOW_ENA_SET(hsd ? 0 : 1),
		 DSM_DEV_TX_STOP_WM_CFG_DEV10G_SHADOW_ENA,
		 priv, DSM_DEV_TX_STOP_WM_CFG(port));

	if (sparx5_port_is_25g(port))
		spx5_rmw(hsd ? 0 : bit, bit, priv, PORT_CONF_DEV25G_MODES);
	else if (sparx5_port_is_10g(port))
		spx5_rmw(hsd ? 0 : bit, bit, priv, PORT_CONF_DEV10G_MODES);
}

/*
 * Bring up the high-speed device behind a BaseR port. A 25G port drives
 * DEV10G's register layout at the DEV25G base, so the maximum length and the
 * MAC live in DEV10G registers addressed by the device instance; only the
 * PCS25G signal-detect and enable are 25G's own.
 */
/*
 * Host-side FEC on a BaseR port: none, or clause 74.
 *
 * Clause 74 has a register per mode, and only the one for the rate the port
 * runs at may be set: the BaseR PCS's serves 10G mode and PCS25G_FEC74_CFG
 * serves 25G. Setting both puts two encoders in one path. Each write carries
 * the other register's zero rather than trusting a previous state, and clause
 * 91 is held clear for the same reason, since it is exclusive with clause 74.
 *
 * The 25G PCS is disabled across the change, as the reference does: the
 * codeword framing is picked up when the PCS is re-enabled, not while it runs.
 */
static void sparx5_port_fec_set(struct sparx5_private *priv, int port,
				u32 code)
{
	bool rate25g = priv->ports[port].bandwidth == SPEED_25000;
	bool kr = code == SPX5_FEC_KR;
	u32 pix = sparx5_port_dev_index(port);
	u32 pcs = sparx5_port_is_25g(port) ? TARGET_PCS25G_BR : TARGET_PCS10G_BR;
	bool pcs_was_ena;

	spx5_inst_rmw(PCS10G_BR_KR_FEC_CFG_FEC_ENA_SET(kr && !rate25g) |
		      PCS10G_BR_KR_FEC_CFG_TX_DATA_FLIP_SET(kr && !rate25g) |
		      PCS10G_BR_KR_FEC_CFG_RX_DATA_FLIP_SET(kr && !rate25g),
		      PCS10G_BR_KR_FEC_CFG_FEC_ENA |
		      PCS10G_BR_KR_FEC_CFG_TX_DATA_FLIP |
		      PCS10G_BR_KR_FEC_CFG_RX_DATA_FLIP,
		      priv, pcs, pix, PCS10G_BR_KR_FEC_CFG(0));

	if (!sparx5_port_is_25g(port))
		return;

	pcs_was_ena = !!DEV25G_PCS25G_CFG_PCS25G_ENA_GET(
		spx5_rd(priv, DEV25G_PCS25G_CFG(pix)));

	spx5_rmw(DEV25G_PCS25G_CFG_PCS25G_ENA_SET(0),
		 DEV25G_PCS25G_CFG_PCS25G_ENA,
		 priv, DEV25G_PCS25G_CFG(pix));

	spx5_rmw(DEV25G_PCS25G_FEC74_CFG_FEC74_ENA_RX_SET(kr && rate25g) |
		 DEV25G_PCS25G_FEC74_CFG_FEC74_ENA_TX_SET(kr && rate25g),
		 DEV25G_PCS25G_FEC74_CFG_FEC74_ENA_RX |
		 DEV25G_PCS25G_FEC74_CFG_FEC74_ENA_TX,
		 priv, DEV25G_PCS25G_FEC74_CFG(pix));

	spx5_rmw(DEV25G_PCS25G_RSFEC_CFG_FEC91_ENA_SET(0),
		 DEV25G_PCS25G_RSFEC_CFG_FEC91_ENA,
		 priv, DEV25G_PCS25G_RSFEC_CFG(pix));

	/*
	 * Only restore what was there. A port whose PCS was not enabled on
	 * entry is mid-configuration, and its caller turns the PCS on after
	 * this returns.
	 */
	if (pcs_was_ena)
		spx5_rmw(DEV25G_PCS25G_CFG_PCS25G_ENA_SET(1),
			 DEV25G_PCS25G_CFG_PCS25G_ENA,
			 priv, DEV25G_PCS25G_CFG(pix));
}

static int sparx5_port_baser_init(struct sparx5_private *priv, int port)
{
	bool is25g = sparx5_port_is_25g(port);
	bool rate25g;
	u32 pix, dev, pcs;

	/*
	 * Only the 10G and 25G devices are described here. Refuse anything
	 * else rather than index a device instance that does not exist: the
	 * 5G ports, which include the NPI at 64, would otherwise resolve to
	 * an instance far past the mapped regions and write into whatever
	 * follows them.
	 */
	if (!is25g && !sparx5_port_is_10g(port)) {
		printf("Port %d: BaseR needs a 10G or 25G port\n", port);
		return -EINVAL;
	}

	pix = sparx5_port_dev_index(port);
	dev = is25g ? TARGET_DEV25G : TARGET_DEV10G;
	pcs = is25g ? TARGET_PCS25G_BR : TARGET_PCS10G_BR;

	/*
	 * Which device a port uses is fixed by where the port sits; which PCS
	 * inside it is used depends on the rate the port is configured for, and
	 * the two must not be confused. A 25G-capable port running at 10G needs
	 * the BaseR PCS and the 25G PCS left off -- enabling the 25G PCS over a
	 * 10G SerDes lane puts a correctly-timed but undecodable stream on the
	 * wire, which a link partner receives as errored blocks with no block
	 * lock.
	 */
	rate25g = priv->ports[port].bandwidth == SPEED_25000;

	sparx5_dev_switch(priv, port, true);

	/*
	 * No maximum-length write. This driver does not set it for the
	 * gigabit path either, and the reset default is well above the 1522
	 * bytes U-Boot's PKTSIZE allows, so there is nothing to widen.
	 *
	 * Signal detect is taken as internal and disabled: the PHY drives the
	 * link over the SerDes rather than a board pin here, and an
	 * unconnected detect input must not hold the PCS down. PCS25G_BR
	 * mirrors PCS10G_BR bit for bit, so one write serves both.
	 */
	spx5_inst_wr(0, priv, pcs, pix, PCS10G_BR_PCS_SD_CFG(0));
	if (is25g)
		spx5_wr(0, priv, DEV25G_PCS25G_SD_CFG(pix));

	/*
	 * Exactly one PCS is enabled. Enabling both is not what the reference
	 * does, and left the far end with a locked CDR and no block lock.
	 * Local-fault generation is left alone: an idle port's local-fault
	 * ordered sets are valid 64b/66b, and are what lets a far end reach
	 * block lock before any traffic exists.
	 *
	 * PCS25G_BR and PCS10G_BR have the same layout, so the BaseR write
	 * serves either group; @pcs already names the right one for the port's
	 * device.
	 */
	if (rate25g)
		spx5_rmw(DEV25G_PCS25G_CFG_PCS25G_ENA_SET(1),
			 DEV25G_PCS25G_CFG_PCS25G_ENA,
			 priv, DEV25G_PCS25G_CFG(pix));
	else
		spx5_inst_rmw(PCS10G_BR_PCS_CFG_PCS_ENA_SET(1),
			      PCS10G_BR_PCS_CFG_PCS_ENA,
			      priv, pcs, pix, PCS10G_BR_PCS_CFG(0));

	/*
	 * And the other one off, which matters when a port changes rate: a
	 * reconfiguration would otherwise leave the previous rate's PCS
	 * enabled alongside the new one.
	 */
	if (is25g) {
		if (rate25g)
			spx5_inst_rmw(PCS10G_BR_PCS_CFG_PCS_ENA_SET(0),
				      PCS10G_BR_PCS_CFG_PCS_ENA,
				      priv, pcs, pix, PCS10G_BR_PCS_CFG(0));
		else
			spx5_rmw(DEV25G_PCS25G_CFG_PCS25G_ENA_SET(0),
				 DEV25G_PCS25G_CFG_PCS25G_ENA,
				 priv, DEV25G_PCS25G_CFG(pix));
	}

	/*
	 * FEC after the PCS is enabled and before the reset is released: the
	 * sequence brackets the PCS itself, so it has to run at a point where
	 * turning the PCS off and on again is harmless.
	 */
	sparx5_port_fec_set(priv, port, priv->ports[port].host_fec);

	/* MAC before the reset release, in that order, on the port's device */
	spx5_inst_wr(DEV10G_MAC_ENA_CFG_RX_ENA_SET(1) |
		     DEV10G_MAC_ENA_CFG_TX_ENA_SET(1),
		     priv, dev, pix, DEV10G_MAC_ENA_CFG(0));

	/*
	 * Out of reset, and the device's own speed selection goes with it:
	 * 0 covers 10G and 25G, 1 is 5G. Left at its reset value the device
	 * clock can disagree with the SerDes, which puts a correctly-timed
	 * but meaningless stream on the wire -- a far end that locks its CDR
	 * and counts nothing but errored blocks.
	 */
	spx5_inst_rmw(DEV10G_DEV_RST_CTRL_PCS_RX_RST_SET(0) |
		      DEV10G_DEV_RST_CTRL_PCS_TX_RST_SET(0) |
		      DEV10G_DEV_RST_CTRL_MAC_RX_RST_SET(0) |
		      DEV10G_DEV_RST_CTRL_MAC_TX_RST_SET(0) |
		      DEV10G_DEV_RST_CTRL_SPEED_SEL_SET(0),
		      DEV10G_DEV_RST_CTRL_PCS_RX_RST |
		      DEV10G_DEV_RST_CTRL_PCS_TX_RST |
		      DEV10G_DEV_RST_CTRL_MAC_RX_RST |
		      DEV10G_DEV_RST_CTRL_MAC_TX_RST |
		      DEV10G_DEV_RST_CTRL_SPEED_SEL,
		      priv, dev, pix, DEV10G_DEV_RST_CTRL(0));

	return 0;
}

static void sparx5_port_sgmii_init(struct sparx5_private *priv, int port)
{
	sparx5_serdes_port_init(priv->ports[port].serdes_phy,
				priv->ports[port].mac_type);

	/* Enable PCS */
	spx5_wr(DEV2G5_PCS1G_CFG_PCS_ENA_SET(1),
		priv, DEV2G5_PCS1G_CFG(port));

	/* Disable Signal Detect */
	spx5_wr(0, priv, DEV2G5_USXGMII_PCS_SD_CFG(port));

	/* Enable MAC RX and TX */
	spx5_wr(DEV2G5_MAC_ENA_CFG_TX_ENA_SET(1) |
		DEV2G5_MAC_ENA_CFG_RX_ENA_SET(1),
		priv, DEV2G5_MAC_ENA_CFG(port));

	/* Enable sgmii_mode_ena */
	spx5_wr(DEV2G5_PCS1G_MODE_CFG_SGMII_MODE_ENA_SET(1),
		priv, DEV2G5_PCS1G_MODE_CFG(port));

	if ((priv->ports[port].mac_type == IF_SGMII ||
	     priv->ports[port].mac_type == IF_QSGMII) &&
	    !priv->ports[port].inband_aneg) {
		/*
		 * Clear sw_resolve_ena(bit 0) and set adv_ability to
		 * something meaningful just in case
		 */
		spx5_wr(DEV2G5_PCS1G_ANEG_CFG_ADV_ABILITY_SET(0x20),
			priv, DEV2G5_PCS1G_ANEG_CFG(port));
	} else {
		/* IF_SGMII_CISCO */
		spx5_wr(DEV2G5_PCS1G_ANEG_CFG_ADV_ABILITY_SET(0x0001) |
			DEV2G5_PCS1G_ANEG_CFG_SW_RESOLVE_ENA_SET(1) |
			DEV2G5_PCS1G_ANEG_CFG_ANEG_ENA_SET(1) |
			DEV2G5_PCS1G_ANEG_CFG_ANEG_RESTART_ONE_SHOT_SET(1),
			priv, DEV2G5_PCS1G_ANEG_CFG(port));
	}

	/* Set MAC IFG Gaps */
	spx5_wr(DEV2G5_MAC_IFG_CFG_TX_IFG_SET(4) |
		DEV2G5_MAC_IFG_CFG_RX_IFG1_SET(5) |
		DEV2G5_MAC_IFG_CFG_RX_IFG2_SET(1),
		priv, DEV2G5_MAC_IFG_CFG(port));

	/* Set link speed and release all resets but USX */
	spx5_wr(DEV2G5_DEV_RST_CTRL_SPEED_SEL_SET(2) |
		DEV2G5_DEV_RST_CTRL_USX_PCS_TX_RST_SET(1) |
		DEV2G5_DEV_RST_CTRL_USX_PCS_RX_RST_SET(1),
		priv, DEV2G5_DEV_RST_CTRL(port));
}

/*
 * A cage on the SerDes at 1G negotiates 1000BASE-X with clause 37, as a
 * partner switch port normally expects: unless the devicetree's
 * microchip,line-aneg (or sparx5_aneg line-off) turns it off, and except for a
 * 1000BASE-T copper module, whose host side varies from module to module.
 * A LAN8044's 1G host link stays forced.
 */
static bool sparx5_port_cl37(struct sparx5_phy_port *p)
{
	return !p->phy && p->mac_type == IF_SFI &&
	       p->bandwidth == SPEED_1000 && p->line_aneg &&
	       !p->sfp_1000base_t;
}

/* The remote fault bits of a clause-37 base page */
#define SPX5_CL37_RFAULT		GENMASK(13, 12)

/*
 * A BaseR port configured for 1G. Gigabit has no BaseR PCS, so the port runs
 * on its DEV2G5 like any gigabit port, with the SerDes at 1000BASE-X -- the
 * same 8b/10b PCS1G the LAN8044 runs on its host side at this rate. Towards a
 * LAN8044, clause-37 autonegotiation stays off at both ends, as the PHY's
 * is: there is nothing to negotiate on a fixed internal link. A cage on the
 * SerDes negotiates with its partner instead (sparx5_port_cl37()),
 * advertising full duplex.
 *
 * sparx5_switch_config() already left every high-speed port on DEV2G5, so the
 * device only has to be confirmed there, and its disassembler pointed at it.
 */
static int sparx5_port_1000basex_init(struct sparx5_private *priv, int port)
{
	if (sparx5_port_is_25g(port) || sparx5_port_is_10g(port))
		sparx5_dev_switch(priv, port, false);

	/*
	 * Mode before speed. A speed change reconfigures a lane that already
	 * has a mode, in that mode, so coming down from BaseR the other order
	 * asks the SerDes for BaseR at 1G, which it has no preset for.
	 */
	if (sparx5_serdes_set_media(priv->ports[port].serdes_phy,
				    PHY_MEDIA_DEFAULT) ||
	    sparx5_serdes_set_mode(priv->ports[port].serdes_phy,
				   PHY_INTERFACE_MODE_1000BASEX) ||
	    sparx5_serdes_set_speed(priv->ports[port].serdes_phy, SPEED_1000)) {
		printf("Port %d: SerDes setup failed\n", port);
		return -EIO;
	}

	spx5_wr(DEV2G5_PCS1G_CFG_PCS_ENA_SET(1),
		priv, DEV2G5_PCS1G_CFG(port));
	spx5_wr(0, priv, DEV2G5_USXGMII_PCS_SD_CFG(port));
	spx5_wr(0, priv, DEV2G5_PCS1G_MODE_CFG(port));
	if (sparx5_port_cl37(&priv->ports[port]))
		spx5_wr(DEV2G5_PCS1G_ANEG_CFG_ADV_ABILITY_SET(ADVERTISE_1000XFULL) |
			DEV2G5_PCS1G_ANEG_CFG_ANEG_ENA_SET(1) |
			DEV2G5_PCS1G_ANEG_CFG_ANEG_RESTART_ONE_SHOT_SET(1),
			priv, DEV2G5_PCS1G_ANEG_CFG(port));
	else
		spx5_wr(0, priv, DEV2G5_PCS1G_ANEG_CFG(port));

	spx5_wr(DEV2G5_MAC_ENA_CFG_TX_ENA_SET(1) |
		DEV2G5_MAC_ENA_CFG_RX_ENA_SET(1),
		priv, DEV2G5_MAC_ENA_CFG(port));

	spx5_wr(DEV2G5_MAC_IFG_CFG_TX_IFG_SET(4) |
		DEV2G5_MAC_IFG_CFG_RX_IFG1_SET(5) |
		DEV2G5_MAC_IFG_CFG_RX_IFG2_SET(1),
		priv, DEV2G5_MAC_IFG_CFG(port));

	spx5_wr(DEV2G5_DEV_RST_CTRL_SPEED_SEL_SET(2) |
		DEV2G5_DEV_RST_CTRL_USX_PCS_TX_RST_SET(1) |
		DEV2G5_DEV_RST_CTRL_USX_PCS_RX_RST_SET(1),
		priv, DEV2G5_DEV_RST_CTRL(port));

	return 0;
}

static void sparx5_port_rgmii_init(struct sparx5_private *priv, int port)
{
	/* This function is called only on lan969x, and the RGMII ports are only
	 * on the D28 and D29. They map in the DEVRGMII
	 */
	int rgmii_index = port - 28;
	struct phy_device *phydev = priv->ports[port].phy;
	int spd = phydev->speed;
	int tx_clk_freq;
	u32 clk_spd;

	clk_spd = spd == SPEED_10 ? 0 : spd == SPEED_100 ? 1 : 2;
	tx_clk_freq = (spd == SPEED_10	? SPX5_RGMII_TX_CLK_2M5MHZ :
		       spd == SPEED_100	? SPX5_RGMII_TX_CLK_25MHZ :
					  SPX5_RGMII_TX_CLK_125MHZ);

	/* Enable the RGMII0 on the GPIOs */
	spx5_wr(HSIO_WRAP_XMII_CFG_GPIO_XMII_CFG_SET(1),
		priv, HSIO_WRAP_XMII_CFG(!rgmii_index));

	/* Take the RGMII out of reset and set speed to 1G */
	spx5_wr(HSIO_WRAP_RGMII_CFG_TX_CLK_CFG_SET(tx_clk_freq),
		priv, HSIO_WRAP_RGMII_CFG(rgmii_index));

	/* Enable the RGMII delays on the MAC both on the RX and TX.
	 * The signal is shft by 90 degress
	 */
	spx5_rmw(HSIO_WRAP_DLL_CFG_DLL_RST_SET(0) |
		 HSIO_WRAP_DLL_CFG_DLL_ENA_SET(1) |
		 HSIO_WRAP_DLL_CFG_DLL_CLK_ENA_SET(0) |
		 HSIO_WRAP_DLL_CFG_DLL_CLK_SEL_SET(3),
		 HSIO_WRAP_DLL_CFG_DLL_ENA |
		 HSIO_WRAP_DLL_CFG_DLL_RST |
		 HSIO_WRAP_DLL_CFG_DLL_CLK_ENA |
		 HSIO_WRAP_DLL_CFG_DLL_CLK_SEL,
		 priv, HSIO_WRAP_DLL_CFG(rgmii_index, 0));

	spx5_rmw(HSIO_WRAP_DLL_CFG_DLL_RST_SET(0) |
		 HSIO_WRAP_DLL_CFG_DLL_ENA_SET(1) |
		 HSIO_WRAP_DLL_CFG_DLL_CLK_ENA_SET(1) |
		 HSIO_WRAP_DLL_CFG_DLL_CLK_SEL_SET(3),
		 HSIO_WRAP_DLL_CFG_DLL_ENA |
		 HSIO_WRAP_DLL_CFG_DLL_RST |
		 HSIO_WRAP_DLL_CFG_DLL_CLK_ENA |
		 HSIO_WRAP_DLL_CFG_DLL_CLK_SEL,
		 priv, HSIO_WRAP_DLL_CFG(rgmii_index, 1));

	/* Configure the port now */
	spx5_wr(DEVRGMII_MAC_ENA_CFG_RX_ENA_SET(1) |
		DEVRGMII_MAC_ENA_CFG_TX_ENA_SET(1),
		priv, DEVRGMII_MAC_ENA_CFG(port));

	spx5_wr(DEVRGMII_MAC_IFG_CFG_TX_IFG_SET(4) |
		DEVRGMII_MAC_IFG_CFG_RX_IFG1_SET(5) |
		DEVRGMII_MAC_IFG_CFG_RX_IFG2_SET(1),
		priv, DEVRGMII_MAC_IFG_CFG(port));

	spx5_wr(DEVRGMII_DEV_RST_CTRL_SPEED_SEL_SET(clk_spd),
		priv, DEVRGMII_DEV_RST_CTRL(port));
}

/*
 * Take an SFI port's devices down before its rate changes: frames off, the
 * MAC and PCS clock domains into reset, and both PCSs of the high-speed device
 * and the gigabit PCS disabled. Moving a port between DEV2G5 and its 10G/25G
 * device only moves the mode select; the device left behind would otherwise
 * keep running, and the bring-up paths release resets but never assert them.
 * The reference's port flush disables the same blocks.
 */
static void sparx5_port_sfi_stop(struct sparx5_private *priv, int port)
{
	bool is25g = sparx5_port_is_25g(port);
	u32 pix, dev, pcs;

	spx5_rmw(QFWD_SWITCH_PORT_MODE_PORT_ENA_SET(0),
		 QFWD_SWITCH_PORT_MODE_PORT_ENA,
		 priv, QFWD_SWITCH_PORT_MODE(port));

	if (is25g || sparx5_port_is_10g(port)) {
		pix = sparx5_port_dev_index(port);
		dev = is25g ? TARGET_DEV25G : TARGET_DEV10G;
		pcs = is25g ? TARGET_PCS25G_BR : TARGET_PCS10G_BR;

		spx5_inst_wr(0, priv, dev, pix, DEV10G_MAC_ENA_CFG(0));
		spx5_inst_rmw(DEV10G_DEV_RST_CTRL_PCS_RX_RST_SET(1) |
			      DEV10G_DEV_RST_CTRL_PCS_TX_RST_SET(1) |
			      DEV10G_DEV_RST_CTRL_MAC_RX_RST_SET(1) |
			      DEV10G_DEV_RST_CTRL_MAC_TX_RST_SET(1),
			      DEV10G_DEV_RST_CTRL_PCS_RX_RST |
			      DEV10G_DEV_RST_CTRL_PCS_TX_RST |
			      DEV10G_DEV_RST_CTRL_MAC_RX_RST |
			      DEV10G_DEV_RST_CTRL_MAC_TX_RST,
			      priv, dev, pix, DEV10G_DEV_RST_CTRL(0));
		spx5_inst_rmw(PCS10G_BR_PCS_CFG_PCS_ENA_SET(0),
			      PCS10G_BR_PCS_CFG_PCS_ENA,
			      priv, pcs, pix, PCS10G_BR_PCS_CFG(0));
		if (is25g)
			spx5_rmw(DEV25G_PCS25G_CFG_PCS25G_ENA_SET(0),
				 DEV25G_PCS25G_CFG_PCS25G_ENA,
				 priv, DEV25G_PCS25G_CFG(pix));
	}

	spx5_wr(0, priv, DEV2G5_MAC_ENA_CFG(port));
	spx5_rmw(DEV2G5_DEV_RST_CTRL_PCS_RX_RST_SET(1) |
		 DEV2G5_DEV_RST_CTRL_PCS_TX_RST_SET(1) |
		 DEV2G5_DEV_RST_CTRL_MAC_RX_RST_SET(1) |
		 DEV2G5_DEV_RST_CTRL_MAC_TX_RST_SET(1),
		 DEV2G5_DEV_RST_CTRL_PCS_RX_RST |
		 DEV2G5_DEV_RST_CTRL_PCS_TX_RST |
		 DEV2G5_DEV_RST_CTRL_MAC_RX_RST |
		 DEV2G5_DEV_RST_CTRL_MAC_TX_RST,
		 priv, DEV2G5_DEV_RST_CTRL(port));
	spx5_rmw(DEV2G5_PCS1G_CFG_PCS_ENA_SET(0),
		 DEV2G5_PCS1G_CFG_PCS_ENA,
		 priv, DEV2G5_PCS1G_CFG(port));
}

static void sparx5_port_init(struct sparx5_private *priv, int port)
{
	switch (priv->ports[port].mac_type) {
	case IF_SGMII:
	case IF_QSGMII:
	case IF_SGMII_CISCO:
		sparx5_port_sgmii_init(priv, port);
		break;
	case IF_SFI:
		/*
		 * Once per boot. Every network command starts the device again,
		 * and each start would reconfigure the SerDes and cycle the PCS,
		 * restarting the link: the PHY at the other end has to acquire
		 * the signal again, and a lossy lane does not always manage it
		 * in time for the frames that follow.
		 *
		 * The port's rate and FEC are read at probe, so nothing here
		 * would have picked up a later change anyway. Anything that
		 * changes them at run time must clear sfi_configured, and
		 * phy_configured for the PHY, to have the next start apply it.
		 */
		if (priv->ports[port].sfi_configured)
			break;
		if (priv->ports[port].bandwidth == SPEED_1000) {
			if (sparx5_port_1000basex_init(priv, port))
				return;
			priv->ports[port].sfi_configured = true;
			break;
		}
		/*
		 * Speed before mode here, the reverse of the 1G path: going
		 * up from 1000BASE-X, the speed change reconfigures in that
		 * mode, which takes any speed, and the mode change then picks
		 * the BaseR preset for the rate.
		 */
		/* A cage on the SerDes takes its module's preset */
		if (sparx5_serdes_set_media(priv->ports[port].serdes_phy,
					    priv->ports[port].phy ?
					    PHY_MEDIA_DEFAULT :
					    priv->ports[port].sfp_media) ||
		    sparx5_serdes_set_speed(priv->ports[port].serdes_phy,
					    priv->ports[port].bandwidth) ||
		    sparx5_serdes_set_mode(priv->ports[port].serdes_phy,
					   PHY_INTERFACE_MODE_10GBASER)) {
			printf("Port %d: SerDes setup failed\n", port);
			return;
		}
		if (sparx5_port_baser_init(priv, port))
			return;
		priv->ports[port].sfi_configured = true;
		break;
	case IF_RGMII:
		sparx5_port_rgmii_init(priv, port);
		break;
	default:
		printf("Unknown interface type: %d\n",
		       priv->ports[port].mac_type);
		return;
	}

	/* Make VLAN aware for CPU traffic */
	spx5_wr(ANA_CL_VLAN_CTRL_VLAN_AWARE_ENA_SET(1) |
		ANA_CL_VLAN_CTRL_VLAN_POP_CNT_SET(1) |
		ANA_CL_VLAN_CTRL_PORT_VID_SET(MAC_VID),
		priv, ANA_CL_VLAN_CTRL(port));

	/* Enable CPU port for any frame transfer */
	spx5_rmw(QFWD_SWITCH_PORT_MODE_PORT_ENA_SET(1),
		 QFWD_SWITCH_PORT_MODE_PORT_ENA,
		 priv, QFWD_SWITCH_PORT_MODE(port));
}

static inline int sparx5_vlant_wait_for_completion(struct sparx5_private *priv)
{
	if (wait_for_bit_le32(spx5_offset(priv, LRN_COMMON_ACCESS_CTRL),
			      LRN_COMMON_ACCESS_CTRL_MAC_TABLE_ACCESS_SHOT,
			      false, 2000, false))
		return -ETIMEDOUT;

	return 0;
}

static void mac_table_write_entry(struct sparx5_private *priv,
				  const unsigned char *mac,
				  u16 vid)
{
	u32 macl = 0, mach = 0;

	/*
	 * Set the MAC address to handle and the vlan associated in a format
	 * understood by the hardware.
	 */
	mach |= vid << 16;
	mach |= ((u32)mac[0]) << 8;
	mach |= ((u32)mac[1]) << 0;
	macl |= ((u32)mac[2]) << 24;
	macl |= ((u32)mac[3]) << 16;
	macl |= ((u32)mac[4]) << 8;
	macl |= ((u32)mac[5]) << 0;

	spx5_wr(mach, priv, LRN_MAC_ACCESS_CFG_0);
	spx5_wr(macl, priv, LRN_MAC_ACCESS_CFG_1);
}

static int sparx5_mac_table_add(struct sparx5_private *priv,
				 const unsigned char *mac, int pgid)
{
	mac_table_write_entry(priv, mac, MAC_VID);

	spx5_wr(LRN_MAC_ACCESS_CFG_2_MAC_ENTRY_ADDR_SET(pgid - priv->data->num_ports) |
		LRN_MAC_ACCESS_CFG_2_MAC_ENTRY_ADDR_TYPE_SET(0x3) |
		LRN_MAC_ACCESS_CFG_2_MAC_ENTRY_CPU_COPY_SET(1) |
		LRN_MAC_ACCESS_CFG_2_MAC_ENTRY_CPU_QU_SET(0) |
		LRN_MAC_ACCESS_CFG_2_MAC_ENTRY_VLD_SET(1) |
		LRN_MAC_ACCESS_CFG_2_MAC_ENTRY_LOCKED_SET(1),
		priv, LRN_MAC_ACCESS_CFG_2);

	spx5_wr(LRN_COMMON_ACCESS_CTRL_MAC_TABLE_ACCESS_SHOT_SET(1),
		priv, LRN_COMMON_ACCESS_CTRL);

	return sparx5_vlant_wait_for_completion(priv);
}

__weak void sparx5_board_switch_init(void)
{
}

static int sparx5_initialize(struct sparx5_private *priv)
{
	int ret, i;

	/* Initialize switch memories, enable core */
	ret = sparx5_switch_init(priv);
	if (ret)
		return ret;

	sparx5_board_switch_init();
	sparx5_switch_config(priv);

	for (i = 0; i < priv->data->num_ports; i++)
		if (priv->ports[i].active)
			sparx5_port_init(priv, i);

	sparx5_cpu_capture_setup(priv);

	return 0;
}

/*
 * Link state for a high-speed port. The transmitter's monitor reads IDLE and
 * nothing else when the link is up, and it latches -- so a dirty first read
 * means the link has been down since it was last looked at, and clearing it
 * and reading again says whether it is down now. Following the reference here
 * rather than observing a window, which keeps this cheap enough for the link
 * poll to call per port. @was_down, when given, reports that history.
 *
 * There is no block-lock bit to consult instead: PCS10G_BR and PCS25G_BR carry
 * PCS_CFG and PCS_SD_CFG and nothing else.
 */
static u32 sparx5_baser_tx_monitor(struct sparx5_private *priv, int port,
				   bool *was_down)
{
	u32 dev = sparx5_port_is_25g(port) ? TARGET_DEV25G : TARGET_DEV10G;
	u32 pix = sparx5_port_dev_index(port);
	bool dirty;
	u32 val;

	val = spx5_inst_rd(priv, dev, pix, DEV10G_MAC_TX_MONITOR_STICKY(0));
	/*
	 * A remote fault says the far end is unhappy, not that this port's
	 * transmitter is, so it does not belong in a transmit-side verdict.
	 * The reference masks it out here too.
	 */
	val &= ~DEV10G_MAC_TX_MONITOR_STICKY_REMOTE_ERR_STATE_STICKY;
	dirty = val != DEV10G_MAC_TX_MONITOR_STICKY_IDLE_STATE_STICKY;
	if (dirty) {
		spx5_inst_wr(0xffffffff, priv, dev, pix,
			     DEV10G_MAC_TX_MONITOR_STICKY(0));
		val = spx5_inst_rd(priv, dev, pix,
				   DEV10G_MAC_TX_MONITOR_STICKY(0));
		val &= ~DEV10G_MAC_TX_MONITOR_STICKY_REMOTE_ERR_STATE_STICKY;
	}
	if (was_down)
		*was_down = dirty;

	return val;
}

/*
 * The link, and in @raw the register the verdict was read from. Which register
 * that is depends on the port, so a caller wanting to show its working cannot
 * pick one itself -- and one that picks the gigabit PCS for every port, as this
 * driver used to, misreports every high-speed port.
 */
bool sparx5_port_has_link(struct sparx5_private *priv, int port, u32 *raw)
{
	u32 mask, val;

	/*
	 * Any port with a PHY of its own, whatever its MAC type. A serial PCS
	 * sees only the internal link to that PHY, which is up whenever the
	 * PHY has power -- so the management port reported Up with nothing in
	 * its socket. The PHY is the only thing that can see the medium.
	 */
	if (priv->ports[port].phy) {
		if (raw)
			*raw = priv->ports[port].phy->link;
		return priv->ports[port].phy->link;
	}

	/*
	 * A BaseR port without a PHY, an SFP cage on the SerDes: up when its
	 * transmit monitor reads idle and nothing else. The reconciliation
	 * sublayer sends idles only while its receiver has the partner's
	 * stream; without one it sends a remote fault and sees a local one,
	 * and either leaves the monitor off pure idle. Linux and the
	 * reference read the link of such a port the same way.
	 */
	if (priv->ports[port].mac_type == IF_SFI &&
	    priv->ports[port].bandwidth != SPEED_1000) {
		val = sparx5_baser_tx_monitor(priv, port, NULL);
		if (raw)
			*raw = val;
		return val == DEV10G_MAC_TX_MONITOR_STICKY_IDLE_STATE_STICKY;
	}

	/*
	 * Any gigabit port without a PHY, a BaseR port run at 1G included:
	 * the gigabit PCS has the link once it is in sync and its link state
	 * says so, and a negotiating port has also completed negotiation.
	 * Completion alone is no verdict: a port that does not negotiate
	 * never completes, and one that did stays complete after its
	 * partner goes.
	 */
	val = spx5_rd(priv, DEV2G5_PCS1G_LINK_STATUS(port));
	if (raw)
		*raw = val;
	mask = DEV2G5_PCS1G_LINK_STATUS_LINK_STATUS |
	       DEV2G5_PCS1G_LINK_STATUS_SYNC_STATUS;
	if ((val & mask) != mask)
		return false;

	/*
	 * A negotiated 1000BASE-X link is up once negotiation completed and
	 * the partner reports no remote fault, as Linux decodes the word
	 */
	if (sparx5_port_cl37(&priv->ports[port])) {
		val = spx5_rd(priv, DEV2G5_PCS1G_ANEG_STATUS(port));
		return (val & DEV2G5_PCS1G_ANEG_STATUS_ANEG_COMPLETE) &&
		       !(DEV2G5_PCS1G_ANEG_STATUS_LP_ADV_ABILITY_GET(val) &
			 SPX5_CL37_RFAULT);
	}
	if (priv->ports[port].mac_type != IF_SGMII_CISCO)
		return true;

	return !!(spx5_rd(priv, DEV2G5_PCS1G_ANEG_STATUS(port)) &
		  DEV2G5_PCS1G_ANEG_STATUS_ANEG_COMPLETE);
}

/*
 * A LAN8044's line side, from its PHY node. The rate and the host side's FEC
 * are the port's own and are not repeated there, so the two ends of the host
 * link cannot be configured apart. An absent line media is the module's, from
 * its ID EEPROM, or else the one malibu_link defaults to for the rate; an
 * absent line FEC is the one 25GBASE-CR requires.
 */
/*
 * How long a freshly configured LAN8044 is given to link before the ports are
 * read. On the bench a 25G line link with RS-FEC aligns within 2 s.
 */
#define SPX5_PHY_LINK_WAIT_MS		3000

/*
 * How long a host link's switch end is given to lock after it, or the PHY at
 * the other end, has been configured. The links that lock do so within it.
 */
#define SPX5_HOST_RELOCK_SETTLE_MS	500

static void __iomem *sparx5_port_kr(struct sparx5_private *priv, int port);
static u64 sparx5_host_aneg_prepare(struct sparx5_private *priv, u64 within);
static void sparx5_host_aneg_start(struct sparx5_private *priv, u64 ports);
static void sparx5_line_aneg_start(struct sparx5_private *priv, u64 ports,
				   bool quiet);
static bool sparx5_host_aneg_wanted(struct sparx5_private *priv, int port);
static void sparx5_port_rate_reset(struct sparx5_private *priv, int port,
				   u32 speed);

static const char * const sparx5_phy_media_names[] = {
	[MALIBU25_MEDIA_SR]		= "sr",
	[MALIBU25_MEDIA_DAC]		= "dac",
	[MALIBU25_MEDIA_25G_SR]		= "25g-sr",
	[MALIBU25_MEDIA_25G_DAC1M]	= "25g-dac1m",
	[MALIBU25_MEDIA_25G_DAC2M]	= "25g-dac2m",
	[MALIBU25_MEDIA_1000BASE_T]	= "1000base-t",
};

static void sparx5_port_phy_parse(struct sparx5_phy_port *p, ofnode node)
{
	const char *s;
	int i;

	p->line_media = -1;
	s = ofnode_read_string(node, "microchip,line-media");
	for (i = 0; s && i < ARRAY_SIZE(sparx5_phy_media_names); i++)
		if (!strcmp(s, sparx5_phy_media_names[i]))
			p->line_media = i;
	if (s && p->line_media < 0)
		printf("PHY %s: unknown microchip,line-media \"%s\"\n",
		       ofnode_get_name(node), s);

	p->line_fec = -1;
	s = ofnode_read_string(node, "microchip,line-fec");
	if (!s)
		return;
	if (!strcmp(s, "none"))
		p->line_fec = MALIBU25_FEC_NONE;
	else if (!strcmp(s, "kr"))
		p->line_fec = MALIBU25_FEC_BASE_R;
	else if (!strcmp(s, "rs"))
		p->line_fec = MALIBU25_FEC_RS;
	else
		printf("PHY %s: unknown microchip,line-fec \"%s\"\n",
		       ofnode_get_name(node), s);
}

static int sparx5_phy_default_media(u32 bandwidth)
{
	switch (bandwidth) {
	case SPEED_25000:
		return MALIBU25_MEDIA_25G_DAC1M;
	case SPEED_10000:
		return MALIBU25_MEDIA_DAC;
	default:
		return MALIBU25_MEDIA_SR;
	}
}

/* The line side's forced FEC: the devicetree's, or what the rate requires */
static int sparx5_port_line_fec(struct sparx5_phy_port *p)
{
	if (p->line_fec >= 0)
		return p->line_fec;
	return p->bandwidth == SPEED_25000 ? MALIBU25_FEC_RS : MALIBU25_FEC_NONE;
}

/*
 * Bring a port's LAN8044 up at the port's rate, once per boot. Nothing else
 * configures it, so without this a cold boot cannot net-boot through it.
 *
 * Once, not on every network start: each start would restart both SerDes,
 * which gives the line side's intermittent startup fault another chance to
 * appear, and would undo anything set by hand with malibu_link since. Returns
 * whether this call configured it.
 */
static bool sparx5_port_phy_setup(struct sparx5_private *priv, int port)
{
	struct sparx5_phy_port *p = &priv->ports[port];
	int sfp_media, line_media, line_fec, host_fec, ret;

	if (p->phy_configured || !sparx5_port_phy_is_lan8044(priv, port))
		return false;

	/*
	 * The line preset: the devicetree's if it names one, else the one for
	 * the module in the cage, from its ID EEPROM, else the rate's default.
	 * Read once here with the rest, so a module swapped after the first
	 * network start is not seen until reboot or a rate change.
	 */
	sfp_media = malibu25_sfp_media(p->phy, p->bandwidth);
	line_media = p->line_media >= 0 ? p->line_media :
		     sfp_media >= 0 ? sfp_media :
		     sparx5_phy_default_media(p->bandwidth);
	p->phy_line_media_dt = p->line_media >= 0;
	/*
	 * A copper SFP's PHY talks SGMII, which the line side must be told
	 * whatever the devicetree gives
	 */
	if (sfp_media == MALIBU25_MEDIA_1000BASE_T) {
		line_media = MALIBU25_MEDIA_1000BASE_T;
		p->phy_line_media_dt = false;
	}
	p->phy_line_media = line_media;
	/*
	 * A DAC is what the line side can negotiate on; optics cannot. The
	 * module's, not the preset's, which the devicetree may have set.
	 */
	p->line_dac = sfp_media == MALIBU25_MEDIA_DAC ||
		      sfp_media == MALIBU25_MEDIA_25G_DAC1M ||
		      sfp_media == MALIBU25_MEDIA_25G_DAC2M;
	line_fec = sparx5_port_line_fec(p);
	host_fec = p->host_fec == SPX5_FEC_KR ? MALIBU25_FEC_BASE_R :
						MALIBU25_FEC_NONE;

	ret = malibu25_config_fixed(p->phy, p->bandwidth, line_media,
				    sparx5_phy_default_media(p->bandwidth),
				    false, line_fec, host_fec);
	if (ret) {
		printf("Port %d: PHY configuration failed (%d)\n", port, ret);
		return false;
	}
	p->phy_configured = true;

	/* The cage's transmitter on, rather than left to the pin's wiring */
	ret = malibu25_sfp_tx_enable(p->phy, true);
	if (ret)
		printf("Port %d: SFP transmitter enable failed (%d)\n", port, ret);

	return true;
}

/*
 * A fixed 10G host link can come up with the LAN8044's host side locked on
 * the switch's signal and the switch's receiver never locking on the PHY's:
 * the port reads up, the PHY reports both sides clean, and the switch end
 * sees nothing but local fault. On the bench this follows the PHY being
 * configured before the switch end, which is the order every bring-up uses,
 * and configuring the PHY once more, with the switch end running, has
 * brought every such link up. Negotiated links have not shown it.
 *
 * So once the switch end is up: a 10G LAN8044 port whose PHY host side has
 * a link while the switch end reports local fault has its PHY configured
 * again, once. Called after sparx5_port_init() on a fixed host link.
 */
static void sparx5_port_host_relock(struct sparx5_private *priv, int port)
{
	struct sparx5_phy_port *p = &priv->ports[port];
	struct malibu25_port_info info;
	u32 mon;

	if (p->mac_type != IF_SFI || p->bandwidth != SPEED_10000 ||
	    !p->sfi_configured || !p->phy_configured ||
	    !sparx5_port_phy_is_lan8044(priv, port))
		return;

	mdelay(SPX5_HOST_RELOCK_SETTLE_MS);
	mon = sparx5_baser_tx_monitor(priv, port, NULL);
	if (!(mon & DEV10G_MAC_TX_MONITOR_STICKY_LOCAL_ERR_STATE_STICKY) ||
	    malibu25_port_info(p->phy, &info) || !info.host_up)
		return;

	p->phy_configured = false;
	if (!sparx5_port_phy_setup(priv, port))
		return;
	mdelay(SPX5_HOST_RELOCK_SETTLE_MS);
	mon = sparx5_baser_tx_monitor(priv, port, NULL);
	printf("Port %d: host link did not lock, PHY configured again%s\n",
	       port, mon & DEV10G_MAC_TX_MONITOR_STICKY_LOCAL_ERR_STATE_STICKY ?
	       ", still not locked" : "");
}

const char *sparx5_port_if_name(u32 mac_type)
{
	switch (mac_type) {
	case IF_SGMII:		return "SGMII";
	case IF_SGMII_CISCO:	return "SGMII";
	case IF_QSGMII:		return "QSGMII";
	case IF_RGMII:		return "RGMII";
	case IF_SFI:		return "SFI";
	default:		return "?";
	}
}

/*
 * One line per port, at network start and in "switch ports": link first, so it
 * stands out -- as the network start found it, or with @live as it is now --
 * then the
 * rate the port runs, its interface, and for a LAN8044 channel the FEC each
 * side runs, as read back from the PHY, not as asked for, how each side's
 * link came up, and the line preset. Then the PHY and its MIIM address, and
 * a copper SFP when the line side runs SGMII for one.
 */
/* The port's label, its node's "label" property, or "" without one */
const char *sparx5_port_label(struct sparx5_private *priv, int port)
{
	return priv->ports[port].label ?: "";
}

/*
 * The switch device a port runs on, by its interface: a BaseR port's 10G or
 * 25G device, any other port's DEV2G5. Sparx5 only; "-" elsewhere.
 */
void sparx5_port_dev_name(struct sparx5_private *priv, int port, char *buf,
			  size_t len)
{
	if (priv->data->target != SPARX5_TARGET)
		snprintf(buf, len, "-");
	else if (priv->ports[port].mac_type == IF_SFI)
		snprintf(buf, len, "%s_%u",
			 sparx5_port_is_25g(port) ? "DEV25G" : "DEV10G",
			 sparx5_port_dev_index(port));
	else
		snprintf(buf, len, "DEV2G5_%d", port);
}

void sparx5_port_print_state(struct sparx5_private *priv, int port, bool live)
{
	struct sparx5_phy_port *p = &priv->ports[port];
	struct malibu25_port_info info;
	bool m25 = sparx5_port_phy_is_lan8044(priv, port);
	char rate[8], fec[16] = "", media[16] = "";

	if (p->bandwidth >= SPEED_1000 && !(p->bandwidth % SPEED_1000))
		snprintf(rate, sizeof(rate), "%uG", p->bandwidth / SPEED_1000);
	else
		snprintf(rate, sizeof(rate), "%uM", p->bandwidth);

	if (m25 && !malibu25_port_info(p->phy, &info))
		snprintf(fec, sizeof(fec), "%s/%s",
			 info.line_fec ? malibu25_fec_name(info.line_fec) : "-",
			 info.host_fec ? malibu25_fec_name(info.host_fec) : "-");
	else
		m25 = false;
	/* A cage on the SerDes has one FEC, its line's, at 10G and 25G */
	if (!p->phy && p->mac_type == IF_SFI && p->bandwidth != SPEED_1000)
		snprintf(fec, sizeof(fec), "%s",
			 p->host_fec == SPX5_FEC_KR ? "cl74" : "-");
	/* The line preset in force, a devicetree's marked with a '*' */
	if (m25 && p->phy_configured)
		snprintf(media, sizeof(media), "%s%s",
			 sparx5_phy_media_names[p->phy_line_media],
			 p->phy_line_media_dt ? "*" : "");
	/* The SerDes preset a cage on the SerDes runs, at 10G or 25G */
	else if (!p->phy && p->sfp_media != PHY_MEDIA_DEFAULT &&
		 p->bandwidth != SPEED_1000)
		snprintf(media, sizeof(media), "%s",
			 p->sfp_media == PHY_MEDIA_SR ? "sr" : "dac");

	printf("%-5s %3s %-6s %-11s",
	       (live ? sparx5_port_link_now(priv, port) :
		sparx5_port_has_link(priv, port, NULL)) ? "Up" : "Down",
	       rate, sparx5_port_if_name(p->mac_type), fec);
	/*
	 * How the host link came up: negotiated, forced by choice, or forced
	 * after a negotiation that did not complete. Only where a
	 * negotiation was possible; blank otherwise, so the columns that
	 * follow stay in line from port to port.
	 */
	printf(" %-11s",
	       !m25 || !sparx5_port_kr(priv, port) ||
	       p->bandwidth == SPEED_1000 ? "" :
	       !p->host_an_done ? "host:fixed" :
	       p->host_an_fallback ? "host:fixed!" :
	       p->host_trained ? "host:an+tr" : "host:an");
	/*
	 * The same for the line side, where a DAC could negotiate it, and
	 * for a cage on the SerDes at 1G, where clause 37 can
	 */
	if (!p->phy && p->mac_type == IF_SFI && p->bandwidth == SPEED_1000)
		printf(" %-11s",
		       sparx5_port_cl37(p) ? "line:an" : "line:fixed");
	else
		printf(" %-11s",
		       !m25 || !p->line_dac || !sparx5_port_kr(priv, port) ||
		       p->bandwidth == SPEED_1000 ? "" :
		       !p->line_an_done ? "line:fixed" :
		       p->line_an_fallback ? "line:fixed!" : "line:an");
	printf(" %-11s", media);
	if (p->phy && p->phy->drv)
		printf(" %s @%d", m25 ? "LAN8044" : p->phy->drv->name,
		       p->phy->addr);
	if (m25 && info.line_sgmii)
		printf(", 1000BASE-T");
	/* A cage on the SerDes that can tell whether it holds a module */
	if (dm_gpio_is_valid(&p->sfp_present))
		printf(" SFP%s", dm_gpio_get_value(&p->sfp_present) > 0 ?
		       "" : " (empty)");
	printf("\n");
}

/*
 * At network start: the port's label, or "Port N" for a port without one,
 * then its state. The name keeps the width "Port N: " always had, so the
 * columns that follow stay where they were.
 */
static void sparx5_port_print(struct sparx5_private *priv, int port)
{
	const char *label = sparx5_port_label(priv, port);

	if (*label)
		printf("%-9s ", label);
	else
		printf("Port %3d  ", port);
	sparx5_port_print_state(priv, port, false);
}

/*
 * A clause-22 PHY that has a link and finished negotiating it. The link bit
 * latches low, so the first read can report a drop that is over; the second
 * is the current state.
 */
static bool sparx5_phy_up(struct phy_device *phy)
{
	int bmsr;

	if (phy->is_c45)
		return false;
	phy_read(phy, MDIO_DEVAD_NONE, MII_BMSR);
	bmsr = phy_read(phy, MDIO_DEVAD_NONE, MII_BMSR);
	return bmsr >= 0 && (bmsr & BMSR_LSTATUS) &&
	       (bmsr & BMSR_ANEGCOMPLETE);
}

/*
 * A port's link as it is now. The network start leaves its verdict in
 * phy->link, which goes stale as links come and go -- a LAN8044 line that
 * comes up after the start, say. A LAN8044's line side as the PHY reports it,
 * a clause-22 PHY's link bit, and otherwise what the switch end reads.
 */
bool sparx5_port_link_now(struct sparx5_private *priv, int port)
{
	struct phy_device *phy = priv->ports[port].phy;
	struct malibu25_port_info info;

	if (IS_ENABLED(CONFIG_PHY_MICROCHIP_LAN80XX) &&
	    sparx5_port_phy_is_lan8044(priv, port))
		return !malibu25_port_info(phy, &info) && info.line_up;
	if (phy && !phy->is_c45)
		return sparx5_phy_up(phy);
	return sparx5_port_has_link(priv, port, NULL);
}

/*
 * The first @len bytes of the base page of the ID EEPROM of the module in a
 * cage on the SerDes, over the cage's I2C bus. Returns 0, -ENOENT for a cage
 * with no bus to read it over (or without driver-model I2C), -ENODEV for an
 * empty cage, -EIO when the EEPROM does not answer, or another negative error.
 */
int sparx5_port_sfp_id(struct sparx5_phy_port *p, u8 *id, int len)
{
	struct udevice *bus, *chip;
	int ret;

	if (!IS_ENABLED(CONFIG_DM_I2C) || !ofnode_valid(p->sfp_i2c))
		return -ENOENT;
	if (dm_gpio_is_valid(&p->sfp_present) &&
	    dm_gpio_get_value(&p->sfp_present) <= 0)
		return -ENODEV;

	ret = uclass_get_device_by_ofnode(UCLASS_I2C, p->sfp_i2c, &bus);
	if (!ret)
		ret = i2c_get_chip(bus, SFP_ID_I2C_ADDR, 1, &chip);
	if (!ret)
		ret = dm_i2c_read(chip, 0, id, len);
	if (ret)
		return ret;

	return sfp_id_valid(id) ? 0 : -EIO;
}

/*
 * The module in a cage on the SerDes: its rate, returned as
 * malibu25_sfp_rate() does, and the SerDes preset for it, kept in the port.
 * An optical module takes the SR preset and a direct-attach cable the DAC
 * one, as Linux chooses them; anything else keeps the default. Without
 * driver-model I2C, the cage keeps the devicetree's rate.
 */
static int sparx5_port_sfp_rate(struct sparx5_phy_port *p)
{
	u8 id[SFP_ID_LEN];
	int ret;

	ret = sparx5_port_sfp_id(p, id, sizeof(id));
	if (ret)
		return ret;

	p->sfp_1000base_t = sfp_id_is_1000base_t(id);
	if (sfp_id_is_dac(id, true))
		p->sfp_media = PHY_MEDIA_DAC;
	else if (sfp_id_is_optical(id, true))
		p->sfp_media = PHY_MEDIA_SR;

	return sfp_id_rate(id);
}

/*
 * Run each SFP port, a LAN8044's or a cage on the SerDes, at the rate of the
 * module in its cage where that is below the devicetree's: a 1G optic or
 * copper SFP in a 25G port cannot link at 25G, and the link partner picks
 * its rate from the module the same way. The devicetree's rate stays the
 * ceiling, since the calendar is laid out for it, and stays in force for an
 * empty cage or a module that gives no rate.
 *
 * Once per port and boot, at the first network start, with the PHY's other
 * once-per-boot setup; a rate set with sparx5_rate before or since wins.
 */
static void sparx5_ports_sfp_rate(struct sparx5_private *priv)
{
	bool changed = false;
	int port, rate;

	for (port = 0; port < priv->data->num_ports; port++) {
		struct sparx5_phy_port *p = &priv->ports[port];

		if (p->sfp_rate_done || !p->active || p->mac_type != IF_SFI)
			continue;
		if (sparx5_port_phy_is_lan8044(priv, port)) {
			rate = malibu25_sfp_rate(p->phy);
		} else if (!p->phy) {
			rate = sparx5_port_sfp_rate(p);
			/*
			 * The probe configured the port before its module was
			 * read: have the start configure it again, with the
			 * module's preset, at whatever rate it runs
			 */
			p->sfi_configured = false;
		} else {
			continue;
		}
		p->sfp_rate_done = true;
		if (rate < 0 || rate >= p->bandwidth)
			continue;
		printf("Port %d: module runs %u Mb/s, not %u\n", port, rate,
		       p->bandwidth);
		sparx5_port_rate_reset(priv, port, rate);
		changed = true;
	}
	if (changed)
		sparx5_cal_update(priv);
}

/*
 * The ports without a PHY, an SFP cage on the SerDes say, at network start:
 * configured as the PHY ports are, then given one shared wait for their links
 * -- the partner has to acquire a signal that has only just appeared -- that
 * ends as soon as every one of them is up, so a cabled port costs only the
 * time its link takes and only an empty cage costs the full wait. Returns
 * whether there was any such port.
 */
static bool sparx5_phyless_start(struct sparx5_private *priv)
{
	bool any = false, all_up;
	ulong start;
	int port;

	for (port = 0; port < priv->data->num_ports; port++) {
		if (!priv->ports[port].active || priv->ports[port].phy)
			continue;
		/* The module's transmitter on, for the partner to lock to */
		if (dm_gpio_is_valid(&priv->ports[port].sfp_tx_disable))
			dm_gpio_set_value(&priv->ports[port].sfp_tx_disable, 0);
		sparx5_port_init(priv, port);
		any = true;
	}
	if (!any)
		return false;

	start = get_timer(0);
	do {
		all_up = true;
		for (port = 0; port < priv->data->num_ports; port++)
			if (priv->ports[port].active &&
			    !priv->ports[port].phy &&
			    !sparx5_port_has_link(priv, port, NULL))
				all_up = false;
		if (all_up)
			break;
		mdelay(10);
	} while (get_timer(start) < SPX5_PHY_LINK_WAIT_MS);

	return true;
}

static int sparx5_start(struct udevice *dev)
{
	const u8 mac[ETH_ALEN] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
	struct sparx5_private *priv = dev_get_priv(dev);
	struct eth_pdata *pdata = dev_get_plat(dev);
	int i, ret, phy_ok = 0, ret_err = 0;
	bool phy_wait = false, configured;
	u64 aneg;

	/* Set MAC address tables entries for CPU redirection */
	ret = sparx5_mac_table_add(priv, mac, PGID_BROADCAST(priv));
	if (ret)
		return ret;

	ret = sparx5_mac_table_add(priv, pdata->enetaddr, PGID_HOST(priv));
	if (ret)
		return ret;

	/*
	 * Configure every LAN8044 first and give the links one shared wait,
	 * rather than one per port: most cages are usually empty, and a
	 * per-port wait would cost the full timeout on each of them. A PHY
	 * whose host link is to be negotiated has its MCU started before, as
	 * that resets its package.
	 */
	sparx5_ports_sfp_rate(priv);
	aneg = sparx5_host_aneg_prepare(priv, ~0ULL);
	for (i = 0; i < priv->data->num_ports; i++)
		if (priv->ports[i].active && priv->ports[i].phy &&
		    sparx5_port_phy_setup(priv, i))
			phy_wait = true;
	if (phy_wait)
		mdelay(SPX5_PHY_LINK_WAIT_MS);

	sparx5_host_aneg_start(priv, aneg);
	/* The line side last, once every host link is settled */
	sparx5_line_aneg_start(priv, ~0ULL, true);

	for (i = 0; i < priv->data->num_ports; i++) {
		struct phy_device *phy = priv->ports[i].phy;

		if (!priv->ports[i].active || !phy)
			continue;

		/*
		 * Configure the PHY once per boot, as the LAN8044s are, and
		 * not at all if it is up and negotiated already. A clause-22
		 * PHY's configuration restarts autonegotiation whenever the
		 * advertisement written does not read back, and the management
		 * port's VSC8221 keeps only the selector in its advertisement
		 * register: each restart took its copper link down for the
		 * 2-3 s it takes to come back, long enough for the start to
		 * read the port down.
		 */
		if (!priv->ports[i].phy_started) {
			if (!sparx5_phy_up(phy))
				phy_config(phy);
			priv->ports[i].phy_started = true;
		}
		ret = phy_startup(phy);
		if (ret) {
			printf("Could not initialize PHY %s (port %d)\n",
			       phy->dev->name, i);
			ret_err = ret;
			continue; /* try all phys */
		}

		phy_ok = 1;

		/*
		 * Configure the port before reporting its link, not after. The
		 * other order reads the link out of a port this pass has not
		 * configured yet, so the first start after the switch has lost
		 * its configuration -- a chip reset with the image still
		 * resident, say -- reports every port down and only the next
		 * start tells the truth.
		 */
		configured = priv->ports[i].sfi_configured;
		sparx5_port_init(priv, i);
		if (!configured)
			sparx5_port_host_relock(priv, i);
	}

	if (sparx5_phyless_start(priv))
		phy_ok = 1;

	/*
	 * Every port once all are configured, ports with a PHY and without
	 * alike, in port order as "switch ports" lists them
	 */
	for (i = 0; i < priv->data->num_ports; i++)
		if (priv->ports[i].active)
			sparx5_port_print(priv, i);
	priv->started = true;

	return phy_ok ? 0 : ret_err;
}

static void sparx5_stop(struct udevice *dev)
{
	struct sparx5_private *priv = dev_get_priv(dev);
	int i;

	for (i = 0; i < priv->data->num_ports; i++) {
		struct phy_device *phy = priv->ports[i].phy;

		if (phy)
			phy_shutdown(phy);
	}
}

static int sparx5_send(struct udevice *dev, void *packet, int length)
{
	struct sparx5_private *priv = dev_get_priv(dev);

	return mscc_send(priv->regs[TARGET_QS], sparx5_regs_qs,
			 NULL, 0, packet, length);
}

static int sparx5_recv(struct udevice *dev, int flags, uchar **packetp)
{
	struct sparx5_private *priv = dev_get_priv(dev);
	u32 *rxbuf = (u32 *)net_rx_packets[0];
	int byte_cnt = 0;

	byte_cnt = mscc_recv(priv->regs[TARGET_QS], sparx5_regs_qs, rxbuf,
			     priv->data->ifh_len, false);

	*packetp = net_rx_packets[0];

	if (byte_cnt > 0) {
		if (byte_cnt >= ETH_FCS_LEN)
			byte_cnt -= ETH_FCS_LEN;
		else
			byte_cnt = 0; /* Runt? */
	}

	return byte_cnt;
}

static struct mii_dev *sparx5_get_mdiobus(struct sparx5_private *priv,
					  phys_addr_t base, unsigned long size)
{
	int i = 0;

	for (i = 0; i < priv->data->num_bus; ++i)
		if (priv->miim[i].miim_base == base &&
		    priv->miim[i].miim_size == size)
			return priv->miim[i].bus;

	return NULL;
}

static phy_interface_t sparx5_mac_to_phy_interface(u32 mac_type)
{
	switch (mac_type) {
	case IF_SGMII:
	case IF_SGMII_CISCO:
		return PHY_INTERFACE_MODE_SGMII;
	case IF_QSGMII:
		return PHY_INTERFACE_MODE_QSGMII;
	case IF_SFI:
		/*
		 * Every BaseR rate uses this one interface mode; 5G, 10G and
		 * 25G are told apart by the speed handed to the SerDes.
		 */
		return PHY_INTERFACE_MODE_10GBASER;
	default:
		return PHY_INTERFACE_MODE_NA;
	};
}

#if IS_ENABLED(CONFIG_CMD_SPARX5_DEBUG)
/*
 * Bring-up diagnostics for a high-speed port. The Malibu side has had
 * commands like these since its own bring-up; the Sparx5 side has had none,
 * which is why its state could only be inferred from what the PHY at the far
 * end reported. This reads a port's own view of its transmitter, and can loop
 * the PCS back at the PMA so that view depends on nothing outside the chip.
 */
static struct sparx5_private *sparx5_cmd_priv(void)
{
	struct udevice *dev;

	/* Both iterators return void here, so the device pointer is the test */
	for (uclass_first_device(UCLASS_ETH, &dev); dev;
	     uclass_next_device(&dev))
		if (device_is_compatible(dev, "mscc,vsc7558-switch"))
			return dev_get_priv(dev);
	return NULL;
}

static void sparx5_pcs_show(struct sparx5_private *priv, int port)
{
	u32 pix = sparx5_port_dev_index(port);
	bool is25g = sparx5_port_is_25g(port);
	u32 dev = is25g ? TARGET_DEV25G : TARGET_DEV10G;
	u32 pcs = is25g ? TARGET_PCS25G_BR : TARGET_PCS10G_BR;
	int ena25 = -1;
	bool was_down;
	u32 sticky, cfg, ena;

	sticky = sparx5_baser_tx_monitor(priv, port, &was_down);

	/*
	 * The enable that applies depends on the rate, so report that one.
	 * At 25G the BaseR PCS is deliberately left disabled and the 25G PCS
	 * in the device is used instead -- printing the BaseR bit for a 25G
	 * port shows a correct configuration as ena=0 and reads like a fault.
	 * The loopback control is in the BaseR PCS either way.
	 */
	cfg = spx5_inst_rd(priv, pcs, pix, PCS10G_BR_PCS_CFG(0));
	ena = !!PCS10G_BR_PCS_CFG_PCS_ENA_GET(cfg);
	if (is25g)
		ena25 = !!DEV25G_PCS25G_CFG_PCS25G_ENA_GET(
			spx5_rd(priv, DEV25G_PCS25G_CFG(pix)));

	printf("port %d (%s dev %u): tx_monitor_sticky 0x%08x -> %s%s\n",
	       port, is25g ? "25g" : "10g", pix, sticky,
	       sticky == DEV10G_MAC_TX_MONITOR_STICKY_IDLE_STATE_STICKY ?
	       "IDLE, link up" : "not idle, link down",
	       was_down ? " (had been down since last read)" : "");
	printf("           rx: %u bytes, %u uc, %u bc, %u symbol errors   tx: %u bytes\n",
	       spx5_rd(priv, ASM_RX_IN_BYTES_CNT(port)),
	       spx5_rd(priv, ASM_RX_UC_CNT(port)),
	       spx5_rd(priv, ASM_RX_BC_CNT(port)),
	       spx5_rd(priv, ASM_RX_SYMBOL_ERR_CNT(port)),
	       spx5_rd(priv, ASM_TX_OUT_BYTES_CNT(port)));
	printf("           fwd port_mode 0x%08x  bcast pgid %08x.%08x.%08x  src_cfg %08x.%08x.%08x\n",
	       spx5_rd(priv, QFWD_SWITCH_PORT_MODE(port)),
	       spx5_rd(priv, ANA_AC_PGID_CFG2(PGID_BROADCAST(priv))),
	       spx5_rd(priv, ANA_AC_PGID_CFG1(PGID_BROADCAST(priv))),
	       spx5_rd(priv, ANA_AC_PGID_CFG(PGID_BROADCAST(priv))),
	       spx5_rd(priv, ANA_AC_SRC_CFG2(port)),
	       spx5_rd(priv, ANA_AC_SRC_CFG1(port)),
	       spx5_rd(priv, ANA_AC_SRC_CFG(port)));
	printf("           dev_rst_ctrl 0x%08x  mac_ena 0x%08x  dev25g_modes 0x%08x  dev10g_modes 0x%08x\n",
	       spx5_inst_rd(priv, dev, pix, DEV10G_DEV_RST_CTRL(0)),
	       spx5_inst_rd(priv, dev, pix, DEV10G_MAC_ENA_CFG(0)),
	       spx5_rd(priv, PORT_CONF_DEV25G_MODES),
	       spx5_rd(priv, PORT_CONF_DEV10G_MODES));
	/*
	 * Both PCS enables, because exactly one should be set and which one
	 * depends on the port's rate rather than its number. Printing only the
	 * one a port's position implies hid a 25G PCS enabled over a 10G lane.
	 * dev25g_ena reads -1 on a port with no 25G device to ask.
	 */
	printf("           idle=%d local_err=%d remote_err=%d  baser_ena=%d dev25g_ena=%d  pcs_cfg 0x%08x (pma_lb=%d)\n",
	       !!DEV10G_MAC_TX_MONITOR_STICKY_IDLE_STATE_STICKY_GET(sticky),
	       !!DEV10G_MAC_TX_MONITOR_STICKY_LOCAL_ERR_STATE_STICKY_GET(sticky),
	       !!DEV10G_MAC_TX_MONITOR_STICKY_REMOTE_ERR_STATE_STICKY_GET(sticky),
	       ena, ena25, cfg,
	       !!PCS10G_BR_PCS_CFG_PMA_LOOPBACK_ENA_GET(cfg));

	if (!is25g)
		return;

	/*
	 * The 25G PCS's own view of its receiver, and which code it runs. The
	 * link verdict comes from the PHY, so this is for reading by hand.
	 */
	sticky = spx5_rd(priv, DEV25G_PCS25G_STATUS(pix));
	printf("           pcs25g: block_lock=%d hi_ber=%d align_done=%d  fec74_cfg 0x%08x\n",
	       !!DEV25G_PCS25G_STATUS_BLOCK_LOCK_GET(sticky),
	       !!DEV25G_PCS25G_STATUS_HI_BER_GET(sticky),
	       !!DEV25G_PCS25G_STATUS_ALIGN_DONE_GET(sticky),
	       spx5_rd(priv, DEV25G_PCS25G_FEC74_CFG(pix)));
}

static int do_sparx5_pcs(struct cmd_tbl *cmdtp, int flag, int argc,
			 char *const argv[])
{
	struct sparx5_private *priv = sparx5_cmd_priv();
	int port;

	if (argc < 2 || argc > 3)
		return CMD_RET_USAGE;
	if (!priv) {
		printf("sparx5_pcs: switch not probed\n");
		return CMD_RET_FAILURE;
	}

	port = simple_strtoul(argv[1], NULL, 10);
	if (port < 0 || port >= priv->data->num_ports) {
		printf("sparx5_pcs: port must be 0 to %d\n",
		       priv->data->num_ports - 1);
		return CMD_RET_USAGE;
	}
	if (!sparx5_port_is_25g(port) && !sparx5_port_is_10g(port)) {
		printf("sparx5_pcs: port %d has no high-speed device\n", port);
		return CMD_RET_FAILURE;
	}

	if (argc == 3) {
		bool on = !strcmp(argv[2], "on");
		u32 pix = sparx5_port_dev_index(port);

		if (!on && strcmp(argv[2], "off"))
			return CMD_RET_USAGE;

		if (sparx5_port_is_25g(port))
			spx5_rmw(PCS25G_BR_PCS_CFG_PMA_LOOPBACK_ENA_SET(on),
				 PCS25G_BR_PCS_CFG_PMA_LOOPBACK_ENA,
				 priv, PCS25G_BR_PCS_CFG(pix));
		else
			spx5_rmw(PCS10G_BR_PCS_CFG_PMA_LOOPBACK_ENA_SET(on),
				 PCS10G_BR_PCS_CFG_PMA_LOOPBACK_ENA,
				 priv, PCS10G_BR_PCS_CFG(pix));
		printf("sparx5_pcs: port %d PMA loopback %s\n", port,
		       on ? "on" : "off");
	}

	sparx5_pcs_show(priv, port);

	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(sparx5_pcs, 3, 0, do_sparx5_pcs,
	  "read a Sparx5 high-speed port's transmitter state",
	  "<chip-port> [on|off]\n"
	  "    Reports the port's own TX monitor, which is what the driver\n"
	  "    uses for link: it reads IDLE and nothing else when the link is\n"
	  "    up. The register latches, so it is cleared and re-read.\n"
	  "    [on|off] loops the PCS back at the PMA, making that reading\n"
	  "    depend on nothing outside this chip -- which is how to tell a\n"
	  "    local misconfiguration from a bad far end.");

/*
 * Set a 25G port's host-side FEC without a rebuild. The devicetree property is
 * read once at probe, so changing the code otherwise costs a new image -- and
 * the order in which the two ends of the internal link are configured is itself
 * something worth experimenting with, since each end resets its receiver.
 *
 * Applies the same sequence sparx5_port_baser_init() uses, so what this
 * configures is what a port configured from the devicetree gets.
 */
static int do_sparx5_fec(struct cmd_tbl *cmdtp, int flag, int argc,
			 char *const argv[])
{
	struct sparx5_private *priv = sparx5_cmd_priv();
	u32 code;
	int port;

	if (argc != 3)
		return CMD_RET_USAGE;
	if (!priv) {
		printf("sparx5_fec: switch not probed\n");
		return CMD_RET_FAILURE;
	}

	port = simple_strtoul(argv[1], NULL, 10);
	if (port < 0 || port >= priv->data->num_ports) {
		printf("sparx5_fec: port must be 0..%d\n",
		       priv->data->num_ports - 1);
		return CMD_RET_FAILURE;
	}
	if (!sparx5_port_is_25g(port) && !sparx5_port_is_10g(port)) {
		printf("sparx5_fec: port %d is not a BaseR port\n", port);
		return CMD_RET_FAILURE;
	}

	if (!strcmp(argv[2], "none")) {
		code = SPX5_FEC_NONE;
	} else if (!strcmp(argv[2], "kr")) {
		code = SPX5_FEC_KR;
	} else {
		printf("sparx5_fec: code must be \"none\" or \"kr\"\n");
		return CMD_RET_USAGE;
	}

	/* A negotiated link's FEC is the negotiation's, at both ends */
	if (priv->ports[port].host_an_done &&
	    !priv->ports[port].host_an_fallback) {
		printf("sparx5_fec: port %d's host link is negotiated; sparx5_aneg %d off first\n",
		       port, port);
		return CMD_RET_FAILURE;
	}

	sparx5_port_fec_set(priv, port, code);
	priv->ports[port].host_fec = code;

	printf("sparx5_fec: port %d %sset to %s\n", port,
	       priv->ports[port].phy ? "host side " : "",
	       code == SPX5_FEC_KR ? "clause 74 KR-FEC" : "no FEC");

	return CMD_RET_SUCCESS;
}

/* Where the LAN8044's commands are built, the one that shows the PHY's side */
#if IS_ENABLED(CONFIG_CMD_MALIBU_PROBE)
#define SPX5_HELP_MALIBU_STATUS \
	"    For a LAN8044 port, malibu_status reports the PHY's.\n"
#else
#define SPX5_HELP_MALIBU_STATUS ""
#endif

U_BOOT_CMD(sparx5_fec, 3, 0, do_sparx5_fec,
	   "set a BaseR port's FEC, a LAN8044 port's host side",
	   "<chip-port> <none|kr>\n"
	   "    kr is clause 74, at 10G or 25G.\n"
	   "    For a port with a LAN8044, this is its host side, the internal\n"
	   "    link to the PHY, and both of its ends must run the same code --\n"
	   "    so this is only half of the configuration, the PHY's own host\n"
	   "    side being the other half. For a port without a PHY, an SFP\n"
	   "    cage on the SerDes, it is the line's FEC, which the link\n"
	   "    partner must run too.\n"
	   "    Read the result with sparx5_pcs, which reports the switch's\n"
	   "    codeword alignment.\n"
	   SPX5_HELP_MALIBU_STATUS
	   "    The setting also sticks for the next port init, so an eth\n"
	   "    start does not undo it; sparx5_rate replaces it with the new\n"
	   "    rate's default.\n");
#endif /* CONFIG_CMD_SPARX5_DEBUG */

/*
 * The settings a port runs at its current rate. At the devicetree's own rate
 * they are the devicetree's; at any other rate they are what the probe would
 * have chosen had the devicetree given that rate, since a devicetree value
 * chosen for one rate need not be valid at another (RS-FEC is 25G only, for
 * one). -1 for the line side means the module's media or the rate's default,
 * chosen when the PHY is configured, from the module's ID EEPROM.
 */
static void sparx5_port_rate_defaults(struct sparx5_phy_port *p)
{
	if (p->bandwidth == p->dt_bandwidth) {
		p->host_fec = p->dt_host_fec;
		p->line_media = p->dt_line_media;
		p->line_fec = p->dt_line_fec;
		return;
	}

	p->host_fec = p->bandwidth == SPEED_25000 ? SPX5_FEC_KR : SPX5_FEC_NONE;
	p->line_media = -1;
	p->line_fec = -1;
}

static void sparx5_port_rate_reset(struct sparx5_private *priv, int port,
				   u32 speed)
{
	struct sparx5_phy_port *p = &priv->ports[port];

	sparx5_port_sfi_stop(priv, port);
	if (sparx5_port_kr(priv, port))
		sparx5_kr_disable(sparx5_port_kr(priv, port));
	p->bandwidth = speed;
	sparx5_port_rate_defaults(p);
	p->sfi_configured = false;
	p->phy_configured = false;
	/* Negotiated again, at the new rate */
	p->host_an_done = false;
	p->host_an_fallback = false;
	p->line_an_done = false;
	p->line_an_fallback = false;
	/* A rate chosen here is not then changed for the module */
	p->sfp_rate_done = true;
}

/* "56", "56-59" or "56,58,60-63", as the malibu_* commands take them */
int sparx5_parse_ports(const char *arg, int num_ports, u64 *mask)
{
	const char *s = arg;
	u64 set = 0;

	while (*s) {
		unsigned long first, last;
		char *end;

		first = simple_strtoul(s, &end, 10);
		if (end == s || first >= num_ports)
			return -EINVAL;
		last = first;
		s = end;
		if (*s == '-') {
			s++;
			last = simple_strtoul(s, &end, 10);
			if (end == s || last >= num_ports || last < first)
				return -EINVAL;
			s = end;
		}
		while (first <= last)
			set |= BIT_ULL(first++);
		if (*s == ',')
			s++;
		else if (*s)
			return -EINVAL;
	}
	if (!set)
		return -EINVAL;

	*mask = set;
	return 0;
}

#if IS_ENABLED(CONFIG_CMD_SPARX5_DEBUG)
/*
 * Change SFI ports' rates, and the LAN8044 channels' of those with one, now
 * rather than at the next network start. The calendar slot follows the rate, so it
 * is rebuilt; each port's devices are stopped first so that the one the new
 * rate does not use is left down; and the once-per-boot setup of both ends is
 * marked undone and run again.
 *
 * Every PHY is configured before any switch port is brought up, with one
 * shared link wait, so each host link comes up once against a PHY already
 * running at its new rate. The ports listed need not be a whole LAN8044
 * package: its channels may run different rates, though each channel's
 * host and line sides always run the same one.
 */
static int sparx5_ports_set_rate(struct sparx5_private *priv, u64 ports,
				 u32 speed)
{
	int port, ret = 0;
	u64 aneg;

	if (speed != SPEED_1000 && speed != SPEED_10000 &&
	    speed != SPEED_25000) {
		printf("sparx5_rate: rate must be 1000, 10000 or 25000\n");
		return -EINVAL;
	}

	for (port = 0; port < priv->data->num_ports; port++) {
		struct sparx5_phy_port *p = &priv->ports[port];

		if (!(ports & BIT_ULL(port)))
			continue;
		if (!p->active || p->mac_type != IF_SFI) {
			printf("Port %d: not a BaseR port\n", port);
			return -EINVAL;
		}
		if (p->phy && !sparx5_port_phy_is_lan8044(priv, port)) {
			printf("Port %d: PHY is not a LAN8044\n", port);
			return -EINVAL;
		}
		if (speed == SPEED_25000 && !sparx5_port_is_25g(port)) {
			printf("Port %d: not a 25G port\n", port);
			return -EINVAL;
		}
	}

	for (port = 0; port < priv->data->num_ports; port++)
		if (ports & BIT_ULL(port))
			sparx5_port_rate_reset(priv, port, speed);
	sparx5_cal_update(priv);

	/*
	 * A package whose MCU this starts is reset by it, so its other ports
	 * are configured again too, at the rate they already run.
	 */
	aneg = sparx5_host_aneg_prepare(priv, ports);

	for (port = 0; port < priv->data->num_ports; port++)
		if (((ports | aneg) & BIT_ULL(port)) &&
		    priv->ports[port].phy &&
		    !sparx5_port_phy_setup(priv, port) &&
		    (ports & BIT_ULL(port)))
			ret = -EIO;
	mdelay(SPX5_PHY_LINK_WAIT_MS);

	for (port = 0; port < priv->data->num_ports; port++) {
		struct sparx5_phy_port *p = &priv->ports[port];

		/* A port without a PHY has none to wait for */
		if (!((ports | aneg) & BIT_ULL(port)) ||
		    (p->phy && !p->phy_configured))
			continue;
		sparx5_port_init(priv, port);
		if (!p->sfi_configured) {
			ret = -EIO;
			continue;
		}
		if (!(aneg & BIT_ULL(port)) ||
		    !sparx5_host_aneg_wanted(priv, port))
			sparx5_port_host_relock(priv, port);
	}

	sparx5_host_aneg_start(priv, aneg);
	sparx5_line_aneg_start(priv, ports | aneg, true);

	for (port = 0; port < priv->data->num_ports; port++)
		if (((ports | aneg) & BIT_ULL(port)) &&
		    priv->ports[port].phy &&
		    priv->ports[port].sfi_configured)
			phy_startup(priv->ports[port].phy);

	return ret;
}

static int do_sparx5_rate(struct cmd_tbl *cmdtp, int flag, int argc,
			  char *const argv[])
{
	struct sparx5_private *priv = sparx5_cmd_priv();
	u64 ports;
	u32 speed;
	int port, ret;

	if (argc != 3)
		return CMD_RET_USAGE;
	if (!priv) {
		printf("sparx5_rate: switch not probed\n");
		return CMD_RET_FAILURE;
	}
	if (sparx5_parse_ports(argv[1], priv->data->num_ports, &ports)) {
		printf("sparx5_rate: ports must be in 0..%d\n",
		       priv->data->num_ports - 1);
		return CMD_RET_USAGE;
	}
	speed = simple_strtoul(argv[2], NULL, 10);

	ret = sparx5_ports_set_rate(priv, ports, speed);
	if (ret == -EINVAL)
		return CMD_RET_FAILURE;

	for (port = 0; port < priv->data->num_ports; port++)
		if (ports & BIT_ULL(port))
			printf("Port %d: %u Mb/s, %sFEC %s, %s\n", port, speed,
			       priv->ports[port].phy ? "host " : "",
			       priv->ports[port].host_fec == SPX5_FEC_KR ?
			       "clause 74" : "none",
			       sparx5_port_has_link(priv, port, NULL) ?
			       "Up" : "Down");

	return ret ? CMD_RET_FAILURE : CMD_RET_SUCCESS;
}

U_BOOT_CMD(sparx5_rate, 3, 0, do_sparx5_rate,
	   "change BaseR ports' rate, and a LAN8044 port's PHY with it",
	   "<chip-ports> <1000|10000|25000>\n"
	   "    <chip-ports> is one port, a range or a list: 56, 56-59,\n"
	   "    56,58,60-63. Reconfigures the ports now: the Sparx5 device and\n"
	   "    PCS (DEV2G5 at 1G, the 10G/25G device above), SerDes, calendar\n"
	   "    slot and FEC, and for a port with a LAN8044 both sides of its\n"
	   "    PHY channel. Every PHY in the list is configured before any\n"
	   "    switch port, with one shared link wait, so change all the\n"
	   "    ports of a LAN8044 package together.\n"
	   "    The settings take the new rate's defaults, as the probe would\n"
	   "    have given them. The FEC is clause 74 at 25G and none below:\n"
	   "    a LAN8044 port's host side's, whose line takes RS-FEC at 25G\n"
	   "    and the module's media for the new rate; a port without a\n"
	   "    PHY, an SFP cage on the SerDes, runs it on its line. Back at\n"
	   "    the devicetree's rate, its settings return. The link partner\n"
	   "    must be set to the same rate. Lasts until reboot, which\n"
	   "    restores the devicetree's rate.\n");
#endif /* CONFIG_CMD_SPARX5_DEBUG */

/* Bounded wait for both ends of a host link to finish negotiating */
#define SPX5_HOST_AN_TIMEOUT_MS		2000
/* The same with clause-72 training, which can run its full 500 ms max-wait */
#define SPX5_HOST_AN_TRAIN_TIMEOUT_MS	3000
/* The PHY's host-side status is four MDIO reads; the switch side is MMIO */
#define SPX5_HOST_AN_PHY_POLL_MS	20

static void __iomem *sparx5_port_kr(struct sparx5_private *priv, int port)
{
	if (priv->data->target != SPARX5_TARGET || !sparx5_port_is_25g(port))
		return NULL;
	return sparx5_serdes_kr_base(priv->serdes, sparx5_port_dev_index(port));
}

/*
 * The four switch ports whose PHYs are the channels of @port's LAN8044
 * package, or 0 if the package is not entirely on switch ports.
 */
static u64 sparx5_m25_package_ports(struct sparx5_private *priv, int port)
{
	struct sparx5_phy_port *p = &priv->ports[port];
	u64 found = 0;
	int q, n = 0;

	for (q = 0; q < priv->data->num_ports; q++) {
		struct sparx5_phy_port *o = &priv->ports[q];

		if (o->active && o->phy && o->bus == p->bus &&
		    o->phy_addr >> 2 == p->phy_addr >> 2 &&
		    sparx5_port_phy_is_lan8044(priv, q)) {
			found |= BIT_ULL(q);
			n++;
		}
	}
	return n == 4 ? found : 0;
}

/*
 * Start the MCU of the package behind @pkg_ports, using the PHY devices the
 * switch already holds. Connecting them again would reconnect each PHY away
 * from the switch.
 */
static int sparx5_m25_package_boot(struct sparx5_private *priv, u64 pkg_ports)
{
	struct phy_device *package[4];
	int q;

	for (q = 0; q < priv->data->num_ports; q++)
		if (pkg_ports & BIT_ULL(q))
			package[priv->ports[q].phy_addr & 3] = priv->ports[q].phy;

	return malibu25_mcu_dfu_boot(package);
}

/*
 * Move the switch end of a host link to @speed for negotiation: the serdes
 * rate, which PCS runs and the FEC, all on the port's own 25G device. The
 * MAC, the device resets and the queue stay as they are -- a full port
 * bring-up here takes long enough for the negotiation to restart. The
 * calendar slot and the PHY's line side stay at the port's own rate, which
 * is what the link runs once negotiation is done.
 */
static int sparx5_host_an_rate(struct sparx5_private *priv, int port,
			       u32 speed, u32 fec, bool train)
{
	struct sparx5_phy_port *p = &priv->ports[port];
	u32 pix = sparx5_port_dev_index(port);
	u32 rate = p->bandwidth;
	bool to25 = speed == SPEED_25000;

	/*
	 * The lane is in BaseR mode already, and a speed change alone
	 * reconfigures it: setting the mode as well would run the whole
	 * 25G setup a second time. Training at 25G runs the lane in its
	 * 64-bit mode, so a 25G request with training on configures it
	 * there; WT_DONE takes it back to 40-bit.
	 */
	if (to25 && train && sparx5_serdes_kr64(p->serdes_phy, true))
		return -EIO;
	if (sparx5_serdes_set_speed(p->serdes_phy, speed))
		return -EIO;
	if (!to25 && sparx5_serdes_kr64(p->serdes_phy, false))
		return -EIO;

	/* One PCS, as sparx5_port_baser_init() leaves it */
	spx5_rmw(DEV25G_PCS25G_CFG_PCS25G_ENA_SET(to25),
		 DEV25G_PCS25G_CFG_PCS25G_ENA, priv, DEV25G_PCS25G_CFG(pix));
	spx5_inst_rmw(PCS10G_BR_PCS_CFG_PCS_ENA_SET(!to25),
		      PCS10G_BR_PCS_CFG_PCS_ENA,
		      priv, TARGET_PCS25G_BR, pix, PCS10G_BR_PCS_CFG(0));

	/* sparx5_port_fec_set() picks the FEC block from the port's rate */
	p->bandwidth = speed;
	sparx5_port_fec_set(priv, port, fec);
	p->bandwidth = rate;

	return 0;
}

/*
 * End 25G training: the lane leaves its 64-bit mode for 40-bit with the 25G
 * PCS off and training protocol ended in between, as the reference does.
 */
static void sparx5_host_an_40b(struct sparx5_private *priv, int port,
			       struct sparx5_kr *kr)
{
	struct sparx5_phy_port *p = &priv->ports[port];
	u32 pix = sparx5_port_dev_index(port);

	spx5_rmw(DEV25G_PCS25G_CFG_PCS25G_ENA_SET(0),
		 DEV25G_PCS25G_CFG_PCS25G_ENA, priv, DEV25G_PCS25G_CFG(pix));
	sparx5_kr_train_stop(kr);
	sparx5_serdes_kr64(p->serdes_phy, false);
	spx5_rmw(DEV25G_PCS25G_CFG_PCS25G_ENA_SET(1),
		 DEV25G_PCS25G_CFG_PCS25G_ENA, priv, DEV25G_PCS25G_CFG(pix));
}

/* The PHY's host-side advertisement for the port's rate and requested FEC */
static void sparx5_host_an_adv(struct sparx5_phy_port *p,
			       struct malibu25_kr_adv *adv)
{
	memset(adv, 0, sizeof(*adv));
	if (p->bandwidth == SPEED_25000) {
		adv->speed_25g = true;
		adv->speed_25g_kr_s = true;
		adv->fec_25g_r = p->host_fec == SPX5_FEC_KR;
		/*
		 * The 10G clause-74 bits as well. They are what puts the
		 * base page's FEC ability and request bits (F0, F1) on the
		 * wire: from the 25G request alone the firmware sends F3
		 * only, and does not start negotiating.
		 */
		adv->fec_10g = p->host_fec == SPX5_FEC_KR;
	} else {
		adv->speed_10g = true;
		adv->fec_10g = p->host_fec == SPX5_FEC_KR;
	}
	adv->bypass_training = !p->host_train;
}

/*
 * Negotiate one port's host link, both ends armed together and polled until
 * both report done or SPX5_HOST_AN_TIMEOUT_MS passes. Returns 0 once the link
 * runs negotiated; on failure the port is left for the caller to put back.
 *
 * Ports go one at a time: each rate request moves this port's serdes, which
 * takes long enough that ports handled in the same loop miss their window.
 */
static int sparx5_host_aneg_port(struct sparx5_private *priv, int port,
				 struct sparx5_kr *kr, bool quiet)
{
	struct sparx5_phy_port *p = &priv->ports[port];
	struct sparx5_kr_conf conf = {
		.speed = p->bandwidth,
		.train = p->host_train,
	};
	enum sparx5_kr_result res = SPARX5_KR_RUNNING;
	ulong timeout = conf.train ? SPX5_HOST_AN_TRAIN_TIMEOUT_MS :
				     SPX5_HOST_AN_TIMEOUT_MS;
	struct sparx5_kr_taps taps0 = { 0 };
	struct malibu25_kr_adv adv;
	bool phy_done = false;
	ulong start, last_phy = 0;
	u32 dly, adv_tap, ampl;
	int ret;

	/* Both ends ask for the port's own host FEC */
	conf.fec_r = p->host_fec == SPX5_FEC_KR;

	/* Training steps the lane's transmit taps from where they stand */
	if (conf.train) {
		if (sparx5_serdes_kr_tap_get(p->serdes_phy, &dly, &adv_tap,
					     &ampl)) {
			printf("Port %d: no transmit taps to train\n", port);
			return -EINVAL;
		}
		taps0.amp = ampl;
		taps0.dly = dly;
		taps0.adv = adv_tap;
	}

	sparx5_kr_arm(kr, sparx5_port_kr(priv, port), &conf, &taps0);
	sparx5_host_an_adv(p, &adv);
	ret = malibu25_mcu_kr_aneg_start(p->phy, p->phy_addr & 3,
					 MALIBU25_KR_HOST, &adv, true);
	if (ret) {
		printf("Port %d: PHY host negotiation did not start (%d)\n",
		       port, ret);
		return ret;
	}

	start = get_timer(0);
	while (res == SPARX5_KR_RUNNING || !phy_done) {
		struct malibu25_kr_status st;
		u32 rate_req, speed, fec;

		if (get_timer(start) >= timeout || ctrlc())
			break;

		if (res == SPARX5_KR_RUNNING) {
			res = sparx5_kr_poll(kr, &rate_req);
			/* A coefficient request moved the transmit taps */
			if (kr->taps_changed) {
				kr->taps_changed = false;
				sparx5_serdes_kr_tap_set(p->serdes_phy,
							 kr->taps.dly,
							 kr->taps.adv,
							 kr->taps.amp);
			}
			/*
			 * Trained at 25G: back to the 40-bit mode, with the
			 * PCS off so that the partner sees the link down
			 * through AN_GOOD_CHECK and waits for it
			 */
			if (kr->to_40b) {
				kr->to_40b = false;
				sparx5_host_an_40b(priv, port, kr);
			}
			/*
			 * The FEC each rate request resolved, not a change
			 * against what was asked: the page exchange at 10G
			 * resolves none, and the request at the port's own
			 * rate then resolves what both ends asked for.
			 */
			if (rate_req)
				p->host_fec = kr->r_fec ? SPX5_FEC_KR :
							  SPX5_FEC_NONE;
			/*
			 * The block exchanges pages at 10G and then asks for
			 * the resolved rate. Each request moves the switch end
			 * of the link there, PCS and serdes only.
			 */
			speed = sparx5_kr_rate_speed(rate_req);
			/* The FEC only once at the port's own rate */
			fec = speed == p->bandwidth ? p->host_fec :
						      SPX5_FEC_NONE;
			if (speed && speed != SPEED_10000 &&
			    speed != p->bandwidth)
				res = SPARX5_KR_FAIL_RATE;
			else if (speed &&
				 sparx5_host_an_rate(priv, port, speed, fec,
						     conf.train))
				res = SPARX5_KR_FAIL_RATE;
			else if (speed)
				sparx5_kr_rate_done(kr);
			if (res != SPARX5_KR_RUNNING && res != SPARX5_KR_OK)
				break;
		}

		if (!phy_done && get_timer(last_phy) >= SPX5_HOST_AN_PHY_POLL_MS) {
			last_phy = get_timer(0);
			phy_done = !malibu25_mcu_kr_status(p->phy, false, &st) &&
				   st.an_complete;
		}
		udelay(100);
	}

	if (res == SPARX5_KR_OK && phy_done &&
	    sparx5_kr_rate_speed(kr->rate) == p->bandwidth &&
	    (!conf.train || kr->trained)) {
		p->host_trained = conf.train;
		if (!quiet && conf.train)
			printf("Port %d: host link negotiated and trained, %s, fec %s, %d updates, taps %d/%d/%d, %lu ms\n",
			       port, p->bandwidth == SPEED_25000 ? "25G" : "10G",
			       kr->r_fec ? "kr" : "none", kr->coef_updates,
			       kr->taps.adv, kr->taps.amp, kr->taps.dly,
			       get_timer(start));
		else if (!quiet)
			printf("Port %d: host link negotiated, %s, fec %s, %lu ms\n",
			       port, p->bandwidth == SPEED_25000 ? "25G" : "10G",
			       kr->r_fec ? "kr" : "none", get_timer(start));
		return 0;
	}

	/*
	 * A training that did not complete leaves the taps where it started,
	 * and the lane out of the 64-bit mode it may have trained in
	 */
	if (conf.train) {
		sparx5_serdes_kr64(p->serdes_phy, false);
		sparx5_serdes_kr_tap_set(p->serdes_phy, taps0.dly, taps0.adv,
					 taps0.amp);
	}
	p->host_trained = false;

	printf("Port %d: host link not negotiated (%s%s), back to fixed\n",
	       port, sparx5_kr_result_name(res),
	       phy_done ? "" : ", PHY side incomplete");
	if (!quiet)
		sparx5_kr_show_log(kr);
	return -EIO;
}

/*
 * Whether a port's host link can be negotiated: a 10G or 25G BaseR port of a
 * Sparx5 with its KR block mapped, to a LAN8044 whose MCU this build can
 * start. 1G stays forced: the host link is a fixed board trace, so a
 * negotiation there would settle nothing a forced link does not. The build
 * check comes first so that, without the MCU support, the calls into it are
 * compiled out -- lan969x builds this file and has no LAN8044 driver.
 */
static bool sparx5_host_aneg_eligible(struct sparx5_private *priv, int port)
{
	struct sparx5_phy_port *p = &priv->ports[port];

	return IS_ENABLED(CONFIG_PHY_MICROCHIP_LAN80XX_MCU_DFU) &&
	       p->active && p->mac_type == IF_SFI &&
	       (p->bandwidth == SPEED_10000 || p->bandwidth == SPEED_25000) &&
	       sparx5_port_phy_is_lan8044(priv, port) &&
	       sparx5_port_kr(priv, port);
}

/*
 * Start the MCU of every package behind @*ports or @*lines whose MCU is not
 * running yet: @*ports want their host link negotiated, @*lines only their
 * line. Starting it resets the whole package, so both ends of every port of a
 * started package are stopped and marked unconfigured, for the bring-up that
 * follows to configure them again, and the port is added to @*ports, the set
 * that bring-up runs over; whether a host link in it negotiates is decided
 * there, port by port. A package whose MCU cannot be started keeps its host
 * links forced: its ports are settled as fallbacks and taken out of @*ports,
 * and its lines stay fixed.
 */
static void sparx5_host_aneg_boot(struct sparx5_private *priv, u64 *ports,
				  u64 *lines)
{
	u32 tried = 0;
	int port, q;

	for (port = 0; port < priv->data->num_ports; port++) {
		struct sparx5_phy_port *p = &priv->ports[port];
		int pkg = p->phy_addr >> 2;
		u64 pkg_ports;
		int ret;

		if (!((*ports | *lines) & BIT_ULL(port)) || (tried & BIT(pkg)) ||
		    malibu25_mcu_running(p->phy))
			continue;
		tried |= BIT(pkg);
		pkg_ports = sparx5_m25_package_ports(priv, port);
		printf("Port %d: starting the PHY's MCU\n", port);
		ret = pkg_ports ? sparx5_m25_package_boot(priv, pkg_ports) :
				  -ENODEV;
		if (ret) {
			printf("Port %d: PHY MCU not started (%d), its package's host links stay fixed\n",
			       port, ret);
			for (q = 0; q < priv->data->num_ports; q++) {
				struct sparx5_phy_port *o = &priv->ports[q];

				if (!((*ports | *lines) & BIT_ULL(q)) ||
				    o->bus != p->bus || o->phy_addr >> 2 != pkg)
					continue;
				if (*ports & BIT_ULL(q)) {
					o->host_an_done = true;
					o->host_an_fallback = true;
				}
				*ports &= ~BIT_ULL(q);
				*lines &= ~BIT_ULL(q);
			}
			continue;
		}
		/* Both ends, so the bring-up that follows does both again */
		for (q = 0; q < priv->data->num_ports; q++) {
			if (!(pkg_ports & BIT_ULL(q)))
				continue;
			sparx5_port_sfi_stop(priv, q);
			priv->ports[q].sfi_configured = false;
			priv->ports[q].phy_configured = false;
		}
		*ports |= pkg_ports;
	}
}

/*
 * Negotiate one port whose two ends both run their fixed configuration; on
 * failure, put it back to forced at the rate's settings. Either way its host
 * link is settled for this boot.
 */
static bool sparx5_host_aneg_negotiate(struct sparx5_private *priv, int port,
				       bool quiet)
{
	struct sparx5_phy_port *p = &priv->ports[port];
	struct sparx5_kr kr;
	bool ok;

	ok = !sparx5_host_aneg_port(priv, port, &kr, quiet);
	if (!ok) {
		sparx5_kr_disable(sparx5_port_kr(priv, port));
		sparx5_port_rate_defaults(p);
		sparx5_port_sfi_stop(priv, port);
		p->sfi_configured = false;
		p->phy_configured = false;
		sparx5_port_phy_setup(priv, port);
		sparx5_port_init(priv, port);
		sparx5_port_host_relock(priv, port);
	}
	p->host_an_done = true;
	p->host_an_fallback = !ok;
	return ok;
}

/* Whether a port negotiates when it is not asked for by name */
static bool sparx5_host_aneg_wanted(struct sparx5_private *priv, int port)
{
	return priv->ports[port].host_aneg &&
	       sparx5_host_aneg_eligible(priv, port);
}

/*
 * Before the PHYs of @within get their fixed configuration: start the MCU of
 * every package that has a link among them still to negotiate, host or line.
 * It goes first because starting it resets the package, so the configuration
 * that follows, with its one shared link wait, is what both ends run when
 * they are armed. A line counts before its cage has been read: whether it
 * holds a DAC is only known from the PHY setup that follows, which is too
 * late to start the MCU. Returns the ports whose host link to negotiate once
 * that is done, with every port of a started package, which needs its
 * configuration again whether or not its host link negotiates.
 */
static u64 sparx5_host_aneg_prepare(struct sparx5_private *priv, u64 within)
{
	u64 ports = 0, lines = 0;
	int port;

	if (!IS_ENABLED(CONFIG_PHY_MICROCHIP_LAN80XX_MCU_DFU))
		return 0;

	for (port = 0; port < priv->data->num_ports; port++) {
		struct sparx5_phy_port *p = &priv->ports[port];

		if (!(within & BIT_ULL(port)))
			continue;
		if (!p->host_an_done && sparx5_host_aneg_wanted(priv, port))
			ports |= BIT_ULL(port);
		else if (!p->line_an_done && p->line_aneg &&
			 sparx5_host_aneg_eligible(priv, port))
			lines |= BIT_ULL(port);
	}
	if (ports | lines)
		sparx5_host_aneg_boot(priv, &ports, &lines);
	return ports;
}

/*
 * Network start, once the PHYs run their fixed configuration: bring up the
 * switch end of each port of @ports at its rate and negotiate it, one port at
 * a time. The ports a package's MCU start brought in are negotiated only if
 * they would have been on their own.
 */
static void sparx5_host_aneg_start(struct sparx5_private *priv, u64 ports)
{
	int port, an = 0, fixed = 0;
	ulong start;

	if (!IS_ENABLED(CONFIG_PHY_MICROCHIP_LAN80XX_MCU_DFU) || !ports)
		return;

	start = get_timer(0);
	for (port = 0; port < priv->data->num_ports; port++) {
		if (!(ports & BIT_ULL(port)) ||
		    !sparx5_host_aneg_wanted(priv, port))
			continue;
		sparx5_port_init(priv, port);
		if (sparx5_host_aneg_negotiate(priv, port, true))
			an++;
		else
			fixed++;
	}
	if (an || fixed)
		printf("Host links: %d negotiated, %d fixed, %lu ms\n", an, fixed,
		       get_timer(start));
}

/*
 * The LAN8044's line side negotiates, towards the cage, where the host link
 * can and a DAC is in the cage: clause 73 is defined for backplane and
 * copper cable, and an optical module has no negotiation to run.
 */
static bool sparx5_line_aneg_eligible(struct sparx5_private *priv, int port)
{
	struct sparx5_phy_port *p = &priv->ports[port];

	return sparx5_host_aneg_eligible(priv, port) && p->line_dac;
}

/*
 * How long a line negotiation is given. Against a negotiating partner it
 * completes in well under 2 s, training included. Against a partner that does
 * not negotiate, the LAN8044 firmware's clause 73 parallel detection can
 * complete it instead, without a page from the partner and without FEC, so
 * only against a partner running no FEC; against any other it does not
 * complete. The driver does not depend on parallel detection: a line that has
 * not completed by then is configured at the port's own rate again
 * (sparx5_line_aneg_settle()).
 */
#define SPX5_LINE_AN_TIMEOUT_MS		3000
/* How long a negotiated line is given to come up before the port line */
#define SPX5_LINE_AN_UP_MS		3000

/* Ask one port's PHY to negotiate its line side, at the port's own rate only */
static int sparx5_line_aneg_arm(struct sparx5_phy_port *p)
{
	struct malibu25_kr_adv adv = { 0 };

	/* With the FEC 25GBASE-CR requires */
	if (p->bandwidth == SPEED_25000) {
		adv.speed_25g = true;
		adv.speed_25g_kr_s = true;
		adv.fec_25g_rs = true;
	} else {
		adv.speed_10g = true;
	}

	return malibu25_mcu_kr_aneg_start(p->phy, p->phy_addr & 3,
					  MALIBU25_KR_LINE, &adv, true);
}

/*
 * Settle one port's line once its negotiation completed or ran out of time.
 * A line that did not negotiate at the port's rate is put back to forced, the
 * host side left alone: a partner forced to 25G is linked that way, as it
 * cannot negotiate. A negotiation that completed without a page from the
 * partner (@par_det) was completed by parallel detection, and is kept but
 * reported as such. Either way the line is settled for this boot.
 */
static bool sparx5_line_aneg_settle(struct sparx5_private *priv, int port,
				    const struct malibu25_kr_status *st,
				    const char *why, bool par_det, ulong ms,
				    bool quiet)
{
	struct sparx5_phy_port *p = &priv->ports[port];
	int ret;

	if (!why && st->speed != p->bandwidth)
		why = "resolved another rate";
	p->line_an_done = true;
	p->line_an_fallback = !!why;
	if (!why) {
		if (!quiet)
			printf("Port %d: line %s, %s, fec %s, %lu ms\n", port,
			       par_det ? "linked by parallel detection" :
					 "negotiated",
			       p->bandwidth == SPEED_25000 ? "25G" : "10G",
			       st->rs_fec ? "rs" : st->r_fec ? "cl74" : "none",
			       ms);
		return true;
	}

	ret = malibu25_config_line(p->phy, p->bandwidth, p->phy_line_media,
				   sparx5_port_line_fec(p));
	printf("Port %d: line not negotiated (%s), back to fixed%s\n", port,
	       why, ret ? ", line configuration failed" : "");
	return false;
}

/* Whether a port's line negotiates when it is not asked for by name */
static bool sparx5_line_aneg_wanted(struct sparx5_private *priv, int port)
{
	return priv->ports[port].line_aneg &&
	       sparx5_line_aneg_eligible(priv, port);
}

/*
 * What a line negotiation went through, as the poll saw it: one entry each
 * time the line's negotiation and training state changed. Printed when the
 * line does not negotiate, with the cause worked out from it.
 */
#define SPX5_LINE_AN_LOG_LEN		16

struct sparx5_line_an_log {
	int len;
	bool page, started, trained, failed;	/* seen during the attempt */
	struct {
		u16 ms;
		u8 bits;
	} ev[SPX5_LINE_AN_LOG_LEN];
};

enum {
	SPX5_LINE_EV_PAGE	= BIT(0),	/* partner's base page received */
	SPX5_LINE_EV_TRAIN	= BIT(1),	/* training in progress */
	SPX5_LINE_EV_FRLOCK	= BIT(2),	/* training frame lock */
	SPX5_LINE_EV_RCVR_RDY	= BIT(3),	/* our receiver trained */
	SPX5_LINE_EV_FAILED	= BIT(4),	/* training failed */
	SPX5_LINE_EV_COMPLETE	= BIT(5),	/* negotiation complete */
	SPX5_LINE_EV_KR_ACTIVE	= BIT(6),	/* frames on the wire */
};

static u8 sparx5_line_an_bits(const struct malibu25_kr_status *st)
{
	return (st->page_received ? SPX5_LINE_EV_PAGE : 0) |
	       (st->train_in_progress ? SPX5_LINE_EV_TRAIN : 0) |
	       (st->frame_lock ? SPX5_LINE_EV_FRLOCK : 0) |
	       (st->rcvr_ready ? SPX5_LINE_EV_RCVR_RDY : 0) |
	       (st->train_failed ? SPX5_LINE_EV_FAILED : 0) |
	       (st->an_complete ? SPX5_LINE_EV_COMPLETE : 0) |
	       (st->kr_active ? SPX5_LINE_EV_KR_ACTIVE : 0);
}

static void sparx5_line_an_note(struct sparx5_line_an_log *log,
				const struct malibu25_kr_status *st, ulong ms)
{
	u8 bits = sparx5_line_an_bits(st);

	log->page |= st->page_received;
	log->started |= st->page_received || st->train_in_progress ||
			st->frame_lock;
	log->trained |= st->rcvr_ready;
	/*
	 * The PHY's training-failed bit stays set from an earlier attempt:
	 * it counts only once this attempt has got as far as training
	 */
	log->failed |= st->train_failed && log->started;
	if (log->len && log->ev[log->len - 1].bits == bits)
		return;
	if (log->len < SPX5_LINE_AN_LOG_LEN) {
		log->ev[log->len].ms = ms;
		log->ev[log->len].bits = bits;
		log->len++;
	}
}

/* Why a line did not negotiate, from what its attempt went through */
static const char *sparx5_line_an_cause(const struct sparx5_line_an_log *log)
{
	if (log->failed)
		return log->trained ? "training failed after our receiver trained" :
				      "training failed";
	if (log->page)
		return "partner answered, training did not finish";
	return "partner not negotiating";
}

static void sparx5_line_an_show(int port, const struct sparx5_line_an_log *log)
{
	static const char * const names[] = {
		"page", "train", "frlock", "rcvr_rdy", "FAILED", "complete",
		"kr_actv",
	};
	int i, b;

	for (i = 0; i < log->len; i++) {
		printf("Port %d:   %5u ms ", port, log->ev[i].ms);
		if (!log->ev[i].bits)
			printf(" -");
		for (b = 0; b < ARRAY_SIZE(names); b++)
			if (log->ev[i].bits & BIT(b))
				printf(" %s", names[b]);
		printf("\n");
	}
	if (log->len == SPX5_LINE_AN_LOG_LEN)
		printf("Port %d:   (log full)\n", port);
}

/*
 * After the host links of @ports are settled: negotiate the line side of
 * each that wants it. All are started first and polled together, as nothing
 * at the switch end is involved, so a forced partner costs the timeout once
 * rather than once per port.
 */
static void sparx5_line_aneg_start(struct sparx5_private *priv, u64 ports,
				   bool quiet)
{
	struct sparx5_line_an_log *log;
	struct malibu25_kr_status st;
	int port, an = 0, fixed = 0;
	u64 armed = 0, done = 0, kick = 0, rs;
	ulong start, start2;

	if (!IS_ENABLED(CONFIG_PHY_MICROCHIP_LAN80XX_MCU_DFU) || !ports)
		return;

	log = calloc(priv->data->num_ports, sizeof(*log));
	if (!log)
		return;

	start = get_timer(0);
	for (port = 0; port < priv->data->num_ports; port++) {
		if (!(ports & BIT_ULL(port)) ||
		    priv->ports[port].line_an_done ||
		    !sparx5_line_aneg_wanted(priv, port))
			continue;
		if (sparx5_line_aneg_arm(&priv->ports[port])) {
			memset(&st, 0, sizeof(st));
			sparx5_line_aneg_settle(priv, port, &st, "did not start",
						false, 0, quiet);
			fixed++;
			continue;
		}
		armed |= BIT_ULL(port);
	}

	while (armed & ~done) {
		bool late = get_timer(start) >= SPX5_LINE_AN_TIMEOUT_MS ||
			    ctrlc();

		for (port = 0; port < priv->data->num_ports; port++) {
			struct sparx5_phy_port *p = &priv->ports[port];
			const char *why = NULL;

			if (!(armed & ~done & BIT_ULL(port)))
				continue;
			if (malibu25_mcu_kr_status(p->phy, true, &st))
				memset(&st, 0, sizeof(st));
			sparx5_line_an_note(&log[port], &st, get_timer(start));
			/*
			 * A training that failed does not recover by itself:
			 * the firmware turns the negotiation off, so waiting
			 * out the timeout gains nothing
			 */
			if (!st.an_complete && !late && !log[port].failed)
				continue;
			done |= BIT_ULL(port);
			if (!st.an_complete)
				why = sparx5_line_an_cause(&log[port]);
			if (st.an_complete && st.rs_fec)
				kick |= BIT_ULL(port);
			if (sparx5_line_aneg_settle(priv, port, &st, why,
						    st.an_complete &&
						    !log[port].page,
						    get_timer(start), quiet)) {
				an++;
			} else {
				fixed++;
				sparx5_line_an_show(port, &log[port]);
			}
		}
		if (armed & ~done)
			mdelay(SPX5_HOST_AN_PHY_POLL_MS);
	}
	free(log);

	/*
	 * A negotiation completes before the line's RS-FEC has aligned, so the
	 * port line that follows would read it down: give each negotiated
	 * line a moment to come up first. A line that negotiated RS-FEC is up
	 * once it runs it -- the firmware switches it on after the
	 * negotiation, and the line can read up before -- and again after the
	 * FIFO pulse below, which takes it down for a moment.
	 */
	rs = kick;
	start2 = get_timer(0);
	while (an && get_timer(start2) < SPX5_LINE_AN_UP_MS) {
		bool all_up = true;

		for (port = 0; port < priv->data->num_ports; port++) {
			struct sparx5_phy_port *p = &priv->ports[port];
			struct malibu25_port_info info;

			if (!(armed & BIT_ULL(port)) || p->line_an_fallback)
				continue;
			if (malibu25_port_info(p->phy, &info) || !info.line_up ||
			    ((rs & BIT_ULL(port)) &&
			     info.line_fec != MALIBU25_FEC_RS)) {
				all_up = false;
				continue;
			}
			/*
			 * The firmware enables RS-FEC itself, so the line needs
			 * the FIFO pulse fixed-speed configuration gives it,
			 * here once the line is up. Now and then a line comes
			 * out of negotiation passing nothing from the host
			 * side, with nothing flagged; the same pulse later
			 * clears it, given here it does not prevent it.
			 */
			if (kick & BIT_ULL(port)) {
				kick &= ~BIT_ULL(port);
				malibu25_rsfec_fifo_kick(p->phy, true);
				all_up = false;
			}
		}
		if (all_up)
			break;
		mdelay(SPX5_HOST_AN_PHY_POLL_MS);
	}

	if (an || fixed)
		printf("Line links: %d negotiated, %d fixed, %lu ms\n", an, fixed,
		       get_timer(start));
}

#if IS_ENABLED(CONFIG_CMD_SPARX5_DEBUG)
/*
 * Negotiate the host links of @asked with clause 73, training off, from ports
 * that run forced: the MCU of each package started if it is not running, both
 * ends given their fixed configuration again, then each port armed and polled
 * at both ends. A port that does not complete goes back to forced. With
 * @nofec the ports asked for negotiate without a FEC.
 */
static int sparx5_host_aneg(struct sparx5_private *priv, u64 asked,
			    bool nofec)
{
	u64 ports = asked, lines = 0;
	int port, ret = 0;

	if (!IS_ENABLED(CONFIG_PHY_MICROCHIP_LAN80XX_MCU_DFU))
		return -EOPNOTSUPP;

	for (port = 0; port < priv->data->num_ports; port++) {
		if ((asked & BIT_ULL(port)) &&
		    !sparx5_host_aneg_eligible(priv, port)) {
			printf("Port %d: no host-link negotiation (needs a 10G or 25G LAN8044 port)\n",
			       port);
			return -EINVAL;
		}
	}

	sparx5_host_aneg_boot(priv, &ports, &lines);

	/* Both ends of every port at its fixed configuration first */
	for (port = 0; port < priv->data->num_ports; port++) {
		struct sparx5_phy_port *p = &priv->ports[port];

		if (!(ports & BIT_ULL(port)))
			continue;
		/*
		 * Asked for: from the rate's own host FEC, not what an
		 * earlier negotiation left
		 */
		if (asked & BIT_ULL(port))
			sparx5_port_rate_defaults(p);
		if (nofec && (asked & BIT_ULL(port)))
			p->host_fec = SPX5_FEC_NONE;
		sparx5_port_sfi_stop(priv, port);
		p->sfi_configured = false;
		p->phy_configured = false;
		/* The PHY's whole configuration again, the line's with it */
		p->line_an_done = false;
		p->line_an_fallback = false;
		if (!sparx5_port_phy_setup(priv, port))
			return -EIO;
		sparx5_port_init(priv, port);
	}

	for (port = 0; port < priv->data->num_ports; port++) {
		if (!(ports & BIT_ULL(port)))
			continue;
		if (!(asked & BIT_ULL(port)) &&
		    !sparx5_host_aneg_wanted(priv, port))
			continue;
		if (!sparx5_host_aneg_negotiate(priv, port, false))
			ret = -EIO;
	}
	sparx5_line_aneg_start(priv, ports, false);

	for (port = 0; port < priv->data->num_ports; port++)
		if (ports & BIT_ULL(port))
			phy_startup(priv->ports[port].phy);

	return ret;
}

static int do_sparx5_aneg(struct cmd_tbl *cmdtp, int flag, int argc,
			  char *const argv[])
{
	struct sparx5_private *priv = sparx5_cmd_priv();
	const char *act = argc == 3 ? argv[2] : "status";
	int port, ret = CMD_RET_SUCCESS;
	u32 dly, adv, ampl;
	u64 ports;

	if (argc < 2 || argc > 3)
		return CMD_RET_USAGE;
	if (strcmp(act, "status") && strcmp(act, "no-training") &&
	    strcmp(act, "no-training-nofec") && strcmp(act, "on") &&
	    strcmp(act, "off") && strcmp(act, "train") &&
	    strcmp(act, "line") && strcmp(act, "line-off"))
		return CMD_RET_USAGE;
	if (!priv) {
		printf("sparx5_aneg: switch not probed\n");
		return CMD_RET_FAILURE;
	}
	if (sparx5_parse_ports(argv[1], priv->data->num_ports, &ports))
		return CMD_RET_USAGE;

	/*
	 * on and off change the port's setting and apply it now: on
	 * negotiates, off brings the link up forced at the port's rate, as
	 * sparx5_rate does, so a negotiated link is not left running.
	 */
	if (!strcmp(act, "on") || !strcmp(act, "off")) {
		bool on = !strcmp(act, "on");

		for (port = 0; port < priv->data->num_ports; port++)
			if ((ports & BIT_ULL(port)) &&
			    !sparx5_host_aneg_eligible(priv, port)) {
				printf("Port %d: no host-link negotiation (needs a 10G or 25G LAN8044 port)\n",
				       port);
				return CMD_RET_FAILURE;
			}
		for (port = 0; port < priv->data->num_ports; port++)
			if (ports & BIT_ULL(port))
				priv->ports[port].host_aneg = on;
		if (on)
			return sparx5_host_aneg(priv, ports, false) ?
			       CMD_RET_FAILURE : CMD_RET_SUCCESS;
		/* Each rate in the list brought up on its own, at that rate */
		while (ports) {
			u32 rate = priv->ports[__ffs64(ports)].bandwidth;
			u64 same = 0;

			for (port = 0; port < priv->data->num_ports; port++)
				if ((ports & BIT_ULL(port)) &&
				    priv->ports[port].bandwidth == rate)
					same |= BIT_ULL(port);
			ports &= ~same;
			if (sparx5_ports_set_rate(priv, same, rate))
				ret = CMD_RET_FAILURE;
		}
		return ret;
	}

	/*
	 * line negotiates the line side now, the host link left as it is;
	 * line-off puts it back to forced now. Either way the setting stays
	 * for later network starts until reboot.
	 */
	if (!strcmp(act, "line") || !strcmp(act, "line-off")) {
		bool on = !strcmp(act, "line");

		for (port = 0; port < priv->data->num_ports; port++) {
			struct sparx5_phy_port *p = &priv->ports[port];

			if (!(ports & BIT_ULL(port)))
				continue;
			/* A cage on the SerDes at 1G: clause 37, applied now */
			if (!p->phy && p->mac_type == IF_SFI &&
			    p->bandwidth == SPEED_1000) {
				p->line_aneg = on;
				p->sfi_configured = false;
				sparx5_port_init(priv, port);
				continue;
			}
			if (!sparx5_line_aneg_eligible(priv, port) ||
			    !p->phy_configured) {
				printf("Port %d: no line negotiation (needs a 1G cage on the SerDes, or a started 10G or 25G LAN8044 port with a DAC)\n",
				       port);
				return CMD_RET_FAILURE;
			}
			p->line_aneg = on;
			p->line_an_done = false;
			p->line_an_fallback = false;
			if (on)
				continue;
			if (malibu25_config_line(p->phy, p->bandwidth,
						 p->phy_line_media,
						 sparx5_port_line_fec(p)))
				ret = CMD_RET_FAILURE;
		}
		if (on)
			sparx5_line_aneg_start(priv, ports, false);
		return ret;
	}

	/*
	 * train negotiates with clause-72 training, no-training without, and
	 * the choice stays for later negotiations of the port until reboot
	 */
	if (!strcmp(act, "train") || !strcmp(act, "no-training") ||
	    !strcmp(act, "no-training-nofec")) {
		for (port = 0; port < priv->data->num_ports; port++)
			if (ports & BIT_ULL(port))
				priv->ports[port].host_train =
					!strcmp(act, "train");
		return sparx5_host_aneg(priv, ports,
					!strcmp(act, "no-training-nofec")) ?
		       CMD_RET_FAILURE : CMD_RET_SUCCESS;
	}

	for (port = 0; port < priv->data->num_ports; port++) {
		void __iomem *kr;

		if (!(ports & BIT_ULL(port)))
			continue;
		kr = sparx5_port_kr(priv, port);
		if (!kr) {
			printf("sparx5_aneg: port %d has no KR block mapped\n",
			       port);
			continue;
		}
		sparx5_kr_show(kr, port);
		if (!sparx5_serdes_kr_tap_get(priv->ports[port].serdes_phy,
					      &dly, &adv, &ampl))
			printf("           tx taps: pre %u, amplitude %u, post %u%s\n",
			       adv, ampl, dly,
			       priv->ports[port].host_trained ? " (trained)" : "");
	}

	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(sparx5_aneg, 3, 0, do_sparx5_aneg,
	   "negotiate or show a 10G/25G LAN8044 port's host link and line",
	   "<chip-ports> [status|on|off|train|no-training|no-training-nofec|line|line-off]\n"
	   "    <chip-ports> as sparx5_rate.\n"
	   "    The host link between a 10G or 25G port and its LAN8044\n"
	   "    channel is negotiated with clause 73 at network start, link\n"
	   "    training off at both ends, at the port's rate and host FEC;\n"
	   "    the port line shows host:an. A port that does not\n"
	   "    complete within 2 s runs forced, shown as host:fixed!;\n"
	   "    microchip,host-aneg = \"off\" keeps it forced, shown as\n"
	   "    host:fixed. 1G stays forced.\n"
	   "    status (the default) reads the port's clause-73/72 block:\n"
	   "    negotiation and training state, the base pages sent and\n"
	   "    received, the event vector and the timers. Read only.\n"
	   "    on and off set whether the port negotiates and apply it now:\n"
	   "    on negotiates, off brings the link up forced at its rate, as\n"
	   "    sparx5_rate does. Until reboot.\n"
	   "    train negotiates now with clause-72 training: the PHY trains\n"
	   "    the port's transmitter, which steps its taps as asked, and the\n"
	   "    port line shows host:an+tr. At 25G the lane trains in its\n"
	   "    64-bit mode and returns to 40-bit when training is done.\n"
	   "    Later negotiations of the port train too, until no-training.\n"
	   "    no-training negotiates now without training, whatever the\n"
	   "    setting. Prints the events a port saw when it does not\n"
	   "    complete. no-training-nofec does the same without a FEC.\n"
	   "    The LAN8044's line side, towards the cage, is negotiated too\n"
	   "    where the cage holds a DAC: after the host links at network\n"
	   "    start, at the port's rate, with RS-FEC at 25G (line:an). A\n"
	   "    line that does not complete within 3 s, as against a partner\n"
	   "    forced to 25G, runs forced (line:fixed!);\n"
	   "    microchip,line-aneg = \"off\" keeps it forced (line:fixed).\n"
	   "    Optics and 1G stay forced. line negotiates the line now and\n"
	   "    line-off forces it now, the host link left as it is; until\n"
	   "    reboot.\n"
	   "    Negotiating starts the PHY's MCU if it is not running, which\n"
	   "    resets the package, so every port of that package is\n"
	   "    configured again.\n"
	   "    A cage on the SerDes without a PHY negotiates 1000BASE-X with\n"
	   "    clause 37 at 1G (line:an), except with a 1000BASE-T module;\n"
	   "    microchip,line-aneg = \"off\" keeps it forced (line:fixed).\n"
	   "    line and line-off set that and apply it now, until reboot.\n");
#endif /* CONFIG_CMD_SPARX5_DEBUG */

bool sparx5_port_phy_is_lan8044(struct sparx5_private *priv, int port)
{
	struct phy_device *phy = priv->ports[port].phy;

	return IS_ENABLED(CONFIG_PHY_MICROCHIP_LAN80XX) && phy && phy->drv &&
	       (phy->phy_id & 0x00fffff0) == 0x00221680;
}

#if IS_ENABLED(CONFIG_CMD_SPARX5_DEBUG)
/*
 * Fault state on a high-speed port and its PHY, read and cleared together so
 * that a read after a burst says what happened during it. The switch side
 * reports what its own transmitter and receiver saw; the PHY side, when the
 * port's PHY is a LAN8044, reports its host-side errored blocks and its packet
 * monitor, which sit between the two ends of the internal link.
 */
struct sparx5_faults {
	u32 tx_mon;		/* DEV10G_MAC_TX_MONITOR_STICKY */
	u32 mac;		/* DEV10G_MAC_STICKY */
	u32 pcs;		/* PCS INTR_STAT */
	bool phy;		/* the PHY fields below are valid */
	u32 host_errored, host_ber;
	struct malibu25_pkt_counters mon;
};

static void sparx5_faults_read(struct sparx5_private *priv, int port,
			       struct sparx5_faults *f)
{
	bool is25g = sparx5_port_is_25g(port);
	u32 dev = is25g ? TARGET_DEV25G : TARGET_DEV10G;
	u32 pcs = is25g ? TARGET_PCS25G_BR : TARGET_PCS10G_BR;
	u32 pix = sparx5_port_dev_index(port);
	struct phy_device *phy = priv->ports[port].phy;

	f->tx_mon = spx5_inst_rd(priv, dev, pix,
				 DEV10G_MAC_TX_MONITOR_STICKY(0));
	f->mac = spx5_inst_rd(priv, dev, pix, DEV10G_MAC_STICKY(0));
	f->pcs = spx5_inst_rd(priv, pcs, pix, PCS10G_BR_PCS_INTR_STAT(0));

	spx5_inst_wr(0xffffffff, priv, dev, pix,
		     DEV10G_MAC_TX_MONITOR_STICKY(0));
	spx5_inst_wr(0xffffffff, priv, dev, pix, DEV10G_MAC_STICKY(0));
	spx5_inst_wr(0xffffffff, priv, pcs, pix, PCS10G_BR_PCS_INTR_STAT(0));

	f->phy = false;
	if (sparx5_port_phy_is_lan8044(priv, port) &&
	    !malibu25_block_errors(phy, false, &f->host_errored,
				   &f->host_ber) &&
	    !malibu25_pkt_mon_read(phy, &f->mon) &&
	    !malibu25_pkt_mon_clear(phy))
		f->phy = true;
}

static void sparx5_faults_print(const struct sparx5_faults *f)
{
	printf("  switch tx monitor: local_fault=%d remote_fault=%d link_interrupt=%d idle=%d  (0x%08x)\n",
	       !!(f->tx_mon & DEV10G_MAC_TX_MONITOR_STICKY_LOCAL_ERR_STATE_STICKY),
	       !!(f->tx_mon & DEV10G_MAC_TX_MONITOR_STICKY_REMOTE_ERR_STATE_STICKY),
	       !!(f->tx_mon & BIT(2)),
	       !!(f->tx_mon & DEV10G_MAC_TX_MONITOR_STICKY_IDLE_STATE_STICKY),
	       f->tx_mon);
	printf("  switch mac:        tx_abort=%d tx_underflow=%d  pcs: lock_changed=%d decode_err=%d hi_ber=%d\n",
	       !!(f->mac & DEV10G_MAC_STICKY_TX_ABORT_STICKY),
	       !!(f->mac & DEV10G_MAC_STICKY_TX_UFLW_STICKY),
	       !!(f->pcs & PCS10G_BR_PCS_INTR_STAT_LOCK_CHANGED_STICKY),
	       !!(f->pcs & PCS10G_BR_PCS_INTR_STAT_C64B66B_ERR_STICKY),
	       !!(f->pcs & PCS10G_BR_PCS_INTR_STAT_RX_HI_BER_STICKY));
	if (!f->phy) {
		printf("  phy:               not a LAN8044, or unreadable\n");
		return;
	}
	printf("  phy host:          errored_blocks=%u%s ber_count=%u%s\n",
	       f->host_errored, f->host_errored == 0xff ? " (saturated)" : "",
	       f->host_ber, f->host_ber == 0x3f ? " (saturated)" : "");
	printf("  phy packet monitor: good=%u bad_crc=%u fragmented=%u lfault=%u ber=%u\n",
	       f->mon.good_crc, f->mon.bad_crc, f->mon.fragmented,
	       f->mon.lfault, f->mon.ber);
}

/*
 * A frame of a chosen size, built here rather than by a protocol, so that size
 * is the only variable. Every frame this driver is known to transmit
 * successfully is 42 bytes -- ARP and an ICMP echo request both are -- which is
 * below the 60-byte threshold in mscc_send() where the padding path runs and
 * the EOF word carries VLD_BYTES of zero. Frames above it have been seen to
 * reach the wire truncated, or not at all, with the driver reporting success.
 * This sweeps that boundary directly.
 *
 * The payload is a counting pattern, so a captured frame shows how many bytes
 * of it arrived and whether the tail is missing rather than corrupt.
 */
static int do_sparx5_txtest(struct cmd_tbl *cmdtp, int flag, int argc,
			    char *const argv[])
{
	struct sparx5_private *priv = sparx5_cmd_priv();
	unsigned int len, count = 1, i, n;
	struct sparx5_faults f;
	int fault_port = -1;
	u8 dst[ARP_HLEN];
	uchar *pkt;
	int ret;

	/*
	 * A leading "-f <port>" brackets the burst with a read-and-clear of
	 * that port's fault state, so what is printed afterwards happened
	 * during it.
	 */
	if (argc > 2 && !strcmp(argv[1], "-f")) {
		fault_port = simple_strtoul(argv[2], NULL, 10);
		argc -= 2;
		argv += 2;
	}

	if (argc < 2 || argc > 4)
		return CMD_RET_USAGE;
	if (fault_port >= 0 && priv &&
	    (fault_port >= priv->data->num_ports ||
	     (!sparx5_port_is_25g(fault_port) &&
	      !sparx5_port_is_10g(fault_port)))) {
		printf("sparx5_txtest: -f needs a 10G or 25G port\n");
		return CMD_RET_FAILURE;
	}
	if (!priv) {
		printf("sparx5_txtest: switch not probed\n");
		return CMD_RET_FAILURE;
	}

	len = simple_strtoul(argv[1], NULL, 10);
	if (argc > 2)
		count = simple_strtoul(argv[2], NULL, 10);

	/*
	 * Broadcast unless told otherwise: it needs no ARP and no cooperation
	 * from the far end, and a link partner counts it whether or not
	 * anything on the network wants it.
	 */
	memset(dst, 0xff, ARP_HLEN);
	if (argc > 3)
		string_to_enetaddr(argv[3], dst);

	if (len < ETHER_HDR_SIZE + 2 || len > PKTSIZE) {
		printf("sparx5_txtest: length must be %lu..%d\n",
		       ETHER_HDR_SIZE + 2, PKTSIZE);
		return CMD_RET_FAILURE;
	}

	if (!eth_get_dev() || eth_init()) {
		printf("sparx5_txtest: no active ethernet device\n");
		return CMD_RET_FAILURE;
	}

	/*
	 * net_tx_packet stays NULL until the network stack has been set up,
	 * which eth_init() does not do; without this, sparx5_txtest as the
	 * first network command after boot writes through a NULL pointer.
	 */
	net_init();
	pkt = net_tx_packet;
	/*
	 * An unregistered EtherType, so nothing on the network tries to
	 * interpret these and no stack answers them.
	 */
	net_set_ether(pkt, dst, 0x88b5);
	for (i = ETHER_HDR_SIZE; i < len; i++)
		pkt[i] = (u8)(i - ETHER_HDR_SIZE);

	printf("sparx5_txtest: %u frame%s of %u bytes to %pM\n",
	       count, count == 1 ? "" : "s", len, dst);

	if (fault_port >= 0) {
		if (sparx5_port_phy_is_lan8044(priv, fault_port))
			malibu25_pkt_mon_enable(priv->ports[fault_port].phy,
						true);
		/* Twice: the first read reports whatever latched before */
		sparx5_faults_read(priv, fault_port, &f);
		sparx5_faults_read(priv, fault_port, &f);
		printf("sparx5_txtest: port %d before the burst:\n",
		       fault_port);
		sparx5_faults_print(&f);
	}

	for (n = 0; n < count; n++) {
		ret = eth_send(pkt, len);
		if (ret) {
			printf("sparx5_txtest: frame %u failed (%d)\n", n, ret);
			return CMD_RET_FAILURE;
		}
	}

	printf("sparx5_txtest: %u sent, driver reported success for all\n",
	       count);

	if (fault_port >= 0) {
		/* Let the last frame drain before reading what it caused */
		mdelay(10);
		sparx5_faults_read(priv, fault_port, &f);
		printf("sparx5_txtest: port %d during the burst:\n", fault_port);
		sparx5_faults_print(&f);
	}

	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(sparx5_txtest, 6, 0, do_sparx5_txtest,
	   "transmit test frames of a given size",
	   "[-f <port>] <bytes> [count] [dst-mac]\n"
	   "    -f <port> reads and clears that port's fault state before the\n"
	   "    burst and again after it: the switch transmit monitor (local\n"
	   "    and remote fault, link interruption), MAC transmit aborts and\n"
	   "    underflows, PCS lock changes and decode errors, and on a LAN8044\n"
	   "    the host side's errored blocks and the packet monitor. Compare\n"
	   "    with the far end's fragment count to relate faults to damage.\n"
	   "    Builds the frame here instead of letting a protocol do it, so\n"
	   "    the size is the only thing that varies and a capture at the far\n"
	   "    end shows exactly how much of it arrived. The payload counts\n"
	   "    up from zero, so a truncated frame is distinguishable from a\n"
	   "    corrupt one. Broadcast by default, which needs no ARP.\n"
	   "    The driver reporting success does not mean the frame reached\n"
	   "    the wire -- that is the point of the command.\n");
#endif /* CONFIG_CMD_SPARX5_DEBUG */

/*
 * An SFP cage straight on the SerDes, from the port's "sfp" node as Linux
 * has it: the transmitter disable, held asserted until the port is brought
 * up at network start, the module's presence, and the I2C bus to its ID
 * EEPROM. All are optional.
 */
static void sparx5_port_sfp_parse(struct sparx5_phy_port *p, ofnode node)
{
	struct ofnode_phandle_args args, bus;

	if (ofnode_parse_phandle_with_args(node, "sfp", NULL, 0, 0, &args))
		return;
	gpio_request_by_name_nodev(args.node, "tx-disable-gpios", 0,
				   &p->sfp_tx_disable,
				   GPIOD_IS_OUT | GPIOD_IS_OUT_ACTIVE);
	gpio_request_by_name_nodev(args.node, "mod-def0-gpios", 0,
				   &p->sfp_present, GPIOD_IS_IN);
	if (!ofnode_parse_phandle_with_args(args.node, "i2c-bus", NULL, 0, 0,
					    &bus))
		p->sfp_i2c = bus.node;
}

static int sparx5_probe(struct udevice *dev)
{
	u32 serdes_args[SERDES_ARG_MAX];
	struct sparx5_private *priv;
	int miim_count = 0;
	int i;
	int ret;
	struct resource res;
	phys_addr_t addr_base;
	unsigned long addr_size;
	ofnode eth_node, node, mdio_node;
	size_t phy_addr;
	struct mii_dev *bus;
	struct ofnode_phandle_args phandle;
	const char *fec, *aneg;

	priv = dev_get_priv(dev);
	if (!priv)
		return -EINVAL;

	priv->dev = dev;

	priv->data = (struct mscc_match_data*)dev_get_driver_data(dev);
	if (!priv->data)
		return -EINVAL;

	/* Allocate the resources dynamically */
	priv->regs = devm_kzalloc(dev,
				  priv->data->num_regs * sizeof(void __iomem *),
				  GFP_KERNEL);
	if (!priv->regs)
		return -ENOMEM;

	priv->miim = devm_kzalloc(dev,
				  priv->data->num_bus * sizeof(struct mscc_miim_dev),
				  GFP_KERNEL);
	if (!priv->miim)
		return -ENOMEM;

	priv->bus = devm_kzalloc(dev,
				 priv->data->num_bus * sizeof(struct mii_dev*),
				 GFP_KERNEL);
	if (!priv->bus)
		return -ENOMEM;

	priv->ports = devm_kzalloc(dev,
				   priv->data->num_ports * sizeof(struct sparx5_phy_port),
				   GFP_KERNEL);
	if (!priv->ports)
		return -ENOMEM;

	/* Get registers and map them to the private structure */
	for (i = 0; i < priv->data->num_regs; i++) {
		priv->regs[i] = dev_remap_addr_name(dev,
						    priv->data->reg_names[i]);
		if (!priv->regs[i]) {
			printf("Error can't get regs base addresses for %s\n",
			       priv->data->reg_names[i]);
			return -ENOMEM;
		}
	}

	priv->serdes = sparx5_serdes_probe(dev);
	if (IS_ERR(priv->serdes))
		return PTR_ERR(priv->serdes);

	/* iterate all the ports and find out on which bus they are */
	i = 0;
	eth_node = dev_read_first_subnode(dev);
	for (node = ofnode_first_subnode(eth_node);
	     ofnode_valid(node);
	     node = ofnode_next_subnode(node)) {
		if (ofnode_read_resource(node, 0, &res))
			return -ENOMEM;
		i = res.start;

		bus = NULL;
		ret = ofnode_parse_phandle_with_args(node, "phy-handle", NULL,
						     0, 0, &phandle);

		/* Do we have a PHY to worry about? */
		if (ret == 0) {
			/* Get phy address on mdio bus */
			if (ofnode_read_resource(phandle.node, 0, &res))
				return -ENOMEM;
			phy_addr = res.start;

			/* Get mdio node */
			mdio_node = ofnode_get_parent(phandle.node);

			if (ofnode_read_resource(mdio_node, 0, &res))
				return -ENOMEM;

			addr_base = res.start;
			addr_size = resource_size(&res);

			/* If the bus is new then create a new bus */
			bus = sparx5_get_mdiobus(priv, addr_base, addr_size);
			if (!bus) {
				bus = mscc_mdiobus_init(priv->miim, &miim_count,
							addr_base, addr_size);
				priv->bus[miim_count - 1] = bus;
				mscc_mdiobus_pinctrl_apply(mdio_node);
			}

			sparx5_port_phy_parse(&priv->ports[i], phandle.node);
			priv->ports[i].dt_line_media = priv->ports[i].line_media;
			priv->ports[i].dt_line_fec = priv->ports[i].line_fec;
		} else {
			bus = NULL;
			phy_addr = -1;
		}

		priv->ports[i].active = true;
		priv->ports[i].label = ofnode_read_string(node, "label");
		sparx5_port_sfp_parse(&priv->ports[i], node);
		priv->ports[i].phy_addr = phy_addr;
		priv->ports[i].bus = bus;

		/*
		 * BaseR ports need their rate from the devicetree, since the
		 * interface mode does not carry it. Absent, a port keeps the
		 * gigabit behaviour it has always had.
		 */
		if (ofnode_read_u32(node, "microchip,bandwidth",
				    &priv->ports[i].bandwidth))
			priv->ports[i].bandwidth = SPEED_1000;

		/*
		 * The host side's FEC, for a BaseR port. Both ends of the
		 * internal link have to run the same code, and the PHY's side
		 * is configured separately. A port without a PHY, an SFP cage
		 * on the SerDes, runs it on the line instead, with the same
		 * defaults and the same property, and its link partner has to
		 * match it.
		 *
		 * Clause 74 by default at 25G, which is what the mode matrix
		 * specifies for the host side and what clause-73 negotiation
		 * would resolve to if this driver negotiated. None at 10G,
		 * where the matrix makes it optional: clause 74 through the
		 * BaseR PCS of a 25G-capable port does not decode the LAN8044's
		 * stream, under the reference driver as well as this one. A
		 * gigabit port has no BaseR PCS and takes none regardless.
		 */
		if (priv->ports[i].bandwidth == SPEED_25000)
			priv->ports[i].host_fec = SPX5_FEC_KR;
		else
			priv->ports[i].host_fec = SPX5_FEC_NONE;

		fec = ofnode_read_string(node, "microchip,host-fec");
		if (!fec) {
			/* keep the default */
		} else if (!strcmp(fec, "none")) {
			priv->ports[i].host_fec = SPX5_FEC_NONE;
		} else if (!strcmp(fec, "kr")) {
			priv->ports[i].host_fec = SPX5_FEC_KR;
		} else {
			printf("Port %d: unknown microchip,host-fec \"%s\"\n",
			       i, fec);
			priv->ports[i].host_fec = SPX5_FEC_NONE;
		}

		priv->ports[i].dt_bandwidth = priv->ports[i].bandwidth;
		priv->ports[i].dt_host_fec = priv->ports[i].host_fec;

		/*
		 * Negotiate the host link with clause 73 at network start,
		 * where the port can (sparx5_host_aneg_eligible()). On by
		 * default, as the reference software runs it; "off" keeps
		 * the link forced from the devicetree's settings.
		 */
		priv->ports[i].host_aneg = true;
		aneg = ofnode_read_string(node, "microchip,host-aneg");
		if (!aneg || !strcmp(aneg, "on")) {
			/* keep the default */
		} else if (!strcmp(aneg, "off")) {
			priv->ports[i].host_aneg = false;
		} else {
			printf("Port %d: unknown microchip,host-aneg \"%s\"\n",
			       i, aneg);
		}
		priv->ports[i].dt_host_aneg = priv->ports[i].host_aneg;

		/*
		 * The same for the line side, where a DAC is in the cage
		 * (sparx5_line_aneg_eligible()): 25GBASE-CR negotiates, and a
		 * partner left on its default does too.
		 */
		priv->ports[i].line_aneg = true;
		aneg = ofnode_read_string(node, "microchip,line-aneg");
		if (!aneg || !strcmp(aneg, "on")) {
			/* keep the default */
		} else if (!strcmp(aneg, "off")) {
			priv->ports[i].line_aneg = false;
		} else {
			printf("Port %d: unknown microchip,line-aneg \"%s\"\n",
			       i, aneg);
		}
		priv->ports[i].dt_line_aneg = priv->ports[i].line_aneg;

		/* Get serdes info */
		ret = ofnode_read_u32_array(node, "phys", serdes_args, SERDES_ARG_MAX);
		if (ret) {
			ret = ofnode_read_u32_array(node, "phys", serdes_args, 1);
			if (ret) {
				printf("%s: Port %d no 'phys' properties?\n",
				       __func__, i);
				return -EINVAL;
			} else {
				priv->ports[i].mac_type = serdes_args[SERDES_ARG_MAC_TYPE];
			}
		} else {
			priv->ports[i].mac_type = serdes_args[SERDES_ARG_MAC_TYPE];
			priv->ports[i].serdes_type = serdes_args[SERDES_ARG_SERDES];
			priv->ports[i].serdes_index = serdes_args[SERDES_ARG_SER_IDX];
			priv->ports[i].serdes_phy = sparx5_serdes_phy_get(priv->serdes,
									  priv->ports[i].serdes_type,
									  priv->ports[i].serdes_index);
		}

		priv->ports[i].inband_aneg = ofnode_eth_uses_inband_aneg(node);

		debug("%s: Add port %d bus %s addr %zd serdes %s serdes# %d\n",
		      __func__, i, bus ? bus->name : "(none)", phy_addr,
		      priv->ports[i].serdes_type == FA_SERDES_TYPE_6G ? "6g" : "10g",
		      priv->ports[i].serdes_index);
	}

	for (i = 0; i < priv->data->num_ports; i++) {
		struct phy_device *phy;

		if (!priv->ports[i].bus)
			continue;

		phy = phy_connect(priv->ports[i].bus,
				  priv->ports[i].phy_addr, dev,
				  sparx5_mac_to_phy_interface(priv->ports[i].mac_type));
		if (phy)
			priv->ports[i].phy = phy;
	}

	sparx5_initialize(priv);

	dev_priv = priv;

	return 0;
}

static int sparx5_remove(struct udevice *dev)
{
	struct sparx5_private *priv = dev_get_priv(dev);
	int i;

	for (i = 0; i < priv->data->num_bus; i++) {
		mdio_unregister(priv->bus[i]);
		mdio_free(priv->bus[i]);
	}

	/* Make sure the core is PROTECTED from reset */
	spx5_rmw(CPU_RESET_PROT_STAT_SYS_RST_PROT_VCORE,
		 CPU_RESET_PROT_STAT_SYS_RST_PROT_VCORE,
		 priv, CPU_RESET_PROT_STAT);

	/* Reset switch core */
	spx5_wr(GCB_SOFT_RST_SOFT_CHIP_RST_SET(1),
		priv, GCB_SOFT_RST);

	dev_priv = NULL;

	return 0;
}

static const struct eth_ops sparx5_ops = {
	.start        = sparx5_start,
	.stop         = sparx5_stop,
	.send         = sparx5_send,
	.recv         = sparx5_recv,
};

static const struct udevice_id mscc_sparx5_ids[] = {
	{.compatible = "mscc,vsc7558-switch", .data = (ulong)&mscc_sparx5_data },
	{.compatible = "microchip,lan969x-switch", .data = (ulong)&mscc_lan969x_data },
	{ /* Sentinel */ }
};

U_BOOT_DRIVER(sparx5) = {
	.name				= "sparx5-switch",
	.id				= UCLASS_ETH,
	.of_match			= mscc_sparx5_ids,
	.probe				= sparx5_probe,
	.remove				= sparx5_remove,
	.ops				= &sparx5_ops,
	.priv_auto			= sizeof(struct sparx5_private),
	.plat_auto			= sizeof(struct eth_pdata),
};

#if IS_ENABLED(CONFIG_CMD_SPARX5_DEBUG)
static int do_sparx5_cnt(struct cmd_tbl *cmdtp, int flag, int argc,
			 char *const argv[])
{
	struct sparx5_private *priv = dev_priv;
	int port, i;

	if (!priv)
		return CMD_RET_FAILURE;
	if (argc < 2 || argc > 3)
		return CMD_RET_USAGE;

	port = simple_strtoul(argv[1], NULL, 10);
	if (port < 0 || port > priv->data->cpu_port) {
		printf("port must be 0 to %d\n", priv->data->cpu_port);
		return CMD_RET_USAGE;
	}

	if (argc == 3) {
		bool on = !strcmp(argv[2], "on");

		if (!on && strcmp(argv[2], "off"))
			return CMD_RET_USAGE;
		spx5_rmw(QFWD_SWITCH_PORT_MODE_PORT_ENA_SET(on),
			 QFWD_SWITCH_PORT_MODE_PORT_ENA,
			 priv, QFWD_SWITCH_PORT_MODE(port));
		printf("port %d forwarding %s\n", port, on ? "on" : "off");
	}

	/*
	 * Queue-system drops for this port. The counters are a single window
	 * selected by STAT_VIEW, so point it at the port first and put it back
	 * to the CPU port afterwards, which is where the driver leaves it.
	 * Offset 16 is the per-queue transmit drop count, 8 queues.
	 */
	spx5_wr(XQS_STAT_CFG_STAT_VIEW_SET(port), priv, XQS_STAT_CFG);
	printf("port %d XQS tx drops per queue:", port);
	for (i = 0; i < 8; i++)
		printf(" %u", spx5_rd(priv, XQS_CNT(16 + i)));
	printf("\n");
	spx5_wr(XQS_STAT_CFG_STAT_VIEW_SET(priv->data->cpu_port), priv,
		XQS_STAT_CFG);

	printf("pgid uc_flood(%d) %08x.%08x.%08x  mc_flood(%d) %08x.%08x.%08x\n",
	       PGID_L2_UC(priv),
	       spx5_rd(priv, ANA_AC_PGID_CFG2(PGID_L2_UC(priv))),
	       spx5_rd(priv, ANA_AC_PGID_CFG1(PGID_L2_UC(priv))),
	       spx5_rd(priv, ANA_AC_PGID_CFG(PGID_L2_UC(priv))),
	       PGID_L2_MC(priv),
	       spx5_rd(priv, ANA_AC_PGID_CFG2(PGID_L2_MC(priv))),
	       spx5_rd(priv, ANA_AC_PGID_CFG1(PGID_L2_MC(priv))),
	       spx5_rd(priv, ANA_AC_PGID_CFG(PGID_L2_MC(priv))));
	printf("vlan %d member mask %08x.%08x.%08x\n", MAC_VID,
	       spx5_rd(priv, ANA_L3_VLAN_MASK_CFG2(MAC_VID)),
	       spx5_rd(priv, ANA_L3_VLAN_MASK_CFG1(MAC_VID)),
	       spx5_rd(priv, ANA_L3_VLAN_MASK_CFG(MAC_VID)));
	printf("port %d: ana_cl vlan_ctrl 0x%08x  qfwd_frame_copy_cfg n/a\n", port,
	       spx5_rd(priv, ANA_CL_VLAN_CTRL(port)));
	printf("port %d: hsch port_mode 0x%08x (dequeue_dis %d)\n", port,
	       spx5_rd(priv, HSCH_PORT_MODE(port)),
	       !!(spx5_rd(priv, HSCH_PORT_MODE(port)) &
		  HSCH_PORT_MODE_DEQUEUE_DIS));
	printf("port %d: dsm tx_stop_wm 0x%08x (dev10g_shadow_ena %d)\n", port,
	       spx5_rd(priv, DSM_DEV_TX_STOP_WM_CFG(port)),
	       !!(spx5_rd(priv, DSM_DEV_TX_STOP_WM_CFG(port)) &
		  DSM_DEV_TX_STOP_WM_CFG_DEV10G_SHADOW_ENA));
	printf("port %d: qfwd 0x%08x (port_ena %d fwd_urgency %d)\n", port,
	       spx5_rd(priv, QFWD_SWITCH_PORT_MODE(port)),
	       !!(spx5_rd(priv, QFWD_SWITCH_PORT_MODE(port)) &
		  QFWD_SWITCH_PORT_MODE_PORT_ENA),
	       (spx5_rd(priv, QFWD_SWITCH_PORT_MODE(port)) >> 10) & 0x1ff);
	printf("port %d ASM: rx %u bytes, %u uc, %u bc, %u symbol err; tx %u bytes\n",
	       port,
	       spx5_rd(priv, ASM_RX_IN_BYTES_CNT(port)),
	       spx5_rd(priv, ASM_RX_UC_CNT(port)),
	       spx5_rd(priv, ASM_RX_BC_CNT(port)),
	       spx5_rd(priv, ASM_RX_SYMBOL_ERR_CNT(port)),
	       spx5_rd(priv, ASM_TX_OUT_BYTES_CNT(port)));

	/*
	 * A port on a high-speed device is not counted in ASM at all -- those
	 * read zero however much traffic passes -- so read the device's own
	 * block as well. Which one it is follows the port, as elsewhere.
	 */
	if (sparx5_port_is_25g(port) || sparx5_port_is_10g(port)) {
		u32 dev = sparx5_port_is_25g(port) ? TARGET_DEV25G
						  : TARGET_DEV10G;
		u32 pix = sparx5_port_dev_index(port);

		/*
		 * Frame counters only. The byte counters in this block read
		 * implausible values on a link that has passed nothing -- the
		 * reference rebases them when it sets a port up, which this
		 * driver does not -- so they are not read here rather than
		 * printed and disbelieved.
		 */
		printf("port %d DEV: rx %u uc, %u mc, %u bc, %u crc err; tx %u uc, %u mc, %u bc\n",
		       port,
		       spx5_inst_rd(priv, dev, pix, DEV10G_RX_UC_CNT(0)),
		       spx5_inst_rd(priv, dev, pix, DEV10G_RX_MC_CNT(0)),
		       spx5_inst_rd(priv, dev, pix, DEV10G_RX_BC_CNT(0)),
		       spx5_inst_rd(priv, dev, pix, DEV10G_RX_CRC_ERR_CNT(0)),
		       spx5_inst_rd(priv, dev, pix, DEV10G_TX_UC_CNT(0)),
		       spx5_inst_rd(priv, dev, pix, DEV10G_TX_MC_CNT(0)),
		       spx5_inst_rd(priv, dev, pix, DEV10G_TX_BC_CNT(0)));
	}

	return 0;
}

U_BOOT_CMD(sparx5_cnt, 3, 0, do_sparx5_cnt,
	   "read a Sparx5 port's ASM frame counters",
	   "<chip-port> [on|off]\n"
	   "    Any port, including the NPI and the CPU port, so a port known\n"
	   "    to carry traffic can validate the reading before a zero\n"
	   "    elsewhere is believed. [on|off] also sets the port's\n"
	   "    forwarding enable, so a port can be taken out of the flood to\n"
	   "    see where traffic goes without it.\n");
#endif /* CONFIG_CMD_SPARX5_DEBUG */
