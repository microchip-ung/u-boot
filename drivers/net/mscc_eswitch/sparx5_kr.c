// SPDX-License-Identifier: GPL-2.0+
/*
 * Sparx5 clause-73 autonegotiation and clause-72 KR training
 *
 * Copyright (c) 2026 Microchip Technology Inc.
 *
 * The block runs the negotiation and training state machines in hardware,
 * reporting progress through an event vector that software acknowledges and
 * answers. The register sequences follow MESA's Sparx5 implementation.
 */

#include <stdio.h>
#include <rand.h>
#include <time.h>
#include <asm/io.h>
#include <linux/bitfield.h>
#include <linux/delay.h>
#include <linux/kernel.h>
#include <linux/string.h>

#include "sparx5_kr.h"
#include "sparx5_kr_regs.h"

static const char *sparx5_kr_sm_name(u32 state)
{
	static const char * const names[] = {
		[0] = "AN_ENABLE", [1] = "XMI_DISABLE", [2] = "ABILITY_DET",
		[3] = "ACK_DET", [4] = "COMPLETE_ACK", [5] = "TRAIN",
		[6] = "AN_GOOD_CHK", [7] = "AN_GOOD", [8] = "RATE_DET",
		[11] = "LINK_STAT_CHK", [12] = "PARLL_DET_FAULT",
		[13] = "WAIT_RATE_DONE", [14] = "NXTPG_WAIT",
	};

	if (state < ARRAY_SIZE(names) && names[state])
		return names[state];
	return "?";
}

static const char *sparx5_kr_rate_name(u32 rate)
{
	switch (rate) {
	case KR_RATE_25G:
		return "25G";
	case KR_RATE_25G_S:
		return "25G-S";
	case KR_RATE_10G:
		return "10G";
	case KR_RATE_1G:
		return "1G";
	case 0:
		return "none";
	default:
		return "?";
	}
}

void sparx5_kr_show(void __iomem *kr, int port)
{
	u32 cfg0 = readl(kr + KR_AN_CFG0);
	u32 sts0 = readl(kr + KR_AN_STS0);
	u32 cfg1 = readl(kr + KR_AN_CFG1);
	u32 sm = readl(kr + KR_AN_SM);
	u32 sts1 = readl(kr + KR_AN_STS1);
	u32 pmd = readl(kr + KR_PMD_STS);

	printf("port %d KR: an_cfg0 0x%04x (enable %d)  an_sts0 0x%04x (complete %d, page %d, link %d)\n",
	       port, cfg0, !!(cfg0 & KR_AN_CFG0_AN_ENABLE), sts0,
	       !!(sts0 & KR_AN_STS0_AN_COMPLETE), !!(sts0 & KR_AN_STS0_PG_RCVD),
	       !!(sts0 & KR_AN_STS0_LINKSTAT));
	printf("           an_cfg1 0x%04x (rate %s, tr_disable %d)  an_sm %u %s  an_hist 0x%04x\n",
	       cfg1, sparx5_kr_rate_name(FIELD_GET(KR_AN_CFG1_RATE, cfg1)),
	       !!(cfg1 & KR_AN_CFG1_TR_DISABLE),
	       (u32)FIELD_GET(KR_AN_SM_STATE, sm),
	       sparx5_kr_sm_name(FIELD_GET(KR_AN_SM_STATE, sm)),
	       readl(kr + KR_AN_HIST));
	printf("           an_sts1 0x%04x (hcd %s, kr_actv %d)  bp_eth_sts 0x%04x\n",
	       sts1, sparx5_kr_rate_name(FIELD_GET(KR_AN_STS1_LINK_HCD, sts1)),
	       !!(sts1 & KR_AN_STS1_KR_ACTV), readl(kr + KR_BP_ETH_STS));
	printf("           ld_adv %04x.%04x.%04x  lp_bp %04x.%04x.%04x\n",
	       readl(kr + KR_LD_ADV0), readl(kr + KR_LD_ADV1),
	       readl(kr + KR_LD_ADV2), readl(kr + KR_LP_BP0),
	       readl(kr + KR_LP_BP1), readl(kr + KR_LP_BP2));
	printf("           pmd_sts 0x%x (tr_fail %d, stprot %d, frlock %d, rcvr_rdy %d)  irq_vec 0x%08x  irq_mask 0x%08x\n",
	       pmd, !!(pmd & KR_PMD_STS_TR_FAIL), !!(pmd & KR_PMD_STS_STPROT),
	       !!(pmd & KR_PMD_STS_FRLOCK), !!(pmd & KR_PMD_STS_RCVR_RDY),
	       readl(kr + KR_IRQ_VEC), readl(kr + KR_IRQ_MASK));
	printf("           gen0_tmr 0x%08x  lp_tmr 0x%08x  clk_en 0x%08x  tr_cfg0 0x%08x\n",
	       readl(kr + KR_GEN0_TMR), readl(kr + KR_LP_TMR),
	       readl(kr + KR_CLK_EN), readl(kr + KR_TR_CFG0));
}

/* Link-pass inhibit timer in AN_GOOD_CHECK, in block clock cycles of 6.4 ns */
#define SPX5_KR_LP_TMR_10MS	1562500
/* Generic timer 0, 500 ms */
#define SPX5_KR_GEN0_TMR_500MS	0x04a817c8
/* Frames counted for each BER measurement during training */
#define SPX5_KR_FRCNT_BER	100
/* Wait after the partner's receiver is ready: 200 training frames */
#define SPX5_KR_WT_TMR_10G	13280
#define SPX5_KR_WT_TMR_25G	5312
/* AN_SM read twice in a row in XMI_DISABLE means the machine is stuck */
#define SPX5_KR_SM_CHECK_MS	100
#define SPX5_KR_MAX_RESTARTS	3

/* LD_ADV1 technology bits, LD_ADV2 FEC bits (IEEE 802.3 clause 73) */
#define SPX5_KR_ADV1_10G_KR	BIT(7)
#define SPX5_KR_ADV1_25G_KR_S	BIT(14)
#define SPX5_KR_ADV1_25G_KR	BIT(15)
#define SPX5_KR_ADV1_MASK	(BIT(5) | BIT(7) | BIT(14) | BIT(15))
#define SPX5_KR_ADV2_RS_REQ	BIT(12)		/* F2 */
#define SPX5_KR_ADV2_R25_REQ	BIT(13)		/* F3, clause 74 at 25G */
#define SPX5_KR_ADV2_FEC_ABLE	BIT(14)		/* F0 */
#define SPX5_KR_ADV2_FEC_REQ	BIT(15)		/* F1 */
#define SPX5_KR_ADV2_MASK	GENMASK(15, 12)

static void kr_rmw(void __iomem *base, u32 reg, u32 val, u32 mask)
{
	clrsetbits_le32(base + reg, mask, val & mask);
}

static u32 kr_rate_code(u32 speed)
{
	return speed == 25000 ? KR_RATE_25G : KR_RATE_10G;
}

void sparx5_kr_disable(void __iomem *base)
{
	kr_rmw(base, KR_AN_CFG0, 0, KR_AN_CFG0_AN_ENABLE);
	writel(0, base + KR_IRQ_MASK);
	writel(0xffffffff, base + KR_IRQ_VEC);
	kr_rmw(base, KR_PMD_STS, 0, KR_PMD_STS_STPROT);
	kr_rmw(base, KR_PMD_CTRL, 0, KR_PMD_CTRL_TR_ENABLE);
	writel(0, base + KR_LD_ADV0);
	kr_rmw(base, KR_TMR_HOLD, 0, KR_TMR_HOLD_LINK_BREAK);
}

void sparx5_kr_arm(struct sparx5_kr *kr, void __iomem *base,
		   const struct sparx5_kr_conf *conf,
		   const struct sparx5_kr_taps *taps)
{
	bool is25 = conf->speed == 25000;
	u32 adv1, adv2;

	memset(kr, 0, sizeof(*kr));
	kr->base = base;
	kr->conf = *conf;
	if (taps)
		kr->taps = *taps;

	/* Stop any negotiation, training and events from before */
	kr_rmw(base, KR_AN_CFG0, 0, KR_AN_CFG0_AN_ENABLE);
	kr_rmw(base, KR_PMD_STS, 0, KR_PMD_STS_STPROT);
	kr_rmw(base, KR_PMD_CTRL, 0, KR_PMD_CTRL_TR_ENABLE);

	/*
	 * The rate the port runs, and the training PRBS for that rate. The
	 * block asks for a change to this rate as soon as negotiation starts,
	 * so it has to be in place before.
	 */
	if (is25)
		kr_rmw(base, KR_TR_CFG0,
		       FIELD_PREP(KR_TR_CFG0_PRBS_SEL, 0) |
		       FIELD_PREP(KR_TR_CFG0_PRBS_SEED, 0x57e),
		       KR_TR_CFG0_PRBS_SEL | KR_TR_CFG0_PRBS_SEED);
	else
		kr_rmw(base, KR_TR_CFG0,
		       FIELD_PREP(KR_TR_CFG0_PRBS_SEL, 4) |
		       FIELD_PREP(KR_TR_CFG0_PRBS_SEED, rand() % 1024),
		       KR_TR_CFG0_PRBS_SEL | KR_TR_CFG0_PRBS_SEED);
	kr_rmw(base, KR_AN_CFG1, FIELD_PREP(KR_AN_CFG1_RATE,
					    kr_rate_code(conf->speed)),
	       KR_AN_CFG1_RATE);

	writel(0xffffffff, base + KR_IRQ_MASK);
	writel(0xffffffff, base + KR_IRQ_VEC);

	/*
	 * Advertise the port's own rate only. A rate change would need the
	 * calendar and the PHY's line side changed with it, which is
	 * sparx5_rate's job, not a negotiation's.
	 */
	writel(1, base + KR_LD_ADV0);	/* selector: IEEE 802.3 */
	adv1 = is25 ? SPX5_KR_ADV1_25G_KR | SPX5_KR_ADV1_25G_KR_S :
		      SPX5_KR_ADV1_10G_KR;
	kr_rmw(base, KR_LD_ADV1, adv1, SPX5_KR_ADV1_MASK);
	/* Clause 91 is never asked for: the host link does not run it */
	adv2 = SPX5_KR_ADV2_FEC_ABLE;
	if (conf->fec_r)
		adv2 |= SPX5_KR_ADV2_FEC_REQ | SPX5_KR_ADV2_R25_REQ;
	kr_rmw(base, KR_LD_ADV2, adv2, SPX5_KR_ADV2_MASK | GENMASK(1, 0));

	kr_rmw(base, KR_AN_CFG1, conf->train ? 0 : KR_AN_CFG1_TR_DISABLE,
	       KR_AN_CFG1_TR_DISABLE);
	kr_rmw(base, KR_AN_CFG1, KR_AN_CFG1_AN_SM_HIST_CLR,
	       KR_AN_CFG1_AN_SM_HIST_CLR);
	kr_rmw(base, KR_AN_CFG1, 0, KR_AN_CFG1_AN_SM_HIST_CLR);

	writel(SPX5_KR_FRCNT_BER, base + KR_FRCNT_BER);
	kr_rmw(base, KR_PMD_CTRL, conf->train ? KR_PMD_CTRL_TR_ENABLE : 0,
	       KR_PMD_CTRL_TR_ENABLE);
	kr_rmw(base, KR_PMD_STS, 0, KR_PMD_STS_TR_FAIL);
	writel(SPX5_KR_GEN0_TMR_500MS, base + KR_GEN0_TMR);
	writel(conf->train ? SPX5_KR_LP_TMR_10MS : 3 * SPX5_KR_LP_TMR_10MS,
	       base + KR_LP_TMR);

	kr->start = get_timer(0);
	kr->last_sm_check = kr->start;
	kr_rmw(base, KR_AN_CFG0, KR_AN_CFG0_AN_ENABLE, KR_AN_CFG0_AN_ENABLE);
	kr_rmw(base, KR_AN_CFG0, KR_AN_CFG0_AN_RESTART, KR_AN_CFG0_AN_RESTART);
}

/*
 * The state machine can stick in XMI_DISABLE; a restart frees it. Checked
 * at an interval so a single pass through the state is not mistaken for it.
 */
static void kr_sm_check(struct sparx5_kr *kr)
{
	u32 sm;

	if (get_timer(kr->last_sm_check) < SPX5_KR_SM_CHECK_MS)
		return;
	kr->last_sm_check = get_timer(0);
	sm = FIELD_GET(KR_AN_SM_STATE, readl(kr->base + KR_AN_SM));
	if (sm != 1) {
		kr->sm_xmit_seen = false;
		return;
	}
	if (kr->sm_xmit_seen)
		kr_rmw(kr->base, KR_AN_CFG0, KR_AN_CFG0_AN_RESTART,
		       KR_AN_CFG0_AN_RESTART);
	kr->sm_xmit_seen = !kr->sm_xmit_seen;
}

void sparx5_kr_train_stop(struct sparx5_kr *kr)
{
	kr_rmw(kr->base, KR_PMD_STS, 0, KR_PMD_STS_STPROT);
}

/* A status report to the partner, with the receiver-ready bit (72.6.10.2.5) */
static void kr_send_status(struct sparx5_kr *kr, u16 sts)
{
	writel(sts | KR_LD_STS_RCVR_RDY, kr->base + KR_LD_STS_RPT);
	kr_rmw(kr->base, KR_FW_MSG, KR_FW_MSG_LDSTAT_VLD, KR_FW_MSG_LDSTAT_VLD);
}

/*
 * Clause-72 training events, respond-only, in the order the reference
 * handles them: the partner trains this end's transmitter, and this end
 * reports its receiver ready from the start rather than train the
 * partner's. Returns SPARX5_KR_RUNNING unless training failed.
 */
static enum sparx5_kr_result kr_train(struct sparx5_kr *kr, u32 irq)
{
	void __iomem *base = kr->base;

	/* Ignored through training, since this end does not train the partner */
	if (kr->training)
		irq &= ~(KR_IRQ_DME_VIOL_0 | KR_IRQ_DME_VIOL_1 |
			 KR_IRQ_REM_RDY_0 | KR_IRQ_FRLOCK_0);

	if (irq & KR_IRQ_AN_XMIT_DISABLE) {
		kr->training = false;
		kr->trained = false;
	}

	if (irq & KR_IRQ_TRAIN) {
		kr->training = true;
		kr->trained = false;
		kr->c0_done = false;
		kr_rmw(base, KR_PMD_STS, KR_PMD_STS_STPROT, KR_PMD_STS_STPROT);
		kr_rmw(base, KR_FW_REQ, KR_FW_REQ_MW_START,
		       KR_FW_REQ_MW_START | KR_FW_REQ_WT_START);
		kr_send_status(kr, 0);
	}

	if ((irq & KR_IRQ_LPCVALID) && kr->training) {
		u16 coef = readl(base + KR_LP_COEF_UPD) & 0xffff;
		bool apply;
		u16 sts;

		sts = sparx5_kr_coef_apply(&kr->taps, &kr->c0_done, coef,
					   kr->conf.speed == 25000, &apply);
		if (apply)
			kr->taps_changed = true;
		kr->coef_updates++;
		kr_send_status(kr, sts);
	}

	/* The partner's receiver is trained: let the wait timer run */
	if ((irq & KR_IRQ_REM_RDY_1) && kr->training) {
		writel(kr->conf.speed == 25000 ? SPX5_KR_WT_TMR_25G :
						  SPX5_KR_WT_TMR_10G,
		       base + KR_WT_TMR);
		kr_rmw(base, KR_FW_REQ, KR_FW_REQ_WT_START,
		       KR_FW_REQ_MW_START | KR_FW_REQ_WT_START);
	}

	/*
	 * Training done. At 25G the lane trained in its 64-bit mode, and the
	 * caller takes it back to 40-bit with the PCS off, clearing STPROT in
	 * between through sparx5_kr_train_stop(): the partner sees the link
	 * down in AN_GOOD_CHECK and waits out its link-fail inhibit timer.
	 */
	if ((irq & KR_IRQ_WT_DONE) && kr->training) {
		kr->training = false;
		kr->trained = true;
		kr_rmw(base, KR_FW_MSG, KR_FW_MSG_TR_DONE, KR_FW_MSG_TR_DONE);
		if (kr->conf.speed == 25000)
			kr->to_40b = true;
		else
			sparx5_kr_train_stop(kr);
	}

	/* The max-wait timer ran out before training completed */
	if ((irq & KR_IRQ_MW_DONE) && kr->training) {
		kr->training = false;
		kr_rmw(base, KR_PMD_STS, KR_PMD_STS_TR_FAIL,
		       KR_PMD_STS_STPROT | KR_PMD_STS_TR_FAIL);
		return SPARX5_KR_FAIL_TRAIN;
	}

	return SPARX5_KR_RUNNING;
}

enum sparx5_kr_result sparx5_kr_poll(struct sparx5_kr *kr, u32 *rate_req)
{
	void __iomem *base = kr->base;
	u32 irq, rate, bp;

	*rate_req = 0;
	kr_sm_check(kr);

	irq = readl(base + KR_IRQ_VEC);
	if (!irq)
		return kr->an_good ? SPARX5_KR_OK : SPARX5_KR_RUNNING;

	/* Hold the link-break timer while the port takes the new rate */
	if (irq & KR_IRQ_AN_RATE)
		kr_rmw(base, KR_TMR_HOLD, KR_TMR_HOLD_LINK_BREAK,
		       KR_TMR_HOLD_LINK_BREAK);
	writel(irq, base + KR_IRQ_VEC);

	/*
	 * Coefficient requests come every few microseconds through training
	 * and would fill the log within it: a run of the same event is kept
	 * as one entry with a count, so what ends a training is still logged.
	 */
	if (kr->log_len && kr->log[kr->log_len - 1].irq == irq &&
	    irq == KR_IRQ_LPCVALID) {
		kr->log[kr->log_len - 1].repeat++;
	} else if (kr->log_len < SPARX5_KR_LOG_LEN) {
		kr->log[kr->log_len].repeat = 0;
		kr->log[kr->log_len].ms = get_timer(kr->start);
		kr->log[kr->log_len].irq = irq;
		kr->log[kr->log_len].cfg1 = readl(base + KR_AN_CFG1);
		kr->log[kr->log_len].sts1 = readl(base + KR_AN_STS1);
		kr->log_len++;
	}

	if (irq & KR_IRQ_AN_XMIT_DISABLE) {
		kr->an_good = false;
		kr->rate_seen = false;
		/* The first one is the restart arm asked for */
		if (kr->xmit_seen && ++kr->restarts > SPX5_KR_MAX_RESTARTS)
			return SPARX5_KR_FAIL_RESTARTS;
		kr->xmit_seen = true;
	}

	/*
	 * Training not enabled: the block still passes through TRAIN, and is
	 * told at once that training is done. The serdes never left its
	 * normal mode, so there is nothing to switch back.
	 */
	if ((irq & KR_IRQ_TRAIN) && !kr->conf.train) {
		kr_rmw(base, KR_PMD_STS, 0, KR_PMD_STS_STPROT);
		kr_rmw(base, KR_FW_MSG, KR_FW_MSG_TR_DONE, KR_FW_MSG_TR_DONE);
	}

	if (kr->conf.train) {
		enum sparx5_kr_result res = kr_train(kr, irq);

		if (res != SPARX5_KR_RUNNING)
			return res;
	}

	if (irq & KR_IRQ_RATE_DET)
		return SPARX5_KR_FAIL_PARALLEL;

	/*
	 * A rate request. Pages are exchanged at 10G whatever the port's own
	 * rate, so the first request is for 10G; once the partner's page
	 * arrives the resolved rate is requested, and with it the FEC.
	 */
	rate = FIELD_GET(KR_IRQ_AN_RATE, irq);
	if (rate) {
		if (!sparx5_kr_rate_speed(rate))
			return SPARX5_KR_FAIL_RATE;
		bp = readl(base + KR_BP_ETH_STS);
		kr->rate = rate;
		kr->rate_seen = true;
		kr->rs_fec = !!(bp & KR_BP_ETH_STS_RS_FEC);
		kr->r_fec = !!(bp & KR_BP_ETH_STS_R_FEC);
		if (kr->rs_fec)
			return SPARX5_KR_FAIL_RS_FEC;
		*rate_req = rate;
	}

	if (irq & KR_IRQ_AN_GOOD)
		kr->an_good = true;

	return kr->an_good ? SPARX5_KR_OK : SPARX5_KR_RUNNING;
}

void sparx5_kr_rate_done(struct sparx5_kr *kr)
{
	kr_rmw(kr->base, KR_FW_MSG, KR_FW_MSG_RATE_DONE, KR_FW_MSG_RATE_DONE);
	kr_rmw(kr->base, KR_TMR_HOLD, 0, KR_TMR_HOLD_LINK_BREAK);
}

u32 sparx5_kr_rate_speed(u32 rate)
{
	switch (rate) {
	case KR_RATE_25G:
	case KR_RATE_25G_S:
		return 25000;
	case KR_RATE_10G:
		return 10000;
	default:
		return 0;
	}
}

const char *sparx5_kr_result_name(enum sparx5_kr_result res)
{
	switch (res) {
	case SPARX5_KR_OK:
		return "negotiated";
	case SPARX5_KR_RUNNING:
		return "timed out";
	case SPARX5_KR_FAIL_RATE:
		return "resolved another rate";
	case SPARX5_KR_FAIL_RS_FEC:
		return "resolved RS-FEC";
	case SPARX5_KR_FAIL_PARALLEL:
		return "partner not negotiating";
	case SPARX5_KR_FAIL_RESTARTS:
		return "kept restarting";
	case SPARX5_KR_FAIL_TRAIN:
		return "training did not complete";
	}
	return "?";
}

void sparx5_kr_show_log(const struct sparx5_kr *kr)
{
	static const char * const bit_names[32] = {
		[31] = "NP_REQ", [30] = "ACK_FINISH", [29] = "ACTV",
		[28] = "LPSVALID", [27] = "LPCVALID", [26] = "WT_DONE",
		[25] = "MW_DONE", [24] = "BER_BUSY_0", [23] = "BER_BUSY_1",
		[22] = "REM_RDY_0", [21] = "REM_RDY_1", [20] = "FRLOCK_0",
		[19] = "FRLOCK_1", [18] = "DME_VIOL_0", [17] = "DME_VIOL_1",
		[16] = "AN_XMIT_DISABLE", [15] = "TRAIN", [14] = "RATE_DET",
		[13] = "CMPL_ACK", [12] = "AN_GOOD", [11] = "LINK_FAIL",
		[10] = "ABD_FAIL", [9] = "ACK_FAIL", [8] = "NP_FAIL",
		[7] = "NP_RX", [6] = "INCP_LINK", [5] = "GEN0_DONE",
		[4] = "GEN1_DONE",
	};
	int i, b;

	for (i = 0; i < kr->log_len; i++) {
		u32 irq = kr->log[i].irq;

		printf("  %5u ms  0x%08x ", kr->log[i].ms, irq);
		for (b = 31; b >= 4; b--)
			if (irq & BIT(b))
				printf(" %s", bit_names[b] ? bit_names[b] : "?");
		if (irq & KR_IRQ_AN_RATE)
			printf(" rate=%s",
			       sparx5_kr_rate_name(irq & KR_IRQ_AN_RATE));
		if (kr->log[i].repeat)
			printf(" (x%u)", kr->log[i].repeat + 1);
		printf("  [cfg1 rate %s, hcd %s]\n",
		       sparx5_kr_rate_name(FIELD_GET(KR_AN_CFG1_RATE,
						     kr->log[i].cfg1)),
		       sparx5_kr_rate_name(FIELD_GET(KR_AN_STS1_LINK_HCD,
						     kr->log[i].sts1)));
	}
	if (kr->log_len == SPARX5_KR_LOG_LEN)
		printf("  (log full)\n");
}
