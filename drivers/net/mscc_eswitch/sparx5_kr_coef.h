/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Clause-72 coefficient handling for a Sparx5 25G lane at 10G and 25G.
 *
 * Copyright (c) 2026 Microchip Technology Inc.
 */

#ifndef _SPARX5_KR_COEF_H_
#define _SPARX5_KR_COEF_H_

#ifdef __UBOOT__
#include <linux/bitops.h>
#include <linux/types.h>
#else
#include <stdbool.h>
#include <stdint.h>
typedef uint16_t u16;
typedef uint32_t u32;
#define BIT(n)	(1U << (n))
#endif

/* A tap's status in a clause-72 status report (IEEE 802.3 72.6.10.2.5) */
enum sparx5_kr_coef_sts {
	SPARX5_KR_COEF_NOT_UPDATED,
	SPARX5_KR_COEF_UPDATED,
	SPARX5_KR_COEF_MIN,
	SPARX5_KR_COEF_MAX,
};

/* The lane's transmit taps, in the units sparx5_serdes_kr_tap_set() takes */
struct sparx5_kr_taps {
	int amp;	/* amplitude code, C0 */
	int dly;	/* post-cursor, CP1, 0-31 */
	int adv;	/* pre-cursor, CM1, 0-15 */
};

/*
 * Apply a link partner's coefficient update @coef (IEEE 802.3 72.6.10.2.3)
 * to @taps, one tap at a time, and return the status report's tap fields.
 * @rate25g picks the lane's 25G algorithm, otherwise its 10G one. *@apply is
 * set when @taps changed and has to be written to the lane. @c0_done carries
 * over from one request to the next and is cleared by a PRESET or INIT;
 * start it false. The 25G algorithm does not use it.
 */
u16 sparx5_kr_coef_apply(struct sparx5_kr_taps *taps, bool *c0_done, u16 coef,
			 bool rate25g, bool *apply);

#endif /* _SPARX5_KR_COEF_H_ */
