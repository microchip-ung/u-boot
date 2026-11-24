// SPDX-License-Identifier: GPL-2.0+
/*
 * What an SFP module is, from its SFF-8472 ID EEPROM.
 *
 * Copyright (c) 2026 Microchip Technology Inc.
 */

#include <errno.h>
#include <phy.h>
#include <sfp_id.h>
#include <stdio.h>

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

/* Trailing spaces trimmed, unprintable bytes shown as '.' */
static void sfp_id_str(const char *what, const u8 *b, int len)
{
	int end = len;

	while (end > 0 && (b[end - 1] == ' ' || !b[end - 1]))
		end--;
	printf("  %-8s \"", what);
	for (int i = 0; i < end; i++)
		putc(b[i] >= 0x20 && b[i] < 0x7f ? b[i] : '.');
	printf("\"\n");
}

/*
 * What the module is, for a person: a cable or an optic at 10G and 25G, and
 * a 1G module by its 1000BASE compliance
 */
static const char *sfp_id_kind(const u8 *id, int rate)
{
	bool is25g = rate == SPEED_25000;
	u8 eth = id[SFP_ID_ETH_COMPLIANCE];

	if (sfp_id_is_dac(id, is25g))
		return "direct-attach cable";
	if (rate != SPEED_1000 && sfp_id_is_optical(id, is25g))
		return "optical";
	if (eth & SFP_ETH_1000BASE_T)
		return "1000BASE-T";
	if (eth & SFP_ETH_1000BASE_CX)
		return "1000BASE-CX";
	if (eth & SFP_ETH_1000BASE_LX)
		return "1000BASE-LX";
	if (eth & SFP_ETH_1000BASE_SX)
		return "1000BASE-SX";
	return "kind not recognised";
}

void sfp_id_print(const u8 *id)
{
	int rate = sfp_id_rate(id);

	printf("  id 0x%02x  connector 0x%02x  rate %u Mb/s  copper length %u m\n",
	       id[0], id[SFP_ID_CONNECTOR], id[SFP_ID_NOMINAL_RATE] * 100,
	       id[SFP_ID_COPPER_LENGTH]);
	printf("  compliance %02x %02x %02x %02x %02x %02x %02x %02x  ext 0x%02x\n",
	       id[3], id[4], id[5], id[6], id[7], id[8], id[9], id[10],
	       id[SFP_ID_EXT_COMPLIANCE]);
	printf("  module   %s, %s\n", sfp_id_kind(id, rate),
	       rate == SPEED_25000 ? "runs 25G" : rate == SPEED_10000 ?
	       "runs 10G" : rate == SPEED_1000 ? "runs 1G" : "gives no rate");
	sfp_id_str("vendor", &id[20], 16);
	sfp_id_str("part", &id[40], 16);
	sfp_id_str("rev", &id[56], 4);
	sfp_id_str("serial", &id[68], 16);
}
