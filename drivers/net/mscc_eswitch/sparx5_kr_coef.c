// SPDX-License-Identifier: GPL-2.0+
/*
 * Clause-72 coefficient handling for a Sparx5 25G lane: how a link partner's
 * request to step one transmit tap moves the lane's post-cursor (CP1,
 * TAP_DLY), main (C0, the amplitude code) and pre-cursor (CM1, TAP_ADV), and
 * the status reported back.
 *
 * Ported from the reference software's two algorithms for the lane. At 10G
 * each tap's step depends on where the amplitude code and post-cursor stand,
 * and the result is held to limits that tighten as the amplitude rises; at
 * 25G each tap steps by a fixed amount within its own range. It is
 * arithmetic only, so it builds outside U-Boot as well, to be checked
 * against the reference on a host.
 *
 * Copyright (c) 2026 Microchip Technology Inc.
 */

#include "sparx5_kr_coef.h"

static bool kr_between(int v, int lo, int hi)
{
	return v >= lo && v <= hi;
}

/* The most the two cursors may add up to at an amplitude code, 99 for no limit */
static int kr_cursor_sum_max(int amp)
{
	if (amp >= 86 && amp <= 94)
		return 37;
	if (amp >= 61 && amp <= 85)
		return 36;
	if (amp >= 44 && amp <= 60)
		return 35;
	if (amp >= 30 && amp <= 43)
		return 34;
	if (amp >= 18 && amp <= 29)
		return 33;
	if (amp >= 16 && amp <= 17)
		return 32;
	return 99;
}

/* A request's tap: bits 13 and 12 are PRESET and INIT, each 2-bit field a tap */
enum kr_tap {
	KR_TAP_PRESET,
	KR_TAP_INIT,
	KR_TAP_CM1,
	KR_TAP_C0,
	KR_TAP_CP1,
};

enum kr_act {
	KR_ACT_HOLD,
	KR_ACT_INCR,
	KR_ACT_DECR,
};

static enum kr_tap kr_coef_tap(u16 coef)
{
	if (coef & BIT(13))
		return KR_TAP_PRESET;
	if (coef & BIT(12))
		return KR_TAP_INIT;
	if (coef & 0x3)
		return KR_TAP_CM1;
	if (coef & 0xc)
		return KR_TAP_C0;
	if (coef & 0x30)
		return KR_TAP_CP1;
	return KR_TAP_CM1;
}

static enum kr_act kr_coef_act(u16 coef)
{
	u32 field = 0;

	if (coef & 0x3)
		field = coef & 0x3;
	else if (coef & 0xc)
		field = (coef >> 2) & 3;
	else if (coef & 0x30)
		field = (coef >> 4) & 3;

	if (field == 1)
		return KR_ACT_INCR;
	if (field == 2)
		return KR_ACT_DECR;
	return KR_ACT_HOLD;
}

/* The status of the first tap field set in a report, C0 before CP1 before CM1 */
static enum sparx5_kr_coef_sts kr_coef_sts(u16 sts)
{
	u32 field = 0;

	if (sts & 0xc)
		field = (sts >> 2) & 3;
	else if (sts & 0x30)
		field = (sts >> 4) & 3;
	else if (sts & 0x3)
		field = sts & 0x3;
	return field;
}

/* A tap's status in its place in the report */
static u16 kr_sts_place(enum kr_tap tap, enum sparx5_kr_coef_sts sts, u16 preset)
{
	if (tap == KR_TAP_PRESET || tap == KR_TAP_INIT)
		return preset;
	if (tap == KR_TAP_CP1)
		return sts << 4;
	if (tap == KR_TAP_C0)
		return sts << 2;
	return sts;
}

/*
 * One step, or with @verify only the limit checks on the values given.
 * Returns whether the values are within the limits (the reference's "status
 * code" is UPDATED); *@status_out gets this tap's status in the report.
 */
static bool kr_coef_calc(struct sparx5_kr_taps *t, bool *c0_done, u16 coef,
			 u16 *status_out, bool verify)
{
	int amp = t->amp, dly = t->dly, adv = t->adv;
	/*
	 * Unsigned, as the reference has them, so a limit compared with a
	 * negative tap reads it as above the limit
	 */
	u32 d_amp = 0, d_dly = 0, d_adv = 0, adv_dly_sum = 99, tap_adv_max = 99;
	enum sparx5_kr_coef_sts status = SPARX5_KR_COEF_UPDATED;
	enum kr_tap tap = kr_coef_tap(coef);
	enum kr_act act = kr_coef_act(coef);
	bool in_range = true;

	switch (tap) {
	case KR_TAP_PRESET:
		amp = 80;
		adv = 0;
		dly = 0;
		*c0_done = false;
		*status_out = SPARX5_KR_COEF_UPDATED << 4 |
			      SPARX5_KR_COEF_MAX << 2 | SPARX5_KR_COEF_UPDATED;
		break;
	case KR_TAP_INIT:
		amp = 80;
		adv = 4;
		dly = 22;
		*c0_done = false;
		*status_out = SPARX5_KR_COEF_UPDATED << 4 |
			      SPARX5_KR_COEF_UPDATED << 2 | SPARX5_KR_COEF_UPDATED;
		break;
	case KR_TAP_CP1:
		if (act == KR_ACT_HOLD) {
			status = SPARX5_KR_COEF_NOT_UPDATED;
			break;
		}
		/* Each row's post-cursor range as the reference gives it */
		if (amp >= 16 && amp <= 35) {
			if (kr_between(dly, 0, 31)) {
				d_amp = 3; d_dly = 3;
			}
		} else if (amp >= 36 && amp <= 48) {
			if (kr_between(dly, 0, 9)) {
				d_amp = 4; d_dly = 3;
			} else if (kr_between(dly, 10, 31)) {
				d_amp = 3; d_dly = 2;
			}
		} else if (amp >= 49 && amp <= 58) {
			if (kr_between(dly, 0, 4)) {
				d_amp = 4; d_dly = 3;
			} else if (kr_between(dly, 5, 31)) {
				d_amp = 3; d_dly = 2;
			}
		} else if (amp >= 59 && amp <= 66) {
			if (kr_between(dly, 0, 31)) {
				d_amp = 3; d_dly = 2;
			}
		} else if (amp >= 67 && amp <= 70) {
			if (kr_between(dly, 0, 17)) {
				d_amp = 3; d_dly = 2;
			} else if (kr_between(dly, 18, 31)) {
				d_amp = 2; d_dly = 1;
			}
		} else if (amp >= 71 && amp <= 76) {
			if (kr_between(dly, 0, 18)) {
				d_amp = 3; d_dly = 2; adv_dly_sum = 28;
			} else if (kr_between(dly, 19, 31)) {
				d_amp = 2; d_dly = 1; adv_dly_sum = 28;
			}
		} else if (amp >= 77 && amp <= 82) {
			if (kr_between(dly, 0, 31)) {
				d_amp = 3; d_dly = 2; adv_dly_sum = 28;
			}
		} else if (amp >= 83 && amp <= 88) {
			if (kr_between(dly, 0, 31)) {
				d_amp = 2; d_dly = 2;
				adv_dly_sum = *c0_done ? dly + dly : 17;
			}
		} else if (amp >= 89 && amp <= 94) {
			if (kr_between(dly, 0, 31)) {
				d_amp = 1; d_dly = 1; tap_adv_max = 13;
			}
		}
		if (!verify) {
			dly += act == KR_ACT_INCR ? -d_dly : d_dly;
			amp += act == KR_ACT_INCR ? -d_amp : d_amp;
		}
		if (amp < 16)
			status = SPARX5_KR_COEF_MAX;
		else if (amp > 94)
			status = SPARX5_KR_COEF_MIN;
		else if (dly < 0)
			status = SPARX5_KR_COEF_MAX;
		else if (dly > 31)
			status = SPARX5_KR_COEF_MIN;
		else if (adv > tap_adv_max)
			status = act == KR_ACT_INCR ? SPARX5_KR_COEF_MAX :
						      SPARX5_KR_COEF_MIN;
		else if (adv + dly > adv_dly_sum)
			status = SPARX5_KR_COEF_MIN;
		break;
	case KR_TAP_C0:
		*c0_done = true;
		if (act == KR_ACT_HOLD) {
			status = SPARX5_KR_COEF_NOT_UPDATED;
			break;
		}
		if (amp >= 16 && amp <= 28) {
			if (kr_between(dly, 0, 12)) {
				d_amp = 5; d_dly = 0;
			} else if (kr_between(dly, 13, 31)) {
				d_amp = 5; d_dly = 1;
			}
		} else if (amp >= 29 && amp <= 55) {
			if (kr_between(dly, 0, 9)) {
				d_amp = 4; d_dly = 0;
			} else if (kr_between(dly, 10, 31)) {
				d_amp = 3; d_dly = 1;
			}
		} else if (amp >= 56 && amp <= 71) {
			if (kr_between(dly, 0, 9)) {
				d_amp = 3; d_dly = 0;
			} else if (kr_between(dly, 10, 31)) {
				d_amp = 2; d_dly = 1;
			}
		} else if (amp >= 72 && amp <= 78) {
			if (kr_between(dly, 0, 12)) {
				d_amp = 3; d_dly = 0;
			} else if (kr_between(dly, 13, 31)) {
				d_amp = 2; d_dly = 1;
			}
		} else if (amp >= 79 && amp <= 84) {
			if (kr_between(dly, 0, 18)) {
				d_amp = 3; d_dly = 0; adv_dly_sum = 27;
			} else if (kr_between(dly, 19, 31)) {
				d_amp = 2; d_dly = 1;
			}
		} else if (amp >= 85 && amp <= 94) {
			if (kr_between(dly, 0, 31)) {
				d_amp = 2; d_dly = 0; adv_dly_sum = 25;
			}
		}
		if (!verify) {
			dly += act == KR_ACT_INCR ? -d_dly : d_dly;
			amp += act == KR_ACT_INCR ? d_amp : -d_amp;
		}
		if (amp < 16)
			status = SPARX5_KR_COEF_MIN;
		else if (amp > 94)
			status = SPARX5_KR_COEF_MAX;
		else if (dly < 0)
			status = SPARX5_KR_COEF_MAX;
		else if (dly > 31)
			status = SPARX5_KR_COEF_MIN;
		else if (adv + dly > adv_dly_sum)
			status = act == KR_ACT_INCR ? SPARX5_KR_COEF_MAX :
						      SPARX5_KR_COEF_MIN;
		break;
	case KR_TAP_CM1:
		if (act == KR_ACT_HOLD) {
			status = SPARX5_KR_COEF_NOT_UPDATED;
			break;
		}
		if (amp >= 16 && amp <= 47) {
			if (kr_between(dly, 0, 8)) {
				d_amp = 3; d_adv = 3; d_dly = 0;
			} else if (kr_between(dly, 9, 31)) {
				d_amp = 2; d_adv = 3; d_dly = 1;
			}
		} else if (amp >= 48 && amp <= 53) {
			if (kr_between(dly, 0, 8)) {
				d_amp = 4; d_adv = 3; d_dly = 0;
			} else if (kr_between(dly, 9, 31)) {
				d_amp = 3; d_adv = 3; d_dly = 1;
			}
		} else if (amp >= 54 && amp <= 69) {
			/*
			 * As the reference has it: the second row covers a
			 * post-cursor of 31 only, so 21-30 step nothing. Most
			 * likely 21-31 was meant; kept until that is confirmed.
			 */
			if (kr_between(dly, 0, 20)) {
				d_amp = 3; d_adv = 2; d_dly = 0;
			} else if (kr_between(dly, 31, 31)) {
				d_amp = 2; d_adv = 2; d_dly = 1;
			}
		} else if (amp >= 70 && amp <= 74) {
			if (kr_between(dly, 0, 17)) {
				d_amp = 3; d_adv = 2; d_dly = 0;
			} else if (kr_between(dly, 18, 31)) {
				d_amp = 2; d_adv = 2; d_dly = 1;
			}
		} else if (amp >= 75 && amp <= 82) {
			if (kr_between(dly, 0, 31)) {
				d_amp = 3; d_adv = 2; d_dly = 0; adv_dly_sum = 27;
			}
		} else if (amp >= 83 && amp <= 90) {
			if (kr_between(dly, 0, 31)) {
				d_amp = 2; d_adv = 2; d_dly = 0; adv_dly_sum = 17;
			}
		} else if (amp >= 91 && amp <= 94) {
			if (kr_between(dly, 0, 31)) {
				d_amp = 1; d_adv = 1; d_dly = 0; tap_adv_max = 13;
			}
		}
		if (!verify) {
			dly += act == KR_ACT_INCR ? d_dly : -d_dly;
			amp += act == KR_ACT_INCR ? -d_amp : d_amp;
			adv += act == KR_ACT_INCR ? -d_adv : d_adv;
		}
		if (amp < 16)
			status = SPARX5_KR_COEF_MAX;
		else if (amp > 94)
			status = SPARX5_KR_COEF_MIN;
		else if (dly < 0)
			status = SPARX5_KR_COEF_MIN;
		else if (dly > 31)
			status = SPARX5_KR_COEF_MAX;
		else if (adv < 0)
			status = SPARX5_KR_COEF_MAX;
		else if (adv + dly > adv_dly_sum)
			status = act == KR_ACT_INCR ? SPARX5_KR_COEF_MAX :
						      SPARX5_KR_COEF_MIN;
		else if (adv > tap_adv_max)
			status = act == KR_ACT_INCR ? SPARX5_KR_COEF_MAX :
						      SPARX5_KR_COEF_MIN;
		break;
	}

	if (status != SPARX5_KR_COEF_UPDATED &&
	    status != SPARX5_KR_COEF_NOT_UPDATED)
		in_range = false;

	/* Limits common to every tap, on the sum of the two cursors */
	if (status == SPARX5_KR_COEF_UPDATED && adv + dly > kr_cursor_sum_max(amp)) {
		status = SPARX5_KR_COEF_MIN;
		in_range = false;
	}

	*status_out = kr_sts_place(tap, status, *status_out);
	t->amp = amp;
	t->dly = dly;
	t->adv = adv;
	return in_range;
}

/*
 * The same at 25G, where the reference steps each tap on its own: the
 * post-cursor and pre-cursor by 2, the amplitude code by 1 within 48-94, with
 * no limit on the two cursors together and nothing carried from one request
 * to the next.
 */
static bool kr_coef_calc_25g(struct sparx5_kr_taps *t, u16 coef,
			     u16 *status_out, bool verify)
{
	int amp = t->amp, dly = t->dly, adv = t->adv;
	enum sparx5_kr_coef_sts status = SPARX5_KR_COEF_UPDATED;
	enum kr_tap tap = kr_coef_tap(coef);
	enum kr_act act = kr_coef_act(coef);

	switch (tap) {
	case KR_TAP_PRESET:
		amp = 80;
		adv = 0;
		dly = 0;
		*status_out = SPARX5_KR_COEF_UPDATED << 4 |
			      SPARX5_KR_COEF_MAX << 2 | SPARX5_KR_COEF_UPDATED;
		break;
	case KR_TAP_INIT:
		amp = 80;
		adv = 4;
		dly = 22;
		*status_out = SPARX5_KR_COEF_UPDATED << 4 |
			      SPARX5_KR_COEF_UPDATED << 2 | SPARX5_KR_COEF_UPDATED;
		break;
	case KR_TAP_CP1:
		if (act == KR_ACT_HOLD) {
			status = SPARX5_KR_COEF_NOT_UPDATED;
			break;
		}
		if (!verify && kr_between(dly, 0, 31))
			dly += act == KR_ACT_INCR ? -2 : 2;
		if (dly < 0)
			status = SPARX5_KR_COEF_MAX;
		else if (dly > 31)
			status = SPARX5_KR_COEF_MIN;
		break;
	case KR_TAP_C0:
		if (act == KR_ACT_HOLD) {
			status = SPARX5_KR_COEF_NOT_UPDATED;
			break;
		}
		if (!verify && kr_between(amp, 48, 94))
			amp += act == KR_ACT_INCR ? 1 : -1;
		if (amp < 48)
			status = SPARX5_KR_COEF_MIN;
		else if (amp > 94)
			status = SPARX5_KR_COEF_MAX;
		break;
	case KR_TAP_CM1:
		if (act == KR_ACT_HOLD) {
			status = SPARX5_KR_COEF_NOT_UPDATED;
			break;
		}
		if (!verify && kr_between(adv, 0, 15))
			adv += act == KR_ACT_INCR ? -2 : 2;
		if (adv < 0)
			status = SPARX5_KR_COEF_MAX;
		else if (adv > 15)
			status = SPARX5_KR_COEF_MIN;
		break;
	}

	/*
	 * The reference sets no limit on the two cursors together at 25G, and
	 * a partner that keeps stepping one of them takes the lane to where its
	 * own receiver loses the training frames: on the bench the LAN8044
	 * stopped requesting, and timed out, at a pre-cursor of 10-12 and a
	 * post-cursor of 28-30. Hold the sum to the limit the 25G lane has at
	 * 10G, so the partner is told the tap is at its minimum instead.
	 */
	if (status == SPARX5_KR_COEF_UPDATED &&
	    (tap == KR_TAP_CP1 || tap == KR_TAP_CM1) &&
	    adv + dly > kr_cursor_sum_max(amp))
		status = SPARX5_KR_COEF_MIN;

	*status_out = kr_sts_place(tap, status, *status_out);
	t->amp = amp;
	t->dly = dly;
	t->adv = adv;
	return status != SPARX5_KR_COEF_MIN && status != SPARX5_KR_COEF_MAX;
}

/*
 * One tap's request, stepped and then the result checked against the limits
 * of where it landed. Applied only when the tap updated, or for PRESET and
 * INIT.
 */
static u16 kr_coef_one(struct sparx5_kr_taps *taps, bool *c0_done, u16 coef,
		       bool rate25g, bool *apply)
{
	struct sparx5_kr_taps t = *taps;
	enum kr_tap tap = kr_coef_tap(coef);
	u16 sts = 0;

	if (rate25g) {
		if (kr_coef_calc_25g(&t, coef, &sts, false))
			kr_coef_calc_25g(&t, coef, &sts, true);
	} else if (kr_coef_calc(&t, c0_done, coef, &sts, false)) {
		kr_coef_calc(&t, c0_done, coef, &sts, true);
	}

	if (kr_coef_sts(sts) == SPARX5_KR_COEF_UPDATED ||
	    tap == KR_TAP_PRESET || tap == KR_TAP_INIT) {
		*taps = t;
		*apply = true;
	}
	return sts;
}

u16 sparx5_kr_coef_apply(struct sparx5_kr_taps *taps, bool *c0_done, u16 coef,
			 bool rate25g, bool *apply)
{
	u16 sts = 0;

	*apply = false;
	if (coef & 0xf000)
		return kr_coef_one(taps, c0_done, coef & 0xf000, rate25g,
				   apply);
	if (coef & 0x3)
		sts |= kr_coef_one(taps, c0_done, coef & 0x3, rate25g, apply);
	if (coef & 0xc)
		sts |= kr_coef_one(taps, c0_done, coef & 0xc, rate25g, apply);
	if (coef & 0x30)
		sts |= kr_coef_one(taps, c0_done, coef & 0x30, rate25g, apply);
	return sts;
}
