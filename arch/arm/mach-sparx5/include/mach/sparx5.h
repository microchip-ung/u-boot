/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Hooks between the Sparx5 SoC drivers and the board.
 */

#ifndef __ASM_ARCH_SPARX5_H
#define __ASM_ARCH_SPARX5_H

/*
 * Board setup the switch's ports need when the switch starts: taking PHYs
 * out of reset, configuring the serial GPIO controller that carries their
 * signals, and the like. The switch driver calls it once its core is up and
 * before it configures any port. Weak, and empty by default.
 */
void sparx5_board_switch_init(void);

#endif /* __ASM_ARCH_SPARX5_H */
