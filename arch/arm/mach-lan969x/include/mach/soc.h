/*
 * Copyright (C) 2023 Microchip Technology Inc. and its subsidiaries.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _LAN969X_SOC_H_
#define _LAN969X_SOC_H_

#include <asm/types.h>
#include <linux/types.h>

typedef enum {
	BOOT_SOURCE_EMMC = 0,
	BOOT_SOURCE_QSPI,
	BOOT_SOURCE_SDMMC,
	BOOT_SOURCE_NONE
} boot_source_type_t;

phys_size_t tfa_get_dram_size(void);

boot_source_type_t tfa_get_boot_source(void);

int tfa_get_board_number(void);

phys_size_t tfa_get_sram_info(int ix, phys_addr_t *start);

/* The board: whether it has DDR, true unless it says otherwise */
bool lan969x_board_has_ddr(void);

/*
 * The board's setup the switch's ports need when the switch starts, such as
 * PHYs to take out of reset. The switch driver calls it once its core is up
 * and before it configures any port. Weak, and empty by default.
 */
void sparx5_board_switch_init(void);

/* The on-chip OTP */
void lan969x_otp_init(void);
bool lan969x_otp_get_mac(u8 *mac);
bool lan969x_otp_get_pcb(u16 *pcb);
bool lan969x_otp_get_mac_count(char *mac_count);
bool lan969x_otp_get_partid(char *part);
bool lan969x_otp_get_serial_number(char *serial);

#endif /* _LAN969X_SOC_H_ */
