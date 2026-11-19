// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * A minimal board built on the Sparx5 SoC alone, as a template for a board of
 * one's own. The SoC code in arch/arm/mach-sparx5/ does everything else: the
 * memory map, caches, DDR from the devicetree, the second CPU, the SPI NOR's
 * chip-select ownership and the boot0 hook.
 *
 * Copyright (c) 2026 Microchip Technology Inc.
 */

#include <init.h>

int board_init(void)
{
	return 0;
}

/*
 * A board whose switch ports need setup when the switch starts -- PHYs to
 * take out of reset, or a serial GPIO controller carrying their signals --
 * implements sparx5_board_switch_init() from <asm/arch/sparx5.h>. This one's
 * PHY needs none, so it keeps the empty default.
 */
