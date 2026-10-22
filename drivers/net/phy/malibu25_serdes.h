/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * SerDes configuration constants for the Microchip LAN8044 (Malibu-25) 25G
 * quad PHY.
 *
 * These are magic values characterised per line rate and per attached media;
 * they are not derived from anything the driver can compute. The per-rate set
 * configures the CMU (PLL, dividers, VCO) and the lane datapath; the per-media
 * set carries only the TX pre-emphasis taps and RX equalisation, which depend
 * on the insertion loss of what is plugged in.
 */

#ifndef _MALIBU25_SERDES_H_
#define _MALIBU25_SERDES_H_

#include "malibu25.h"

/* Per-line-rate SerDes constants. Field names follow the register field they
 * drive, so each one can be traced to its CMU_xx / LANE_xx bitfield.
 */
struct malibu25_serdes_conf {
	u8 r_dwidthctrl_from_hwt;
	u8 r_reg_manual;
	u8 cfg_common_reserve;
	u8 cfg_en_dummy;
	u8 cfg_pll_reserve_3_0;
	u8 l0_cfg_txcal_en;
	u8 l0_cfg_tx_reserve_15_8;
	u8 l0_cfg_tx_reserve_7_0;
	u8 cfg_pll_lol_set;
	u8 cfg_i_vco_3_0;
	u8 cfg_icp_base_sel_3_0;
	u8 cfg_icp_sel_2_0;
	u8 cfg_rsel_2_0;
	u8 r_dwidthctrl_2_0;
	u8 r_txfifo_ck_div_pmad_2_0;
	u8 r_rxfifo_ck_div_pmad_2_0;
	u8 cfg_vco_div_mode_1_0;
	u8 cfg_pre_divsel_1_0;
	u8 cfg_sel_div_3_0;
	u8 r_multi_lane_mode;
	u8 ln_cfg_pma_tx_ck_bitwidth_2_0;
	u8 ln_cfg_tx_prediv_1_0;
	u8 ln_cfg_rxdiv_sel_2_0;
	u8 ln_cfg_tx_subrate_2_0;
	u8 ln_cfg_rx_subrate_2_0;
	u8 ln_cfg_erramp_pd;
	u8 ln_cfg_ecdr_pd;
	u8 ln_cfg_itx_ipdriver_base_2_0;
	u8 ln_cfg_dmux_pd;
	u8 ln_cfg_pd_cml;
	u8 ln_cfg_pd_driver;
	u8 ln_cfg_rx_reg_pu;
	u8 ln_cfg_pd_rms_det;
	u8 ln_cfg_dcdr_pd;
	u8 ln_cfg_pd_sq;
	u8 ln_cfg_iscan_en;
	u8 ln_cfg_en_fast_iscan;
	u8 ln_cfg_dmux_clk_pd;
	u8 ln_cfg_pi_en;
	u8 ln_cfg_pd_ctle;
	u8 ln_cfg_summer_en;
	u8 ln_cfg_pmad_ck_pd;
	u8 ln_cfg_pd_clk;
	u8 ln_cfg_filter2nd_yz_6_0;
	u8 ln_cfg_tx_reserve_15_8;
	u8 ln_cfg_tx_reserve_7_0;
	u8 ln_cfg_bw_1_0;
	u8 ln_cfg_txcal_man_en;
	u8 ln_cfg_txcal_shift_code_5_0;
	u8 ln_cfg_txcal_valid_sel_3_0;
	u8 ln_cfg_cdr_kf_2_0;
	/*
	 * Receive CDR bandwidth. 0x03 at every rate, not the reference
	 * presets' 0x04 (25G, 1G) and 0x02 (10G): the PHY's own erratum
	 * requires it, since the CDR otherwise occasionally fails to lock.
	 * The resulting link fault is forwarded to the other side, so the
	 * channel stays down at both ends while each PCS reports lock.
	 * Erratum: UNG_MALIBU_25G-2535 ("Link/Remote Fault Forwarding causes
	 * spurious link behavior").
	 */
	u8 ln_cfg_cdr_m_7_0;
	u8 ln_cfg_pi_bw_3_0;
	u8 ln_cfg_dis_2ndorder;
	u8 ln_cfg_ctle_rstn;
	u8 ln_cfg_rx_reserve_7_0;
	u8 ln_cfg_rx_reserve_15_8;
	u8 ln_cfg_rxterm_2_0;
	u8 ln_cfg_sum_setcm_en;
	u8 ln_cfg_init_pos_iscan_6_0;
	u8 ln_cfg_init_pos_ipi_6_0;
	u8 ln_cfg_dfedig_m_2_0;
	u8 ln_cfg_en_dfedig;
	u8 ln_cfg_cdrck_en;
};

/* Per-media TX tap and RX equalisation settings. Only the fields the bring-up
 * sequence consumes are kept; the reference also carries pin-control and
 * duplicate tap values used solely by the KR training path.
 */
struct malibu25_media_conf {
	u8 ln_cfg_en_adv;
	u8 ln_cfg_en_main;
	u8 ln_cfg_en_dly;
	u8 ln_cfg_tap_adv_3_0;
	u8 ln_cfg_tap_main;
	u8 ln_cfg_tap_dly_4_0;
	u8 cfg_vga_ctrl_bypass_4_0;
	u8 cfg_eqr_force;
	u8 cfg_eqc_force_3_0;
	u8 ln_cfg_alos_thr_2_0;
	u8 dfe_enable;
};

static const struct malibu25_serdes_conf malibu25_serdes_25g = {
	.r_dwidthctrl_from_hwt		= 0x00,
	.r_reg_manual			= 0x01,
	.cfg_common_reserve		= 0x01,
	.cfg_en_dummy			= 0x00,
	.cfg_pll_reserve_3_0		= 0x0f,
	.l0_cfg_txcal_en		= 0x00,
	.l0_cfg_tx_reserve_15_8		= 0x4c,
	.l0_cfg_tx_reserve_7_0		= 0xf0,
	.cfg_pll_lol_set		= 0x01,
	.cfg_i_vco_3_0			= 0x06,
	.cfg_icp_base_sel_3_0		= 0x03,
	.cfg_icp_sel_2_0		= 0x03,
	.cfg_rsel_2_0			= 0x05,
	.r_dwidthctrl_2_0		= 0x04,
	.r_txfifo_ck_div_pmad_2_0	= 0x00,
	.r_rxfifo_ck_div_pmad_2_0	= 0x00,
	.cfg_vco_div_mode_1_0		= 0x00,
	.cfg_pre_divsel_1_0		= 0x01,
	.cfg_sel_div_3_0		= 0x0f,
	.r_multi_lane_mode		= 0x00,
	.ln_cfg_pma_tx_ck_bitwidth_2_0	= 0x03,
	.ln_cfg_tx_prediv_1_0		= 0x00,
	.ln_cfg_rxdiv_sel_2_0		= 0x03,
	.ln_cfg_tx_subrate_2_0		= 0x00,
	.ln_cfg_rx_subrate_2_0		= 0x00,
	.ln_cfg_erramp_pd		= 0x00,
	.ln_cfg_ecdr_pd			= 0x01,
	.ln_cfg_itx_ipdriver_base_2_0	= 0x01,
	.ln_cfg_dmux_pd			= 0x00,
	.ln_cfg_pd_cml			= 0x00,
	.ln_cfg_pd_driver		= 0x00,
	.ln_cfg_rx_reg_pu		= 0x01,
	.ln_cfg_pd_rms_det		= 0x01,
	.ln_cfg_dcdr_pd			= 0x00,
	.ln_cfg_pd_sq			= 0x00,
	.ln_cfg_iscan_en		= 0x00,
	.ln_cfg_en_fast_iscan		= 0x00,
	.ln_cfg_dmux_clk_pd		= 0x00,
	.ln_cfg_pi_en			= 0x01,
	.ln_cfg_pd_ctle			= 0x00,
	.ln_cfg_summer_en		= 0x01,
	.ln_cfg_pmad_ck_pd		= 0x00,
	.ln_cfg_pd_clk			= 0x00,
	.ln_cfg_filter2nd_yz_6_0	= 0x3f,
	.ln_cfg_tx_reserve_15_8		= 0xcc,
	.ln_cfg_tx_reserve_7_0		= 0xfe,
	.ln_cfg_bw_1_0			= 0x03,
	.ln_cfg_txcal_man_en		= 0x01,
	.ln_cfg_txcal_shift_code_5_0	= 0x02,
	.ln_cfg_txcal_valid_sel_3_0	= 0x04,
	.ln_cfg_cdr_kf_2_0		= 0x01,
	.ln_cfg_cdr_m_7_0		= 0x03,
	.ln_cfg_pi_bw_3_0		= 0x00,
	.ln_cfg_dis_2ndorder		= 0x00,
	.ln_cfg_ctle_rstn		= 0x01,
	.ln_cfg_rx_reserve_7_0		= 0xbf,
	.ln_cfg_rx_reserve_15_8		= 0x61,
	.ln_cfg_rxterm_2_0		= 0x00,
	.ln_cfg_sum_setcm_en		= 0x01,
	.ln_cfg_init_pos_iscan_6_0	= 0x06,
	.ln_cfg_init_pos_ipi_6_0	= 0x09,
	.ln_cfg_dfedig_m_2_0		= 0x06,
	.ln_cfg_en_dfedig		= 0x01,
	.ln_cfg_cdrck_en		= 0x01,
};

static const struct malibu25_serdes_conf malibu25_serdes_10g = {
	.r_dwidthctrl_from_hwt		= 0x00,
	.r_reg_manual			= 0x01,
	.cfg_common_reserve		= 0x01,
	.cfg_en_dummy			= 0x00,
	.cfg_pll_reserve_3_0		= 0x0f,
	.l0_cfg_txcal_en		= 0x01,
	.l0_cfg_tx_reserve_15_8		= 0x40,
	.l0_cfg_tx_reserve_7_0		= 0x40,
	.cfg_pll_lol_set		= 0x01,
	.cfg_i_vco_3_0			= 0x06,
	.cfg_icp_base_sel_3_0		= 0x03,
	.cfg_icp_sel_2_0		= 0x03,
	.cfg_rsel_2_0			= 0x06,
	.r_dwidthctrl_2_0		= 0x04,
	.r_txfifo_ck_div_pmad_2_0	= 0x00,
	.r_rxfifo_ck_div_pmad_2_0	= 0x00,
	.cfg_vco_div_mode_1_0		= 0x01,
	.cfg_pre_divsel_1_0		= 0x00,
	.cfg_sel_div_3_0		= 0x09,
	.r_multi_lane_mode		= 0x00,
	.ln_cfg_pma_tx_ck_bitwidth_2_0	= 0x03,
	.ln_cfg_tx_prediv_1_0		= 0x00,
	.ln_cfg_rxdiv_sel_2_0		= 0x03,
	.ln_cfg_tx_subrate_2_0		= 0x00,
	.ln_cfg_rx_subrate_2_0		= 0x00,
	.ln_cfg_erramp_pd		= 0x01,
	.ln_cfg_ecdr_pd			= 0x01,
	.ln_cfg_itx_ipdriver_base_2_0	= 0x00,
	.ln_cfg_dmux_pd			= 0x00,
	.ln_cfg_pd_cml			= 0x00,
	.ln_cfg_pd_driver		= 0x00,
	.ln_cfg_rx_reg_pu		= 0x01,
	.ln_cfg_pd_rms_det		= 0x01,
	.ln_cfg_dcdr_pd			= 0x00,
	.ln_cfg_pd_sq			= 0x00,
	.ln_cfg_iscan_en		= 0x00,
	.ln_cfg_en_fast_iscan		= 0x00,
	.ln_cfg_dmux_clk_pd		= 0x00,
	.ln_cfg_pi_en			= 0x01,
	.ln_cfg_pd_ctle			= 0x00,
	.ln_cfg_summer_en		= 0x01,
	.ln_cfg_pmad_ck_pd		= 0x00,
	.ln_cfg_pd_clk			= 0x00,
	.ln_cfg_filter2nd_yz_6_0	= 0x3f,
	.ln_cfg_tx_reserve_15_8		= 0x4c,
	.ln_cfg_tx_reserve_7_0		= 0x44,
	.ln_cfg_bw_1_0			= 0x03,
	.ln_cfg_txcal_man_en		= 0x01,
	.ln_cfg_txcal_shift_code_5_0	= 0x02,
	.ln_cfg_txcal_valid_sel_3_0	= 0x04,
	.ln_cfg_cdr_kf_2_0		= 0x01,
	.ln_cfg_cdr_m_7_0		= 0x03,
	.ln_cfg_pi_bw_3_0		= 0x00,
	.ln_cfg_dis_2ndorder		= 0x00,
	.ln_cfg_ctle_rstn		= 0x01,
	.ln_cfg_rx_reserve_7_0		= 0xbf,
	.ln_cfg_rx_reserve_15_8		= 0x61,
	.ln_cfg_rxterm_2_0		= 0x03,
	.ln_cfg_sum_setcm_en		= 0x01,
	.ln_cfg_init_pos_iscan_6_0	= 0x06,
	.ln_cfg_init_pos_ipi_6_0	= 0x09,
	.ln_cfg_dfedig_m_2_0		= 0x06,
	.ln_cfg_en_dfedig		= 0x00,
	.ln_cfg_cdrck_en		= 0x01,
};

/*
 * 1G runs the same analog macro as 25G: the PLL feedback divider drops one
 * step and the lane divides down from there, so the transmit and receive
 * subrates select the /8 path and the FIFO clocks halve. The datapath narrows
 * to 10 bits, the lane bandwidth and receive termination drop to their lowest
 * settings and the equaliser is held in reset -- at this rate the link needs
 * none of it.
 */
static const struct malibu25_serdes_conf malibu25_serdes_1g = {
	.r_dwidthctrl_from_hwt		= 0x00,
	.r_reg_manual			= 0x01,
	.cfg_common_reserve		= 0x01,
	.cfg_en_dummy			= 0x00,
	.cfg_pll_reserve_3_0		= 0x0f,
	.l0_cfg_txcal_en		= 0x01,
	.l0_cfg_tx_reserve_15_8		= 0x00,
	.l0_cfg_tx_reserve_7_0		= 0x61,
	.cfg_pll_lol_set		= 0x01,
	.cfg_i_vco_3_0			= 0x06,
	.cfg_icp_base_sel_3_0		= 0x03,
	.cfg_icp_sel_2_0		= 0x03,
	.cfg_rsel_2_0			= 0x05,
	.r_dwidthctrl_2_0		= 0x00,
	.r_txfifo_ck_div_pmad_2_0	= 0x01,
	.r_rxfifo_ck_div_pmad_2_0	= 0x01,
	.cfg_vco_div_mode_1_0		= 0x01,
	.cfg_pre_divsel_1_0		= 0x00,
	.cfg_sel_div_3_0		= 0x08,
	.r_multi_lane_mode		= 0x00,
	.ln_cfg_pma_tx_ck_bitwidth_2_0	= 0x03,
	.ln_cfg_tx_prediv_1_0		= 0x00,
	.ln_cfg_rxdiv_sel_2_0		= 0x03,
	.ln_cfg_tx_subrate_2_0		= 0x03,
	.ln_cfg_rx_subrate_2_0		= 0x03,
	.ln_cfg_erramp_pd		= 0x01,
	.ln_cfg_ecdr_pd			= 0x01,
	.ln_cfg_itx_ipdriver_base_2_0	= 0x00,
	.ln_cfg_dmux_pd			= 0x00,
	.ln_cfg_pd_cml			= 0x00,
	.ln_cfg_pd_driver		= 0x00,
	.ln_cfg_rx_reg_pu		= 0x01,
	.ln_cfg_pd_rms_det		= 0x01,
	.ln_cfg_dcdr_pd			= 0x00,
	.ln_cfg_pd_sq			= 0x00,
	.ln_cfg_iscan_en		= 0x00,
	.ln_cfg_en_fast_iscan		= 0x00,
	.ln_cfg_dmux_clk_pd		= 0x00,
	.ln_cfg_pi_en			= 0x01,
	.ln_cfg_pd_ctle			= 0x00,
	.ln_cfg_summer_en		= 0x01,
	.ln_cfg_pmad_ck_pd		= 0x00,
	.ln_cfg_pd_clk			= 0x00,
	.ln_cfg_filter2nd_yz_6_0	= 0x3f,
	.ln_cfg_tx_reserve_15_8		= 0x08,
	.ln_cfg_tx_reserve_7_0		= 0xce,
	.ln_cfg_bw_1_0			= 0x00,
	.ln_cfg_txcal_man_en		= 0x01,
	.ln_cfg_txcal_shift_code_5_0	= 0x02,
	.ln_cfg_txcal_valid_sel_3_0	= 0x04,
	.ln_cfg_cdr_kf_2_0		= 0x01,
	.ln_cfg_cdr_m_7_0		= 0x03,
	.ln_cfg_pi_bw_3_0		= 0x00,
	.ln_cfg_dis_2ndorder		= 0x00,
	.ln_cfg_ctle_rstn		= 0x00,
	.ln_cfg_rx_reserve_7_0		= 0xbf,
	.ln_cfg_rx_reserve_15_8		= 0x61,
	.ln_cfg_rxterm_2_0		= 0x00,
	.ln_cfg_sum_setcm_en		= 0x01,
	.ln_cfg_init_pos_iscan_6_0	= 0x06,
	.ln_cfg_init_pos_ipi_6_0	= 0x09,
	.ln_cfg_dfedig_m_2_0		= 0x06,
	.ln_cfg_en_dfedig		= 0x00,
	.ln_cfg_cdrck_en		= 0x01,
};

static const struct malibu25_media_conf malibu25_media[MALIBU25_MEDIA_MAX] = {
	[MALIBU25_MEDIA_SR] = {
		.ln_cfg_en_adv			= 1,
		.ln_cfg_en_main			= 1,
		.ln_cfg_en_dly			= 1,
		.ln_cfg_tap_adv_3_0		= 0x00,
		.ln_cfg_tap_main		= 1,
		.ln_cfg_tap_dly_4_0		= 0x14,
		.cfg_vga_ctrl_bypass_4_0	= 0x08,
		.cfg_eqr_force			= 0x04,
		.cfg_eqc_force_3_0		= 0x0f,
		.ln_cfg_alos_thr_2_0		= 0x00,
		.dfe_enable			= 0,
	},
	[MALIBU25_MEDIA_DAC] = {
		.ln_cfg_en_adv			= 0,
		.ln_cfg_en_main			= 1,
		.ln_cfg_en_dly			= 1,
		.ln_cfg_tap_adv_3_0		= 0x00,
		.ln_cfg_tap_main		= 1,
		.ln_cfg_tap_dly_4_0		= 0x0d,
		.cfg_vga_ctrl_bypass_4_0	= 0x0a,
		.cfg_eqr_force			= 0x07,
		.cfg_eqc_force_3_0		= 0x07,
		.ln_cfg_alos_thr_2_0		= 0x00,
		.dfe_enable			= 0,
	},
	[MALIBU25_MEDIA_25G_SR] = {
		.ln_cfg_en_adv			= 1,
		.ln_cfg_en_main			= 1,
		.ln_cfg_en_dly			= 1,
		.ln_cfg_tap_adv_3_0		= 0x03,
		.ln_cfg_tap_main		= 1,
		.ln_cfg_tap_dly_4_0		= 0x08,
		.cfg_vga_ctrl_bypass_4_0	= 0x0f,
		.cfg_eqr_force			= 0x0a,
		.cfg_eqc_force_3_0		= 0x00,
		.ln_cfg_alos_thr_2_0		= 0x00,
		.dfe_enable			= 1,
	},
	[MALIBU25_MEDIA_25G_DAC1M] = {
		.ln_cfg_en_adv			= 1,
		.ln_cfg_en_main			= 1,
		.ln_cfg_en_dly			= 1,
		.ln_cfg_tap_adv_3_0		= 0x08,
		.ln_cfg_tap_main		= 1,
		.ln_cfg_tap_dly_4_0		= 0x12,
		.cfg_vga_ctrl_bypass_4_0	= 0x0f,
		.cfg_eqr_force			= 0x0b,
		.cfg_eqc_force_3_0		= 0x00,
		.ln_cfg_alos_thr_2_0		= 0x00,
		.dfe_enable			= 1,
	},
	[MALIBU25_MEDIA_25G_DAC2M] = {
		.ln_cfg_en_adv			= 1,
		.ln_cfg_en_main			= 1,
		.ln_cfg_en_dly			= 1,
		.ln_cfg_tap_adv_3_0		= 0x08,
		.ln_cfg_tap_main		= 1,
		.ln_cfg_tap_dly_4_0		= 0x12,
		.cfg_vga_ctrl_bypass_4_0	= 0x0f,
		.cfg_eqr_force			= 0x0f,
		.cfg_eqc_force_3_0		= 0x00,
		.ln_cfg_alos_thr_2_0		= 0x00,
		.dfe_enable			= 1,
	},
	/* The SR values: the reference equalises 1000BASE-T and SR alike */
	[MALIBU25_MEDIA_1000BASE_T] = {
		.ln_cfg_en_adv			= 1,
		.ln_cfg_en_main			= 1,
		.ln_cfg_en_dly			= 1,
		.ln_cfg_tap_adv_3_0		= 0x00,
		.ln_cfg_tap_main		= 1,
		.ln_cfg_tap_dly_4_0		= 0x14,
		.cfg_vga_ctrl_bypass_4_0	= 0x08,
		.cfg_eqr_force			= 0x04,
		.cfg_eqc_force_3_0		= 0x0f,
		.ln_cfg_alos_thr_2_0		= 0x00,
		.dfe_enable			= 0,
	},
};

#endif /* _MALIBU25_SERDES_H_ */
