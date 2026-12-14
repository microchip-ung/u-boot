/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Sparx5 clause-73 autonegotiation and clause-72 KR training
 *
 * Copyright (c) 2026 Microchip Technology Inc.
 */

#ifndef _SPARX5_KR_H_
#define _SPARX5_KR_H_

#include <linux/types.h>

#include "sparx5_kr_coef.h"

#define SPARX5_KR_LOG_LEN	32

/* What the caller asks of one negotiation */
struct sparx5_kr_conf {
	u32 speed;		/* Mbit/s: 10000 or 25000, the only rate advertised */
	bool fec_r;		/* request clause 74 */
	bool train;		/* clause-72 training; false leaves it disabled */
};

/* One event vector as read, with the time it was read */
struct sparx5_kr_event {
	u32 ms;
	u32 irq;
	u32 cfg1;	/* AN_CFG1 when the event was read */
	u32 sts1;	/* AN_STS1, the negotiated HCD */
	u16 repeat;	/* times the same event came again straight after */
};

/* Per-port state between sparx5_kr_arm() and the end of the negotiation */
struct sparx5_kr {
	void __iomem *base;
	struct sparx5_kr_conf conf;
	ulong start;		/* get_timer() at arm */
	bool an_good;		/* the block reached AN_GOOD */
	bool rate_seen;		/* a rate was resolved */
	u32 rate;		/* KR_RATE_* resolved */
	bool r_fec;		/* clause 74 resolved */
	bool rs_fec;		/* clause 91 resolved */
	bool sm_xmit_seen;	/* AN_SM read XMI_DISABLE on the last check */
	ulong last_sm_check;
	int restarts;		/* AN_XMIT_DISABLE seen after the first */
	bool xmit_seen;		/* the first AN_XMIT_DISABLE, which arm caused */
	/*
	 * Clause-72 training, respond-only: the partner trains, and this end
	 * steps its own transmit taps as asked. @taps is where they stand;
	 * @taps_changed is set when a request moved them and the lane has to
	 * be written. @trained once the wait timer after training has run out.
	 */
	struct sparx5_kr_taps taps;
	bool taps_changed;
	bool c0_done;
	bool training;
	bool trained;
	bool to_40b;		/* trained at 25G: the lane goes back to 40-bit */
	int coef_updates;	/* requests answered */
	int log_len;
	struct sparx5_kr_event log[SPARX5_KR_LOG_LEN];
};

/* Why a negotiation ended without completing; SPARX5_KR_OK while it runs */
enum sparx5_kr_result {
	SPARX5_KR_OK,
	SPARX5_KR_RUNNING,
	SPARX5_KR_FAIL_RATE,		/* resolved a rate other than asked */
	SPARX5_KR_FAIL_RS_FEC,		/* resolved clause 91, which the host link does not run */
	SPARX5_KR_FAIL_PARALLEL,	/* the partner is not negotiating */
	SPARX5_KR_FAIL_RESTARTS,	/* negotiation kept restarting */
	SPARX5_KR_FAIL_TRAIN,		/* training ran out of time (max-wait timer) */
};

/*
 * Start a negotiation on the block, with the port's PCS and serdes already
 * configured at conf->speed. With conf->train, @taps are the lane's transmit
 * taps as they stand, which training steps from.
 */
void sparx5_kr_arm(struct sparx5_kr *kr, void __iomem *base,
		   const struct sparx5_kr_conf *conf,
		   const struct sparx5_kr_taps *taps);

/*
 * Read and acknowledge the block's events and answer them. Returns
 * SPARX5_KR_RUNNING until the block reaches AN_GOOD (SPARX5_KR_OK) or the
 * negotiation fails.
 *
 * *rate_req is set to a KR_RATE_* code when the block asks for the port to
 * run at that rate: it exchanges pages at 10G, and asks for the resolved
 * rate once the partner's page arrives. The caller moves the port's PCS and
 * serdes there, with the FEC that request resolved, in kr->r_fec, and calls
 * sparx5_kr_rate_done().
 */
enum sparx5_kr_result sparx5_kr_poll(struct sparx5_kr *kr, u32 *rate_req);

/*
 * Acknowledge a rate request from sparx5_kr_poll(), once the port's PCS
 * and serdes run at that rate, and release the link-break timer.
 */
void sparx5_kr_rate_done(struct sparx5_kr *kr);

/*
 * End training protocol (STPROT) on the block. sparx5_kr_poll() does it
 * itself at 10G; at 25G it sets kr->to_40b instead, and the caller does it
 * with the port's PCS off, before taking the lane back to 40-bit.
 */
void sparx5_kr_train_stop(struct sparx5_kr *kr);

/* Mbit/s of a KR_RATE_* request; 0 for a rate the host link cannot run */
u32 sparx5_kr_rate_speed(u32 rate);

/* Stop negotiating and return the block to idle; the link runs forced */
void sparx5_kr_disable(void __iomem *base);

/* Print the block's negotiation state, read-only */
void sparx5_kr_show(void __iomem *base, int port);

/* Print the events recorded since arm */
void sparx5_kr_show_log(const struct sparx5_kr *kr);

const char *sparx5_kr_result_name(enum sparx5_kr_result res);

#endif /* _SPARX5_KR_H_ */
