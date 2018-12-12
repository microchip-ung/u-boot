/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2018 Microsemi Corporation
 */

enum {DDR3, DDR4} DDR_TYPE;
#define params_mem_type DDR4
#define params_device_config 0x2
#define params_active_ranks 0x1
#define params_ctl_clk_period 1.6
#define params_dfi_unit 1638
#define params_tCK_min  750
// Actual delay values for reset assertion and initialization
 #define params_wait_reset 0x7B
 #define params_wait_init 0x132
 #define params_wait_post 0xAF
// Modified delay values to reduce simulation run time
//#define params_wait_reset 50
//#define params_wait_init  80
//#define params_wait_post  80
#define params_reg_ddrc_mr 0xA40
#define params_reg_ddrc_emr 0x501
#define params_reg_ddrc_emr3 0x0
#define params_reg_ddrc_emr2 0x20
#define params_reg_ddrc_mr5 0x400
#define params_reg_ddrc_mr4 0x0
#define params_reg_ddrc_mr6 0xC99
#define params_RL 18
#define params_BL 8
#define params_WR_PREAMBLE 1
#define params_RD_PREAMBLE 1
#define params_WL 14
#define params_CWLc 14
#define params_CLc  18
#define params_tPLc 0
#define params_tWTRc 10
#define params_write_preamble 0
#define params_tCCDc_L 7
#define params_tRRDc_L 9
#define params_tRRDc 7
#define params_tWRc 20
#define params_tFAWc 40
#define params_tRASc_min 43
#define params_tRAS_max 70200000
#define params_tRASc_max 93600
#define params_tRCc 60
#define params_tXPc 8
#define params_AL 0
#define params_tRTPc 10
#define params_tRRDc_S 8
#define params_tWTRc_S 4
#define params_tREFIc 10400
#define params_tMRDc 8
#define params_tWR_MPRc 24
#define params_tRCDc 17
#define params_tRPc 17
#define params_tCKSRXc 14
#define params_tCKSREc 14
#define params_tCKEc 7
#define params_tCCDc_S 4
#define params_tCCDc -1
#define params_tRRDc 7
#define params_tMOD 0
#define params_tWLMRDc 40
#define params_tXSc 480
#define params_tDLLKc 854
#define params_tXS_tRFC4c 170000
#define params_tXS_tRFCc 360000
#define params_tRFCc 467
#define params_tRRDc 7
#define params_DDRMD 4
#define params_tZQinitc 1024
#define CPU_CLK_NS  1
#define params_dq_bits_used x32
enum {x8, x16, x32} BIT_CNT_TYPE;
#define init_by_pub 0
#define params_data_training 0
