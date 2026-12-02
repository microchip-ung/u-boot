/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * What an SFP module is, from its SFF-8472 ID EEPROM: the bytes of the base
 * page at I2C address 0x50 that give its rate and its kind, and helpers that
 * read them. Code values for the connector and the extended compliance are
 * SFF-8024's.
 *
 * Copyright (c) 2026 Microchip Technology Inc.
 */

#ifndef __SFP_ID_H
#define __SFP_ID_H

#include <linux/bitops.h>
#include <linux/types.h>

#define SFP_ID_I2C_ADDR			0x50

#define SFP_ID_CONNECTOR		2
#define SFP_CONNECTOR_COPPER_PIGTAIL	0x21
#define SFP_ID_10G_COMPLIANCE		3
#define SFP_10GBASE_SR_LR_LRM_ER	GENMASK(7, 4)
#define SFP_ID_ETH_COMPLIANCE		6
#define SFP_ETH_1000BASE_T		BIT(3)
#define SFP_ETH_1000BASE_CX		BIT(2)
#define SFP_ETH_1000BASE_LX		BIT(1)
#define SFP_ETH_1000BASE_SX		BIT(0)
#define SFP_ID_CABLE_TECH		8
#define SFP_CABLE_PASSIVE		BIT(2)
#define SFP_CABLE_ACTIVE		BIT(3)
#define SFP_ID_NOMINAL_RATE		12	/* 100 MBd, 0xff = above 25.4 GBd */
#define SFP_RATE_25G			250
#define SFP_RATE_10G			100
#define SFP_ID_COPPER_LENGTH		18	/* metres, 0 = unspecified */
#define SFP_ID_EXT_COMPLIANCE		36
#define SFP_EXT_25GBASE_SR		0x02
#define SFP_EXT_25GBASE_LR		0x03
#define SFP_EXT_25GBASE_ER		0x04
#define SFP_EXT_25GBASE_CR_S		0x0c
#define SFP_EXT_25GBASE_CR		0x0d

/* The ID bytes the helpers below read, from the start of the base page */
#define SFP_ID_LEN			(SFP_ID_EXT_COMPLIANCE + 1)
/* Those and the module's names, its vendor, part, revision and serial */
#define SFP_ID_INFO_LEN			96

/* Whether @id came from a module: an unanswered read returns all ones */
bool sfp_id_valid(const u8 *id);

/*
 * The fastest Ethernet rate the module runs, from its nominal signalling
 * rate: SPEED_25000 from 25 GBd, SPEED_10000 from 10 GBd, SPEED_1000 below,
 * or -ENOENT when the module gives none.
 */
int sfp_id_rate(const u8 *id);

/* A 1000BASE-T copper module */
bool sfp_id_is_1000base_t(const u8 *id);

/*
 * A direct-attach copper cable: a copper pigtail, a passive or active cable,
 * or, at 25G (@is25g), one whose extended compliance is 25GBASE-CR.
 */
bool sfp_id_is_dac(const u8 *id, bool is25g);

/* An optical module: 25GBASE-SR/LR/ER at 25G (@is25g), or 10GBASE-SR/LR/LRM/ER */
bool sfp_id_is_optical(const u8 *id, bool is25g);

/*
 * Print what @id, SFP_ID_INFO_LEN bytes of the base page, says the module
 * is: its code bytes, its rate and kind, and its names. Each line is
 * indented by two spaces.
 */
void sfp_id_print(const u8 *id);

#endif /* __SFP_ID_H */
