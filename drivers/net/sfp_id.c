// SPDX-License-Identifier: GPL-2.0+
/*
 * What an SFP module is, from its SFF-8472 ID EEPROM.
 *
 * Copyright (c) 2026 Microchip Technology Inc.
 */

#include <errno.h>
#include <phy.h>
#include <sfp_id.h>

bool sfp_id_valid(const u8 *id)
{
	return id[SFP_ID_CONNECTOR] != 0xff;
}

/*
 * With the reference's thresholds. 0xff, a rate above what the byte holds,
 * counts as 25G, as SFF-8472 reserves it for rates beyond 25.4 GBd.
 */
int sfp_id_rate(const u8 *id)
{
	u8 rate = id[SFP_ID_NOMINAL_RATE];

	if (!rate)
		return -ENOENT;
	if (rate >= SFP_RATE_25G)
		return SPEED_25000;
	if (rate >= SFP_RATE_10G)
		return SPEED_10000;
	return SPEED_1000;
}

bool sfp_id_is_1000base_t(const u8 *id)
{
	return !!(id[SFP_ID_ETH_COMPLIANCE] & SFP_ETH_1000BASE_T);
}

bool sfp_id_is_dac(const u8 *id, bool is25g)
{
	u8 ext = id[SFP_ID_EXT_COMPLIANCE];

	return id[SFP_ID_CONNECTOR] == SFP_CONNECTOR_COPPER_PIGTAIL ||
	       id[SFP_ID_CABLE_TECH] & (SFP_CABLE_PASSIVE | SFP_CABLE_ACTIVE) ||
	       (is25g && (ext == SFP_EXT_25GBASE_CR_S ||
			  ext == SFP_EXT_25GBASE_CR));
}

bool sfp_id_is_optical(const u8 *id, bool is25g)
{
	u8 ext = id[SFP_ID_EXT_COMPLIANCE];

	if (is25g && (ext == SFP_EXT_25GBASE_SR || ext == SFP_EXT_25GBASE_LR ||
		      ext == SFP_EXT_25GBASE_ER))
		return true;

	return !!(id[SFP_ID_10G_COMPLIANCE] & SFP_10GBASE_SR_LR_LRM_ER);
}
