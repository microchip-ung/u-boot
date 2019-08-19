/*
 Copyright (c) 2004-2018 Microsemi Corporation "Microsemi".

 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all
 copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 SOFTWARE.
*/

#include <common.h>

#include "symreg.h"
#include "vtss_fireant_regs_common.h"

static const vtss_symreg_reg_t regs_within_AFI_MISC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MISC_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {"NEW_FRM_CTRL"                         , 0x00000001, 0x00000001, 0x00000001},
    {"NEW_FRM_INFO"                         , 0x00000002, 0x00000001, 0x00000001},
    {"ERR"                                  , 0x00000003, 0x00000001, 0x00000001},
    {"WARN"                                 , 0x00000004, 0x00000001, 0x00000001},
    {"STICKY_INFO"                          , 0x00000005, 0x00000001, 0x00000001},
    {"STICKY_INFO_ENA"                      , 0x00000006, 0x00000001, 0x00000001},
    {"DTI_DURATION_TICK_LEN"                , 0x00000007, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_AFI_FRM_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRM_NEXT_AND_TYPE"                    , 0x00000000, 0x00000001, 0x00000001},
    {"FRM_ENTRY_PART0"                      , 0x00000001, 0x00000001, 0x00000001},
    {"FRM_ENTRY_PART1"                      , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_AFI_DTI_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DTI_MODE"                             , 0x00000000, 0x00000001, 0x00000001},
    {"DTI_PORT_QU"                          , 0x00000001, 0x00000001, 0x00000001},
    {"DTI_FRM"                              , 0x00000002, 0x00000001, 0x00000001},
    {"DTI_CNT"                              , 0x00000003, 0x00000001, 0x00000001},
    {"DTI_DURATION"                         , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_AFI_DTI_MISC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DTI_FC_CNT_DOWN"                      , 0x00000000, 0x00000001, 0x00000001},
    {"DTI_CNT_DOWN"                         , 0x00000001, 0x00000001, 0x00000001},
    {"DTI_CTRL"                             , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_AFI_TTI_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TTI_PORT_QU"                          , 0x00000000, 0x00000001, 0x00000001},
    {"TTI_TIMER"                            , 0x00000001, 0x00000001, 0x00000001},
    {"TTI_FRM"                              , 0x00000002, 0x00000001, 0x00000001},
    {"TTI_TICKS"                            , 0x00000003, 0x00000001, 0x00000001},
    {"TTI_MISC_CFG"                         , 0x00000004, 0x00000001, 0x00000001},
    {"TTI_TUPE_CTRL"                        , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_AFI_TTI_TICKS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TTI_TICK_BASE"                        , 0x00000000, 0x00000001, 0x00000001},
    {"TTI_TICK_LEN_0_3"                     , 0x00000001, 0x00000001, 0x00000001},
    {"TTI_TICK_LEN_4_7"                     , 0x00000002, 0x00000001, 0x00000001},
    {"TTI_TICK_STATE"                       , 0x00000003, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_AFI_TTI_MISC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TTI_CAL_SLOT_PTRS"                    , 0x00000000, 0x00000004, 0x00000001},
    {"TTI_CAL_SLOT_CNT"                     , 0x00000004, 0x00000004, 0x00000001},
    {"TTI_CAL_STATE"                        , 0x00000008, 0x00000004, 0x00000001},
    {"TTI_CTRL"                             , 0x0000000c, 0x00000001, 0x00000001},
    {"TTI_CTRL2"                            , 0x0000000d, 0x00000001, 0x00000001},
    {"TTI_INJ_CNT"                          , 0x0000000e, 0x00000001, 0x00000001},
    {"TTI_RAND_STATE"                       , 0x0000000f, 0x00000001, 0x00000001},
    {"TTI_PORT_FRM_OUT"                     , 0x00000010, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_AFI_PORT_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PORT_FRM_OUT"                         , 0x00000000, 0x00000001, 0x00000001},
    {"PORT_CFG"                             , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_AFI_TUPE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TUPE_MISC"                            , 0x00000000, 0x00000001, 0x00000001},
    {"TUPE_ADDR"                            , 0x00000001, 0x00000001, 0x00000001},
    {"TUPE_CRIT1"                           , 0x00000002, 0x00000001, 0x00000001},
    {"TUPE_CRIT2"                           , 0x00000003, 0x00000001, 0x00000001},
    {"TUPE_CRIT3"                           , 0x00000004, 0x00000002, 0x00000001},
    {"TUPE_CMD1"                            , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_AFI[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"MISC"                                 , 0x0000c18c, 0x00000001, 0x00000008, regs_within_AFI_MISC},
    {"FRM_TBL"                              , 0x00008000, 0x00001000, 0x00000004, regs_within_AFI_FRM_TBL},
    {"DTI_TBL"                              , 0x0000c000, 0x00000020, 0x00000008, regs_within_AFI_DTI_TBL},
    {"DTI_MISC"                             , 0x0000c194, 0x00000020, 0x00000003, regs_within_AFI_DTI_MISC},
    {"TTI_TBL"                              , 0x00000000, 0x00001000, 0x00000008, regs_within_AFI_TTI_TBL},
    {"TTI_TICKS"                            , 0x0000c1f4, 0x00000001, 0x0000000b, regs_within_AFI_TTI_TICKS},
    {"TTI_MISC"                             , 0x0000c1ff, 0x00000001, 0x00000011, regs_within_AFI_TTI_MISC},
    {"PORT_TBL"                             , 0x0000c100, 0x00000046, 0x00000002, regs_within_AFI_PORT_TBL},
    {"TUPE"                                 , 0x0000c210, 0x00000001, 0x00000007, regs_within_AFI_TUPE},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_RAM_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RAM_INIT"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_COREMEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CM_ADDR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CM_DATA_WR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"CM_DATA_RD"                           , 0x00000002, 0x00000001, 0x00000001},
    {"CM_OP"                                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_PS_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MISC_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {"PS_COMMON_CFG"                        , 0x00000001, 0x00000001, 0x00000001},
    {"SFLOW_CFG"                            , 0x00000002, 0x00000001, 0x00000001},
    {"SFLOW_RESET_CTRL"                     , 0x00000003, 0x00000001, 0x00000001},
    {"PHYS_SRC_AGGR_CFG"                    , 0x00000004, 0x00000001, 0x00000001},
    {"PHYS_SRC_AGGR_CFG1"                   , 0x00000005, 0x00000001, 0x00000001},
    {"PHYS_SRC_AGGR_CFG2"                   , 0x00000006, 0x00000001, 0x00000001},
    {"STACK_CFG"                            , 0x00000007, 0x00000001, 0x00000001},
    {"STACK_CFG1"                           , 0x00000008, 0x00000001, 0x00000001},
    {"STACK_CFG2"                           , 0x00000009, 0x00000001, 0x00000001},
    {"STACK_A_CFG"                          , 0x0000000a, 0x00000001, 0x00000001},
    {"STACK_A_CFG1"                         , 0x0000000b, 0x00000001, 0x00000001},
    {"STACK_A_CFG2"                         , 0x0000000c, 0x00000001, 0x00000001},
    {"OWN_UPSID"                            , 0x0000000d, 0x00000003, 0x00000001},
    {"COMMON_VSTAX_CFG"                     , 0x00000010, 0x00000001, 0x00000001},
    {"COMMON_EQUAL_STACK_LINK_TTL_CFG"      , 0x00000011, 0x00000001, 0x00000001},
    {"VSTAX_CTRL"                           , 0x00000012, 0x00000041, 0x00000001},
    {"VSTAX_GMIRROR_CFG"                    , 0x00000053, 0x00000001, 0x00000001},
    {"VSTAX_GMIRROR_CFG1"                   , 0x00000054, 0x00000001, 0x00000001},
    {"VSTAX_GMIRROR_CFG2"                   , 0x00000055, 0x00000001, 0x00000001},
    {"CPU_CFG"                              , 0x00000056, 0x00000001, 0x00000001},
    {"PS_DBG_CTRL"                          , 0x00000057, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_MIRROR_PROBE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PROBE_CFG"                            , 0x00000000, 0x00000001, 0x00000001},
    {"PROBE_CFG2"                           , 0x00000001, 0x00000001, 0x00000001},
    {"PROBE_PORT_CFG"                       , 0x00000002, 0x00000001, 0x00000001},
    {"PROBE_PORT_CFG1"                      , 0x00000003, 0x00000001, 0x00000001},
    {"PROBE_PORT_CFG2"                      , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_AGGR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AGGR_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"AGGR_CFG1"                            , 0x00000001, 0x00000001, 0x00000001},
    {"AGGR_CFG2"                            , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SRC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SRC_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"SRC_CFG1"                             , 0x00000001, 0x00000001, 0x00000001},
    {"SRC_CFG2"                             , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SFLOW[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SFLOW_CTRL"                           , 0x00000000, 0x00000001, 0x00000001},
    {"SFLOW_CNT"                            , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_UPSID[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STACK_LINK_EQUAL_COST_CFG"            , 0x00000000, 0x00000001, 0x00000001},
    {"UPSID_CFG"                            , 0x00000001, 0x00000001, 0x00000001},
    {"UPSID_CFG1"                           , 0x00000002, 0x00000001, 0x00000001},
    {"UPSID_CFG2"                           , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_GLAG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MBR_CNT_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_PGID[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PGID_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"PGID_CFG1"                            , 0x00000001, 0x00000001, 0x00000001},
    {"PGID_CFG2"                            , 0x00000002, 0x00000001, 0x00000001},
    {"PGID_MISC_CFG"                        , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_CSD[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CSD_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CSD_CFG1"                             , 0x00000001, 0x00000001, 0x00000001},
    {"CSD_CFG2"                             , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_LAG_RST[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LAG_RST_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"LAG_RST_CFG1"                         , 0x00000001, 0x00000001, 0x00000001},
    {"LAG_RST_CFG2"                         , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_PS_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STICKY"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_PS_STICKY_MASK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STICKY_MASK"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_FRER_GEN[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_GEN"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_FRER_GEN_STATE_ACC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_GEN_STATE_ACC"                   , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_FRER_GEN_STATE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_GEN_STATE"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_TSN_SF[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TSN_SF"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_TSN_SF_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TSN_SF_CFG"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_TSN_SF_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TSN_SF_STATUS"                        , 0x00000000, 0x00000001, 0x00000001},
    {"TSTAMP_LO"                            , 0x00000001, 0x00000001, 0x00000001},
    {"TSTAMP_HI"                            , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SG_ACCESS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SG_ACCESS_CTRL"                       , 0x00000000, 0x00000001, 0x00000001},
    {"SG_PTP_DOMAIN_CFG"                    , 0x00000001, 0x00000001, 0x00000001},
    {"SG_CYCLETIME_UPDATE_PERIOD"           , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SG_CONFIG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SG_CONFIG_REG_1"                      , 0x0000000c, 0x00000001, 0x00000001},
    {"SG_CONFIG_REG_2"                      , 0x0000000d, 0x00000001, 0x00000001},
    {"SG_CONFIG_REG_3"                      , 0x0000000e, 0x00000001, 0x00000001},
    {"SG_CONFIG_REG_4"                      , 0x0000000f, 0x00000001, 0x00000001},
    {"SG_CONFIG_REG_5"                      , 0x00000010, 0x00000001, 0x00000001},
    {"SG_GCL_GS_CONFIG"                     , 0x00000000, 0x00000004, 0x00000001},
    {"SG_GCL_TI_CONFIG"                     , 0x00000004, 0x00000004, 0x00000001},
    {"SG_GCL_OCT_CONFIG"                    , 0x00000008, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SG_STATUS_REG_1"                      , 0x00000000, 0x00000001, 0x00000001},
    {"SG_STATUS_REG_2"                      , 0x00000001, 0x00000001, 0x00000001},
    {"SG_STATUS_REG_3"                      , 0x00000002, 0x00000001, 0x00000001},
    {"SG_STATUS_REG_4"                      , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SG_STATUS_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SG_STICKY"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_GLOBAL_CFG_PORT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_GLOBAL_EVENT_MASK"               , 0x00000000, 0x00000004, 0x00000001},
    {"STAT_RESET"                           , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_CNT_CFG_PORT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_EVENTS_STICKY"                   , 0x00000000, 0x00000001, 0x00000001},
    {"STAT_CFG"                             , 0x00000001, 0x00000004, 0x00000001},
    {"STAT_LSB_CNT"                         , 0x00000005, 0x00000004, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000009, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_GLOBAL_CFG_ACL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GLOBAL_CNT_FRM_TYPE_CFG"              , 0x00000000, 0x00000002, 0x00000001},
    {"STAT_GLOBAL_CFG"                      , 0x00000002, 0x00000002, 0x00000001},
    {"STAT_GLOBAL_EVENT_MASK"               , 0x00000004, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_CNT_CFG_ACL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_LSB_CNT"                         , 0x00000000, 0x00000002, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000002, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_GLOBAL_CFG_QUEUE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GLOBAL_CNT_FRM_TYPE_CFG"              , 0x00000000, 0x00000002, 0x00000001},
    {"STAT_GLOBAL_CFG"                      , 0x00000002, 0x00000002, 0x00000001},
    {"STAT_GLOBAL_EVENT_MASK"               , 0x00000004, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_CNT_CFG_QUEUE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_LSB_CNT"                         , 0x00000000, 0x00000002, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000002, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_GLOBAL_CFG_ISDX[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GLOBAL_CNT_FRM_TYPE_CFG"              , 0x00000000, 0x00000006, 0x00000001},
    {"STAT_GLOBAL_CFG"                      , 0x00000006, 0x00000006, 0x00000001},
    {"STAT_GLOBAL_EVENT_MASK"               , 0x0000000c, 0x00000006, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_CNT_CFG_ISDX[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_LSB_CNT"                         , 0x00000000, 0x00000006, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000006, 0x00000003, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_GLOBAL_CFG_BDLB[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GLOBAL_CNT_FRM_TYPE_CFG"              , 0x00000000, 0x00000002, 0x00000001},
    {"STAT_GLOBAL_CFG"                      , 0x00000002, 0x00000002, 0x00000001},
    {"STAT_GLOBAL_EVENT_MASK"               , 0x00000004, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_CNT_CFG_BDLB[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_LSB_CNT"                         , 0x00000000, 0x00000002, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000002, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_GLOBAL_CFG_BUM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GLOBAL_CNT_FRM_TYPE_CFG"              , 0x00000000, 0x00000006, 0x00000001},
    {"STAT_GLOBAL_CFG"                      , 0x00000006, 0x00000006, 0x00000001},
    {"STAT_GLOBAL_EVENT_MASK"               , 0x0000000c, 0x00000006, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_CNT_CFG_BUM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_LSB_CNT"                         , 0x00000000, 0x00000006, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000006, 0x00000006, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_GLOBAL_CFG_IRLEG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GLOBAL_CNT_FRM_TYPE_CFG"              , 0x00000000, 0x00000008, 0x00000001},
    {"STAT_GLOBAL_CFG"                      , 0x00000008, 0x00000008, 0x00000001},
    {"STAT_GLOBAL_EVENT_MASK"               , 0x00000010, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_CNT_CFG_IRLEG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_LSB_CNT"                         , 0x00000000, 0x00000008, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000008, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_GLOBAL_CFG_ERLEG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GLOBAL_CNT_FRM_TYPE_CFG"              , 0x00000000, 0x00000008, 0x00000001},
    {"STAT_GLOBAL_CFG"                      , 0x00000008, 0x00000008, 0x00000001},
    {"STAT_GLOBAL_EVENT_MASK"               , 0x00000010, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_CNT_CFG_ERLEG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_LSB_CNT"                         , 0x00000000, 0x00000008, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000008, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ANA_AC[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"RAM_CTRL"                             , 0x00033371, 0x00000001, 0x00000001, regs_within_ANA_AC_RAM_CTRL},
#ifndef VTSS_RELEASE
    {"COREMEM"                              , 0x00033372, 0x00000001, 0x00000004, regs_within_ANA_AC_COREMEM},
#endif
    {"PS_COMMON"                            , 0x00036982, 0x00000001, 0x00000058, regs_within_ANA_AC_PS_COMMON},
    {"MIRROR_PROBE"                         , 0x000368c0, 0x00000003, 0x00000008, regs_within_ANA_AC_MIRROR_PROBE},
    {"AGGR"                                 , 0x00033fc0, 0x00000010, 0x00000004, regs_within_ANA_AC_AGGR},
    {"SRC"                                  , 0x00033e00, 0x00000066, 0x00000004, regs_within_ANA_AC_SRC},
    {"SFLOW"                                , 0x00036900, 0x00000041, 0x00000002, regs_within_ANA_AC_SFLOW},
    {"UPSID"                                , 0x00033380, 0x00000020, 0x00000004, regs_within_ANA_AC_UPSID},
    {"GLAG"                                 , 0x00033c60, 0x00000020, 0x00000001, regs_within_ANA_AC_GLAG},
    {"PGID"                                 , 0x00030000, 0x00000cda, 0x00000004, regs_within_ANA_AC_PGID},
    {"CSD"                                  , 0x00020000, 0x00001000, 0x00000004, regs_within_ANA_AC_CSD},
    {"LAG_RST"                              , 0x00033c80, 0x00000020, 0x00000004, regs_within_ANA_AC_LAG_RST},
    {"PS_STICKY"                            , 0x00033376, 0x00000001, 0x00000001, regs_within_ANA_AC_PS_STICKY},
    {"PS_STICKY_MASK"                       , 0x000369da, 0x00000004, 0x00000010, regs_within_ANA_AC_PS_STICKY_MASK},
    {"FRER_GEN"                             , 0x00034000, 0x00001000, 0x00000001, regs_within_ANA_AC_FRER_GEN},
#ifndef VTSS_RELEASE
    {"FRER_GEN_STATE_ACC"                   , 0x00033377, 0x00000001, 0x00000001, regs_within_ANA_AC_FRER_GEN_STATE_ACC},
#endif
#ifndef VTSS_RELEASE
    {"FRER_GEN_STATE"                       , 0x00033370, 0x00000001, 0x00000001, regs_within_ANA_AC_FRER_GEN_STATE},
#endif
    {"TSN_SF"                               , 0x00033378, 0x00000001, 0x00000001, regs_within_ANA_AC_TSN_SF},
    {"TSN_SF_CFG"                           , 0x00033400, 0x00000400, 0x00000001, regs_within_ANA_AC_TSN_SF_CFG},
#ifndef VTSS_RELEASE
    {"TSN_SF_STATUS"                        , 0x00033368, 0x00000001, 0x00000004, regs_within_ANA_AC_TSN_SF_STATUS},
#endif
    {"SG_ACCESS"                            , 0x00033379, 0x00000001, 0x00000003, regs_within_ANA_AC_SG_ACCESS},
    {"SG_CONFIG"                            , 0x00033fa0, 0x00000001, 0x00000020, regs_within_ANA_AC_SG_CONFIG},
    {"SG_STATUS"                            , 0x0003336c, 0x00000001, 0x00000004, regs_within_ANA_AC_SG_STATUS},
    {"SG_STATUS_STICKY"                     , 0x0003337c, 0x00000001, 0x00000001, regs_within_ANA_AC_SG_STATUS_STICKY},
    {"STAT_GLOBAL_CFG_PORT"                 , 0x00033f98, 0x00000001, 0x00000005, regs_within_ANA_AC_STAT_GLOBAL_CFG_PORT},
    {"STAT_CNT_CFG_PORT"                    , 0x00033800, 0x00000046, 0x00000010, regs_within_ANA_AC_STAT_CNT_CFG_PORT},
    {"STAT_GLOBAL_CFG_ACL"                  , 0x000368d8, 0x00000001, 0x00000006, regs_within_ANA_AC_STAT_GLOBAL_CFG_ACL},
    {"STAT_CNT_CFG_ACL"                     , 0x00033d00, 0x00000040, 0x00000004, regs_within_ANA_AC_STAT_CNT_CFG_ACL},
    {"STAT_GLOBAL_CFG_QUEUE"                , 0x000368de, 0x00000001, 0x00000006, regs_within_ANA_AC_STAT_GLOBAL_CFG_QUEUE},
    {"STAT_CNT_CFG_QUEUE"                   , 0x00036000, 0x00000230, 0x00000004, regs_within_ANA_AC_STAT_CNT_CFG_QUEUE},
    {"STAT_GLOBAL_CFG_ISDX"                 , 0x000368e4, 0x00000001, 0x00000012, regs_within_ANA_AC_STAT_GLOBAL_CFG_ISDX},
    {"STAT_CNT_CFG_ISDX"                    , 0x00000000, 0x00002000, 0x00000010, regs_within_ANA_AC_STAT_CNT_CFG_ISDX},
    {"STAT_GLOBAL_CFG_BDLB"                 , 0x000368f6, 0x00000001, 0x00000006, regs_within_ANA_AC_STAT_GLOBAL_CFG_BDLB},
    {"STAT_CNT_CFG_BDLB"                    , 0x00035000, 0x00000400, 0x00000004, regs_within_ANA_AC_STAT_CNT_CFG_BDLB},
    {"STAT_GLOBAL_CFG_BUM"                  , 0x00036a1a, 0x00000001, 0x00000012, regs_within_ANA_AC_STAT_GLOBAL_CFG_BUM},
    {"STAT_CNT_CFG_BUM"                     , 0x00024000, 0x00000400, 0x00000010, regs_within_ANA_AC_STAT_CNT_CFG_BUM},
    {"STAT_GLOBAL_CFG_IRLEG"                , 0x00036a2c, 0x00000001, 0x00000018, regs_within_ANA_AC_STAT_GLOBAL_CFG_IRLEG},
    {"STAT_CNT_CFG_IRLEG"                   , 0x00028000, 0x00000400, 0x00000010, regs_within_ANA_AC_STAT_CNT_CFG_IRLEG},
    {"STAT_GLOBAL_CFG_ERLEG"                , 0x00036a44, 0x00000001, 0x00000018, regs_within_ANA_AC_STAT_GLOBAL_CFG_ERLEG},
    {"STAT_CNT_CFG_ERLEG"                   , 0x0002c000, 0x00000400, 0x00000010, regs_within_ANA_AC_STAT_CNT_CFG_ERLEG},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_OAM_MOD_VOE_SRV_LM_CNT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SRV_LM_CNT_LSB"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_OAM_MOD_VOE_PORT_LM_CNT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PORT_LM_CNT_LSB"                      , 0x00000000, 0x00000001, 0x00000001},
    {"PORT_FRM_CNT_LSB"                     , 0x00000001, 0x00000001, 0x00000001},
    {"PORT_BYTE_CNT_MSB"                    , 0x00000002, 0x00000001, 0x00000001},
    {"PORT_BYTE_CNT_LSB"                    , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_OAM_MOD_OAM_PDU_MOD_CONT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TEMP_CNT_REG"                         , 0x00000000, 0x00000001, 0x00000001},
    {"LM_CNT_FRAME"                         , 0x00000001, 0x00000001, 0x00000001},
    {"CCM_LM_INFO_REG"                      , 0x00000002, 0x00000001, 0x00000001},
    {"CCM_LM_TX_B_REG"                      , 0x00000003, 0x00000001, 0x00000001},
    {"CCM_LM_RX_B_REG"                      , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_OAM_MOD_PDU_MOD_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DM_PTP_DOMAIN_CFG"                    , 0x00000000, 0x00000041, 0x00000001},
    {"PTP_NTP_OFFSET_CFG"                   , 0x00000041, 0x00000003, 0x00000001},
    {"RD_LAST_PORT_LM_CNT_LSB"              , 0x00000044, 0x00000001, 0x00000001},
    {"RD_LAST_PORT_FRM_CNT_LSB"             , 0x00000045, 0x00000001, 0x00000001},
    {"RD_LAST_PORT_BYTE_CNT_MSB"            , 0x00000046, 0x00000001, 0x00000001},
    {"RD_LAST_PORT_BYTE_CNT_LSB"            , 0x00000047, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ANA_AC_OAM_MOD[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"VOE_SRV_LM_CNT"                       , 0x00000000, 0x00002000, 0x00000001, regs_within_ANA_AC_OAM_MOD_VOE_SRV_LM_CNT},
    {"VOE_PORT_LM_CNT"                      , 0x00003000, 0x00000208, 0x00000004, regs_within_ANA_AC_OAM_MOD_VOE_PORT_LM_CNT},
#ifndef VTSS_RELEASE
    {"OAM_PDU_MOD_CONT"                     , 0x00002000, 0x00000109, 0x00000008, regs_within_ANA_AC_OAM_MOD_OAM_PDU_MOD_CONT},
#endif
    {"PDU_MOD_CFG"                          , 0x00002848, 0x00000001, 0x00000048, regs_within_ANA_AC_OAM_MOD_PDU_MOD_CFG},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_POL_POL_ALL_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"POL_STORM_RATE_CFG"                   , 0x00000000, 0x00000008, 0x00000001},
    {"POL_STORM_THRES_CFG"                  , 0x00000008, 0x00000008, 0x00000001},
    {"POL_STORM_CTRL"                       , 0x00000010, 0x00000008, 0x00000001},
    {"POL_ACL_RATE_CFG"                     , 0x00000018, 0x00000040, 0x00000001},
    {"POL_ACL_THRES_CFG"                    , 0x00000058, 0x00000040, 0x00000001},
    {"POL_ACL_CTRL"                         , 0x00000098, 0x00000040, 0x00000001},
    {"POL_PORT_FC_CFG"                      , 0x000000d8, 0x00000046, 0x00000001},
    {"POL_ALL_CFG"                          , 0x0000011e, 0x00000001, 0x00000001},
    {"POL_UPD_INT_CFG"                      , 0x0000011f, 0x00000001, 0x00000001},
    {"POL_STICKY"                           , 0x00000120, 0x00000001, 0x00000001},
    {"POL_STICKY1"                          , 0x00000121, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_POL_POL_PORT_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"POL_PORT_THRES_CFG_0"                 , 0x00000000, 0x00000118, 0x00000001},
    {"POL_PORT_THRES_CFG_1"                 , 0x00000200, 0x00000118, 0x00000001},
    {"POL_PORT_RATE_CFG"                    , 0x00000400, 0x00000118, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_POL_POL_PORT_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"POL_PORT_GAP"                         , 0x00000000, 0x00000001, 0x00000001},
    {"POL_PORT_CFG"                         , 0x00000001, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_POL_PORT_PT_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ACTION_CTRL"                          , 0x00000000, 0x00000005, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_POL_COMMON_BDLB[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DLB_CTRL"                             , 0x00000000, 0x00000001, 0x00000001},
    {"DLB_STICKY"                           , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_POL_BDLB[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MISC_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"DLB_CFG"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LB_CFG"                               , 0x00000002, 0x00000002, 0x00000001},
    {"LB_BUCKET_VAL"                        , 0x00000004, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_POL_COMMON_BUM_SLB[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DLB_CTRL"                             , 0x00000000, 0x00000001, 0x00000001},
    {"TRAFFIC_MASK_CFG"                     , 0x00000001, 0x00000003, 0x00000001},
    {"SLB_STICKY"                           , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_POL_BUM_SLB[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MISC_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"SLB_CFG"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LB_CFG"                               , 0x00000002, 0x00000003, 0x00000001},
    {"LB_BUCKET_VAL"                        , 0x00000005, 0x00000003, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ANA_AC_POL[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"POL_ALL_CFG"                          , 0x00004a30, 0x00000001, 0x00000122, regs_within_ANA_AC_POL_POL_ALL_CFG},
    {"POL_PORT_CFG"                         , 0x00004000, 0x00000001, 0x00000800, regs_within_ANA_AC_POL_POL_PORT_CFG},
    {"POL_PORT_CTRL"                        , 0x00004800, 0x00000046, 0x00000008, regs_within_ANA_AC_POL_POL_PORT_CTRL},
    {"PORT_PT_CTRL"                         , 0x00004b52, 0x00000060, 0x00000005, regs_within_ANA_AC_POL_PORT_PT_CTRL},
    {"COMMON_BDLB"                          , 0x00004d32, 0x00000001, 0x00000002, regs_within_ANA_AC_POL_COMMON_BDLB},
    {"BDLB"                                 , 0x00000000, 0x00000400, 0x00000008, regs_within_ANA_AC_POL_BDLB},
    {"COMMON_BUM_SLB"                       , 0x00004d34, 0x00000001, 0x00000005, regs_within_ANA_AC_POL_COMMON_BUM_SLB},
    {"BUM_SLB"                              , 0x00002000, 0x00000400, 0x00000008, regs_within_ANA_AC_POL_BUM_SLB},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SDLB_MISC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"XLB_NEXT_TR_CTRL"                     , 0x00000000, 0x00000001, 0x00000001},
    {"XLB_NEXT_TR_ORG"                      , 0x00000001, 0x00000001, 0x00000001},
    {"XLB_NEXT_TR_NEW"                      , 0x00000002, 0x00000001, 0x00000001},
    {"MISC_CTRL"                            , 0x00000003, 0x00000001, 0x00000001},
    {"MISC_RATE_CTRL"                       , 0x00000004, 0x00000001, 0x00000001},
    {"MARK_ALL_FRMS_RED_SET"                , 0x00000005, 0x00000001, 0x00000001},
    {"MARK_ALL_FRMS_RED_CLR"                , 0x00000006, 0x00000001, 0x00000001},
    {"WARN"                                 , 0x00000007, 0x00000001, 0x00000001},
    {"FAIL"                                 , 0x00000008, 0x00000001, 0x00000001},
    {"TBL_ACC_CTRL"                         , 0x00000009, 0x00000001, 0x00000001},
    {"TBL_ACC_VAL"                          , 0x0000000a, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SDLB_LBGRP_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"XLB_START"                            , 0x00000000, 0x00000001, 0x00000001},
    {"PUP_INTERVAL"                         , 0x00000001, 0x00000001, 0x00000001},
    {"PUP_CTRL"                             , 0x00000002, 0x00000001, 0x00000001},
    {"LBGRP_MISC"                           , 0x00000003, 0x00000001, 0x00000001},
    {"FRM_RATE_TOKENS"                      , 0x00000004, 0x00000001, 0x00000001},
    {"LBGRP_STATE_TBL"                      , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SDLB_LBSET_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PUP_TOKENS"                           , 0x00000000, 0x00000002, 0x00000001},
    {"THRES"                                , 0x00000002, 0x00000002, 0x00000001},
    {"XLB_NEXT"                             , 0x00000004, 0x00000001, 0x00000001},
    {"INH_CTRL"                             , 0x00000005, 0x00000002, 0x00000001},
    {"INH_LBSET_ADDR"                       , 0x00000007, 0x00000001, 0x00000001},
    {"DLB_MISC"                             , 0x00000008, 0x00000001, 0x00000001},
    {"DLB_CFG"                              , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ANA_AC_SDLB[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"MISC"                                 , 0x00012080, 0x00000001, 0x0000000b, regs_within_ANA_AC_SDLB_MISC},
    {"LBGRP_TBL"                            , 0x0001208b, 0x0000000a, 0x00000006, regs_within_ANA_AC_SDLB_LBGRP_TBL},
    {"LBSET_TBL"                            , 0x00000000, 0x00001208, 0x00000010, regs_within_ANA_AC_SDLB_LBSET_TBL},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ANA_ACL_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_S2_CFG"                          , 0x00000000, 0x00000046, 0x00000001},
    {"SWAP_SIP"                             , 0x00000046, 0x00000020, 0x00000001},
    {"PTP_MISC_CTRL"                        , 0x00000066, 0x00000001, 0x00000001},
    {"SWAP_IP_CTRL"                         , 0x00000067, 0x00000001, 0x00000001},
    {"VCAP_S2_MISC_CTRL"                    , 0x00000068, 0x00000001, 0x00000001},
    {"VCAP_S2_MISC_CTRL2"                   , 0x00000069, 0x00000001, 0x00000001},
    {"VCAP_S2_RLEG_STAT"                    , 0x0000006a, 0x00000004, 0x00000001},
    {"VCAP_S2_FRAGMENT_CFG"                 , 0x0000006e, 0x00000001, 0x00000001},
    {"VCAP_S2_RNG_CTRL"                     , 0x0000006f, 0x00000010, 0x00000001},
    {"VCAP_S2_RNG_VALUE_CFG"                , 0x0000007f, 0x00000010, 0x00000001},
    {"VCAP_S2_RNG_OFFSET_CFG"               , 0x0000008f, 0x00000001, 0x00000001},
    {"VOE_LOOPBACK_CFG"                     , 0x00000090, 0x00000001, 0x00000001},
    {"OWN_UPSID"                            , 0x00000091, 0x00000003, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_ACL_PORT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"MAPPED_PORT_CFG"                      , 0x00000001, 0x00000001, 0x00000001},
    {"MISC_CFG"                             , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_ACL_KEY_SEL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_S2_KEY_SEL"                      , 0x00000000, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_ACL_CNT_A[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CNT_A"                                , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_ACL_CNT_B[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CNT_B"                                , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_ACL_PTP_MASTER_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_CLOCK_ID_MSB"                     , 0x00000000, 0x00000001, 0x00000001},
    {"PTP_CLOCK_ID_LSB"                     , 0x00000001, 0x00000001, 0x00000001},
    {"PTP_SRC_PORT_CFG"                     , 0x00000002, 0x00000001, 0x00000001},
    {"PTP_MISC_CFG"                         , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_ACL_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SEC_LOOKUP_STICKY"                    , 0x00000000, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ANA_ACL[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"COMMON"                               , 0x00002000, 0x00000001, 0x00000094, regs_within_ANA_ACL_COMMON},
    {"PORT"                                 , 0x00002094, 0x00000046, 0x00000003, regs_within_ANA_ACL_PORT},
    {"KEY_SEL"                              , 0x00002166, 0x00000086, 0x00000004, regs_within_ANA_ACL_KEY_SEL},
    {"CNT_A"                                , 0x00000000, 0x00001000, 0x00000001, regs_within_ANA_ACL_CNT_A},
    {"CNT_B"                                , 0x00001000, 0x00001000, 0x00000001, regs_within_ANA_ACL_CNT_B},
    {"PTP_MASTER_CFG"                       , 0x0000237e, 0x00000004, 0x00000004, regs_within_ANA_ACL_PTP_MASTER_CFG},
    {"STICKY"                               , 0x0000238e, 0x00000001, 0x00000004, regs_within_ANA_ACL_STICKY},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_PORT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CSC_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"FILTER_CTRL"                          , 0x00000001, 0x00000001, 0x00000001},
    {"VLAN_FILTER_CTRL"                     , 0x00000002, 0x00000003, 0x00000001},
    {"ETAG_FILTER_CTRL"                     , 0x00000005, 0x00000001, 0x00000001},
    {"STACKING_CTRL"                        , 0x00000006, 0x00000001, 0x00000001},
    {"VLAN_TPID_CTRL"                       , 0x00000007, 0x00000001, 0x00000001},
    {"VLAN_CTRL"                            , 0x00000008, 0x00000001, 0x00000001},
    {"VLAN_CTRL_2"                          , 0x00000009, 0x00000001, 0x00000001},
    {"PCP_DEI_TRANS_CFG"                    , 0x0000000a, 0x00000010, 0x00000001},
    {"PORT_ID_CFG"                          , 0x0000001a, 0x00000001, 0x00000001},
    {"PCP_DEI_MAP_CFG"                      , 0x0000001b, 0x00000010, 0x00000001},
    {"QOS_CFG"                              , 0x0000002b, 0x00000001, 0x00000001},
    {"MAP_CFG"                              , 0x0000002c, 0x00000002, 0x00000001},
    {"CAPTURE_CFG"                          , 0x0000002e, 0x00000001, 0x00000001},
    {"CAPTURE_Y1731_AG_CFG"                 , 0x0000002f, 0x00000001, 0x00000001},
    {"CAPTURE_GXRP_CFG"                     , 0x00000030, 0x00000001, 0x00000001},
    {"CAPTURE_BPDU_CFG"                     , 0x00000031, 0x00000001, 0x00000001},
    {"ADV_CL_CFG_2"                         , 0x00000032, 0x00000006, 0x00000001},
    {"ADV_CL_CFG"                           , 0x00000038, 0x00000006, 0x00000001},
    {"ADV_PORT_RNG_CTRL"                    , 0x0000003e, 0x00000008, 0x00000001},
    {"ADV_PORT_RNG_VALUE_CFG"               , 0x00000046, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"OWN_UPSID"                            , 0x00000000, 0x00000003, 0x00000001},
    {"AGGR_CFG"                             , 0x00000003, 0x00000001, 0x00000001},
    {"VLAN_STAG_CFG"                        , 0x00000004, 0x00000003, 0x00000001},
    {"ETAG_CFG"                             , 0x00000007, 0x00000001, 0x00000001},
    {"RTAG_CFG"                             , 0x00000008, 0x00000001, 0x00000001},
    {"CPU_PROTO_QU_CFG"                     , 0x00000009, 0x00000001, 0x00000001},
    {"CPU_8021_QU_CFG"                      , 0x0000000a, 0x00000010, 0x00000001},
    {"CPU_8021_QOS_CFG"                     , 0x0000001a, 0x00000010, 0x00000001},
    {"VRAP_CFG"                             , 0x0000002a, 0x00000001, 0x00000001},
    {"VRAP_HDR_DATA"                        , 0x0000002b, 0x00000001, 0x00000001},
    {"VRAP_HDR_MASK"                        , 0x0000002c, 0x00000001, 0x00000001},
    {"ADV_RNG_CTRL"                         , 0x0000002d, 0x00000008, 0x00000001},
    {"ADV_RNG_VALUE_CFG"                    , 0x00000035, 0x00000008, 0x00000001},
    {"COMMON_VSTAX_CFG"                     , 0x0000003d, 0x00000001, 0x00000001},
    {"CLM_MISC_CTRL"                        , 0x0000003e, 0x00000001, 0x00000001},
    {"CLM_FRAGMENT_CFG"                     , 0x0000003f, 0x00000001, 0x00000001},
    {"DSCP_CFG"                             , 0x00000040, 0x00000040, 0x00000001},
    {"QOS_MAP_CFG"                          , 0x00000080, 0x00000020, 0x00000001},
    {"MPLS_RSV_LBL_CFG"                     , 0x000000a0, 0x00000010, 0x00000001},
    {"CLM_KEY_CFG"                          , 0x000000b0, 0x00000006, 0x00000001},
    {"MPLS_MISC_CFG"                        , 0x000000b6, 0x00000001, 0x00000001},
    {"MPLS_LM_CFG"                          , 0x000000b7, 0x00000001, 0x00000001},
    {"MPLS_CFG"                             , 0x000000b8, 0x00000001, 0x00000001},
    {"OAM_CFG"                              , 0x000000b9, 0x00000001, 0x00000001},
    {"MIP_CTRL"                             , 0x000000ba, 0x00000001, 0x00000001},
    {"GRE_MISC_CFG"                         , 0x000000bb, 0x00000001, 0x00000001},
    {"MISC_CFG"                             , 0x000000bc, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_MPLS_PROFILE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PROFILE_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_MIP_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MIP_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CCM_HMO_CTRL"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MIP_CL_VID_CTRL"                      , 0x00000002, 0x00000001, 0x00000001},
    {"LBM_MAC_HIGH"                         , 0x00000003, 0x00000001, 0x00000001},
    {"LBM_MAC_LOW"                          , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_L2CP_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"L2CP_ENTRY_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_MAP_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SET_CTRL"                             , 0x00000000, 0x00000001, 0x00000001},
    {"MAP_ENTRY"                            , 0x00000001, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_IPT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ISDX_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"OAM_MEP_CFG"                          , 0x00000001, 0x00000001, 0x00000001},
    {"IPT"                                  , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_PPT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PP_CFG"                               , 0x00000000, 0x00000010, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_VMID[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LPM_AFFIX"                            , 0x00000000, 0x00000001, 0x00000001},
    {"VD2_CAPTURE_CFG"                      , 0x00000001, 0x00000001, 0x00000001},
    {"VD2_QOS_CFG"                          , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_CSC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CSC_DISC_CFG"                         , 0x00000000, 0x00000001, 0x00000001},
    {"CSC_DISC_CFG1"                        , 0x00000001, 0x00000001, 0x00000001},
    {"CSC_DISC_CFG2"                        , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FILTER_STICKY"                        , 0x00000000, 0x00000001, 0x00000001},
    {"VLAN_FILTER_STICKY"                   , 0x00000001, 0x00000003, 0x00000001},
    {"ETAG_FILTER_STICKY"                   , 0x00000004, 0x00000001, 0x00000001},
    {"CLASS_STICKY"                         , 0x00000005, 0x00000001, 0x00000001},
    {"CAT_STICKY"                           , 0x00000006, 0x00000001, 0x00000001},
    {"ADV_CL_MPLS_STICKY"                   , 0x00000007, 0x00000001, 0x00000001},
    {"ADV_CL_STICKY"                        , 0x00000008, 0x00000001, 0x00000001},
    {"MIP_STICKY"                           , 0x00000009, 0x00000001, 0x00000001},
    {"IP_HDR_CHK_STICKY"                    , 0x0000000a, 0x00000001, 0x00000001},
    {"GRE_HDR_CHK_STICKY"                   , 0x0000000b, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_STICKY_MASK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FILTER_STICKY_MASK"                   , 0x00000000, 0x00000001, 0x00000001},
    {"VLAN_FILTER_STICKY_MASK"              , 0x00000001, 0x00000003, 0x00000001},
    {"ETAG_FILTER_STICKY_MASK"              , 0x00000004, 0x00000001, 0x00000001},
    {"CLASS_STICKY_MASK"                    , 0x00000005, 0x00000001, 0x00000001},
    {"CAT_STICKY_MASK"                      , 0x00000006, 0x00000001, 0x00000001},
    {"MIP_STICKY_MASK"                      , 0x00000007, 0x00000001, 0x00000001},
    {"IP_HDR_CHK_STICKY_MASK"               , 0x00000008, 0x00000001, 0x00000001},
    {"GRE_HDR_CHK_STICKY_MASK"              , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ANA_CL[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"PORT"                                 , 0x00008000, 0x00000046, 0x00000080, regs_within_ANA_CL_PORT},
    {"COMMON"                               , 0x0000a300, 0x00000001, 0x000000bd, regs_within_ANA_CL_COMMON},
    {"MPLS_PROFILE"                         , 0x0000a3bd, 0x00000012, 0x00000001, regs_within_ANA_CL_MPLS_PROFILE},
    {"MIP_TBL"                              , 0x0000c000, 0x00000400, 0x00000008, regs_within_ANA_CL_MIP_TBL},
    {"L2CP_TBL"                             , 0x00010000, 0x00001020, 0x00000001, regs_within_ANA_CL_L2CP_TBL},
    {"MAP_TBL"                              , 0x0000e000, 0x00000200, 0x00000010, regs_within_ANA_CL_MAP_TBL},
    {"IPT"                                  , 0x00000000, 0x00001000, 0x00000004, regs_within_ANA_CL_IPT},
    {"PPT"                                  , 0x0000a3cf, 0x00000001, 0x00000010, regs_within_ANA_CL_PPT},
    {"VMID"                                 , 0x0000a800, 0x000001ff, 0x00000004, regs_within_ANA_CL_VMID},
    {"CSC"                                  , 0x00004000, 0x00001000, 0x00000004, regs_within_ANA_CL_CSC},
    {"STICKY"                               , 0x0000a3df, 0x00000001, 0x0000000c, regs_within_ANA_CL_STICKY},
    {"STICKY_MASK"                          , 0x0000a3eb, 0x00000004, 0x0000000a, regs_within_ANA_CL_STICKY_MASK},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ANA_L2_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FWD_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"LRN_CFG"                              , 0x00000001, 0x00000001, 0x00000001},
    {"FILTER_OTHER_CTRL"                    , 0x00000002, 0x00000001, 0x00000001},
    {"FILTER_LOCAL_CTRL"                    , 0x00000003, 0x00000001, 0x00000001},
    {"FILTER_LOCAL_CTRL1"                   , 0x00000004, 0x00000001, 0x00000001},
    {"FILTER_LOCAL_CTRL2"                   , 0x00000005, 0x00000001, 0x00000001},
    {"AUTO_LRN_CFG"                         , 0x00000006, 0x00000001, 0x00000001},
    {"AUTO_LRN_CFG1"                        , 0x00000007, 0x00000001, 0x00000001},
    {"AUTO_LRN_CFG2"                        , 0x00000008, 0x00000001, 0x00000001},
    {"LRN_SECUR_CFG"                        , 0x00000009, 0x00000001, 0x00000001},
    {"LRN_SECUR_CFG1"                       , 0x0000000a, 0x00000001, 0x00000001},
    {"LRN_SECUR_CFG2"                       , 0x0000000b, 0x00000001, 0x00000001},
    {"LRN_SECUR_LOCKED_CFG"                 , 0x0000000c, 0x00000001, 0x00000001},
    {"LRN_SECUR_LOCKED_CFG1"                , 0x0000000d, 0x00000001, 0x00000001},
    {"LRN_SECUR_LOCKED_CFG2"                , 0x0000000e, 0x00000001, 0x00000001},
    {"LRN_COPY_CFG"                         , 0x0000000f, 0x00000001, 0x00000001},
    {"LRN_COPY_CFG1"                        , 0x00000010, 0x00000001, 0x00000001},
    {"LRN_COPY_CFG2"                        , 0x00000011, 0x00000001, 0x00000001},
    {"PORT_DLB_CFG"                         , 0x00000012, 0x00000041, 0x00000001},
    {"PORT_ISDX_LIMIT_CFG"                  , 0x00000053, 0x00000041, 0x00000001},
    {"SCAN_FID_CTRL"                        , 0x00000094, 0x00000001, 0x00000001},
    {"SCAN_FID_CFG"                         , 0x00000095, 0x00000010, 0x00000001},
    {"MOVELOG_STICKY"                       , 0x000000a5, 0x00000001, 0x00000001},
    {"MOVELOG_STICKY1"                      , 0x000000a6, 0x00000001, 0x00000001},
    {"MOVELOG_STICKY2"                      , 0x000000a7, 0x00000001, 0x00000001},
    {"OWN_UPSID"                            , 0x000000a8, 0x00000003, 0x00000001},
    {"VSTAX_CTRL"                           , 0x000000ab, 0x00000001, 0x00000001},
    {"INTR"                                 , 0x000000ac, 0x00000001, 0x00000001},
    {"INTR_ENA"                             , 0x000000ad, 0x00000001, 0x00000001},
    {"INTR_IDENT"                           , 0x000000ae, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L2_LRN_LIMIT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FID_LIMIT_STATUS"                     , 0x00000000, 0x00000001, 0x00000001},
    {"FID_LIMIT_CTRL"                       , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L2_ISDX_LIMIT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ISDX_LIMIT_STATUS"                    , 0x00000000, 0x00000001, 0x00000001},
    {"ISDX_LIMIT_CTRL"                      , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L2_PORT_LIMIT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PORT_LIMIT_STATUS"                    , 0x00000000, 0x00000001, 0x00000001},
    {"PORT_LIMIT_CTRL"                      , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L2_ISDX[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SERVICE_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"PORT_MASK_CFG"                        , 0x00000001, 0x00000001, 0x00000001},
    {"PORT_MASK_CFG1"                       , 0x00000002, 0x00000001, 0x00000001},
    {"PORT_MASK_CFG2"                       , 0x00000003, 0x00000001, 0x00000001},
    {"QGRP_CFG"                             , 0x00000004, 0x00000001, 0x00000001},
    {"MISC_CFG"                             , 0x00000005, 0x00000001, 0x00000001},
    {"DLB_COS_CFG"                          , 0x00000006, 0x00000008, 0x00000001},
    {"DLB_CFG"                              , 0x0000000e, 0x00000001, 0x00000001},
    {"ISDX_BASE_CFG"                        , 0x0000000f, 0x00000001, 0x00000001},
    {"ISDX_COS_CFG"                         , 0x00000010, 0x00000008, 0x00000001},
    {"ISDX_LIMIT_CFG"                       , 0x00000018, 0x00000001, 0x00000001},
    {"TSN_CFG"                              , 0x00000019, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L2_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STICKY"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L2_STICKY_MASK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STICKY_MASK"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ANA_L2[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"COMMON"                               , 0x000228c2, 0x00000001, 0x000000af, regs_within_ANA_L2_COMMON},
    {"LRN_LIMIT"                            , 0x00020000, 0x00001400, 0x00000002, regs_within_ANA_L2_LRN_LIMIT},
    {"ISDX_LIMIT"                           , 0x00023000, 0x00000600, 0x00000002, regs_within_ANA_L2_ISDX_LIMIT},
    {"PORT_LIMIT"                           , 0x00022800, 0x00000061, 0x00000002, regs_within_ANA_L2_PORT_LIMIT},
    {"ISDX"                                 , 0x00000000, 0x00001000, 0x00000020, regs_within_ANA_L2_ISDX},
    {"STICKY"                               , 0x00022971, 0x00000001, 0x00000001, regs_within_ANA_L2_STICKY},
    {"STICKY_MASK"                          , 0x00022972, 0x00000004, 0x00000001, regs_within_ANA_L2_STICKY_MASK},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MISC_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {"VLAN_CTRL"                            , 0x00000001, 0x00000001, 0x00000001},
    {"L3_UC_ENA"                            , 0x00000002, 0x00000001, 0x00000001},
    {"L3_UC_ENA1"                           , 0x00000003, 0x00000001, 0x00000001},
    {"L3_UC_ENA2"                           , 0x00000004, 0x00000001, 0x00000001},
    {"L3_MC_ENA"                            , 0x00000005, 0x00000001, 0x00000001},
    {"L3_MC_ENA1"                           , 0x00000006, 0x00000001, 0x00000001},
    {"L3_MC_ENA2"                           , 0x00000007, 0x00000001, 0x00000001},
    {"SKIP_RLEG_DMAC_CHK"                   , 0x00000008, 0x00000001, 0x00000001},
    {"SKIP_RLEG_DMAC_CHK1"                  , 0x00000009, 0x00000001, 0x00000001},
    {"SKIP_RLEG_DMAC_CHK2"                  , 0x0000000a, 0x00000001, 0x00000001},
    {"PORT_FWD_CTRL"                        , 0x0000000b, 0x00000001, 0x00000001},
    {"PORT_FWD_CTRL1"                       , 0x0000000c, 0x00000001, 0x00000001},
    {"PORT_FWD_CTRL2"                       , 0x0000000d, 0x00000001, 0x00000001},
    {"PORT_LRN_CTRL"                        , 0x0000000e, 0x00000001, 0x00000001},
    {"PORT_LRN_CTRL1"                       , 0x0000000f, 0x00000001, 0x00000001},
    {"PORT_LRN_CTRL2"                       , 0x00000010, 0x00000001, 0x00000001},
    {"VLAN_FILTER_CTRL"                     , 0x00000011, 0x00000001, 0x00000001},
    {"VLAN_FILTER_CTRL1"                    , 0x00000012, 0x00000001, 0x00000001},
    {"VLAN_FILTER_CTRL2"                    , 0x00000013, 0x00000001, 0x00000001},
    {"VLAN_ISOLATED_CFG"                    , 0x00000014, 0x00000001, 0x00000001},
    {"VLAN_ISOLATED_CFG1"                   , 0x00000015, 0x00000001, 0x00000001},
    {"VLAN_ISOLATED_CFG2"                   , 0x00000016, 0x00000001, 0x00000001},
    {"VLAN_COMMUNITY_CFG"                   , 0x00000017, 0x00000001, 0x00000001},
    {"VLAN_COMMUNITY_CFG1"                  , 0x00000018, 0x00000001, 0x00000001},
    {"VLAN_COMMUNITY_CFG2"                  , 0x00000019, 0x00000001, 0x00000001},
    {"ROUTING_CFG"                          , 0x0000001a, 0x00000001, 0x00000001},
    {"ROUTING_CFG2"                         , 0x0000001b, 0x00000001, 0x00000001},
    {"RLEG_CFG_0"                           , 0x0000001c, 0x00000001, 0x00000001},
    {"RLEG_CFG_1"                           , 0x0000001d, 0x00000001, 0x00000001},
    {"CPU_QU_CFG"                           , 0x0000001e, 0x00000001, 0x00000001},
    {"CPU_QU_CFG2"                          , 0x0000001f, 0x00000001, 0x00000001},
    {"VRRP_IP4_CFG_0"                       , 0x00000020, 0x00000001, 0x00000001},
    {"VRRP_IP4_CFG_1"                       , 0x00000021, 0x00000001, 0x00000001},
    {"VRRP_IP6_CFG_0"                       , 0x00000022, 0x00000001, 0x00000001},
    {"VRRP_IP6_CFG_1"                       , 0x00000023, 0x00000001, 0x00000001},
    {"SIP_SECURE_ENA"                       , 0x00000024, 0x00000001, 0x00000001},
    {"SIP_SECURE_ENA1"                      , 0x00000025, 0x00000001, 0x00000001},
    {"SIP_SECURE_ENA2"                      , 0x00000026, 0x00000001, 0x00000001},
    {"DIP_SECURE_ENA"                       , 0x00000027, 0x00000001, 0x00000001},
    {"DIP_SECURE_ENA1"                      , 0x00000028, 0x00000001, 0x00000001},
    {"DIP_SECURE_ENA2"                      , 0x00000029, 0x00000001, 0x00000001},
    {"SIP_RPF_ENA"                          , 0x0000002a, 0x00000001, 0x00000001},
    {"SIP_RPF_ENA1"                         , 0x0000002b, 0x00000001, 0x00000001},
    {"SIP_RPF_ENA2"                         , 0x0000002c, 0x00000001, 0x00000001},
    {"SERVICE_CFG"                          , 0x0000002d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_TUPE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TUPE_MISC"                            , 0x00000000, 0x00000001, 0x00000001},
    {"TUPE_ADDR"                            , 0x00000001, 0x00000001, 0x00000001},
    {"TUPE_CMD_PORT_MASK_CLR"               , 0x00000002, 0x00000001, 0x00000001},
    {"TUPE_CMD_PORT_MASK_CLR1"              , 0x00000003, 0x00000001, 0x00000001},
    {"TUPE_CMD_PORT_MASK_CLR2"              , 0x00000004, 0x00000001, 0x00000001},
    {"TUPE_CMD_PORT_MASK_SET"               , 0x00000005, 0x00000001, 0x00000001},
    {"TUPE_CMD_PORT_MASK_SET1"              , 0x00000006, 0x00000001, 0x00000001},
    {"TUPE_CMD_PORT_MASK_SET2"              , 0x00000007, 0x00000001, 0x00000001},
    {"TUPE_CTRL_VAL"                        , 0x00000008, 0x00000001, 0x00000001},
    {"TUPE_CTRL_VAL_MASK"                   , 0x00000009, 0x00000001, 0x00000001},
    {"TUPE_CTRL_BIT_MASK"                   , 0x0000000a, 0x00000001, 0x00000001},
    {"TUPE_PORT_MASK_A"                     , 0x0000000b, 0x00000001, 0x00000001},
    {"TUPE_PORT_MASK_A1"                    , 0x0000000c, 0x00000001, 0x00000001},
    {"TUPE_PORT_MASK_A2"                    , 0x0000000d, 0x00000001, 0x00000001},
    {"TUPE_PORT_MASK_B"                     , 0x0000000e, 0x00000001, 0x00000001},
    {"TUPE_PORT_MASK_B1"                    , 0x0000000f, 0x00000001, 0x00000001},
    {"TUPE_PORT_MASK_B2"                    , 0x00000010, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_VLAN[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VMID_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"BUM_CFG"                              , 0x00000001, 0x00000001, 0x00000001},
    {"VLAN_CFG"                             , 0x00000002, 0x00000001, 0x00000001},
    {"TUPE_CTRL"                            , 0x00000003, 0x00000001, 0x00000001},
    {"VLAN_MASK_CFG"                        , 0x00000004, 0x00000001, 0x00000001},
    {"VLAN_MASK_CFG1"                       , 0x00000005, 0x00000001, 0x00000001},
    {"VLAN_MASK_CFG2"                       , 0x00000006, 0x00000001, 0x00000001},
    {"QGRP_CFG"                             , 0x00000007, 0x00000001, 0x00000001},
    {"MISC"                                 , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_MSTP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MSTP_FWD_CFG"                         , 0x00000000, 0x00000001, 0x00000001},
    {"MSTP_FWD_CFG1"                        , 0x00000001, 0x00000001, 0x00000001},
    {"MSTP_FWD_CFG2"                        , 0x00000002, 0x00000001, 0x00000001},
    {"MSTP_LRN_CFG"                         , 0x00000003, 0x00000001, 0x00000001},
    {"MSTP_LRN_CFG1"                        , 0x00000004, 0x00000001, 0x00000001},
    {"MSTP_LRN_CFG2"                        , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_VMID[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RLEG_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {"VRRP_CFG"                             , 0x00000001, 0x00000004, 0x00000001},
    {"VMID_MC"                              , 0x00000005, 0x00000001, 0x00000001},
    {"SIP_RPF"                              , 0x00000006, 0x00000001, 0x00000001},
    {"MAX_LEN"                              , 0x00000007, 0x00000001, 0x00000001},
    {"VMID_ENCAP"                           , 0x00000008, 0x00000001, 0x00000001},
    {"VMID_MISC"                            , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_ARP_PTR_REMAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ARP_PTR_REMAP_CFG"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_ARP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ARP_CFG_0"                            , 0x00000000, 0x00000001, 0x00000001},
    {"ARP_CFG_1"                            , 0x00000001, 0x00000001, 0x00000001},
    {"ARP_CFG_2"                            , 0x00000002, 0x00000001, 0x00000001},
    {"ARP_ENCAP"                            , 0x00000003, 0x00000001, 0x00000001},
    {"ARP_MISC"                             , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_L3MC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EVMID_MASK_CFG"                       , 0x00000000, 0x00000004, 0x00000001},
    {"L3MC_CTRL"                            , 0x00000004, 0x00000001, 0x00000001},
    {"L3MC_NEXT_PTR"                        , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_LPM_REMAP_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"L3_LPM_REMAP_STICKY"                  , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_VLAN_ARP_L3MC_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VLAN_STICKY"                          , 0x00000000, 0x00000001, 0x00000001},
    {"L3_ARP_IPMC_STICKY"                   , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_L3_STICKY_MASK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RLEG_STICKY_MASK"                     , 0x00000000, 0x00000001, 0x00000001},
    {"ROUT_STICKY_MASK"                     , 0x00000001, 0x00000001, 0x00000001},
    {"SECUR_STICKY_MASK"                    , 0x00000002, 0x00000001, 0x00000001},
    {"VLAN_MSTP_STICKY_MASK"                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ANA_L3[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"COMMON"                               , 0x0001e210, 0x00000001, 0x0000002e, regs_within_ANA_L3_COMMON},
    {"TUPE"                                 , 0x0001e280, 0x00000001, 0x00000011, regs_within_ANA_L3_TUPE},
    {"VLAN"                                 , 0x00000000, 0x00001400, 0x00000010, regs_within_ANA_L3_VLAN},
    {"MSTP"                                 , 0x0001e000, 0x00000042, 0x00000008, regs_within_ANA_L3_MSTP},
    {"VMID"                                 , 0x0001c000, 0x000001ff, 0x00000010, regs_within_ANA_L3_VMID},
    {"ARP_PTR_REMAP"                        , 0x0001e240, 0x00000040, 0x00000001, regs_within_ANA_L3_ARP_PTR_REMAP},
    {"ARP"                                  , 0x00014000, 0x00000800, 0x00000008, regs_within_ANA_L3_ARP},
    {"L3MC"                                 , 0x00018000, 0x00000800, 0x00000008, regs_within_ANA_L3_L3MC},
    {"LPM_REMAP_STICKY"                     , 0x0001dff0, 0x00000001, 0x00000001, regs_within_ANA_L3_LPM_REMAP_STICKY},
    {"VLAN_ARP_L3MC_STICKY"                 , 0x0001dff1, 0x00000001, 0x00000002, regs_within_ANA_L3_VLAN_ARP_L3MC_STICKY},
    {"L3_STICKY_MASK"                       , 0x0001e291, 0x00000004, 0x00000004, regs_within_ANA_L3_L3_STICKY_MASK},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ASM_DEV_STATISTICS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RX_IN_BYTES_CNT"                      , 0x00000000, 0x00000001, 0x00000001},
    {"RX_SYMBOL_ERR_CNT"                    , 0x00000001, 0x00000001, 0x00000001},
    {"RX_PAUSE_CNT"                         , 0x00000002, 0x00000001, 0x00000001},
    {"RX_UNSUP_OPCODE_CNT"                  , 0x00000003, 0x00000001, 0x00000001},
    {"RX_OK_BYTES_CNT"                      , 0x00000004, 0x00000001, 0x00000001},
    {"RX_BAD_BYTES_CNT"                     , 0x00000005, 0x00000001, 0x00000001},
    {"RX_UC_CNT"                            , 0x00000006, 0x00000001, 0x00000001},
    {"RX_MC_CNT"                            , 0x00000007, 0x00000001, 0x00000001},
    {"RX_BC_CNT"                            , 0x00000008, 0x00000001, 0x00000001},
    {"RX_CRC_ERR_CNT"                       , 0x00000009, 0x00000001, 0x00000001},
    {"RX_UNDERSIZE_CNT"                     , 0x0000000a, 0x00000001, 0x00000001},
    {"RX_FRAGMENTS_CNT"                     , 0x0000000b, 0x00000001, 0x00000001},
    {"RX_IN_RANGE_LEN_ERR_CNT"              , 0x0000000c, 0x00000001, 0x00000001},
    {"RX_OUT_OF_RANGE_LEN_ERR_CNT"          , 0x0000000d, 0x00000001, 0x00000001},
    {"RX_OVERSIZE_CNT"                      , 0x0000000e, 0x00000001, 0x00000001},
    {"RX_JABBERS_CNT"                       , 0x0000000f, 0x00000001, 0x00000001},
    {"RX_SIZE64_CNT"                        , 0x00000010, 0x00000001, 0x00000001},
    {"RX_SIZE65TO127_CNT"                   , 0x00000011, 0x00000001, 0x00000001},
    {"RX_SIZE128TO255_CNT"                  , 0x00000012, 0x00000001, 0x00000001},
    {"RX_SIZE256TO511_CNT"                  , 0x00000013, 0x00000001, 0x00000001},
    {"RX_SIZE512TO1023_CNT"                 , 0x00000014, 0x00000001, 0x00000001},
    {"RX_SIZE1024TO1518_CNT"                , 0x00000015, 0x00000001, 0x00000001},
    {"RX_SIZE1519TOMAX_CNT"                 , 0x00000016, 0x00000001, 0x00000001},
    {"RX_IPG_SHRINK_CNT"                    , 0x00000017, 0x00000001, 0x00000001},
    {"TX_OUT_BYTES_CNT"                     , 0x00000018, 0x00000001, 0x00000001},
    {"TX_PAUSE_CNT"                         , 0x00000019, 0x00000001, 0x00000001},
    {"TX_OK_BYTES_CNT"                      , 0x0000001a, 0x00000001, 0x00000001},
    {"TX_UC_CNT"                            , 0x0000001b, 0x00000001, 0x00000001},
    {"TX_MC_CNT"                            , 0x0000001c, 0x00000001, 0x00000001},
    {"TX_BC_CNT"                            , 0x0000001d, 0x00000001, 0x00000001},
    {"TX_SIZE64_CNT"                        , 0x0000001e, 0x00000001, 0x00000001},
    {"TX_SIZE65TO127_CNT"                   , 0x0000001f, 0x00000001, 0x00000001},
    {"TX_SIZE128TO255_CNT"                  , 0x00000020, 0x00000001, 0x00000001},
    {"TX_SIZE256TO511_CNT"                  , 0x00000021, 0x00000001, 0x00000001},
    {"TX_SIZE512TO1023_CNT"                 , 0x00000022, 0x00000001, 0x00000001},
    {"TX_SIZE1024TO1518_CNT"                , 0x00000023, 0x00000001, 0x00000001},
    {"TX_SIZE1519TOMAX_CNT"                 , 0x00000024, 0x00000001, 0x00000001},
    {"RX_ALIGNMENT_LOST_CNT"                , 0x00000025, 0x00000001, 0x00000001},
    {"RX_TAGGED_FRMS_CNT"                   , 0x00000026, 0x00000001, 0x00000001},
    {"RX_UNTAGGED_FRMS_CNT"                 , 0x00000027, 0x00000001, 0x00000001},
    {"TX_TAGGED_FRMS_CNT"                   , 0x00000028, 0x00000001, 0x00000001},
    {"TX_UNTAGGED_FRMS_CNT"                 , 0x00000029, 0x00000001, 0x00000001},
    {"PMAC_RX_SYMBOL_ERR_CNT"               , 0x0000002a, 0x00000001, 0x00000001},
    {"PMAC_RX_PAUSE_CNT"                    , 0x0000002b, 0x00000001, 0x00000001},
    {"PMAC_RX_UNSUP_OPCODE_CNT"             , 0x0000002c, 0x00000001, 0x00000001},
    {"PMAC_RX_OK_BYTES_CNT"                 , 0x0000002d, 0x00000001, 0x00000001},
    {"PMAC_RX_BAD_BYTES_CNT"                , 0x0000002e, 0x00000001, 0x00000001},
    {"PMAC_RX_UC_CNT"                       , 0x0000002f, 0x00000001, 0x00000001},
    {"PMAC_RX_MC_CNT"                       , 0x00000030, 0x00000001, 0x00000001},
    {"PMAC_RX_BC_CNT"                       , 0x00000031, 0x00000001, 0x00000001},
    {"PMAC_RX_CRC_ERR_CNT"                  , 0x00000032, 0x00000001, 0x00000001},
    {"PMAC_RX_UNDERSIZE_CNT"                , 0x00000033, 0x00000001, 0x00000001},
    {"PMAC_RX_FRAGMENTS_CNT"                , 0x00000034, 0x00000001, 0x00000001},
    {"PMAC_RX_IN_RANGE_LEN_ERR_CNT"         , 0x00000035, 0x00000001, 0x00000001},
    {"PMAC_RX_OUT_OF_RANGE_LEN_ERR_CNT"     , 0x00000036, 0x00000001, 0x00000001},
    {"PMAC_RX_OVERSIZE_CNT"                 , 0x00000037, 0x00000001, 0x00000001},
    {"PMAC_RX_JABBERS_CNT"                  , 0x00000038, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE64_CNT"                   , 0x00000039, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE65TO127_CNT"              , 0x0000003a, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE128TO255_CNT"             , 0x0000003b, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE256TO511_CNT"             , 0x0000003c, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE512TO1023_CNT"            , 0x0000003d, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE1024TO1518_CNT"           , 0x0000003e, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE1519TOMAX_CNT"            , 0x0000003f, 0x00000001, 0x00000001},
    {"PMAC_TX_PAUSE_CNT"                    , 0x00000040, 0x00000001, 0x00000001},
    {"PMAC_TX_OK_BYTES_CNT"                 , 0x00000041, 0x00000001, 0x00000001},
    {"PMAC_TX_UC_CNT"                       , 0x00000042, 0x00000001, 0x00000001},
    {"PMAC_TX_MC_CNT"                       , 0x00000043, 0x00000001, 0x00000001},
    {"PMAC_TX_BC_CNT"                       , 0x00000044, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE64_CNT"                   , 0x00000045, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE65TO127_CNT"              , 0x00000046, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE128TO255_CNT"             , 0x00000047, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE256TO511_CNT"             , 0x00000048, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE512TO1023_CNT"            , 0x00000049, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE1024TO1518_CNT"           , 0x0000004a, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE1519TOMAX_CNT"            , 0x0000004b, 0x00000001, 0x00000001},
    {"PMAC_RX_ALIGNMENT_LOST_CNT"           , 0x0000004c, 0x00000001, 0x00000001},
    {"MM_RX_ASSEMBLY_ERR_CNT"               , 0x0000004d, 0x00000001, 0x00000001},
    {"MM_RX_SMD_ERR_CNT"                    , 0x0000004e, 0x00000001, 0x00000001},
    {"MM_RX_ASSEMBLY_OK_CNT"                , 0x0000004f, 0x00000001, 0x00000001},
    {"MM_RX_MERGE_FRAG_CNT"                 , 0x00000050, 0x00000001, 0x00000001},
    {"MM_TX_PFRAGMENT_CNT"                  , 0x00000051, 0x00000001, 0x00000001},
    {"TX_MULTI_COLL_CNT"                    , 0x00000052, 0x00000001, 0x00000001},
    {"TX_LATE_COLL_CNT"                     , 0x00000053, 0x00000001, 0x00000001},
    {"TX_XCOLL_CNT"                         , 0x00000054, 0x00000001, 0x00000001},
    {"TX_DEFER_CNT"                         , 0x00000055, 0x00000001, 0x00000001},
    {"TX_XDEFER_CNT"                        , 0x00000056, 0x00000001, 0x00000001},
    {"TX_BACKOFF1_CNT"                      , 0x00000057, 0x00000001, 0x00000001},
    {"TX_CSENSE_CNT"                        , 0x00000058, 0x00000001, 0x00000001},
    {"RX_IN_BYTES_MSB_CNT"                  , 0x00000059, 0x00000001, 0x00000001},
    {"RX_OK_BYTES_MSB_CNT"                  , 0x0000005a, 0x00000001, 0x00000001},
    {"PMAC_RX_OK_BYTES_MSB_CNT"             , 0x0000005b, 0x00000001, 0x00000001},
    {"RX_BAD_BYTES_MSB_CNT"                 , 0x0000005c, 0x00000001, 0x00000001},
    {"PMAC_RX_BAD_BYTES_MSB_CNT"            , 0x0000005d, 0x00000001, 0x00000001},
    {"TX_OUT_BYTES_MSB_CNT"                 , 0x0000005e, 0x00000001, 0x00000001},
    {"TX_OK_BYTES_MSB_CNT"                  , 0x0000005f, 0x00000001, 0x00000001},
    {"PMAC_TX_OK_BYTES_MSB_CNT"             , 0x00000060, 0x00000001, 0x00000001},
    {"RX_SYNC_LOST_ERR_CNT"                 , 0x00000061, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"MAC_ADDR_HIGH_CFG"                    , 0x00000001, 0x00000043, 0x00000001},
    {"MAC_ADDR_LOW_CFG"                     , 0x00000044, 0x00000043, 0x00000001},
    {"PORT_CFG"                             , 0x00000087, 0x00000043, 0x00000001},
    {"CPU_FC_CFG"                           , 0x000000ca, 0x00000001, 0x00000001},
    {"PAUSE_CFG"                            , 0x000000cb, 0x00000043, 0x00000001},
    {"INJ_VLAN_CFG"                         , 0x0000010e, 0x00000001, 0x00000001},
    {"TIME_TICK_CFG"                        , 0x0000010f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_DBG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DBG_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"ERR_STICKY"                           , 0x00000001, 0x00000009, 0x00000001},
    {"PRE_CNT_OFLW_STICKY"                  , 0x0000000a, 0x00000001, 0x00000001},
    {"CELLBUF_STAT"                         , 0x0000000b, 0x00000009, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_PORT_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PORT_STICKY"                          , 0x00000000, 0x00000043, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_PFC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PFC_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"PFC_TIMER"                            , 0x00000001, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_PFC_TIMER_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PFC_TIMER_MAX"                        , 0x00000000, 0x00000007, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_LBK_WM_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VD_FC_WM"                             , 0x00000000, 0x00000003, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_LBK_MISC_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LBK_AGING_DIS"                        , 0x00000000, 0x00000005, 0x00000001},
    {"LBK_FIFO_CFG"                         , 0x00000005, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_LBK_STAT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LBK_OVFLW_STICKY"                     , 0x00000000, 0x00000005, 0x00000001},
    {"LBK_AGING_STICKY"                     , 0x00000005, 0x00000005, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_RAM_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RAM_INIT"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_COREMEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CM_ADDR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CM_DATA_WR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"CM_DATA_RD"                           , 0x00000002, 0x00000001, 0x00000001},
    {"CM_OP"                                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ASM[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"DEV_STATISTICS"                       , 0x00000000, 0x00000041, 0x00000080, regs_within_ASM_DEV_STATISTICS},
    {"CFG"                                  , 0x00002080, 0x00000001, 0x00000110, regs_within_ASM_CFG},
#ifndef VTSS_RELEASE
    {"DBG"                                  , 0x00002190, 0x00000001, 0x00000014, regs_within_ASM_DBG},
#endif
    {"PORT_STATUS"                          , 0x000021a4, 0x00000001, 0x00000043, regs_within_ASM_PORT_STATUS},
    {"PFC"                                  , 0x00002800, 0x00000043, 0x00000010, regs_within_ASM_PFC},
    {"PFC_TIMER_CFG"                        , 0x000021e7, 0x00000001, 0x00000007, regs_within_ASM_PFC_TIMER_CFG},
    {"LBK_WM_CFG"                           , 0x000021ee, 0x00000001, 0x00000003, regs_within_ASM_LBK_WM_CFG},
    {"LBK_MISC_CFG"                         , 0x000021f1, 0x00000001, 0x00000009, regs_within_ASM_LBK_MISC_CFG},
    {"LBK_STAT"                             , 0x000021fa, 0x00000001, 0x0000000a, regs_within_ASM_LBK_STAT},
    {"RAM_CTRL"                             , 0x00002204, 0x00000001, 0x00000001, regs_within_ASM_RAM_CTRL},
#ifndef VTSS_RELEASE
    {"COREMEM"                              , 0x00002205, 0x00000001, 0x00000004, regs_within_ASM_COREMEM},
#endif
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_OTP_MEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"OTP_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"OTP_RCR"                              , 0x00000001, 0x00000003, 0x00000001},
    {"OTP_MSC"                              , 0x00000004, 0x00000004, 0x00000001},
    {"OTP_ID"                               , 0x00000008, 0x00000001, 0x00000001},
    {"OTP_RND"                              , 0x00000009, 0x00000008, 0x00000001},
    {"OTP_PRD"                              , 0x00000011, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_CHIP_TOP[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"OTP_MEM"                              , 0x00000000, 0x00000001, 0x00000019, regs_within_CHIP_TOP_OTP_MEM},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_CLKGEN_AOUT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AOUT_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CLKGEN_HSIO_CLKTREE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"HSIO_CLKTREE_CFG"                     , 0x00000000, 0x00000001, 0x00000001},
    {"HSIO_CLKTREE_STATUS"                  , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CLKGEN_LCPLL1[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LCPLL1_CORE_CLK_CFG"                  , 0x00000000, 0x00000001, 0x00000001},
    {"LCPLL1_DDR_CLK_CFG"                   , 0x00000001, 0x00000001, 0x00000001},
    {"LCPLL1_CPU2_CLK_CFG"                  , 0x00000002, 0x00000001, 0x00000001},
    {"LCPLL1_ARM2_CLK_CFG"                  , 0x00000003, 0x00000001, 0x00000001},
    {"LCPLL1_AUX1_CLK_CFG"                  , 0x00000004, 0x00000001, 0x00000001},
    {"LCPLL1_AUX2_CLK_CFG"                  , 0x00000005, 0x00000001, 0x00000001},
    {"LCPLL1_AUX3_CLK_CFG"                  , 0x00000006, 0x00000001, 0x00000001},
    {"LCPLL1_AUX4_CLK_CFG"                  , 0x00000007, 0x00000001, 0x00000001},
    {"LCPLL1_SYNCE_CFG"                     , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_CLKGEN[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"AOUT"                                 , 0x00000000, 0x00000001, 0x00000001, regs_within_CLKGEN_AOUT},
    {"HSIO_CLKTREE"                         , 0x00000001, 0x00000001, 0x00000002, regs_within_CLKGEN_HSIO_CLKTREE},
    {"LCPLL1"                               , 0x00000003, 0x00000001, 0x00000009, regs_within_CLKGEN_LCPLL1},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_DEV10G_MAC_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MAC_ENA_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"MAC_MODE_CFG"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MAC_MAXLEN_CFG"                       , 0x00000002, 0x00000001, 0x00000001},
    {"MAC_NUM_TAGS_CFG"                     , 0x00000003, 0x00000001, 0x00000001},
    {"MAC_TAGS_CFG"                         , 0x00000004, 0x00000003, 0x00000001},
    {"MAC_ADV_CHK_CFG"                      , 0x00000007, 0x00000001, 0x00000001},
    {"MAC_LFS_CFG"                          , 0x00000008, 0x00000001, 0x00000001},
    {"MAC_LB_CFG"                           , 0x00000009, 0x00000001, 0x00000001},
    {"MAC_RX_LANE_STICKY_0"                 , 0x0000000a, 0x00000001, 0x00000001},
    {"MAC_RX_LANE_STICKY_1"                 , 0x0000000b, 0x00000001, 0x00000001},
    {"MAC_TX_MONITOR_STICKY"                , 0x0000000c, 0x00000001, 0x00000001},
    {"MAC_STICKY"                           , 0x0000000d, 0x00000001, 0x00000001},
    {"PMAC_STICKY"                          , 0x0000000e, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_DEV_STATISTICS_32BIT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RX_SYMBOL_ERR_CNT"                    , 0x00000000, 0x00000001, 0x00000001},
    {"RX_PAUSE_CNT"                         , 0x00000001, 0x00000001, 0x00000001},
    {"RX_UNSUP_OPCODE_CNT"                  , 0x00000002, 0x00000001, 0x00000001},
    {"RX_UC_CNT"                            , 0x00000003, 0x00000001, 0x00000001},
    {"RX_MC_CNT"                            , 0x00000004, 0x00000001, 0x00000001},
    {"RX_BC_CNT"                            , 0x00000005, 0x00000001, 0x00000001},
    {"RX_CRC_ERR_CNT"                       , 0x00000006, 0x00000001, 0x00000001},
    {"RX_UNDERSIZE_CNT"                     , 0x00000007, 0x00000001, 0x00000001},
    {"RX_FRAGMENTS_CNT"                     , 0x00000008, 0x00000001, 0x00000001},
    {"RX_IN_RANGE_LEN_ERR_CNT"              , 0x00000009, 0x00000001, 0x00000001},
    {"RX_OUT_OF_RANGE_LEN_ERR_CNT"          , 0x0000000a, 0x00000001, 0x00000001},
    {"RX_OVERSIZE_CNT"                      , 0x0000000b, 0x00000001, 0x00000001},
    {"RX_JABBERS_CNT"                       , 0x0000000c, 0x00000001, 0x00000001},
    {"RX_SIZE64_CNT"                        , 0x0000000d, 0x00000001, 0x00000001},
    {"RX_SIZE65TO127_CNT"                   , 0x0000000e, 0x00000001, 0x00000001},
    {"RX_SIZE128TO255_CNT"                  , 0x0000000f, 0x00000001, 0x00000001},
    {"RX_SIZE256TO511_CNT"                  , 0x00000010, 0x00000001, 0x00000001},
    {"RX_SIZE512TO1023_CNT"                 , 0x00000011, 0x00000001, 0x00000001},
    {"RX_SIZE1024TO1518_CNT"                , 0x00000012, 0x00000001, 0x00000001},
    {"RX_SIZE1519TOMAX_CNT"                 , 0x00000013, 0x00000001, 0x00000001},
    {"RX_IPG_SHRINK_CNT"                    , 0x00000014, 0x00000001, 0x00000001},
    {"TX_PAUSE_CNT"                         , 0x00000015, 0x00000001, 0x00000001},
    {"TX_UC_CNT"                            , 0x00000016, 0x00000001, 0x00000001},
    {"TX_MC_CNT"                            , 0x00000017, 0x00000001, 0x00000001},
    {"TX_BC_CNT"                            , 0x00000018, 0x00000001, 0x00000001},
    {"TX_SIZE64_CNT"                        , 0x00000019, 0x00000001, 0x00000001},
    {"TX_SIZE65TO127_CNT"                   , 0x0000001a, 0x00000001, 0x00000001},
    {"TX_SIZE128TO255_CNT"                  , 0x0000001b, 0x00000001, 0x00000001},
    {"TX_SIZE256TO511_CNT"                  , 0x0000001c, 0x00000001, 0x00000001},
    {"TX_SIZE512TO1023_CNT"                 , 0x0000001d, 0x00000001, 0x00000001},
    {"TX_SIZE1024TO1518_CNT"                , 0x0000001e, 0x00000001, 0x00000001},
    {"TX_SIZE1519TOMAX_CNT"                 , 0x0000001f, 0x00000001, 0x00000001},
    {"RX_ALIGNMENT_LOST_CNT"                , 0x00000020, 0x00000001, 0x00000001},
    {"RX_TAGGED_FRMS_CNT"                   , 0x00000021, 0x00000001, 0x00000001},
    {"RX_UNTAGGED_FRMS_CNT"                 , 0x00000022, 0x00000001, 0x00000001},
    {"TX_TAGGED_FRMS_CNT"                   , 0x00000023, 0x00000001, 0x00000001},
    {"TX_UNTAGGED_FRMS_CNT"                 , 0x00000024, 0x00000001, 0x00000001},
    {"PMAC_RX_SYMBOL_ERR_CNT"               , 0x00000025, 0x00000001, 0x00000001},
    {"PMAC_RX_PAUSE_CNT"                    , 0x00000026, 0x00000001, 0x00000001},
    {"PMAC_RX_UNSUP_OPCODE_CNT"             , 0x00000027, 0x00000001, 0x00000001},
    {"PMAC_RX_UC_CNT"                       , 0x00000028, 0x00000001, 0x00000001},
    {"PMAC_RX_MC_CNT"                       , 0x00000029, 0x00000001, 0x00000001},
    {"PMAC_RX_BC_CNT"                       , 0x0000002a, 0x00000001, 0x00000001},
    {"PMAC_RX_CRC_ERR_CNT"                  , 0x0000002b, 0x00000001, 0x00000001},
    {"PMAC_RX_UNDERSIZE_CNT"                , 0x0000002c, 0x00000001, 0x00000001},
    {"PMAC_RX_FRAGMENTS_CNT"                , 0x0000002d, 0x00000001, 0x00000001},
    {"PMAC_RX_IN_RANGE_LEN_ERR_CNT"         , 0x0000002e, 0x00000001, 0x00000001},
    {"PMAC_RX_OUT_OF_RANGE_LEN_ERR_CNT"     , 0x0000002f, 0x00000001, 0x00000001},
    {"PMAC_RX_OVERSIZE_CNT"                 , 0x00000030, 0x00000001, 0x00000001},
    {"PMAC_RX_JABBERS_CNT"                  , 0x00000031, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE64_CNT"                   , 0x00000032, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE65TO127_CNT"              , 0x00000033, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE128TO255_CNT"             , 0x00000034, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE256TO511_CNT"             , 0x00000035, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE512TO1023_CNT"            , 0x00000036, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE1024TO1518_CNT"           , 0x00000037, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE1519TOMAX_CNT"            , 0x00000038, 0x00000001, 0x00000001},
    {"PMAC_TX_PAUSE_CNT"                    , 0x00000039, 0x00000001, 0x00000001},
    {"PMAC_TX_UC_CNT"                       , 0x0000003a, 0x00000001, 0x00000001},
    {"PMAC_TX_MC_CNT"                       , 0x0000003b, 0x00000001, 0x00000001},
    {"PMAC_TX_BC_CNT"                       , 0x0000003c, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE64_CNT"                   , 0x0000003d, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE65TO127_CNT"              , 0x0000003e, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE128TO255_CNT"             , 0x0000003f, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE256TO511_CNT"             , 0x00000040, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE512TO1023_CNT"            , 0x00000041, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE1024TO1518_CNT"           , 0x00000042, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE1519TOMAX_CNT"            , 0x00000043, 0x00000001, 0x00000001},
    {"PMAC_RX_ALIGNMENT_LOST_CNT"           , 0x00000044, 0x00000001, 0x00000001},
    {"MM_RX_ASSEMBLY_ERR_CNT"               , 0x00000045, 0x00000001, 0x00000001},
    {"MM_RX_SMD_ERR_CNT"                    , 0x00000046, 0x00000001, 0x00000001},
    {"MM_RX_ASSEMBLY_OK_CNT"                , 0x00000047, 0x00000001, 0x00000001},
    {"MM_RX_MERGE_FRAG_CNT"                 , 0x00000048, 0x00000001, 0x00000001},
    {"MM_TX_PFRAGMENT_CNT"                  , 0x00000049, 0x00000001, 0x00000001},
    {"RX_HIH_CKSM_ERR_CNT"                  , 0x0000004a, 0x00000001, 0x00000001},
    {"RX_XGMII_PROT_ERR_CNT"                , 0x0000004b, 0x00000001, 0x00000001},
    {"PMAC_RX_HIH_CKSM_ERR_CNT"             , 0x0000004c, 0x00000001, 0x00000001},
    {"PMAC_RX_XGMII_PROT_ERR_CNT"           , 0x0000004d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_DEV_STATISTICS_40BIT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RX_IN_BYTES_CNT"                      , 0x00000000, 0x00000001, 0x00000001},
    {"RX_IN_BYTES_MSB_CNT"                  , 0x00000001, 0x00000001, 0x00000001},
    {"RX_OK_BYTES_CNT"                      , 0x00000002, 0x00000001, 0x00000001},
    {"RX_OK_BYTES_MSB_CNT"                  , 0x00000003, 0x00000001, 0x00000001},
    {"RX_BAD_BYTES_CNT"                     , 0x00000004, 0x00000001, 0x00000001},
    {"RX_BAD_BYTES_MSB_CNT"                 , 0x00000005, 0x00000001, 0x00000001},
    {"TX_OUT_BYTES_CNT"                     , 0x00000006, 0x00000001, 0x00000001},
    {"TX_OUT_BYTES_MSB_CNT"                 , 0x00000007, 0x00000001, 0x00000001},
    {"TX_OK_BYTES_CNT"                      , 0x00000008, 0x00000001, 0x00000001},
    {"TX_OK_BYTES_MSB_CNT"                  , 0x00000009, 0x00000001, 0x00000001},
    {"PMAC_RX_OK_BYTES_CNT"                 , 0x0000000a, 0x00000001, 0x00000001},
    {"PMAC_RX_OK_BYTES_MSB_CNT"             , 0x0000000b, 0x00000001, 0x00000001},
    {"PMAC_RX_BAD_BYTES_CNT"                , 0x0000000c, 0x00000001, 0x00000001},
    {"PMAC_RX_BAD_BYTES_MSB_CNT"            , 0x0000000d, 0x00000001, 0x00000001},
    {"PMAC_TX_OK_BYTES_CNT"                 , 0x0000000e, 0x00000001, 0x00000001},
    {"PMAC_TX_OK_BYTES_MSB_CNT"             , 0x0000000f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_DEV_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DEV_RST_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"DEV_PORT_PROTECT"                     , 0x00000001, 0x00000001, 0x00000001},
    {"DEV_LB_CFG"                           , 0x00000002, 0x00000001, 0x00000001},
    {"USXGMII_TX_RADAPT_CFG"                , 0x00000003, 0x00000001, 0x00000001},
    {"DEV_MISC_CFG"                         , 0x00000004, 0x00000001, 0x00000001},
    {"PTP_STAMPER_CFG"                      , 0x00000005, 0x00000001, 0x00000001},
    {"DEV_STICKY"                           , 0x00000006, 0x00000001, 0x00000001},
    {"INTR"                                 , 0x00000007, 0x00000001, 0x00000001},
    {"INTR_ENA"                             , 0x00000008, 0x00000001, 0x00000001},
    {"INTR_IDENT"                           , 0x00000009, 0x00000001, 0x00000001},
    {"DEV_RX_STATUS"                        , 0x0000000a, 0x00000001, 0x00000001},
    {"EEE_CFG"                              , 0x0000000b, 0x00000001, 0x00000001},
    {"PFC_PAUSE_MODE_CTRL"                  , 0x0000000c, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_PCS25G_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS25G_CFG"                           , 0x00000000, 0x00000001, 0x00000001},
    {"PCS25G_SD_CFG"                        , 0x00000001, 0x00000001, 0x00000001},
    {"PCS25G_STATUS"                        , 0x00000002, 0x00000001, 0x00000001},
    {"PCS25G_FEC74_CFG"                     , 0x00000003, 0x00000001, 0x00000001},
    {"PCS25G_FEC74_STATUS"                  , 0x00000004, 0x00000001, 0x00000001},
    {"PCS25G_FEC74_CERR_CNT"                , 0x00000005, 0x00000001, 0x00000001},
    {"PCS25G_FEC74_NCERR_CNT"               , 0x00000006, 0x00000001, 0x00000001},
    {"PCS25G_RSFEC_CFG"                     , 0x00000007, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_MM_CONFIG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ENABLE_CONFIG"                        , 0x00000000, 0x00000001, 0x00000001},
    {"VERIF_CONFIG"                         , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_MM_STATISTICS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MM_STATUS"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_USXGMII_ANEG_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"USXGMII_ANEG_CFG"                     , 0x00000000, 0x00000001, 0x00000001},
    {"USXGMII_ANEG_STATUS"                  , 0x00000001, 0x00000001, 0x00000001},
    {"USXGMII_PCS_SD_CFG"                   , 0x00000002, 0x00000001, 0x00000001},
    {"USXGMII_PCS_STATUS"                   , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_PTP_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"PTP_RXDLY_CFG"                        , 0x00000001, 0x00000001, 0x00000001},
    {"PTP_TXDLY_CFG"                        , 0x00000002, 0x00000001, 0x00000001},
    {"PTP_PREDICT_CFG"                      , 0x00000003, 0x00000001, 0x00000001},
    {"PTP_EVENTS"                           , 0x00000004, 0x00000001, 0x00000001},
    {"DEV_TX_CFG"                           , 0x00000005, 0x00000001, 0x00000001},
    {"DEV_PFRAME_CFG"                       , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_PHASE_DETECTOR_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PHAD_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {"PHAD_CYC_STAT"                        , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_DEV10G[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"MAC_CFG_STATUS"                       , 0x00000000, 0x00000001, 0x0000000f, regs_within_DEV10G_MAC_CFG_STATUS},
    {"DEV_STATISTICS_32BIT"                 , 0x0000000f, 0x00000001, 0x0000004e, regs_within_DEV10G_DEV_STATISTICS_32BIT},
    {"DEV_STATISTICS_40BIT"                 , 0x0000005d, 0x00000001, 0x00000010, regs_within_DEV10G_DEV_STATISTICS_40BIT},
    {"DEV_CFG_STATUS"                       , 0x0000006d, 0x00000001, 0x0000000d, regs_within_DEV10G_DEV_CFG_STATUS},
    {"PCS25G_CFG_STATUS"                    , 0x0000007a, 0x00000001, 0x00000008, regs_within_DEV10G_PCS25G_CFG_STATUS},
    {"MM_CONFIG"                            , 0x00000082, 0x00000001, 0x00000002, regs_within_DEV10G_MM_CONFIG},
    {"MM_STATISTICS"                        , 0x00000084, 0x00000001, 0x00000001, regs_within_DEV10G_MM_STATISTICS},
    {"USXGMII_ANEG_CFG_STATUS"              , 0x00000085, 0x00000001, 0x00000004, regs_within_DEV10G_USXGMII_ANEG_CFG_STATUS},
    {"PTP_CFG_STATUS"                       , 0x00000089, 0x00000001, 0x00000007, regs_within_DEV10G_PTP_CFG_STATUS},
    {"PHASE_DETECTOR_CTRL"                  , 0x00000090, 0x00000002, 0x00000002, regs_within_DEV10G_PHASE_DETECTOR_CTRL},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_DEV1G_DEV_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DEV_RST_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"DEV_STICKY"                           , 0x00000001, 0x00000001, 0x00000001},
    {"DEV_DBG_CFG"                          , 0x00000002, 0x00000001, 0x00000001},
    {"DEV_PORT_PROTECT"                     , 0x00000003, 0x00000001, 0x00000001},
    {"DEV_LB_CFG"                           , 0x00000004, 0x00000001, 0x00000001},
    {"USXGMII_TX_RADAPT_CFG"                , 0x00000005, 0x00000001, 0x00000001},
    {"USXGMII_GMII_XGMII_MAP_CFG"           , 0x00000006, 0x00000001, 0x00000001},
    {"USXGMII_RX_RADAPT_CFG"                , 0x00000007, 0x00000001, 0x00000001},
    {"EEE_CFG"                              , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_USXGMII_ANEG_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"USXGMII_ANEG_CFG"                     , 0x00000000, 0x00000001, 0x00000001},
    {"USXGMII_ANEG_STATUS"                  , 0x00000001, 0x00000001, 0x00000001},
    {"USXGMII_PCS_SD_CFG"                   , 0x00000002, 0x00000001, 0x00000001},
    {"USXGMII_PCS_STATUS"                   , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_MAC_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MAC_ENA_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"MAC_MODE_CFG"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MAC_MAXLEN_CFG"                       , 0x00000002, 0x00000001, 0x00000001},
    {"MAC_TAGS_CFG"                         , 0x00000003, 0x00000001, 0x00000001},
    {"MAC_TAGS_CFG2"                        , 0x00000004, 0x00000001, 0x00000001},
    {"MAC_ADV_CHK_CFG"                      , 0x00000005, 0x00000001, 0x00000001},
    {"MAC_IFG_CFG"                          , 0x00000006, 0x00000001, 0x00000001},
    {"MAC_HDX_CFG"                          , 0x00000007, 0x00000001, 0x00000001},
    {"MAC_STICKY"                           , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_PCS1G_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS1G_CFG"                            , 0x00000000, 0x00000001, 0x00000001},
    {"PCS1G_MODE_CFG"                       , 0x00000001, 0x00000001, 0x00000001},
    {"PCS1G_SD_CFG"                         , 0x00000002, 0x00000001, 0x00000001},
    {"PCS1G_ANEG_CFG"                       , 0x00000003, 0x00000001, 0x00000001},
    {"PCS1G_ANEG_NP_CFG"                    , 0x00000004, 0x00000001, 0x00000001},
    {"PCS1G_LB_CFG"                         , 0x00000005, 0x00000001, 0x00000001},
    {"PCS1G_DBG_CFG"                        , 0x00000006, 0x00000001, 0x00000001},
    {"PCS1G_CDET_CFG"                       , 0x00000007, 0x00000001, 0x00000001},
    {"PCS1G_ANEG_STATUS"                    , 0x00000008, 0x00000001, 0x00000001},
    {"PCS1G_ANEG_NP_STATUS"                 , 0x00000009, 0x00000001, 0x00000001},
    {"PCS1G_LINK_STATUS"                    , 0x0000000a, 0x00000001, 0x00000001},
    {"PCS1G_LINK_DOWN_CNT"                  , 0x0000000b, 0x00000001, 0x00000001},
    {"PCS1G_STICKY"                         , 0x0000000c, 0x00000001, 0x00000001},
    {"PCS1G_DEBUG_STATUS"                   , 0x0000000d, 0x00000001, 0x00000001},
    {"PCS1G_LPI_CFG"                        , 0x0000000e, 0x00000001, 0x00000001},
    {"PCS1G_LPI_WAKE_ERROR_CNT"             , 0x0000000f, 0x00000001, 0x00000001},
    {"PCS1G_LPI_STATUS"                     , 0x00000010, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_PCS1G_TSTPAT_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS1G_TSTPAT_MODE_CFG"                , 0x00000000, 0x00000001, 0x00000001},
    {"PCS1G_TSTPAT_STATUS"                  , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_PCS_FX100_CONFIGURATION[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS_FX100_CFG"                        , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_PCS_FX100_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS_FX100_STATUS"                     , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_PTP_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"PTP_RXDLY_CFG"                        , 0x00000001, 0x00000001, 0x00000001},
    {"PTP_TXDLY_CFG"                        , 0x00000002, 0x00000001, 0x00000001},
    {"PTP_PREDICT_CFG"                      , 0x00000003, 0x00000001, 0x00000001},
    {"PTP_EVENTS"                           , 0x00000004, 0x00000001, 0x00000001},
    {"DEV_TX_CFG"                           , 0x00000005, 0x00000001, 0x00000001},
    {"DEV_PFRAME_CFG"                       , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_PHASE_DETECTOR_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PHAD_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {"PHAD_CYC_STAT"                        , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_MM_CONFIG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ENABLE_CONFIG"                        , 0x00000000, 0x00000001, 0x00000001},
    {"VERIF_CONFIG"                         , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_MM_STATISTICS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MM_STATUS"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_DEV2G5_INTR_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DEV2G5_INTR_CFG"                      , 0x00000000, 0x00000001, 0x00000001},
    {"DEV2G5_INTR"                          , 0x00000001, 0x00000001, 0x00000001},
    {"DEV2G5_INTR_IDENT"                    , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_DEV2G5U_INTR_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"INTR"                                 , 0x00000000, 0x00000001, 0x00000001},
    {"INTR_ENA"                             , 0x00000001, 0x00000001, 0x00000001},
    {"INTR_IDENT"                           , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_DEV1G[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"DEV_CFG_STATUS"                       , 0x00000000, 0x00000001, 0x00000009, regs_within_DEV1G_DEV_CFG_STATUS},
    {"USXGMII_ANEG_CFG_STATUS"              , 0x00000009, 0x00000001, 0x00000004, regs_within_DEV1G_USXGMII_ANEG_CFG_STATUS},
    {"MAC_CFG_STATUS"                       , 0x0000000d, 0x00000001, 0x00000009, regs_within_DEV1G_MAC_CFG_STATUS},
    {"PCS1G_CFG_STATUS"                     , 0x00000016, 0x00000001, 0x00000011, regs_within_DEV1G_PCS1G_CFG_STATUS},
    {"PCS1G_TSTPAT_CFG_STATUS"              , 0x00000027, 0x00000001, 0x00000002, regs_within_DEV1G_PCS1G_TSTPAT_CFG_STATUS},
    {"PCS_FX100_CONFIGURATION"              , 0x00000029, 0x00000001, 0x00000001, regs_within_DEV1G_PCS_FX100_CONFIGURATION},
    {"PCS_FX100_STATUS"                     , 0x0000002a, 0x00000001, 0x00000001, regs_within_DEV1G_PCS_FX100_STATUS},
    {"PTP_CFG_STATUS"                       , 0x0000002b, 0x00000001, 0x00000007, regs_within_DEV1G_PTP_CFG_STATUS},
    {"PHASE_DETECTOR_CTRL"                  , 0x00000032, 0x00000002, 0x00000002, regs_within_DEV1G_PHASE_DETECTOR_CTRL},
    {"MM_CONFIG"                            , 0x00000036, 0x00000001, 0x00000002, regs_within_DEV1G_MM_CONFIG},
    {"MM_STATISTICS"                        , 0x00000038, 0x00000001, 0x00000001, regs_within_DEV1G_MM_STATISTICS},
    {"DEV2G5_INTR_CFG_STATUS"               , 0x00000039, 0x00000001, 0x00000003, regs_within_DEV1G_DEV2G5_INTR_CFG_STATUS},
    {"DEV2G5U_INTR_CFG_STATUS"              , 0x0000003c, 0x00000001, 0x00000003, regs_within_DEV1G_DEV2G5U_INTR_CFG_STATUS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_CHIP_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CHIP_ID"                              , 0x00000000, 0x00000001, 0x00000001},
    {"GPR"                                  , 0x00000001, 0x00000001, 0x00000001},
    {"SOFT_RST"                             , 0x00000002, 0x00000001, 0x00000001},
    {"HW_CFG"                               , 0x00000003, 0x00000001, 0x00000001},
    {"HW_STAT"                              , 0x00000004, 0x00000001, 0x00000001},
    {"HW_SGPIO_SD_CFG"                      , 0x00000005, 0x00000001, 0x00000001},
    {"HW_SGPIO_TO_SD_MAP_CFG"               , 0x00000006, 0x00000041, 0x00000001},
    {"HW_SGPIO_TO_SERDES_SD_MAP_CFG"        , 0x00000047, 0x00000021, 0x00000001},
    {"FEA_STAT"                             , 0x00000068, 0x00000001, 0x00000001},
    {"FEA_DIS"                              , 0x00000069, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_SI_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IF_CTRL"                              , 0x00000000, 0x00000001, 0x00000001},
    {"IF_CFGSTAT"                           , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_SI_SS_MAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SPI_MASTER_SS0_MASK"                  , 0x00000000, 0x00000001, 0x00000001},
    {"SPI_MASTER_SS1_MASK"                  , 0x00000001, 0x00000001, 0x00000001},
    {"SPI_MASTER_SS2_MASK"                  , 0x00000002, 0x00000001, 0x00000001},
    {"SPI_MASTER_SS3_MASK"                  , 0x00000003, 0x00000001, 0x00000001},
    {"SI_SLV_SS"                            , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_SW_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SW_INTR"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_VCORE_ACCESS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VA_CTRL"                              , 0x00000000, 0x00000001, 0x00000001},
    {"VA_ADDR_LSB"                          , 0x00000001, 0x00000001, 0x00000001},
    {"VA_ADDR_MSB"                          , 0x00000002, 0x00000001, 0x00000001},
    {"VA_DATA"                              , 0x00000003, 0x00000001, 0x00000001},
    {"VA_DATA_INCR"                         , 0x00000004, 0x00000001, 0x00000001},
    {"VA_DATA_INERT"                        , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_GPIO[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GPIO_OUT_SET"                         , 0x00000000, 0x00000001, 0x00000001},
    {"GPIO_OUT_SET1"                        , 0x00000001, 0x00000001, 0x00000001},
    {"GPIO_OUT_CLR"                         , 0x00000002, 0x00000001, 0x00000001},
    {"GPIO_OUT_CLR1"                        , 0x00000003, 0x00000001, 0x00000001},
    {"GPIO_OUT"                             , 0x00000004, 0x00000001, 0x00000001},
    {"GPIO_OUT1"                            , 0x00000005, 0x00000001, 0x00000001},
    {"GPIO_IN"                              , 0x00000006, 0x00000001, 0x00000001},
    {"GPIO_IN1"                             , 0x00000007, 0x00000001, 0x00000001},
    {"GPIO_OE"                              , 0x00000008, 0x00000001, 0x00000001},
    {"GPIO_OE1"                             , 0x00000009, 0x00000001, 0x00000001},
    {"GPIO_INTR"                            , 0x0000000a, 0x00000001, 0x00000001},
    {"GPIO_INTR1"                           , 0x0000000b, 0x00000001, 0x00000001},
    {"GPIO_INTR_ENA"                        , 0x0000000c, 0x00000001, 0x00000001},
    {"GPIO_INTR_ENA1"                       , 0x0000000d, 0x00000001, 0x00000001},
    {"GPIO_INTR_IDENT"                      , 0x0000000e, 0x00000001, 0x00000001},
    {"GPIO_INTR_IDENT1"                     , 0x0000000f, 0x00000001, 0x00000001},
    {"GPIO_ALT"                             , 0x00000010, 0x00000002, 0x00000001},
    {"GPIO_ALT1"                            , 0x00000012, 0x00000002, 0x00000001},
    {"GPIO_SD_MAP"                          , 0x00000014, 0x00000020, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_MIIM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MII_STATUS"                           , 0x00000000, 0x00000001, 0x00000001},
    {"MII_CFG_7226"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MII_CMD"                              , 0x00000002, 0x00000001, 0x00000001},
    {"MII_DATA"                             , 0x00000003, 0x00000001, 0x00000001},
    {"MII_CFG"                              , 0x00000004, 0x00000001, 0x00000001},
    {"MII_SCAN_0"                           , 0x00000005, 0x00000001, 0x00000001},
    {"MII_SCAN_1"                           , 0x00000006, 0x00000001, 0x00000001},
    {"MII_SCAN_LAST_RSLTS"                  , 0x00000007, 0x00000001, 0x00000001},
    {"MII_SCAN_LAST_RSLTS_VLD"              , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_MIIM_READ_SCAN[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MII_SCAN_RSLTS_STICKY"                , 0x00000000, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_ROSC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ROSC_CFG"                             , 0x00000000, 0x00000005, 0x00000001},
    {"ROSC_MEASURE_CFG"                     , 0x00000005, 0x00000001, 0x00000001},
    {"ROSC_FREQ_CNT"                        , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_SIO_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SIO_INPUT_DATA"                       , 0x00000000, 0x00000004, 0x00000001},
    {"SIO_CFG"                              , 0x00000004, 0x00000001, 0x00000001},
    {"SIO_CLOCK"                            , 0x00000005, 0x00000001, 0x00000001},
    {"SIO_PORT_CFG"                         , 0x00000006, 0x00000020, 0x00000001},
    {"SIO_PORT_ENA"                         , 0x00000026, 0x00000001, 0x00000001},
    {"SIO_PWM_CFG"                          , 0x00000027, 0x00000003, 0x00000001},
    {"SIO_INTR_POL"                         , 0x0000002a, 0x00000004, 0x00000001},
    {"SIO_INTR_RAW"                         , 0x0000002e, 0x00000004, 0x00000001},
    {"SIO_INTR_TRIGGER0"                    , 0x00000032, 0x00000004, 0x00000001},
    {"SIO_INTR_TRIGGER1"                    , 0x00000036, 0x00000004, 0x00000001},
    {"SIO_INTR"                             , 0x0000003a, 0x00000004, 0x00000001},
    {"SIO_INTR_ENA"                         , 0x0000003e, 0x00000004, 0x00000001},
    {"SIO_INTR_IDENT"                       , 0x00000042, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_FAN_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FAN_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"PWM_FREQ"                             , 0x00000001, 0x00000001, 0x00000001},
    {"FAN_CNT"                              , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_MEMITGR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MEMITGR_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"MEMITGR_STAT"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MEMITGR_INFO"                         , 0x00000002, 0x00000001, 0x00000001},
    {"MEMITGR_IDX"                          , 0x00000003, 0x00000001, 0x00000001},
    {"MEMITGR_DIV"                          , 0x00000004, 0x00000001, 0x00000001},
    {"MEMITGR_DBG"                          , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_VRAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VRAP_ACCESS_STAT"                     , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_DEVCPU_GCB[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"CHIP_REGS"                            , 0x00000000, 0x00000001, 0x0000006a, regs_within_DEVCPU_GCB_CHIP_REGS},
    {"SI_REGS"                              , 0x0000006a, 0x00000001, 0x00000002, regs_within_DEVCPU_GCB_SI_REGS},
    {"SI_SS_MAP"                            , 0x0000006c, 0x00000001, 0x00000005, regs_within_DEVCPU_GCB_SI_SS_MAP},
#ifndef VTSS_RELEASE
    {"SW_REGS"                              , 0x00000071, 0x00000001, 0x00000001, regs_within_DEVCPU_GCB_SW_REGS},
#endif
    {"VCORE_ACCESS"                         , 0x00000072, 0x00000001, 0x00000006, regs_within_DEVCPU_GCB_VCORE_ACCESS},
    {"GPIO"                                 , 0x00000078, 0x00000001, 0x00000034, regs_within_DEVCPU_GCB_GPIO},
    {"MIIM"                                 , 0x000000ac, 0x00000004, 0x00000009, regs_within_DEVCPU_GCB_MIIM},
    {"MIIM_READ_SCAN"                       , 0x000000d0, 0x00000001, 0x00000004, regs_within_DEVCPU_GCB_MIIM_READ_SCAN},
#ifndef VTSS_RELEASE
    {"ROSC"                                 , 0x000000d4, 0x00000001, 0x00000007, regs_within_DEVCPU_GCB_ROSC},
#endif
    {"SIO_CTRL"                             , 0x000000db, 0x00000003, 0x00000046, regs_within_DEVCPU_GCB_SIO_CTRL},
    {"FAN_CTRL"                             , 0x000001ad, 0x00000001, 0x00000003, regs_within_DEVCPU_GCB_FAN_CTRL},
    {"MEMITGR"                              , 0x000001b0, 0x00000001, 0x00000006, regs_within_DEVCPU_GCB_MEMITGR},
    {"VRAP"                                 , 0x000001b6, 0x00000001, 0x00000001, regs_within_DEVCPU_GCB_VRAP},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_ORG_DEVCPU_ORG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IF_CTRL"                              , 0x00000000, 0x00000001, 0x00000001},
    {"IF_CFGSTAT"                           , 0x00000001, 0x00000001, 0x00000001},
    {"ORG_CFG"                              , 0x00000002, 0x00000001, 0x00000001},
    {"ERR_CNTS"                             , 0x00000003, 0x00000001, 0x00000001},
    {"TIMEOUT_CFG"                          , 0x00000004, 0x00000001, 0x00000001},
    {"GPR"                                  , 0x00000005, 0x00000001, 0x00000001},
    {"MAILBOX_SET"                          , 0x00000006, 0x00000001, 0x00000001},
    {"MAILBOX_CLR"                          , 0x00000007, 0x00000001, 0x00000001},
    {"MAILBOX"                              , 0x00000008, 0x00000001, 0x00000001},
    {"SEMA_CFG"                             , 0x00000009, 0x00000001, 0x00000001},
    {"SEMA0"                                , 0x0000000a, 0x00000001, 0x00000001},
    {"SEMA0_OWNER"                          , 0x0000000b, 0x00000001, 0x00000001},
    {"SEMA1"                                , 0x0000000c, 0x00000001, 0x00000001},
    {"SEMA1_OWNER"                          , 0x0000000d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_DEVCPU_ORG[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"DEVCPU_ORG"                           , 0x00000000, 0x00000001, 0x0000000e, regs_within_DEVCPU_ORG_DEVCPU_ORG},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_PTP_PTP_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_PIN_INTR"                         , 0x00000000, 0x00000001, 0x00000001},
    {"PTP_PIN_INTR_ENA"                     , 0x00000001, 0x00000001, 0x00000001},
    {"PTP_INTR_IDENT"                       , 0x00000002, 0x00000001, 0x00000001},
    {"PTP_DOM_CFG"                          , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_PTP_PTP_TOD_DOMAINS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CLK_PER_CFG"                          , 0x00000000, 0x00000002, 0x00000001},
    {"PTP_CUR_NSEC"                         , 0x00000002, 0x00000001, 0x00000001},
    {"PTP_CUR_NSEC_FRAC"                    , 0x00000003, 0x00000001, 0x00000001},
    {"PTP_CUR_SEC_LSB"                      , 0x00000004, 0x00000001, 0x00000001},
    {"PTP_CUR_SEC_MSB"                      , 0x00000005, 0x00000001, 0x00000001},
    {"NTP_CUR_NSEC"                         , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_PTP_PTP_PINS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_PIN_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"PTP_TOD_SEC_MSB"                      , 0x00000001, 0x00000001, 0x00000001},
    {"PTP_TOD_SEC_LSB"                      , 0x00000002, 0x00000001, 0x00000001},
    {"PTP_TOD_NSEC"                         , 0x00000003, 0x00000001, 0x00000001},
    {"PTP_TOD_NSEC_FRAC"                    , 0x00000004, 0x00000001, 0x00000001},
    {"NTP_NSEC"                             , 0x00000005, 0x00000001, 0x00000001},
    {"PIN_WF_HIGH_PERIOD"                   , 0x00000006, 0x00000001, 0x00000001},
    {"PIN_WF_LOW_PERIOD"                    , 0x00000007, 0x00000001, 0x00000001},
    {"PIN_IOBOUNCH_DELAY"                   , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_PTP_PHASE_DETECTOR_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PHAD_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {"PHAD_CYC_STAT"                        , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_DEVCPU_PTP[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"PTP_CFG"                              , 0x00000050, 0x00000001, 0x00000004, regs_within_DEVCPU_PTP_PTP_CFG},
    {"PTP_TOD_DOMAINS"                      , 0x00000054, 0x00000003, 0x00000007, regs_within_DEVCPU_PTP_PTP_TOD_DOMAINS},
    {"PTP_PINS"                             , 0x00000000, 0x00000005, 0x00000010, regs_within_DEVCPU_PTP_PTP_PINS},
    {"PHASE_DETECTOR_CTRL"                  , 0x00000069, 0x00000005, 0x00000002, regs_within_DEVCPU_PTP_PHASE_DETECTOR_CTRL},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_QS_XTR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"XTR_GRP_CFG"                          , 0x00000000, 0x00000002, 0x00000001},
    {"XTR_RD"                               , 0x00000002, 0x00000002, 0x00000001},
    {"XTR_FRM_PRUNING"                      , 0x00000004, 0x00000002, 0x00000001},
    {"XTR_FLUSH"                            , 0x00000006, 0x00000001, 0x00000001},
    {"XTR_DATA_PRESENT"                     , 0x00000007, 0x00000001, 0x00000001},
    {"XTR_CFG"                              , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_QS_INJ[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"INJ_GRP_CFG"                          , 0x00000000, 0x00000002, 0x00000001},
    {"INJ_WR"                               , 0x00000002, 0x00000002, 0x00000001},
    {"INJ_CTRL"                             , 0x00000004, 0x00000002, 0x00000001},
    {"INJ_STATUS"                           , 0x00000006, 0x00000001, 0x00000001},
    {"INJ_ERR"                              , 0x00000007, 0x00000002, 0x00000001},
    {"VTSS_DBG"                             , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_DEVCPU_QS[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"XTR"                                  , 0x00000000, 0x00000001, 0x00000009, regs_within_DEVCPU_QS_XTR},
    {"INJ"                                  , 0x00000009, 0x00000001, 0x0000000a, regs_within_DEVCPU_QS_INJ},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_DSM_RAM_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RAM_INIT"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DSM_COREMEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CM_ADDR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CM_DATA_WR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"CM_DATA_RD"                           , 0x00000002, 0x00000001, 0x00000001},
    {"CM_OP"                                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DSM_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"BUF_CFG"                              , 0x00000000, 0x00000043, 0x00000001},
    {"RATE_CTRL"                            , 0x00000043, 0x00000043, 0x00000001},
    {"IPG_SHRINK_CFG"                       , 0x00000086, 0x00000043, 0x00000001},
    {"CLR_BUF"                              , 0x000000c9, 0x00000005, 0x00000001},
    {"SCH_STOP_WM_CFG"                      , 0x000000ce, 0x00000043, 0x00000001},
    {"TX_START_WM_CFG"                      , 0x00000111, 0x00000043, 0x00000001},
    {"DEV_TX_STOP_WM_CFG"                   , 0x00000154, 0x00000043, 0x00000001},
    {"RX_PAUSE_CFG"                         , 0x00000197, 0x00000043, 0x00000001},
    {"ETH_FC_CFG"                           , 0x000001da, 0x00000043, 0x00000001},
    {"ETH_PFC_CFG"                          , 0x0000021d, 0x00000043, 0x00000001},
    {"MAC_CFG"                              , 0x00000260, 0x00000043, 0x00000001},
    {"MAC_ADDR_BASE_HIGH_CFG"               , 0x000002a3, 0x00000041, 0x00000001},
    {"MAC_ADDR_BASE_LOW_CFG"                , 0x000002e4, 0x00000041, 0x00000001},
    {"DBG_CTRL"                             , 0x00000325, 0x00000001, 0x00000001},
    {"TAXI_CAL_CFG"                         , 0x00000326, 0x00000009, 0x00000001},
    {"PREEMPT_CFG"                          , 0x0000032f, 0x00000043, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DSM_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AGED_FRMS"                            , 0x00000000, 0x00000087, 0x00000001},
    {"CELL_BUS_STICKY"                      , 0x00000087, 0x00000001, 0x00000001},
    {"BUF_OFLW_STICKY"                      , 0x00000088, 0x00000005, 0x00000001},
    {"BUF_UFLW_STICKY"                      , 0x0000008d, 0x00000005, 0x00000001},
    {"PRE_CNT_OFLW_STICKY"                  , 0x00000092, 0x00000001, 0x00000001},
    {"BUF_MAX_FILL"                         , 0x00000093, 0x00000087, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DSM_RATE_LIMIT_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TX_RATE_LIMIT_MODE"                   , 0x00000000, 0x00000043, 0x00000001},
    {"TX_IPG_STRETCH_RATIO_CFG"             , 0x00000043, 0x00000043, 0x00000001},
    {"TX_FRAME_RATE_START_CFG"              , 0x00000086, 0x00000043, 0x00000001},
    {"TX_RATE_LIMIT_HDR_CFG"                , 0x000000c9, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DSM_RATE_LIMIT_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TX_RATE_LIMIT_STICKY"                 , 0x00000000, 0x00000003, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_DSM[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"RAM_CTRL"                             , 0x00000000, 0x00000001, 0x00000001, regs_within_DSM_RAM_CTRL},
#ifndef VTSS_RELEASE
    {"COREMEM"                              , 0x00000001, 0x00000001, 0x00000004, regs_within_DSM_COREMEM},
#endif
    {"CFG"                                  , 0x00000005, 0x00000001, 0x00000372, regs_within_DSM_CFG},
    {"STATUS"                               , 0x00000377, 0x00000001, 0x0000011a, regs_within_DSM_STATUS},
    {"RATE_LIMIT_CFG"                       , 0x00000491, 0x00000001, 0x000000ca, regs_within_DSM_RATE_LIMIT_CFG},
    {"RATE_LIMIT_STATUS"                    , 0x0000055b, 0x00000001, 0x00000003, regs_within_DSM_RATE_LIMIT_STATUS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_EACL_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"OPTIONS"                              , 0x00000000, 0x00000001, 0x00000001},
    {"TPID_CFG"                             , 0x00000001, 0x00000003, 0x00000001},
    {"ETAG_CFG"                             , 0x00000004, 0x00000001, 0x00000001},
    {"RTAG_CFG"                             , 0x00000005, 0x00000001, 0x00000001},
    {"ES2_CTRL"                             , 0x00000006, 0x00000001, 0x00000001},
    {"DP_MAP"                               , 0x00000007, 0x00000001, 0x00000001},
    {"GCPU_CFG"                             , 0x00000008, 0x00000008, 0x00000001},
    {"RLEG_CFG_0"                           , 0x00000010, 0x00000001, 0x00000001},
    {"RLEG_CFG_1"                           , 0x00000011, 0x00000001, 0x00000001},
    {"VCAP_ES2_FRAGMENT_CFG"                , 0x00000012, 0x00000001, 0x00000001},
    {"VCAP_ES2_RNG_CTRL"                    , 0x00000013, 0x00000010, 0x00000001},
    {"VCAP_ES2_RNG_VALUE_CFG"               , 0x00000023, 0x00000010, 0x00000001},
    {"INTR"                                 , 0x00000033, 0x00000001, 0x00000001},
    {"INTR_ENA"                             , 0x00000034, 0x00000001, 0x00000001},
    {"INTR_IDENT"                           , 0x00000035, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_INTERFACE_MAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IF_MAP_TBL"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_ES2_KEY_SELECT_PROFILE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_ES2_KEY_SEL"                     , 0x00000000, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_CNT_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ES2_CNT"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_POL_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"POL_EACL_RATE_CFG"                    , 0x00000000, 0x00000040, 0x00000001},
    {"POL_EACL_THRES_CFG"                   , 0x00000040, 0x00000040, 0x00000001},
    {"POL_EACL_CTRL"                        , 0x00000080, 0x00000040, 0x00000001},
    {"POL_EACL_CFG"                         , 0x000000c0, 0x00000001, 0x00000001},
    {"POL_UPD_INT_CFG"                      , 0x000000c1, 0x00000001, 0x00000001},
    {"POL_EACL_STICKY"                      , 0x000000c2, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_ES2_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SEC_LOOKUP_STICKY"                    , 0x00000000, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_DBG_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DBG_STICKY"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_FRER_MAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_FIRST_MEMBER"                    , 0x00000000, 0x00000001, 0x00000001},
    {"FRER_EGR_PORT"                        , 0x00000001, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_FRER_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_FRER_CFG_COMPOUND[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_CFG_COMPOUND"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_FRER_CFG_MEMBER[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_CFG_MEMBER"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_FRER_STA_COMPOUND[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_STA_COMPOUND"                    , 0x00000000, 0x00000001, 0x00000001},
    {"FRER_HST_COMPOUND"                    , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_FRER_STA_MEMBER[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_STA_MEMBER"                      , 0x00000000, 0x00000001, 0x00000001},
    {"FRER_HST_MEMBER"                      , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_FRER_CNT_COMPOUND[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CNT_COMPOUND_RESETS"                  , 0x00000000, 0x00000001, 0x00000001},
    {"CNT_COMPOUND_TAGLESS"                 , 0x00000001, 0x00000001, 0x00000001},
    {"CNT_COMPOUND_PASSED"                  , 0x00000002, 0x00000001, 0x00000001},
    {"CNT_COMPOUND_DISCARDED"               , 0x00000003, 0x00000001, 0x00000001},
    {"CNT_COMPOUND_OUTOFORDER"              , 0x00000004, 0x00000001, 0x00000001},
    {"CNT_COMPOUND_ROGUE"                   , 0x00000005, 0x00000001, 0x00000001},
    {"CNT_COMPOUND_LOST"                    , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_FRER_CNT_MEMBER[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CNT_MEMBER_RESETS"                    , 0x00000000, 0x00000001, 0x00000001},
    {"CNT_MEMBER_TAGLESS"                   , 0x00000001, 0x00000001, 0x00000001},
    {"CNT_MEMBER_PASSED"                    , 0x00000002, 0x00000001, 0x00000001},
    {"CNT_MEMBER_DISCARDED"                 , 0x00000003, 0x00000001, 0x00000001},
    {"CNT_MEMBER_OUTOFORDER"                , 0x00000004, 0x00000001, 0x00000001},
    {"CNT_MEMBER_ROGUE"                     , 0x00000005, 0x00000001, 0x00000001},
    {"CNT_MEMBER_LOST"                      , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_STAT_GLOBAL_CFG_EACL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GLOBAL_CNT_FRM_TYPE_CFG"              , 0x00000000, 0x00000002, 0x00000001},
    {"STAT_GLOBAL_CFG"                      , 0x00000002, 0x00000002, 0x00000001},
    {"STAT_GLOBAL_EVENT_MASK"               , 0x00000004, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_STAT_CNT_CFG_EACL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_LSB_CNT"                         , 0x00000000, 0x00000002, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000002, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_RAM_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RAM_INIT"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_COREMEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CM_ADDR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CM_DATA_WR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"CM_DATA_RD"                           , 0x00000002, 0x00000001, 0x00000001},
    {"CM_OP"                                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_EACL[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"COMMON"                               , 0x000073b4, 0x00000001, 0x00000036, regs_within_EACL_COMMON},
    {"INTERFACE_MAP"                        , 0x00006000, 0x000013b0, 0x00000001, regs_within_EACL_INTERFACE_MAP},
    {"ES2_KEY_SELECT_PROFILE"               , 0x00009200, 0x0000008a, 0x00000002, regs_within_EACL_ES2_KEY_SELECT_PROFILE},
    {"CNT_TBL"                              , 0x00007800, 0x00000800, 0x00000001, regs_within_EACL_CNT_TBL},
    {"POL_CFG"                              , 0x00009314, 0x00000001, 0x000000c3, regs_within_EACL_POL_CFG},
    {"ES2_STICKY"                           , 0x000073ea, 0x00000001, 0x00000002, regs_within_EACL_ES2_STICKY},
#ifndef VTSS_RELEASE
    {"DBG_STICKY"                           , 0x000073ec, 0x00000001, 0x00000001, regs_within_EACL_DBG_STICKY},
#endif
    {"FRER_MAP"                             , 0x00000000, 0x00001000, 0x00000004, regs_within_EACL_FRER_MAP},
    {"FRER_CFG"                             , 0x000073ed, 0x00000001, 0x00000001, regs_within_EACL_FRER_CFG},
    {"FRER_CFG_COMPOUND"                    , 0x00009000, 0x00000200, 0x00000001, regs_within_EACL_FRER_CFG_COMPOUND},
    {"FRER_CFG_MEMBER"                      , 0x00007400, 0x00000400, 0x00000001, regs_within_EACL_FRER_CFG_MEMBER},
#ifndef VTSS_RELEASE
    {"FRER_STA_COMPOUND"                    , 0x000073b0, 0x00000001, 0x00000002, regs_within_EACL_FRER_STA_COMPOUND},
#endif
#ifndef VTSS_RELEASE
    {"FRER_STA_MEMBER"                      , 0x000073b2, 0x00000001, 0x00000002, regs_within_EACL_FRER_STA_MEMBER},
#endif
    {"FRER_CNT_COMPOUND"                    , 0x00008000, 0x00000200, 0x00000008, regs_within_EACL_FRER_CNT_COMPOUND},
    {"FRER_CNT_MEMBER"                      , 0x00004000, 0x00000400, 0x00000008, regs_within_EACL_FRER_CNT_MEMBER},
    {"STAT_GLOBAL_CFG_EACL"                 , 0x000073ee, 0x00000001, 0x00000006, regs_within_EACL_STAT_GLOBAL_CFG_EACL},
    {"STAT_CNT_CFG_EACL"                    , 0x00009400, 0x00000040, 0x00000004, regs_within_EACL_STAT_CNT_CFG_EACL},
    {"RAM_CTRL"                             , 0x000073f4, 0x00000001, 0x00000001, regs_within_EACL_RAM_CTRL},
#ifndef VTSS_RELEASE
    {"COREMEM"                              , 0x000073f5, 0x00000001, 0x00000004, regs_within_EACL_COREMEM},
#endif
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_L0_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"HSCH_L0_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_L1_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"HSCH_L1_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CIR_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"EIR_CFG"                              , 0x00000001, 0x00000001, 0x00000001},
    {"SE_CFG"                               , 0x00000002, 0x00000001, 0x00000001},
    {"SE_CONNECT"                           , 0x00000003, 0x00000001, 0x00000001},
    {"SE_DLB_SENSE"                         , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CIR_STATE"                            , 0x00000000, 0x00000001, 0x00000001},
    {"EIR_STATE"                            , 0x00000001, 0x00000001, 0x00000001},
    {"SE_STATE"                             , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_QSHP_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QSHP_CIR_CFG"                         , 0x00000000, 0x00000001, 0x00000001},
    {"QSHP_CFG"                             , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_QSHP_ALLOC_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QSHP_ALLOC_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"QSHP_CONNECT"                         , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_QSHP_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QSHP_CIR_STATE"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_INP_STATE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"INP_STATE"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_DWRR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DWRR_ENTRY"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_MISC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"HSCH_MISC_CFG"                        , 0x00000000, 0x00000001, 0x00000001},
    {"HSCH_MISC_PORT_CFG"                   , 0x00000001, 0x00000046, 0x00000001},
    {"HSCH_CFG_CFG"                         , 0x00000047, 0x00000001, 0x00000001},
    {"PFC_CFG"                              , 0x00000048, 0x00000041, 0x00000001},
    {"HSCH_LARGE_ENA"                       , 0x00000089, 0x00000014, 0x00000001},
    {"EVENTS_CORE"                          , 0x0000009d, 0x00000001, 0x00000001},
    {"DEBUG_CTRL"                           , 0x0000009e, 0x00000001, 0x00000001},
    {"HSCH_UPDATE_STAT"                     , 0x0000009f, 0x00000001, 0x00000001},
    {"SYS_CLK_PER"                          , 0x000000a0, 0x00000001, 0x00000001},
    {"HSCH_FORCE_CTRL"                      , 0x000000a1, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_LEAK_LISTS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"HSCH_TIMER_CFG"                       , 0x00000000, 0x00000004, 0x00000001},
    {"HSCH_LEAK_CFG"                        , 0x00000004, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_SYSTEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EQ_STAT"                              , 0x00000000, 0x00000001, 0x00000001},
    {"FLUSH_CTRL"                           , 0x00000001, 0x00000001, 0x00000001},
    {"PORT_MODE"                            , 0x00000002, 0x00000046, 0x00000001},
    {"OUTB_SHARE_ENA"                       , 0x00000048, 0x00000005, 0x00000001},
    {"OUTB_CPU_SHARE_ENA"                   , 0x0000004d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_MMGT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MMGT"                                 , 0x00000000, 0x00000001, 0x00000001},
    {"MMGT_FAST"                            , 0x00000001, 0x00000001, 0x00000001},
    {"RESET_CFG"                            , 0x00000002, 0x00000001, 0x00000001},
    {"PMEM_SIZE"                            , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_TAS_CONFIG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TAS_CFG_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"TAS_GATE_STATE_CTRL"                  , 0x00000001, 0x00000001, 0x00000001},
    {"TAS_STATEMACHINE_CFG"                 , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_TAS_PROFILE_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TAS_QMAXSDU_CFG"                      , 0x00000000, 0x00000008, 0x00000001},
    {"TAS_PROFILE_CONFIG"                   , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_TAS_LIST_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TAS_BASE_TIME_NSEC"                   , 0x00000000, 0x00000001, 0x00000001},
    {"TAS_BASE_TIME_SEC_LSB"                , 0x00000001, 0x00000001, 0x00000001},
    {"TAS_BASE_TIME_SEC_MSB"                , 0x00000002, 0x00000001, 0x00000001},
    {"TAS_NEXT_OPER_TIME_NSEC"              , 0x00000003, 0x00000001, 0x00000001},
    {"TAS_NEXT_OPER_TIME_SEC_LSB"           , 0x00000004, 0x00000001, 0x00000001},
    {"TAS_NEXT_OPER_TIME_SEC_MSB"           , 0x00000005, 0x00000001, 0x00000001},
    {"TAS_CYCLE_TIME_CFG"                   , 0x00000006, 0x00000001, 0x00000001},
    {"TAS_STARTUP_CFG"                      , 0x00000007, 0x00000001, 0x00000001},
    {"TAS_LIST_CFG"                         , 0x00000008, 0x00000001, 0x00000001},
    {"TAS_LIST_STATE"                       , 0x00000009, 0x00000001, 0x00000001},
    {"TAS_LIST_STATE_INT"                   , 0x0000000a, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_TAS_GCL_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TAS_GCL_CTRL_CFG"                     , 0x00000000, 0x00000001, 0x00000001},
    {"TAS_GCL_TIME_CFG"                     , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_TAS_STATE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TAS_GATE_STATE"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_HSCH[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"HSCH_L0_CFG"                          , 0x0000a000, 0x000013b0, 0x00000001, regs_within_HSCH_HSCH_L0_CFG},
    {"HSCH_L1_CFG"                          , 0x00009ec0, 0x00000040, 0x00000001, regs_within_HSCH_HSCH_L1_CFG},
    {"HSCH_CFG"                             , 0x00000000, 0x000013b0, 0x00000008, regs_within_HSCH_HSCH_CFG},
    {"HSCH_STATUS"                          , 0x00010000, 0x000013b0, 0x00000004, regs_within_HSCH_HSCH_STATUS},
    {"QSHP_CFG"                             , 0x00009e00, 0x00000048, 0x00000002, regs_within_HSCH_QSHP_CFG},
    {"QSHP_ALLOC_CFG"                       , 0x0000c000, 0x000013b0, 0x00000002, regs_within_HSCH_QSHP_ALLOC_CFG},
    {"QSHP_STATUS"                          , 0x00009d80, 0x00000048, 0x00000001, regs_within_HSCH_QSHP_STATUS},
    {"HSCH_INP_STATE"                       , 0x00009dc8, 0x00000003, 0x00000001, regs_within_HSCH_HSCH_INP_STATE},
    {"HSCH_DWRR"                            , 0x00009f00, 0x00000048, 0x00000001, regs_within_HSCH_HSCH_DWRR},
    {"HSCH_MISC"                            , 0x00009f48, 0x00000001, 0x000000a2, regs_within_HSCH_HSCH_MISC},
    {"HSCH_LEAK_LISTS"                      , 0x00009de0, 0x00000004, 0x00000008, regs_within_HSCH_HSCH_LEAK_LISTS},
    {"SYSTEM"                               , 0x0000b3b0, 0x00000001, 0x0000004e, regs_within_HSCH_SYSTEM},
    {"MMGT"                                 , 0x00009e90, 0x00000001, 0x00000004, regs_within_HSCH_MMGT},
    {"TAS_CONFIG"                           , 0x00009e94, 0x00000001, 0x00000003, regs_within_HSCH_TAS_CONFIG},
    {"TAS_PROFILE_CFG"                      , 0x0000b800, 0x00000064, 0x00000010, regs_within_HSCH_TAS_PROFILE_CFG},
    {"TAS_LIST_CFG"                         , 0x00009dd0, 0x00000001, 0x00000010, regs_within_HSCH_TAS_LIST_CFG},
    {"TAS_GCL_CFG"                          , 0x00009dcc, 0x00000001, 0x00000002, regs_within_HSCH_TAS_GCL_CFG},
    {"HSCH_TAS_STATE"                       , 0x00009dcb, 0x00000001, 0x00000001, regs_within_HSCH_HSCH_TAS_STATE},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_HSIOWRAP_SYNC_ETH_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SYNC_ETH_CFG"                         , 0x00000000, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSIOWRAP_GPIO_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GPIO_CFG"                             , 0x00000000, 0x00000040, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSIOWRAP_TEMP_SENSOR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TEMP_SENSOR_CTRL"                     , 0x00000000, 0x00000001, 0x00000001},
    {"TEMP_SENSOR_CFG"                      , 0x00000001, 0x00000001, 0x00000001},
    {"TEMP_SENSOR_STAT"                     , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_HSIOWRAP[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SYNC_ETH_CFG"                         , 0x00000000, 0x00000001, 0x00000004, regs_within_HSIOWRAP_SYNC_ETH_CFG},
    {"GPIO_CFG"                             , 0x00000004, 0x00000001, 0x00000040, regs_within_HSIOWRAP_GPIO_CFG},
    {"TEMP_SENSOR"                          , 0x00000044, 0x00000001, 0x00000003, regs_within_HSIOWRAP_TEMP_SENSOR},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_LCPLL28_LCPLL28[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LCPLL_CONFIG1"                        , 0x00000000, 0x00000001, 0x00000001},
    {"LCPLL_CONFIG2"                        , 0x00000001, 0x00000001, 0x00000001},
    {"LCPLL_CONFIG3"                        , 0x00000002, 0x00000001, 0x00000001},
    {"LCPLL_CONFIG4"                        , 0x00000003, 0x00000001, 0x00000001},
    {"LCPLL_CONFIG5"                        , 0x00000004, 0x00000001, 0x00000001},
    {"LCPLL_MISC_CONFIG"                    , 0x00000005, 0x00000001, 0x00000001},
    {"LCPLL_STATUS"                         , 0x00000006, 0x00000001, 0x00000001},
    {"LCPLL_MISC_STATUS"                    , 0x00000007, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_LCPLL28[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"LCPLL28"                              , 0x00000000, 0x00000001, 0x00000008, regs_within_LCPLL28_LCPLL28},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_LRN_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"COMMON_ACCESS_CTRL"                   , 0x00000000, 0x00000001, 0x00000001},
    {"MAC_ACCESS_CFG_0"                     , 0x00000001, 0x00000001, 0x00000001},
    {"MAC_ACCESS_CFG_1"                     , 0x00000002, 0x00000001, 0x00000001},
    {"MAC_ACCESS_CFG_2"                     , 0x00000003, 0x00000001, 0x00000001},
    {"MAC_ACCESS_CFG_3"                     , 0x00000004, 0x00000001, 0x00000001},
    {"SCAN_NEXT_CFG"                        , 0x00000005, 0x00000001, 0x00000001},
    {"SCAN_NEXT_CFG_1"                      , 0x00000006, 0x00000001, 0x00000001},
    {"SCAN_LAST_ROW_CFG"                    , 0x00000007, 0x00000001, 0x00000001},
    {"SCAN_NEXT_CNT"                        , 0x00000008, 0x00000001, 0x00000001},
    {"AUTOAGE_CFG"                          , 0x00000009, 0x00000004, 0x00000001},
    {"AUTOAGE_CFG_1"                        , 0x0000000d, 0x00000001, 0x00000001},
    {"AUTOAGE_CFG_2"                        , 0x0000000e, 0x00000001, 0x00000001},
    {"AUTO_LRN_CFG"                         , 0x0000000f, 0x00000001, 0x00000001},
    {"EVENT_STICKY"                         , 0x00000010, 0x00000001, 0x00000001},
    {"LATEST_POS_STATUS"                    , 0x00000011, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_LRN[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"COMMON"                               , 0x00000000, 0x00000001, 0x00000012, regs_within_LRN_COMMON},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_PCIEPHYWRAP_PCIE_PHY_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCIE_PHY_CFG"                         , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCIEPHYWRAP_PCIE_EXTCFG_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCIE_EXTCFG_CFG"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_PCIEPHYWRAP[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"PCIE_PHY_CFG"                         , 0x00000000, 0x00000001, 0x00000001, regs_within_PCIEPHYWRAP_PCIE_PHY_CFG},
    {"PCIE_EXTCFG_CFG"                      , 0x00000001, 0x00000001, 0x00000001, regs_within_PCIEPHYWRAP_PCIE_EXTCFG_CFG},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_PCS_10GBR_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"PCS_SD_CFG"                           , 0x00000001, 0x00000001, 0x00000001},
    {"TX_SEEDA_MSB"                         , 0x00000002, 0x00000001, 0x00000001},
    {"TX_SEEDA_LSB"                         , 0x00000003, 0x00000001, 0x00000001},
    {"TX_SEEDB_MSB"                         , 0x00000004, 0x00000001, 0x00000001},
    {"TX_SEEDB_LSB"                         , 0x00000005, 0x00000001, 0x00000001},
    {"RX_PRBS31_INIT"                       , 0x00000006, 0x00000001, 0x00000001},
    {"TX_DATAPAT_MSB"                       , 0x00000007, 0x00000001, 0x00000001},
    {"TX_DATAPAT_LSB"                       , 0x00000008, 0x00000001, 0x00000001},
    {"RX_DATAPAT_MSB"                       , 0x00000009, 0x00000001, 0x00000001},
    {"RX_DATAPAT_LSB"                       , 0x0000000a, 0x00000001, 0x00000001},
    {"TEST_CFG"                             , 0x0000000b, 0x00000001, 0x00000001},
    {"PCS_INTR_MASK"                        , 0x0000000c, 0x00000001, 0x00000001},
    {"TIMER_125"                            , 0x0000000d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_PCS_10GBR_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS_INTR_STAT"                        , 0x00000000, 0x00000001, 0x00000001},
    {"PCS_STATUS"                           , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_PCS_10GBR_HA_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TEST_ERR_CNT"                         , 0x00000000, 0x00000001, 0x00000001},
    {"TX_ERRBLK_CNT"                        , 0x00000001, 0x00000001, 0x00000001},
    {"TX_CHARERR_CNT"                       , 0x00000002, 0x00000001, 0x00000001},
    {"RX_BER_CNT"                           , 0x00000003, 0x00000001, 0x00000001},
    {"RX_ERRBLK_CNT"                        , 0x00000004, 0x00000001, 0x00000001},
    {"RX_CHARERR_CNT"                       , 0x00000005, 0x00000001, 0x00000001},
    {"RX_OSET_FIFO_STAT"                    , 0x00000006, 0x00000001, 0x00000001},
    {"RX_OSET_FIFO_DATA"                    , 0x00000007, 0x00000001, 0x00000001},
    {"RX_FSET_FIFO_STAT"                    , 0x00000008, 0x00000001, 0x00000001},
    {"RX_FSET_FIFO_DATA"                    , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_KR_FEC_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"KR_FEC_CFG"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_KR_FEC_THRESHOLD_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FIXED_ERROR_COUNT_THRESHOLD"          , 0x00000000, 0x00000001, 0x00000001},
    {"UNFIXABLE_ERROR_COUNT_THRESHOLD"      , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_KR_FEC_HA_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"KR_FEC_CORRECTED"                     , 0x00000000, 0x00000001, 0x00000001},
    {"KR_FEC_UNCORRECTED"                   , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_KR_FEC_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"KR_FEC_STICKY"                        , 0x00000000, 0x00000001, 0x00000001},
    {"KR_FEC_STICKY_MASK"                   , 0x00000001, 0x00000001, 0x00000001},
    {"KR_FEC_STATUS"                        , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_KR_FEC_CAPABILITY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"KR_FEC_CAPABILITY"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_EEE_TIMER_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ONE_US_TIMER_REG"                     , 0x00000000, 0x00000001, 0x00000001},
    {"TX_TS_TIMER_REG"                      , 0x00000001, 0x00000001, 0x00000001},
    {"TX_TQ_TIMER_REG"                      , 0x00000002, 0x00000001, 0x00000001},
    {"TX_TW_TIMER_REG"                      , 0x00000003, 0x00000001, 0x00000001},
    {"RX_TQ_TIMER_REG"                      , 0x00000004, 0x00000001, 0x00000001},
    {"RX_TW_TIMER_REG"                      , 0x00000005, 0x00000001, 0x00000001},
    {"RX_WF_TIMER_REG"                      , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_EEE_STATS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"WAKE_ERR_CNT"                         , 0x00000000, 0x00000001, 0x00000001},
    {"EEE_STATUS"                           , 0x00000001, 0x00000001, 0x00000001},
    {"EEE_INTR_MASK"                        , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_PCS_10GBASE_R[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"PCS_10GBR_CFG"                        , 0x00000000, 0x00000001, 0x0000000e, regs_within_PCS_10GBASE_R_PCS_10GBR_CFG},
    {"PCS_10GBR_STATUS"                     , 0x0000000e, 0x00000001, 0x00000002, regs_within_PCS_10GBASE_R_PCS_10GBR_STATUS},
    {"PCS_10GBR_HA_STATUS"                  , 0x00000010, 0x00000001, 0x0000000a, regs_within_PCS_10GBASE_R_PCS_10GBR_HA_STATUS},
    {"KR_FEC_CFG"                           , 0x0000001a, 0x00000001, 0x00000001, regs_within_PCS_10GBASE_R_KR_FEC_CFG},
    {"KR_FEC_THRESHOLD_CFG"                 , 0x0000001b, 0x00000001, 0x00000002, regs_within_PCS_10GBASE_R_KR_FEC_THRESHOLD_CFG},
    {"KR_FEC_HA_STATUS"                     , 0x0000001d, 0x00000001, 0x00000002, regs_within_PCS_10GBASE_R_KR_FEC_HA_STATUS},
    {"KR_FEC_STATUS"                        , 0x0000001f, 0x00000001, 0x00000003, regs_within_PCS_10GBASE_R_KR_FEC_STATUS},
    {"KR_FEC_CAPABILITY"                    , 0x00000022, 0x00000001, 0x00000001, regs_within_PCS_10GBASE_R_KR_FEC_CAPABILITY},
    {"EEE_TIMER_CFG"                        , 0x00000023, 0x00000001, 0x00000007, regs_within_PCS_10GBASE_R_EEE_TIMER_CFG},
    {"EEE_STATS"                            , 0x0000002a, 0x00000001, 0x00000003, regs_within_PCS_10GBASE_R_EEE_STATS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_PCS25G_RSFEC_PCS_REGISTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CONTROL1"                             , 0x00000000, 0x00000001, 0x00000001},
    {"STATUS1"                              , 0x00000001, 0x00000001, 0x00000001},
    {"DEVICE_ID0"                           , 0x00000002, 0x00000001, 0x00000001},
    {"DEVICE_ID1"                           , 0x00000003, 0x00000001, 0x00000001},
    {"SPEED_ABILITY"                        , 0x00000004, 0x00000001, 0x00000001},
    {"DEVICES_IN_PKG1"                      , 0x00000005, 0x00000001, 0x00000001},
    {"DEVICES_IN_PKG2"                      , 0x00000006, 0x00000001, 0x00000001},
    {"CONTROL2"                             , 0x00000007, 0x00000001, 0x00000001},
    {"STATUS2"                              , 0x00000008, 0x00000001, 0x00000001},
    {"PKG_ID0"                              , 0x0000000e, 0x00000001, 0x00000001},
    {"PKG_ID1"                              , 0x0000000f, 0x00000001, 0x00000001},
    {"EEE_CTRL_CAPABILITY"                  , 0x00000014, 0x00000001, 0x00000001},
    {"WAKE_ERR_COUNTER"                     , 0x00000016, 0x00000001, 0x00000001},
    {"BASER_STATUS1"                        , 0x00000020, 0x00000001, 0x00000001},
    {"BASER_STATUS2"                        , 0x00000021, 0x00000001, 0x00000001},
    {"SEED_A0"                              , 0x00000022, 0x00000001, 0x00000001},
    {"SEED_A1"                              , 0x00000023, 0x00000001, 0x00000001},
    {"SEED_A2"                              , 0x00000024, 0x00000001, 0x00000001},
    {"SEED_A3"                              , 0x00000025, 0x00000001, 0x00000001},
    {"SEED_B0"                              , 0x00000026, 0x00000001, 0x00000001},
    {"SEED_B1"                              , 0x00000027, 0x00000001, 0x00000001},
    {"SEED_B2"                              , 0x00000028, 0x00000001, 0x00000001},
    {"SEED_B3"                              , 0x00000029, 0x00000001, 0x00000001},
    {"BASER_TEST_CONTROL"                   , 0x0000002a, 0x00000001, 0x00000001},
    {"BASER_TEST_ERR_CNT"                   , 0x0000002b, 0x00000001, 0x00000001},
    {"BER_HIGH_ORDER_CNT"                   , 0x0000002c, 0x00000001, 0x00000001},
    {"ERR_BLK_HIGH_ORDER_CNT"               , 0x0000002d, 0x00000001, 0x00000001},
    {"MULTILANE_ALIGN_STAT1"                , 0x00000032, 0x00000001, 0x00000001},
    {"MULTILANE_ALIGN_STAT3"                , 0x00000034, 0x00000001, 0x00000001},
    {"BIP_ERR_CNT_LANE0"                    , 0x000000c8, 0x00000001, 0x00000001},
    {"BIP_ERR_CNT_LANE1"                    , 0x000000c9, 0x00000001, 0x00000001},
    {"BIP_ERR_CNT_LANE2"                    , 0x000000ca, 0x00000001, 0x00000001},
    {"BIP_ERR_CNT_LANE3"                    , 0x000000cb, 0x00000001, 0x00000001},
    {"VENDOR_SCRATCH"                       , 0x00000100, 0x00000001, 0x00000001},
    {"VENDOR_CORE_REV"                      , 0x00000101, 0x00000001, 0x00000001},
    {"VENDOR_VL_INTVL"                      , 0x00000102, 0x00000001, 0x00000001},
    {"VENDOR_TXLANE_THRESH"                 , 0x00000103, 0x00000001, 0x00000001},
    {"VENDOR_VL0_0"                         , 0x00000108, 0x00000001, 0x00000001},
    {"VENDOR_VL0_1"                         , 0x00000109, 0x00000001, 0x00000001},
    {"VENDOR_VL1_0"                         , 0x0000010a, 0x00000001, 0x00000001},
    {"VENDOR_VL1_1"                         , 0x0000010b, 0x00000001, 0x00000001},
    {"VENDOR_VL2_0"                         , 0x0000010c, 0x00000001, 0x00000001},
    {"VENDOR_VL2_1"                         , 0x0000010d, 0x00000001, 0x00000001},
    {"VENDOR_VL3_0"                         , 0x0000010e, 0x00000001, 0x00000001},
    {"VENDOR_VL3_1"                         , 0x0000010f, 0x00000001, 0x00000001},
    {"VENDOR_PCS_MODE"                      , 0x00000110, 0x00000001, 0x00000001},
    {"GB_SHIFT"                             , 0x00000111, 0x00000001, 0x00000001},
    {"LATENCY"                              , 0x00000112, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS25G_RSFEC_RS_FEC_REGISTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RS_FEC_CONTROL"                       , 0x00000000, 0x00000001, 0x00000001},
    {"RS_FEC_STATUS"                        , 0x00000001, 0x00000001, 0x00000001},
    {"RS_FEC_CCW_LO"                        , 0x00000002, 0x00000001, 0x00000001},
    {"RS_FEC_CCW_HI"                        , 0x00000003, 0x00000001, 0x00000001},
    {"RS_FEC_NCCW_LO"                       , 0x00000004, 0x00000001, 0x00000001},
    {"RS_FEC_NCCW_HI"                       , 0x00000005, 0x00000001, 0x00000001},
    {"RS_FEC_LANEMAP"                       , 0x00000006, 0x00000001, 0x00000001},
    {"RS_FEC_SYMBLERR0_LO"                  , 0x0000000a, 0x00000001, 0x00000001},
    {"RS_FEC_SYMBLERR0_HI"                  , 0x0000000b, 0x00000001, 0x00000001},
    {"RS_FEC_SYMBLERR1_LO"                  , 0x0000000c, 0x00000001, 0x00000001},
    {"RS_FEC_SYMBLERR1_HI"                  , 0x0000000d, 0x00000001, 0x00000001},
    {"RS_FEC_SYMBLERR2_LO"                  , 0x0000000e, 0x00000001, 0x00000001},
    {"RS_FEC_SYMBLERR2_HI"                  , 0x0000000f, 0x00000001, 0x00000001},
    {"RS_FEC_SYMBLERR3_LO"                  , 0x00000010, 0x00000001, 0x00000001},
    {"RS_FEC_SYMBLERR3_HI"                  , 0x00000011, 0x00000001, 0x00000001},
    {"RS_FEC_VENDOR_CONTROL"                , 0x00000080, 0x00000001, 0x00000001},
    {"RS_FEC_VENDOR_INFO1"                  , 0x00000081, 0x00000001, 0x00000001},
    {"RS_FEC_VENDOR_INFO2"                  , 0x00000082, 0x00000001, 0x00000001},
    {"RS_FEC_VENDOR_REVISION"               , 0x00000083, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_PCS25G_RSFEC[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"PCS_REGISTERS"                        , 0x00000000, 0x00000001, 0x00000200, regs_within_PCS25G_RSFEC_PCS_REGISTERS},
    {"RS_FEC_REGISTERS"                     , 0x00000200, 0x00000001, 0x00000200, regs_within_PCS25G_RSFEC_RS_FEC_REGISTERS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_PORT_CONF_HW_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DEV5G_MODES"                          , 0x00000000, 0x00000001, 0x00000001},
    {"DEV10G_MODES"                         , 0x00000001, 0x00000001, 0x00000001},
    {"DEV25G_MODES"                         , 0x00000002, 0x00000001, 0x00000001},
    {"QSGMII_ENA"                           , 0x00000003, 0x00000001, 0x00000001},
    {"USGMII_ENA"                           , 0x00000004, 0x00000001, 0x00000001},
    {"USXGMII_ENA"                          , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PORT_CONF_QSGMII_CFG_STAT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QSGMII_CFG"                           , 0x00000000, 0x00000001, 0x00000001},
    {"QSGMII_STAT"                          , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PORT_CONF_USGMII_CFG_STAT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"USGMII_CFG"                           , 0x00000000, 0x00000001, 0x00000001},
    {"USGMII_STAT"                          , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PORT_CONF_USXGMII_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"USXGMII_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"USXGMII_AM_CFG"                       , 0x00000001, 0x00000001, 0x00000001},
    {"USXGMII_LFRF_SEQ"                     , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PORT_CONF_USXGMII_STAT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"USXGMII_RX_STATUS"                    , 0x00000000, 0x00000001, 0x00000001},
    {"USXGMII_RX_ERR_STATUS"                , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_PORT_CONF[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"HW_CFG"                               , 0x00000000, 0x00000001, 0x00000006, regs_within_PORT_CONF_HW_CFG},
    {"QSGMII_CFG_STAT"                      , 0x00000006, 0x00000006, 0x00000002, regs_within_PORT_CONF_QSGMII_CFG_STAT},
    {"USGMII_CFG_STAT"                      , 0x00000012, 0x00000006, 0x00000002, regs_within_PORT_CONF_USGMII_CFG_STAT},
    {"USXGMII_CFG"                          , 0x0000001e, 0x00000020, 0x00000003, regs_within_PORT_CONF_USXGMII_CFG},
    {"USXGMII_STAT"                         , 0x0000007e, 0x00000020, 0x00000002, regs_within_PORT_CONF_USXGMII_STAT},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_QFWD_SYSTEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SWITCH_PORT_MODE"                     , 0x00000000, 0x00000046, 0x00000001},
    {"FWD_CTRL"                             , 0x00000046, 0x00000001, 0x00000001},
    {"FRAME_COPY_CFG"                       , 0x00000047, 0x0000000c, 0x00000001},
    {"FWD_PRESS_DROP_CNT"                   , 0x00000053, 0x00000001, 0x00000001},
    {"AFWD_PRESS_DROP_CNT"                  , 0x00000054, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_QFWD[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SYSTEM"                               , 0x00000000, 0x00000001, 0x00000055, regs_within_QFWD_SYSTEM},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_QRES_RES_WRED[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"WRED_PROFILE"                         , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QRES_RES_QOS_ADV[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"WRED_GROUP"                           , 0x00000000, 0x00000046, 0x00000001},
    {"RES_QOS_MODE"                         , 0x00000046, 0x00000001, 0x00000001},
    {"RES_DLB_OFFSET"                       , 0x00000047, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QRES_RES_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RES_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"RES_STAT"                             , 0x00000001, 0x00000001, 0x00000001},
    {"RES_STAT_CUR"                         , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_QRES[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"RES_WRED"                             , 0x00005000, 0x00000048, 0x00000001, regs_within_QRES_RES_WRED},
    {"RES_QOS_ADV"                          , 0x00005048, 0x00000001, 0x00000048, regs_within_QRES_RES_QOS_ADV},
    {"RES_CTRL"                             , 0x00000000, 0x00001400, 0x00000004, regs_within_QRES_RES_CTRL},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_QSYS_SYSTEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EEE_CFG"                              , 0x00000000, 0x00000041, 0x00000001},
    {"EEE_THRES"                            , 0x00000041, 0x00000001, 0x00000001},
    {"FRM_AGING"                            , 0x00000042, 0x00000001, 0x00000001},
    {"DP_MAP"                               , 0x00000043, 0x00000001, 0x00000001},
    {"STAT_CFG"                             , 0x00000044, 0x00000001, 0x00000001},
    {"IQUEUE_CFG"                           , 0x00000045, 0x00000041, 0x00000001},
    {"DBG_UTIL"                             , 0x00000086, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QSYS_MISC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EVENTS_CORE"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QSYS_PAUSE_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PAUSE_CFG"                            , 0x00000000, 0x00000046, 0x00000001},
    {"PAUSE_TOT_CFG"                        , 0x00000046, 0x00000001, 0x00000001},
    {"ATOP"                                 , 0x00000047, 0x00000046, 0x00000001},
    {"FWD_PRESSURE"                         , 0x0000008d, 0x00000046, 0x00000001},
    {"ATOP_TOT_CFG"                         , 0x000000d3, 0x00000001, 0x00000001},
    {"PFC_CFG"                              , 0x000000d4, 0x00000046, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QSYS_MMGT_PORT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MMGT_PORT_VIEW"                       , 0x00000000, 0x00000001, 0x00000001},
    {"MMGT_PORT_USE"                        , 0x00000001, 0x00000001, 0x00000001},
    {"MMGT_PRIO_USE"                        , 0x00000002, 0x00000008, 0x00000001},
    {"MMGT_IQ_STAT"                         , 0x0000000a, 0x00000001, 0x00000001},
    {"MMGT_TAILDROP_CNT"                    , 0x0000000b, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QSYS_SOFDATA_POOL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SOFDATA_STAT_SHR"                     , 0x00000000, 0x00000001, 0x00000001},
    {"SOFDATA_STAT"                         , 0x00000001, 0x00000046, 0x00000001},
    {"SOFDATA_CFG"                          , 0x00000047, 0x00000046, 0x00000001},
    {"SOFDATA_WM_VAL"                       , 0x0000008d, 0x00000005, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QSYS_CALCFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CAL_AUTO"                             , 0x00000000, 0x00000007, 0x00000001},
    {"CAL_SEQ"                              , 0x00000007, 0x00000001, 0x00000001},
    {"CAL_SEQ_SEL_CFG"                      , 0x00000008, 0x00000001, 0x00000001},
    {"CAL_CTRL"                             , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QSYS_RAM_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RAM_INIT"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QSYS_COREMEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CM_ADDR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CM_DATA_WR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"CM_DATA_RD"                           , 0x00000002, 0x00000001, 0x00000001},
    {"CM_OP"                                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_QSYS[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SYSTEM"                               , 0x00000000, 0x00000001, 0x00000087, regs_within_QSYS_SYSTEM},
#ifndef VTSS_RELEASE
    {"MISC"                                 , 0x00000087, 0x00000001, 0x00000001, regs_within_QSYS_MISC},
#endif
    {"PAUSE_CFG"                            , 0x00000088, 0x00000001, 0x0000011a, regs_within_QSYS_PAUSE_CFG},
    {"MMGT_PORT"                            , 0x000001a2, 0x00000001, 0x0000000c, regs_within_QSYS_MMGT_PORT},
    {"SOFDATA_POOL"                         , 0x000001ae, 0x00000001, 0x00000092, regs_within_QSYS_SOFDATA_POOL},
    {"CALCFG"                               , 0x00000240, 0x00000001, 0x0000000a, regs_within_QSYS_CALCFG},
    {"RAM_CTRL"                             , 0x0000024a, 0x00000001, 0x00000001, regs_within_QSYS_RAM_CTRL},
#ifndef VTSS_RELEASE
    {"COREMEM"                              , 0x0000024b, 0x00000001, 0x00000004, regs_within_QSYS_COREMEM},
#endif
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_REW_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"OWN_UPSID"                            , 0x00000000, 0x00000003, 0x00000001},
    {"COMMON_CTRL"                          , 0x00000003, 0x00000001, 0x00000001},
    {"IFH_CTRL"                             , 0x00000004, 0x00000041, 0x00000001},
    {"IFH_CTRL_CPUVD"                       , 0x00000045, 0x00000001, 0x00000001},
    {"PORT_CTRL"                            , 0x00000046, 0x00000046, 0x00000001},
    {"RTAG_ETAG_CTRL"                       , 0x0000008c, 0x00000046, 0x00000001},
    {"TPID_CFG"                             , 0x000000d2, 0x00000003, 0x00000001},
    {"ES0_CTRL"                             , 0x000000d5, 0x00000001, 0x00000001},
    {"MIP_CTRL"                             , 0x000000d6, 0x00000001, 0x00000001},
    {"MIRROR_PROBE_CFG"                     , 0x000000d7, 0x00000003, 0x00000001},
    {"MIRROR_TAG_A_CFG"                     , 0x000000da, 0x00000003, 0x00000001},
    {"MIRROR_TAG_B_CFG"                     , 0x000000dd, 0x00000003, 0x00000001},
    {"DP_MAP"                               , 0x000000e0, 0x00000001, 0x00000001},
    {"DSCP_REMAP"                           , 0x000000e1, 0x00000040, 0x00000001},
    {"RLEG_CFG_0"                           , 0x00000121, 0x00000001, 0x00000001},
    {"RLEG_CFG_1"                           , 0x00000122, 0x00000001, 0x00000001},
    {"CNT_CTRL"                             , 0x00000123, 0x00000001, 0x00000001},
    {"STICKY_EVENT_COUNT"                   , 0x00000124, 0x00000001, 0x00000001},
    {"STICKY_EVENT_CNT_MASK_CFG"            , 0x00000125, 0x00000001, 0x00000001},
    {"STICKY_EVENT"                         , 0x00000126, 0x00000001, 0x00000001},
    {"GCPU_CFG"                             , 0x00000127, 0x00000008, 0x00000001},
    {"VSTAX_PORT_GRP_CFG"                   , 0x0000012f, 0x00000002, 0x00000001},
    {"GCPU_TAG_CFG"                         , 0x00000131, 0x00000002, 0x00000001},
    {"MIP_STICKY_EVENT"                     , 0x00000133, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_MAP_RES_A[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MAP_VAL_A"                            , 0x00000000, 0x00000001, 0x00000001},
    {"MAP_LBL_A"                            , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_MAP_RES_B[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MAP_VAL_B"                            , 0x00000000, 0x00000001, 0x00000001},
    {"MAP_LBL_B"                            , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_PORT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PORT_VLAN_CFG"                        , 0x00000000, 0x00000001, 0x00000001},
    {"PCP_MAP_DE0"                          , 0x00000001, 0x00000008, 0x00000001},
    {"PCP_MAP_DE1"                          , 0x00000009, 0x00000008, 0x00000001},
    {"DEI_MAP_DE0"                          , 0x00000011, 0x00000008, 0x00000001},
    {"DEI_MAP_DE1"                          , 0x00000019, 0x00000008, 0x00000001},
    {"TAG_CTRL"                             , 0x00000021, 0x00000001, 0x00000001},
    {"DSCP_MAP"                             , 0x00000022, 0x00000001, 0x00000001},
    {"PTP_MODE_CFG"                         , 0x00000023, 0x00000002, 0x00000001},
    {"PTP_MISC_CFG"                         , 0x00000025, 0x00000001, 0x00000001},
    {"PTP_EDLY_CFG"                         , 0x00000026, 0x00000001, 0x00000001},
    {"PTP_EDLY_CFG1"                        , 0x00000027, 0x00000001, 0x00000001},
    {"PTP_IDLY1_CFG"                        , 0x00000028, 0x00000001, 0x00000001},
    {"PTP_IDLY1_CFG1"                       , 0x00000029, 0x00000001, 0x00000001},
    {"PTP_IDLY2_CFG"                        , 0x0000002a, 0x00000001, 0x00000001},
    {"PTP_IDLY2_CFG1"                       , 0x0000002b, 0x00000001, 0x00000001},
    {"PTP_SMAC_LOW"                         , 0x0000002c, 0x00000001, 0x00000001},
    {"PTP_SMAC_HIGH"                        , 0x0000002d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_MIP_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MIP_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CCM_HMO_CTRL"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MIP_VID_CTRL"                         , 0x00000002, 0x00000001, 0x00000001},
    {"LBM_MAC_HIGH"                         , 0x00000003, 0x00000001, 0x00000001},
    {"LBM_MAC_LOW"                          , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_MAC_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MAC_TBL_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"EACL_MAC_HIGH"                        , 0x00000001, 0x00000001, 0x00000001},
    {"EACL_MAC_LOW"                         , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_ISDX_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"COS_CTRL"                             , 0x00000000, 0x00000003, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_PTP_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_TWOSTEP_CTRL"                     , 0x00000000, 0x00000001, 0x00000001},
    {"PTP_TWOSTEP_STAMP"                    , 0x00000001, 0x00000001, 0x00000001},
    {"PTP_TWOSTEP_STAMP_SUBNS"              , 0x00000002, 0x00000001, 0x00000001},
    {"PTP_RSRV_NOT_ZERO"                    , 0x00000003, 0x00000001, 0x00000001},
    {"PTP_RSRV_NOT_ZERO1"                   , 0x00000004, 0x00000001, 0x00000001},
    {"PTP_RSRV_NOT_ZERO2"                   , 0x00000005, 0x00000001, 0x00000001},
    {"PTP_GEN_STAMP_FMT"                    , 0x00000006, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_ENCAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MPLS_ENCAP_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"LL_DMAC_MSB"                          , 0x00000001, 0x00000001, 0x00000001},
    {"LL_DMAC_LSB"                          , 0x00000002, 0x00000001, 0x00000001},
    {"LL_SMAC_MSB"                          , 0x00000003, 0x00000001, 0x00000001},
    {"LL_SMAC_LSB"                          , 0x00000004, 0x00000001, 0x00000001},
    {"LL_ETYPE"                             , 0x00000005, 0x00000001, 0x00000001},
    {"MPLS_LABEL_CFG"                       , 0x00000006, 0x00000001, 0x00000001},
    {"RSV_LABEL_CFG"                        , 0x00000007, 0x00000001, 0x00000001},
    {"CW_VAL"                               , 0x00000008, 0x00000001, 0x00000001},
    {"LABEL_VAL"                            , 0x00000009, 0x00000004, 0x00000001},
    {"RSV_LABEL_VAL"                        , 0x0000000d, 0x00000001, 0x00000001},
    {"MPLS_REMARK_CFG"                      , 0x0000000e, 0x00000004, 0x00000001},
    {"LL_TAG_CFG"                           , 0x00000012, 0x00000001, 0x00000001},
    {"LL_TAG_VAL"                           , 0x00000013, 0x00000002, 0x00000001},
    {"LL_TAG_REMARK_CFG"                    , 0x00000015, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_ENCAP_IP4[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IPV4_ENCAP_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"IP_HDR_CFG"                           , 0x00000001, 0x00000001, 0x00000001},
    {"GRE_PROTOCOL_CFG"                     , 0x00000002, 0x00000001, 0x00000001},
    {"SIP_CFG"                              , 0x00000003, 0x00000001, 0x00000001},
    {"DIP_CFG"                              , 0x00000004, 0x00000001, 0x00000001},
    {"IRLEG_CFG"                            , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_VMID[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RLEG_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_PTP_SEQ_NO[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_SEQ_NO"                           , 0x00000000, 0x00000400, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_VOE_SRV_LM_CNT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SRV_LM_CNT_LSB"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_VOE_PORT_LM_CNT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PORT_LM_CNT_LSB"                      , 0x00000000, 0x00000001, 0x00000001},
    {"PORT_FRM_CNT_LSB"                     , 0x00000001, 0x00000001, 0x00000001},
    {"PORT_BYTE_CNT_MSB"                    , 0x00000002, 0x00000001, 0x00000001},
    {"PORT_BYTE_CNT_LSB"                    , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_OAM_PDU_MOD_CONT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TEMP_CNT_REG"                         , 0x00000000, 0x00000001, 0x00000001},
    {"LM_CNT_FRAME"                         , 0x00000001, 0x00000001, 0x00000001},
    {"CCM_LM_INFO_REG"                      , 0x00000002, 0x00000001, 0x00000001},
    {"CCM_LM_TX_B_REG"                      , 0x00000003, 0x00000001, 0x00000001},
    {"CCM_LM_RX_B_REG"                      , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_PDU_MOD_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DM_PTP_DOMAIN_CFG"                    , 0x00000000, 0x00000041, 0x00000001},
    {"PTP_NTP_OFFSET_CFG"                   , 0x00000041, 0x00000003, 0x00000001},
    {"RD_LAST_PORT_LM_CNT_LSB"              , 0x00000044, 0x00000001, 0x00000001},
    {"RD_LAST_PORT_FRM_CNT_LSB"             , 0x00000045, 0x00000001, 0x00000001},
    {"RD_LAST_PORT_BYTE_CNT_MSB"            , 0x00000046, 0x00000001, 0x00000001},
    {"RD_LAST_PORT_BYTE_CNT_LSB"            , 0x00000047, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_RAM_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RAM_INIT"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_COREMEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CM_ADDR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CM_DATA_WR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"CM_DATA_RD"                           , 0x00000002, 0x00000001, 0x00000001},
    {"CM_OP"                                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_REW[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"COMMON"                               , 0x00017a30, 0x00000001, 0x00000134, regs_within_REW_COMMON},
    {"MAP_RES_A"                            , 0x0000c000, 0x00001000, 0x00000002, regs_within_REW_MAP_RES_A},
    {"MAP_RES_B"                            , 0x0000e000, 0x00001000, 0x00000002, regs_within_REW_MAP_RES_B},
    {"PORT"                                 , 0x00016000, 0x00000046, 0x00000040, regs_within_REW_PORT},
    {"MIP_TBL"                              , 0x00010000, 0x00000400, 0x00000008, regs_within_REW_MIP_TBL},
    {"MAC_TBL"                              , 0x00017200, 0x00000080, 0x00000004, regs_within_REW_MAC_TBL},
    {"ISDX_TBL"                             , 0x00008000, 0x00001000, 0x00000004, regs_within_REW_ISDX_TBL},
    {"PTP_CTRL"                             , 0x00017180, 0x00000001, 0x0000000a, regs_within_REW_PTP_CTRL},
    {"ENCAP"                                , 0x00000000, 0x00000400, 0x00000020, regs_within_REW_ENCAP},
    {"ENCAP_IP4"                            , 0x00012000, 0x00000400, 0x00000008, regs_within_REW_ENCAP_IP4},
    {"VMID"                                 , 0x00017c00, 0x000001ff, 0x00000001, regs_within_REW_VMID},
    {"PTP_SEQ_NO"                           , 0x00017400, 0x00000001, 0x00000400, regs_within_REW_PTP_SEQ_NO},
    {"VOE_SRV_LM_CNT"                       , 0x00014000, 0x00002000, 0x00000001, regs_within_REW_VOE_SRV_LM_CNT},
    {"VOE_PORT_LM_CNT"                      , 0x00018000, 0x00000208, 0x00000004, regs_within_REW_VOE_PORT_LM_CNT},
#ifndef VTSS_RELEASE
    {"OAM_PDU_MOD_CONT"                     , 0x00017800, 0x00000046, 0x00000008, regs_within_REW_OAM_PDU_MOD_CONT},
#endif
    {"PDU_MOD_CFG"                          , 0x0001718a, 0x00000001, 0x00000048, regs_within_REW_PDU_MOD_CFG},
    {"RAM_CTRL"                             , 0x000171d2, 0x00000001, 0x00000001, regs_within_REW_RAM_CTRL},
#ifndef VTSS_RELEASE
    {"COREMEM"                              , 0x000171d3, 0x00000001, 0x00000004, regs_within_REW_COREMEM},
#endif
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_SD10G_CMU_TARGET_CMU_GRP_0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CMU_00"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD10G_CMU_TARGET_CMU_GRP_1[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CMU_05"                               , 0x00000000, 0x00000001, 0x00000001},
    {"CMU_06"                               , 0x00000001, 0x00000001, 0x00000001},
    {"CMU_07"                               , 0x00000002, 0x00000001, 0x00000001},
    {"CMU_08"                               , 0x00000003, 0x00000001, 0x00000001},
    {"CMU_09"                               , 0x00000004, 0x00000001, 0x00000001},
    {"CMU_0A"                               , 0x00000005, 0x00000001, 0x00000001},
    {"CMU_0B"                               , 0x00000006, 0x00000001, 0x00000001},
    {"CMU_0C"                               , 0x00000007, 0x00000001, 0x00000001},
    {"CMU_0D"                               , 0x00000008, 0x00000001, 0x00000001},
    {"CMU_0E"                               , 0x00000009, 0x00000001, 0x00000001},
    {"CMU_0F"                               , 0x0000000a, 0x00000001, 0x00000001},
    {"CMU_10"                               , 0x0000000b, 0x00000001, 0x00000001},
    {"CMU_11"                               , 0x0000000c, 0x00000001, 0x00000001},
    {"CMU_12"                               , 0x0000000d, 0x00000001, 0x00000001},
    {"CMU_13"                               , 0x0000000e, 0x00000001, 0x00000001},
    {"CMU_14"                               , 0x0000000f, 0x00000001, 0x00000001},
    {"CMU_15"                               , 0x00000010, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD10G_CMU_TARGET_CMU_GRP_2[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CMU_17"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD10G_CMU_TARGET_CMU_GRP_3[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CMU_1A"                               , 0x00000000, 0x00000001, 0x00000001},
    {"CMU_1B"                               , 0x00000001, 0x00000001, 0x00000001},
    {"CMU_1C"                               , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD10G_CMU_TARGET_CMU_GRP_4[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CMU_1F"                               , 0x00000000, 0x00000001, 0x00000001},
    {"CMU_20"                               , 0x00000001, 0x00000001, 0x00000001},
    {"CMU_21"                               , 0x00000002, 0x00000001, 0x00000001},
    {"CMU_22"                               , 0x00000003, 0x00000001, 0x00000001},
    {"CMU_23"                               , 0x00000004, 0x00000001, 0x00000001},
    {"CMU_24"                               , 0x00000005, 0x00000001, 0x00000001},
    {"CMU_25"                               , 0x00000006, 0x00000001, 0x00000001},
    {"CMU_26"                               , 0x00000007, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD10G_CMU_TARGET_CMU_GRP_5[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CMU_30"                               , 0x00000000, 0x00000001, 0x00000001},
    {"CMU_31"                               , 0x00000001, 0x00000001, 0x00000001},
    {"CMU_32"                               , 0x00000002, 0x00000001, 0x00000001},
    {"CMU_33"                               , 0x00000003, 0x00000001, 0x00000001},
    {"CMU_34"                               , 0x00000004, 0x00000001, 0x00000001},
    {"CMU_35"                               , 0x00000005, 0x00000001, 0x00000001},
    {"CMU_36"                               , 0x00000006, 0x00000001, 0x00000001},
    {"CMU_37"                               , 0x00000007, 0x00000001, 0x00000001},
    {"CMU_38"                               , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD10G_CMU_TARGET_CMU_GRP_6[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CMU_42"                               , 0x00000000, 0x00000001, 0x00000001},
    {"CMU_43"                               , 0x00000001, 0x00000001, 0x00000001},
    {"CMU_44"                               , 0x00000002, 0x00000001, 0x00000001},
    {"CMU_45"                               , 0x00000003, 0x00000001, 0x00000001},
    {"CMU_46"                               , 0x00000004, 0x00000001, 0x00000001},
    {"CMU_47"                               , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD10G_CMU_TARGET_CMU_GRP_7[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CMU_E0"                               , 0x00000000, 0x00000001, 0x00000001},
    {"CMU_E1"                               , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_SD10G_CMU_TARGET[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"CMU_GRP_0"                            , 0x00000000, 0x00000001, 0x00000005, regs_within_SD10G_CMU_TARGET_CMU_GRP_0},
    {"CMU_GRP_1"                            , 0x00000005, 0x00000001, 0x00000012, regs_within_SD10G_CMU_TARGET_CMU_GRP_1},
    {"CMU_GRP_2"                            , 0x00000017, 0x00000001, 0x00000003, regs_within_SD10G_CMU_TARGET_CMU_GRP_2},
    {"CMU_GRP_3"                            , 0x0000001a, 0x00000001, 0x00000005, regs_within_SD10G_CMU_TARGET_CMU_GRP_3},
    {"CMU_GRP_4"                            , 0x0000001f, 0x00000001, 0x00000011, regs_within_SD10G_CMU_TARGET_CMU_GRP_4},
    {"CMU_GRP_5"                            , 0x00000030, 0x00000001, 0x00000012, regs_within_SD10G_CMU_TARGET_CMU_GRP_5},
    {"CMU_GRP_6"                            , 0x00000042, 0x00000001, 0x0000009e, regs_within_SD10G_CMU_TARGET_CMU_GRP_6},
    {"CMU_GRP_7"                            , 0x000000e0, 0x00000001, 0x00000002, regs_within_SD10G_CMU_TARGET_CMU_GRP_7},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_SD_CMU_NONTERM_TARGET_SD_CMU_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_CMU_CFG"                           , 0x00000000, 0x00000001, 0x00000001},
    {"SD_CMU_STAT"                          , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_CMU_NONTERM_TARGET_SD_EXTCFG_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_EXTCFG_CFG"                        , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_CMU_NONTERM_TARGET_SD_LCPLL_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LCPLL_CFG"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_SD_CMU_NONTERM_TARGET[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SD_CMU_CFG"                           , 0x00000000, 0x00000001, 0x00000002, regs_within_SD_CMU_NONTERM_TARGET_SD_CMU_CFG},
    {"SD_EXTCFG_CFG"                        , 0x00000002, 0x00000001, 0x00000001, regs_within_SD_CMU_NONTERM_TARGET_SD_EXTCFG_CFG},
#ifndef VTSS_RELEASE
    {"SD_LCPLL_CFG"                         , 0x00000003, 0x00000001, 0x00000001, regs_within_SD_CMU_NONTERM_TARGET_SD_LCPLL_CFG},
#endif
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_SD_CMU_TERM_TARGET_SD_CMU_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_CMU_CFG"                           , 0x00000000, 0x00000001, 0x00000001},
    {"SD_CMU_STAT"                          , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_CMU_TERM_TARGET_SD_EXTCFG_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_EXTCFG_CFG"                        , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_CMU_TERM_TARGET_SD_LCPLL_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LCPLL_CFG"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_SD_CMU_TERM_TARGET[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SD_CMU_CFG"                           , 0x00000000, 0x00000001, 0x00000002, regs_within_SD_CMU_TERM_TARGET_SD_CMU_CFG},
    {"SD_EXTCFG_CFG"                        , 0x00000002, 0x00000001, 0x00000001, regs_within_SD_CMU_TERM_TARGET_SD_EXTCFG_CFG},
#ifndef VTSS_RELEASE
    {"SD_LCPLL_CFG"                         , 0x00000003, 0x00000001, 0x00000001, regs_within_SD_CMU_TERM_TARGET_SD_LCPLL_CFG},
#endif
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_SD10G_LANE_TARGET_LANE_GRP_0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LANE_00"                              , 0x00000000, 0x00000001, 0x00000001},
    {"LANE_01"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LANE_02"                              , 0x00000002, 0x00000001, 0x00000001},
    {"LANE_03"                              , 0x00000003, 0x00000001, 0x00000001},
    {"LANE_04"                              , 0x00000004, 0x00000001, 0x00000001},
    {"LANE_05"                              , 0x00000005, 0x00000001, 0x00000001},
    {"LANE_06"                              , 0x00000006, 0x00000001, 0x00000001},
    {"LANE_07"                              , 0x00000007, 0x00000001, 0x00000001},
    {"LANE_08"                              , 0x00000008, 0x00000001, 0x00000001},
    {"LANE_09"                              , 0x00000009, 0x00000001, 0x00000001},
    {"LANE_0A"                              , 0x0000000a, 0x00000001, 0x00000001},
    {"LANE_0B"                              , 0x0000000b, 0x00000001, 0x00000001},
    {"LANE_0C"                              , 0x0000000c, 0x00000001, 0x00000001},
    {"LANE_0D"                              , 0x0000000d, 0x00000001, 0x00000001},
    {"LANE_0E"                              , 0x0000000e, 0x00000001, 0x00000001},
    {"LANE_0F"                              , 0x0000000f, 0x00000001, 0x00000001},
    {"LANE_10"                              , 0x00000010, 0x00000001, 0x00000001},
    {"LANE_11"                              , 0x00000011, 0x00000001, 0x00000001},
    {"LANE_12"                              , 0x00000012, 0x00000001, 0x00000001},
    {"LANE_13"                              , 0x00000013, 0x00000001, 0x00000001},
    {"LANE_14"                              , 0x00000014, 0x00000001, 0x00000001},
    {"LANE_15"                              , 0x00000015, 0x00000001, 0x00000001},
    {"LANE_16"                              , 0x00000016, 0x00000001, 0x00000001},
    {"LANE_17"                              , 0x00000017, 0x00000001, 0x00000001},
    {"LANE_18"                              , 0x00000018, 0x00000001, 0x00000001},
    {"LANE_19"                              , 0x00000019, 0x00000001, 0x00000001},
    {"LANE_1A"                              , 0x0000001a, 0x00000001, 0x00000001},
    {"LANE_1B"                              , 0x0000001b, 0x00000001, 0x00000001},
    {"LANE_1C"                              , 0x0000001c, 0x00000001, 0x00000001},
    {"LANE_1D"                              , 0x0000001d, 0x00000001, 0x00000001},
    {"LANE_1E"                              , 0x0000001e, 0x00000001, 0x00000001},
    {"LANE_1F"                              , 0x0000001f, 0x00000001, 0x00000001},
    {"LANE_20"                              , 0x00000020, 0x00000001, 0x00000001},
    {"LANE_21"                              , 0x00000021, 0x00000001, 0x00000001},
    {"LANE_22"                              , 0x00000022, 0x00000001, 0x00000001},
    {"LANE_23"                              , 0x00000023, 0x00000001, 0x00000001},
    {"LANE_24"                              , 0x00000024, 0x00000001, 0x00000001},
    {"LANE_25"                              , 0x00000025, 0x00000001, 0x00000001},
    {"LANE_26"                              , 0x00000026, 0x00000001, 0x00000001},
    {"LANE_27"                              , 0x00000027, 0x00000001, 0x00000001},
    {"LANE_28"                              , 0x00000028, 0x00000001, 0x00000001},
    {"LANE_29"                              , 0x00000029, 0x00000001, 0x00000001},
    {"LANE_2A"                              , 0x0000002a, 0x00000001, 0x00000001},
    {"LANE_2B"                              , 0x0000002b, 0x00000001, 0x00000001},
    {"LANE_2C"                              , 0x0000002c, 0x00000001, 0x00000001},
    {"LANE_2D"                              , 0x0000002d, 0x00000001, 0x00000001},
    {"LANE_2E"                              , 0x0000002e, 0x00000001, 0x00000001},
    {"LANE_2F"                              , 0x0000002f, 0x00000001, 0x00000001},
    {"LANE_30"                              , 0x00000030, 0x00000001, 0x00000001},
    {"LANE_31"                              , 0x00000031, 0x00000001, 0x00000001},
    {"LANE_32"                              , 0x00000032, 0x00000001, 0x00000001},
    {"LANE_33"                              , 0x00000033, 0x00000001, 0x00000001},
    {"LANE_34"                              , 0x00000034, 0x00000001, 0x00000001},
    {"LANE_35"                              , 0x00000035, 0x00000001, 0x00000001},
    {"LANE_36"                              , 0x00000036, 0x00000001, 0x00000001},
    {"LANE_37"                              , 0x00000037, 0x00000001, 0x00000001},
    {"LANE_38"                              , 0x00000038, 0x00000001, 0x00000001},
    {"LANE_39"                              , 0x00000039, 0x00000001, 0x00000001},
    {"LANE_3A"                              , 0x0000003a, 0x00000001, 0x00000001},
    {"LANE_3B"                              , 0x0000003b, 0x00000001, 0x00000001},
    {"LANE_3C"                              , 0x0000003c, 0x00000001, 0x00000001},
    {"LANE_3D"                              , 0x0000003d, 0x00000001, 0x00000001},
    {"LANE_3E"                              , 0x0000003e, 0x00000001, 0x00000001},
    {"LANE_3F"                              , 0x0000003f, 0x00000001, 0x00000001},
    {"LANE_40"                              , 0x00000040, 0x00000001, 0x00000001},
    {"LANE_41"                              , 0x00000041, 0x00000001, 0x00000001},
    {"LANE_42"                              , 0x00000042, 0x00000001, 0x00000001},
    {"LANE_43"                              , 0x00000043, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD10G_LANE_TARGET_LANE_GRP_1[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LANE_48"                              , 0x00000000, 0x00000001, 0x00000001},
    {"LANE_49"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LANE_4A"                              , 0x00000002, 0x00000001, 0x00000001},
    {"LANE_4B"                              , 0x00000003, 0x00000001, 0x00000001},
    {"LANE_4C"                              , 0x00000004, 0x00000001, 0x00000001},
    {"LANE_4D"                              , 0x00000005, 0x00000001, 0x00000001},
    {"LANE_4E"                              , 0x00000006, 0x00000001, 0x00000001},
    {"LANE_4F"                              , 0x00000007, 0x00000001, 0x00000001},
    {"LANE_50"                              , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD10G_LANE_TARGET_LANE_GRP_2[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LANE_52"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD10G_LANE_TARGET_LANE_GRP_3[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LANE_58"                              , 0x00000000, 0x00000001, 0x00000001},
    {"LANE_59"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LANE_5A"                              , 0x00000002, 0x00000001, 0x00000001},
    {"LANE_5B"                              , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD10G_LANE_TARGET_LANE_GRP_4[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LANE_74"                              , 0x00000000, 0x00000001, 0x00000001},
    {"LANE_75"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LANE_76"                              , 0x00000002, 0x00000001, 0x00000001},
    {"LANE_77"                              , 0x00000003, 0x00000001, 0x00000001},
    {"LANE_78"                              , 0x00000004, 0x00000001, 0x00000001},
    {"LANE_79"                              , 0x00000005, 0x00000001, 0x00000001},
    {"LANE_7A"                              , 0x00000006, 0x00000001, 0x00000001},
    {"LANE_7B"                              , 0x00000007, 0x00000001, 0x00000001},
    {"LANE_7C"                              , 0x00000008, 0x00000001, 0x00000001},
    {"LANE_7D"                              , 0x00000009, 0x00000001, 0x00000001},
    {"LANE_7E"                              , 0x0000000a, 0x00000001, 0x00000001},
    {"LANE_7F"                              , 0x0000000b, 0x00000001, 0x00000001},
    {"LANE_80"                              , 0x0000000c, 0x00000001, 0x00000001},
    {"LANE_81"                              , 0x0000000d, 0x00000001, 0x00000001},
    {"LANE_82"                              , 0x0000000e, 0x00000001, 0x00000001},
    {"LANE_83"                              , 0x0000000f, 0x00000001, 0x00000001},
    {"LANE_84"                              , 0x00000010, 0x00000001, 0x00000001},
    {"LANE_85"                              , 0x00000011, 0x00000001, 0x00000001},
    {"LANE_86"                              , 0x00000012, 0x00000001, 0x00000001},
    {"LANE_87"                              , 0x00000013, 0x00000001, 0x00000001},
    {"LANE_88"                              , 0x00000014, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD10G_LANE_TARGET_LANE_GRP_5[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LANE_90"                              , 0x00000000, 0x00000001, 0x00000001},
    {"LANE_91"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LANE_92"                              , 0x00000002, 0x00000001, 0x00000001},
    {"LANE_93"                              , 0x00000003, 0x00000001, 0x00000001},
    {"LANE_94"                              , 0x00000004, 0x00000001, 0x00000001},
    {"LANE_95"                              , 0x00000005, 0x00000001, 0x00000001},
    {"LANE_96"                              , 0x00000006, 0x00000001, 0x00000001},
    {"LANE_97"                              , 0x00000007, 0x00000001, 0x00000001},
    {"LANE_98"                              , 0x00000008, 0x00000001, 0x00000001},
    {"LANE_99"                              , 0x00000009, 0x00000001, 0x00000001},
    {"LANE_9A"                              , 0x0000000a, 0x00000001, 0x00000001},
    {"LANE_9B"                              , 0x0000000b, 0x00000001, 0x00000001},
    {"LANE_9C"                              , 0x0000000c, 0x00000001, 0x00000001},
    {"LANE_9D"                              , 0x0000000d, 0x00000001, 0x00000001},
    {"LANE_9E"                              , 0x0000000e, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD10G_LANE_TARGET_LANE_GRP_6[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LANE_A0"                              , 0x00000000, 0x00000001, 0x00000001},
    {"LANE_A1"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LANE_A2"                              , 0x00000002, 0x00000001, 0x00000001},
    {"LANE_A3"                              , 0x00000003, 0x00000001, 0x00000001},
    {"LANE_A4"                              , 0x00000004, 0x00000001, 0x00000001},
    {"LANE_A5"                              , 0x00000005, 0x00000001, 0x00000001},
    {"LANE_A6"                              , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD10G_LANE_TARGET_LANE_GRP_7[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LANE_C0"                              , 0x00000000, 0x00000001, 0x00000001},
    {"LANE_C1"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LANE_C2"                              , 0x00000002, 0x00000001, 0x00000001},
    {"LANE_C3"                              , 0x00000003, 0x00000001, 0x00000001},
    {"LANE_C4"                              , 0x00000004, 0x00000001, 0x00000001},
    {"LANE_C5"                              , 0x00000005, 0x00000001, 0x00000001},
    {"LANE_C6"                              , 0x00000006, 0x00000001, 0x00000001},
    {"LANE_C7"                              , 0x00000007, 0x00000001, 0x00000001},
    {"LANE_C8"                              , 0x00000008, 0x00000001, 0x00000001},
    {"LANE_C9"                              , 0x00000009, 0x00000001, 0x00000001},
    {"LANE_CA"                              , 0x0000000a, 0x00000001, 0x00000001},
    {"LANE_CB"                              , 0x0000000b, 0x00000001, 0x00000001},
    {"LANE_CC"                              , 0x0000000c, 0x00000001, 0x00000001},
    {"LANE_CD"                              , 0x0000000d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD10G_LANE_TARGET_LANE_GRP_8[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LANE_D0"                              , 0x00000000, 0x00000001, 0x00000001},
    {"LANE_D1"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LANE_D2"                              , 0x00000002, 0x00000001, 0x00000001},
    {"LANE_D3"                              , 0x00000003, 0x00000001, 0x00000001},
    {"LANE_D4"                              , 0x00000004, 0x00000001, 0x00000001},
    {"LANE_D5"                              , 0x00000005, 0x00000001, 0x00000001},
    {"LANE_D6"                              , 0x00000006, 0x00000001, 0x00000001},
    {"LANE_D7"                              , 0x00000007, 0x00000001, 0x00000001},
    {"LANE_D8"                              , 0x00000008, 0x00000001, 0x00000001},
    {"LANE_D9"                              , 0x00000009, 0x00000001, 0x00000001},
    {"LANE_DA"                              , 0x0000000a, 0x00000001, 0x00000001},
    {"LANE_DB"                              , 0x0000000b, 0x00000001, 0x00000001},
    {"LANE_DC"                              , 0x0000000c, 0x00000001, 0x00000001},
    {"LANE_DD"                              , 0x0000000d, 0x00000001, 0x00000001},
    {"LANE_DE"                              , 0x0000000e, 0x00000001, 0x00000001},
    {"LANE_DF"                              , 0x0000000f, 0x00000001, 0x00000001},
    {"LANE_E0"                              , 0x00000010, 0x00000001, 0x00000001},
    {"LANE_E1"                              , 0x00000011, 0x00000001, 0x00000001},
    {"LANE_E2"                              , 0x00000012, 0x00000001, 0x00000001},
    {"LANE_E3"                              , 0x00000013, 0x00000001, 0x00000001},
    {"LANE_E4"                              , 0x00000014, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_SD10G_LANE_TARGET[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"LANE_GRP_0"                           , 0x00000000, 0x00000001, 0x00000048, regs_within_SD10G_LANE_TARGET_LANE_GRP_0},
    {"LANE_GRP_1"                           , 0x00000048, 0x00000001, 0x0000000a, regs_within_SD10G_LANE_TARGET_LANE_GRP_1},
    {"LANE_GRP_2"                           , 0x00000052, 0x00000001, 0x00000006, regs_within_SD10G_LANE_TARGET_LANE_GRP_2},
    {"LANE_GRP_3"                           , 0x00000058, 0x00000001, 0x0000001c, regs_within_SD10G_LANE_TARGET_LANE_GRP_3},
    {"LANE_GRP_4"                           , 0x00000074, 0x00000001, 0x0000001c, regs_within_SD10G_LANE_TARGET_LANE_GRP_4},
    {"LANE_GRP_5"                           , 0x00000090, 0x00000001, 0x00000010, regs_within_SD10G_LANE_TARGET_LANE_GRP_5},
    {"LANE_GRP_6"                           , 0x000000a0, 0x00000001, 0x00000020, regs_within_SD10G_LANE_TARGET_LANE_GRP_6},
    {"LANE_GRP_7"                           , 0x000000c0, 0x00000001, 0x00000010, regs_within_SD10G_LANE_TARGET_LANE_GRP_7},
    {"LANE_GRP_8"                           , 0x000000d0, 0x00000001, 0x00000015, regs_within_SD10G_LANE_TARGET_LANE_GRP_8},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_CLK_EN[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CLK_EN"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_TMR_HOLD[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TMR_HOLD"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_AN_CFG0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AN_CFG0"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_AN_STS0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AN_STS0"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LD_ADV[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LD_ADV0"                              , 0x00000000, 0x00000001, 0x00000001},
    {"LD_ADV1"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LD_ADV2"                              , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LP_BP0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LP_BP0"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LP_BP1[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LP_BP1"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LP_BP2[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LP_BP2"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LD_NP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LD_NP0"                               , 0x00000000, 0x00000001, 0x00000001},
    {"LD_NP1"                               , 0x00000001, 0x00000001, 0x00000001},
    {"LD_NP2"                               , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LP_NP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LP_NP0"                               , 0x00000000, 0x00000001, 0x00000001},
    {"LP_NP1"                               , 0x00000001, 0x00000001, 0x00000001},
    {"LP_NP2"                               , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_BP_ETH_STS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"BP_ETH_STS"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_AN_CFG1[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AN_CFG1"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_BL_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"BL_TMR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_AW_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AW_TMR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LFLONG_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LFLONG_TMR"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LFSHORT_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LFSHORT_TMR"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LP_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LP_TMR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_PD_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PD_TMR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_GEN0_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GEN0_TMR"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_GEN1_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GEN1_TMR"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_AN_HIST[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AN_HIST"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_AN_SM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AN_SM"                                , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_AN_STS1[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AN_STS1"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_FW_MSG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FW_MSG"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_FW_REQ[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FW_REQ"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_IRQ_VEC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IRQ_VEC"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_IRQ_MASK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IRQ_MASK"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_IP_KRANEG[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"CLK_EN"                               , 0x00001100, 0x00000001, 0x00000001, regs_within_IP_KRANEG_CLK_EN},
    {"TMR_HOLD"                             , 0x00001101, 0x00000001, 0x00000001, regs_within_IP_KRANEG_TMR_HOLD},
    {"AN_CFG0"                              , 0x00000000, 0x00000001, 0x00000001, regs_within_IP_KRANEG_AN_CFG0},
    {"AN_STS0"                              , 0x00000001, 0x00000001, 0x00000001, regs_within_IP_KRANEG_AN_STS0},
    {"LD_ADV"                               , 0x00000010, 0x00000001, 0x00000003, regs_within_IP_KRANEG_LD_ADV},
    {"LP_BP0"                               , 0x00000013, 0x00000001, 0x00000001, regs_within_IP_KRANEG_LP_BP0},
    {"LP_BP1"                               , 0x00000014, 0x00000001, 0x00000001, regs_within_IP_KRANEG_LP_BP1},
    {"LP_BP2"                               , 0x00000015, 0x00000001, 0x00000001, regs_within_IP_KRANEG_LP_BP2},
    {"LD_NP"                                , 0x00000016, 0x00000001, 0x00000003, regs_within_IP_KRANEG_LD_NP},
    {"LP_NP"                                , 0x00000019, 0x00000001, 0x00000004, regs_within_IP_KRANEG_LP_NP},
    {"BP_ETH_STS"                           , 0x00000030, 0x00000001, 0x00000001, regs_within_IP_KRANEG_BP_ETH_STS},
    {"AN_CFG1"                              , 0x00001000, 0x00000001, 0x00000001, regs_within_IP_KRANEG_AN_CFG1},
    {"BL_TMR"                               , 0x00001010, 0x00000001, 0x00000001, regs_within_IP_KRANEG_BL_TMR},
    {"AW_TMR"                               , 0x00001012, 0x00000001, 0x00000001, regs_within_IP_KRANEG_AW_TMR},
    {"LFLONG_TMR"                           , 0x00001014, 0x00000001, 0x00000001, regs_within_IP_KRANEG_LFLONG_TMR},
    {"LFSHORT_TMR"                          , 0x00001016, 0x00000001, 0x00000001, regs_within_IP_KRANEG_LFSHORT_TMR},
    {"LP_TMR"                               , 0x00001018, 0x00000001, 0x00000001, regs_within_IP_KRANEG_LP_TMR},
    {"PD_TMR"                               , 0x0000101c, 0x00000001, 0x00000001, regs_within_IP_KRANEG_PD_TMR},
    {"GEN0_TMR"                             , 0x00001028, 0x00000001, 0x00000001, regs_within_IP_KRANEG_GEN0_TMR},
    {"GEN1_TMR"                             , 0x0000102a, 0x00000001, 0x00000001, regs_within_IP_KRANEG_GEN1_TMR},
#ifndef VTSS_RELEASE
    {"AN_HIST"                              , 0x00001030, 0x00000001, 0x00000001, regs_within_IP_KRANEG_AN_HIST},
#endif
    {"AN_SM"                                , 0x00001031, 0x00000001, 0x00000001, regs_within_IP_KRANEG_AN_SM},
    {"AN_STS1"                              , 0x00001032, 0x00000001, 0x00000001, regs_within_IP_KRANEG_AN_STS1},
    {"FW_MSG"                               , 0x00001040, 0x00000001, 0x00000001, regs_within_IP_KRANEG_FW_MSG},
    {"FW_REQ"                               , 0x00001041, 0x00000001, 0x00000001, regs_within_IP_KRANEG_FW_REQ},
    {"IRQ_VEC"                              , 0x00001042, 0x00000001, 0x00000001, regs_within_IP_KRANEG_IRQ_VEC},
    {"IRQ_MASK"                             , 0x00001043, 0x00000001, 0x00000001, regs_within_IP_KRANEG_IRQ_MASK},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_SD_LANE_TARGET_SD_RESET[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_SER_RST"                           , 0x00000000, 0x00000001, 0x00000001},
    {"SD_DES_RST"                           , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_LANE_TARGET_SD_LANE_CFG_STAT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_LANE_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"SD_LANE_STAT"                         , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_LANE_TARGET_SD_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_CFG"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_LANE_TARGET_SD_CLK_GATE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_CLK_GATE"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_LANE_TARGET_SD_PWR_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"NORMAL_MODE"                          , 0x00000000, 0x00000001, 0x00000001},
    {"QUIET_MODE_6G"                        , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_LANE_TARGET_SD_ANEG_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_KR_ANEG_MODE"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_LANE_TARGET_SD_EXTCFG_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_EXTCFG_CFG"                        , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_LANE_TARGET_SD_FIFO_DELAY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_DELAY_CFG"                         , 0x00000000, 0x00000001, 0x00000001},
    {"SD_DELAY_VAR"                         , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_LANE_TARGET_SYNC_ETH_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SYNC_ETH_SD_CFG"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_LANE_TARGET_HW_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"KR_DATA_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_LANE_TARGET_CFG_STAT_FX100[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MISC"                                 , 0x00000000, 0x00000001, 0x00000001},
    {"STICKY_BITS"                          , 0x00000001, 0x00000001, 0x00000001},
    {"EDGE_CFG"                             , 0x00000002, 0x00000001, 0x00000001},
    {"LOCK_PERIOD"                          , 0x00000003, 0x00000001, 0x00000001},
    {"LOCK_PERIOD_PTR_ADJ_SUM_ABS_THRES"    , 0x00000004, 0x00000001, 0x00000001},
    {"LOCK_PERIOD_PTR_ADJ_CNT_THRES"        , 0x00000005, 0x00000001, 0x00000001},
    {"FILTER_CFG"                           , 0x00000006, 0x00000002, 0x00000001},
    {"M_CTRL"                               , 0x00000008, 0x00000001, 0x00000001},
    {"M_STAT_MISC"                          , 0x00000009, 0x00000001, 0x00000001},
    {"M_STAT_SD_ONE_CNT"                    , 0x0000000a, 0x00000001, 0x00000001},
    {"M_STAT_FX_ONE_CNT"                    , 0x0000000b, 0x00000001, 0x00000001},
    {"M_STAT_FILTER_MATCH_CNT"              , 0x0000000c, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_SD_LANE_TARGET[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SD_RESET"                             , 0x00000000, 0x00000001, 0x00000002, regs_within_SD_LANE_TARGET_SD_RESET},
    {"SD_LANE_CFG_STAT"                     , 0x00000002, 0x00000001, 0x00000002, regs_within_SD_LANE_TARGET_SD_LANE_CFG_STAT},
    {"SD_CFG"                               , 0x00000004, 0x00000001, 0x00000001, regs_within_SD_LANE_TARGET_SD_CFG},
    {"SD_CLK_GATE"                          , 0x00000005, 0x00000001, 0x00000001, regs_within_SD_LANE_TARGET_SD_CLK_GATE},
    {"SD_PWR_CFG"                           , 0x00000006, 0x00000001, 0x00000002, regs_within_SD_LANE_TARGET_SD_PWR_CFG},
#ifndef VTSS_RELEASE
    {"SD_ANEG_CFG"                          , 0x00000008, 0x00000001, 0x00000001, regs_within_SD_LANE_TARGET_SD_ANEG_CFG},
#endif
    {"SD_EXTCFG_CFG"                        , 0x00000009, 0x00000001, 0x00000001, regs_within_SD_LANE_TARGET_SD_EXTCFG_CFG},
    {"SD_FIFO_DELAY"                        , 0x0000000a, 0x00000001, 0x00000002, regs_within_SD_LANE_TARGET_SD_FIFO_DELAY},
    {"SYNC_ETH_CFG"                         , 0x0000000c, 0x00000001, 0x00000001, regs_within_SD_LANE_TARGET_SYNC_ETH_CFG},
#ifndef VTSS_RELEASE
    {"HW_CFG"                               , 0x0000000d, 0x00000001, 0x00000001, regs_within_SD_LANE_TARGET_HW_CFG},
#endif
    {"CFG_STAT_FX100"                       , 0x0000000e, 0x00000001, 0x0000000e, regs_within_SD_LANE_TARGET_CFG_STAT_FX100},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_SD25G_TARGET_CMU_GRP_0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CMU_00"                               , 0x00000000, 0x00000001, 0x00000001},
    {"CMU_01"                               , 0x00000001, 0x00000001, 0x00000001},
    {"CMU_02"                               , 0x00000002, 0x00000001, 0x00000001},
    {"CMU_03"                               , 0x00000003, 0x00000001, 0x00000001},
    {"CMU_04"                               , 0x00000004, 0x00000001, 0x00000001},
    {"CMU_05"                               , 0x00000005, 0x00000001, 0x00000001},
    {"CMU_06"                               , 0x00000006, 0x00000001, 0x00000001},
    {"CMU_07"                               , 0x00000007, 0x00000001, 0x00000001},
    {"CMU_08"                               , 0x00000008, 0x00000001, 0x00000001},
    {"CMU_09"                               , 0x00000009, 0x00000001, 0x00000001},
    {"CMU_0A"                               , 0x0000000a, 0x00000001, 0x00000001},
    {"CMU_0B"                               , 0x0000000b, 0x00000001, 0x00000001},
    {"CMU_0C"                               , 0x0000000c, 0x00000001, 0x00000001},
    {"CMU_0D"                               , 0x0000000d, 0x00000001, 0x00000001},
    {"CMU_0E"                               , 0x0000000e, 0x00000001, 0x00000001},
    {"CMU_0F"                               , 0x0000000f, 0x00000001, 0x00000001},
    {"CMU_10"                               , 0x00000010, 0x00000001, 0x00000001},
    {"CMU_11"                               , 0x00000011, 0x00000001, 0x00000001},
    {"CMU_12"                               , 0x00000012, 0x00000001, 0x00000001},
    {"CMU_13"                               , 0x00000013, 0x00000001, 0x00000001},
    {"CMU_14"                               , 0x00000014, 0x00000001, 0x00000001},
    {"CMU_15"                               , 0x00000015, 0x00000001, 0x00000001},
    {"CMU_16"                               , 0x00000016, 0x00000001, 0x00000001},
    {"CMU_17"                               , 0x00000017, 0x00000001, 0x00000001},
    {"CMU_18"                               , 0x00000018, 0x00000001, 0x00000001},
    {"CMU_19"                               , 0x00000019, 0x00000001, 0x00000001},
    {"CMU_1A"                               , 0x0000001a, 0x00000001, 0x00000001},
    {"CMU_1B"                               , 0x0000001b, 0x00000001, 0x00000001},
    {"CMU_1C"                               , 0x0000001c, 0x00000001, 0x00000001},
    {"CMU_1D"                               , 0x0000001d, 0x00000001, 0x00000001},
    {"CMU_1E"                               , 0x0000001e, 0x00000001, 0x00000001},
    {"CMU_1F"                               , 0x0000001f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD25G_TARGET_CMU_GRP_1[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CMU_21"                               , 0x00000000, 0x00000001, 0x00000001},
    {"CMU_22"                               , 0x00000001, 0x00000001, 0x00000001},
    {"CMU_23"                               , 0x00000002, 0x00000001, 0x00000001},
    {"CMU_24"                               , 0x00000003, 0x00000001, 0x00000001},
    {"CMU_25"                               , 0x00000004, 0x00000001, 0x00000001},
    {"CMU_26"                               , 0x00000005, 0x00000001, 0x00000001},
    {"CMU_27"                               , 0x00000006, 0x00000001, 0x00000001},
    {"CMU_28"                               , 0x00000007, 0x00000001, 0x00000001},
    {"CMU_29"                               , 0x00000008, 0x00000001, 0x00000001},
    {"CMU_2A"                               , 0x00000009, 0x00000001, 0x00000001},
    {"CMU_2B"                               , 0x0000000a, 0x00000001, 0x00000001},
    {"CMU_2C"                               , 0x0000000b, 0x00000001, 0x00000001},
    {"CMU_2D"                               , 0x0000000c, 0x00000001, 0x00000001},
    {"CMU_2E"                               , 0x0000000d, 0x00000001, 0x00000001},
    {"CMU_2F"                               , 0x0000000e, 0x00000001, 0x00000001},
    {"CMU_30"                               , 0x0000000f, 0x00000001, 0x00000001},
    {"CMU_31"                               , 0x00000010, 0x00000001, 0x00000001},
    {"CMU_32"                               , 0x00000011, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD25G_TARGET_CMU_GRP_2[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CMU_40"                               , 0x00000000, 0x00000001, 0x00000001},
    {"CMU_41"                               , 0x00000001, 0x00000001, 0x00000001},
    {"CMU_42"                               , 0x00000002, 0x00000001, 0x00000001},
    {"CMU_43"                               , 0x00000003, 0x00000001, 0x00000001},
    {"CMU_44"                               , 0x00000004, 0x00000001, 0x00000001},
    {"CMU_45"                               , 0x00000005, 0x00000001, 0x00000001},
    {"CMU_46"                               , 0x00000006, 0x00000001, 0x00000001},
    {"CMU_47"                               , 0x00000007, 0x00000001, 0x00000001},
    {"CMU_48"                               , 0x00000008, 0x00000001, 0x00000001},
    {"CMU_49"                               , 0x00000009, 0x00000001, 0x00000001},
    {"CMU_4A"                               , 0x0000000a, 0x00000001, 0x00000001},
    {"CMU_4B"                               , 0x0000000b, 0x00000001, 0x00000001},
    {"CMU_4C"                               , 0x0000000c, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD25G_TARGET_CMU_GRP_3[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CMU_C0"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD25G_TARGET_CMU_GRP_4[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CMU_FF"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD25G_TARGET_LANE_GRP_0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LANE_00"                              , 0x00000000, 0x00000001, 0x00000001},
    {"LANE_01"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LANE_02"                              , 0x00000002, 0x00000001, 0x00000001},
    {"LANE_03"                              , 0x00000003, 0x00000001, 0x00000001},
    {"LANE_04"                              , 0x00000004, 0x00000001, 0x00000001},
    {"LANE_05"                              , 0x00000005, 0x00000001, 0x00000001},
    {"LANE_06"                              , 0x00000006, 0x00000001, 0x00000001},
    {"LANE_07"                              , 0x00000007, 0x00000001, 0x00000001},
    {"LANE_08"                              , 0x00000008, 0x00000001, 0x00000001},
    {"LANE_09"                              , 0x00000009, 0x00000001, 0x00000001},
    {"LANE_0A"                              , 0x0000000a, 0x00000001, 0x00000001},
    {"LANE_0B"                              , 0x0000000b, 0x00000001, 0x00000001},
    {"LANE_0C"                              , 0x0000000c, 0x00000001, 0x00000001},
    {"LANE_0D"                              , 0x0000000d, 0x00000001, 0x00000001},
    {"LANE_0E"                              , 0x0000000e, 0x00000001, 0x00000001},
    {"LANE_0F"                              , 0x0000000f, 0x00000001, 0x00000001},
    {"LANE_10"                              , 0x00000010, 0x00000001, 0x00000001},
    {"LANE_11"                              , 0x00000011, 0x00000001, 0x00000001},
    {"LANE_12"                              , 0x00000012, 0x00000001, 0x00000001},
    {"LANE_13"                              , 0x00000013, 0x00000001, 0x00000001},
    {"LANE_14"                              , 0x00000014, 0x00000001, 0x00000001},
    {"LANE_15"                              , 0x00000015, 0x00000001, 0x00000001},
    {"LANE_16"                              , 0x00000016, 0x00000001, 0x00000001},
    {"LANE_17"                              , 0x00000017, 0x00000001, 0x00000001},
    {"LANE_18"                              , 0x00000018, 0x00000001, 0x00000001},
    {"LANE_19"                              , 0x00000019, 0x00000001, 0x00000001},
    {"LANE_1A"                              , 0x0000001a, 0x00000001, 0x00000001},
    {"LANE_1B"                              , 0x0000001b, 0x00000001, 0x00000001},
    {"LANE_1C"                              , 0x0000001c, 0x00000001, 0x00000001},
    {"LANE_1D"                              , 0x0000001d, 0x00000001, 0x00000001},
    {"LANE_1E"                              , 0x0000001e, 0x00000001, 0x00000001},
    {"LANE_1F"                              , 0x0000001f, 0x00000001, 0x00000001},
    {"LANE_20"                              , 0x00000020, 0x00000001, 0x00000001},
    {"LANE_21"                              , 0x00000021, 0x00000001, 0x00000001},
    {"LANE_22"                              , 0x00000022, 0x00000001, 0x00000001},
    {"LANE_23"                              , 0x00000023, 0x00000001, 0x00000001},
    {"LANE_24"                              , 0x00000024, 0x00000001, 0x00000001},
    {"LANE_25"                              , 0x00000025, 0x00000001, 0x00000001},
    {"LANE_26"                              , 0x00000026, 0x00000001, 0x00000001},
    {"LANE_27"                              , 0x00000027, 0x00000001, 0x00000001},
    {"LANE_28"                              , 0x00000028, 0x00000001, 0x00000001},
    {"LANE_29"                              , 0x00000029, 0x00000001, 0x00000001},
    {"LANE_2A"                              , 0x0000002a, 0x00000001, 0x00000001},
    {"LANE_2B"                              , 0x0000002b, 0x00000001, 0x00000001},
    {"LANE_2C"                              , 0x0000002c, 0x00000001, 0x00000001},
    {"LANE_2D"                              , 0x0000002d, 0x00000001, 0x00000001},
    {"LANE_2E"                              , 0x0000002e, 0x00000001, 0x00000001},
    {"LANE_2F"                              , 0x0000002f, 0x00000001, 0x00000001},
    {"LANE_30"                              , 0x00000030, 0x00000001, 0x00000001},
    {"LANE_31"                              , 0x00000031, 0x00000001, 0x00000001},
    {"LANE_32"                              , 0x00000032, 0x00000001, 0x00000001},
    {"LANE_33"                              , 0x00000033, 0x00000001, 0x00000001},
    {"LANE_34"                              , 0x00000034, 0x00000001, 0x00000001},
    {"LANE_35"                              , 0x00000035, 0x00000001, 0x00000001},
    {"LANE_36"                              , 0x00000036, 0x00000001, 0x00000001},
    {"LANE_37"                              , 0x00000037, 0x00000001, 0x00000001},
    {"LANE_38"                              , 0x00000038, 0x00000001, 0x00000001},
    {"LANE_39"                              , 0x00000039, 0x00000001, 0x00000001},
    {"LANE_3A"                              , 0x0000003a, 0x00000001, 0x00000001},
    {"LANE_3B"                              , 0x0000003b, 0x00000001, 0x00000001},
    {"LANE_3C"                              , 0x0000003c, 0x00000001, 0x00000001},
    {"LANE_3D"                              , 0x0000003d, 0x00000001, 0x00000001},
    {"LANE_3E"                              , 0x0000003e, 0x00000001, 0x00000001},
    {"LANE_3F"                              , 0x0000003f, 0x00000001, 0x00000001},
    {"LANE_40"                              , 0x00000040, 0x00000001, 0x00000001},
    {"LANE_41"                              , 0x00000041, 0x00000001, 0x00000001},
    {"LANE_42"                              , 0x00000042, 0x00000001, 0x00000001},
    {"LANE_43"                              , 0x00000043, 0x00000001, 0x00000001},
    {"LANE_44"                              , 0x00000044, 0x00000001, 0x00000001},
    {"LANE_45"                              , 0x00000045, 0x00000001, 0x00000001},
    {"LANE_46"                              , 0x00000046, 0x00000001, 0x00000001},
    {"LANE_47"                              , 0x00000047, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD25G_TARGET_LANE_GRP_1[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LANE_C0"                              , 0x00000000, 0x00000001, 0x00000001},
    {"LANE_C1"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LANE_C2"                              , 0x00000002, 0x00000001, 0x00000001},
    {"LANE_C3"                              , 0x00000003, 0x00000001, 0x00000001},
    {"LANE_C4"                              , 0x00000004, 0x00000001, 0x00000001},
    {"LANE_C5"                              , 0x00000005, 0x00000001, 0x00000001},
    {"LANE_C6"                              , 0x00000006, 0x00000001, 0x00000001},
    {"LANE_C7"                              , 0x00000007, 0x00000001, 0x00000001},
    {"LANE_C8"                              , 0x00000008, 0x00000001, 0x00000001},
    {"LANE_C9"                              , 0x00000009, 0x00000001, 0x00000001},
    {"LANE_CA"                              , 0x0000000a, 0x00000001, 0x00000001},
    {"LANE_CB"                              , 0x0000000b, 0x00000001, 0x00000001},
    {"LANE_CC"                              , 0x0000000c, 0x00000001, 0x00000001},
    {"LANE_CD"                              , 0x0000000d, 0x00000001, 0x00000001},
    {"LANE_CE"                              , 0x0000000e, 0x00000001, 0x00000001},
    {"LANE_CF"                              , 0x0000000f, 0x00000001, 0x00000001},
    {"LANE_D0"                              , 0x00000010, 0x00000001, 0x00000001},
    {"LANE_D1"                              , 0x00000011, 0x00000001, 0x00000001},
    {"LANE_D2"                              , 0x00000012, 0x00000001, 0x00000001},
    {"LANE_D3"                              , 0x00000013, 0x00000001, 0x00000001},
    {"LANE_D4"                              , 0x00000014, 0x00000001, 0x00000001},
    {"LANE_D5"                              , 0x00000015, 0x00000001, 0x00000001},
    {"LANE_D6"                              , 0x00000016, 0x00000001, 0x00000001},
    {"LANE_D7"                              , 0x00000017, 0x00000001, 0x00000001},
    {"LANE_D8"                              , 0x00000018, 0x00000001, 0x00000001},
    {"LANE_D9"                              , 0x00000019, 0x00000001, 0x00000001},
    {"LANE_DA"                              , 0x0000001a, 0x00000001, 0x00000001},
    {"LANE_DB"                              , 0x0000001b, 0x00000001, 0x00000001},
    {"LANE_DC"                              , 0x0000001c, 0x00000001, 0x00000001},
    {"LANE_DD"                              , 0x0000001d, 0x00000001, 0x00000001},
    {"LANE_DE"                              , 0x0000001e, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD25G_TARGET_LANE_GRP_2[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LANE_E0"                              , 0x00000000, 0x00000001, 0x00000001},
    {"LANE_E1"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LANE_E2"                              , 0x00000002, 0x00000001, 0x00000001},
    {"LANE_E3"                              , 0x00000003, 0x00000001, 0x00000001},
    {"LANE_E4"                              , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_SD25G_TARGET[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"CMU_GRP_0"                            , 0x00000000, 0x00000001, 0x00000021, regs_within_SD25G_TARGET_CMU_GRP_0},
    {"CMU_GRP_1"                            , 0x00000021, 0x00000001, 0x0000001f, regs_within_SD25G_TARGET_CMU_GRP_1},
    {"CMU_GRP_2"                            , 0x00000040, 0x00000001, 0x00000080, regs_within_SD25G_TARGET_CMU_GRP_2},
    {"CMU_GRP_3"                            , 0x000000c0, 0x00000001, 0x0000003f, regs_within_SD25G_TARGET_CMU_GRP_3},
    {"CMU_GRP_4"                            , 0x000000ff, 0x00000001, 0x00000001, regs_within_SD25G_TARGET_CMU_GRP_4},
    {"LANE_GRP_0"                           , 0x00000100, 0x00000001, 0x000000c0, regs_within_SD25G_TARGET_LANE_GRP_0},
    {"LANE_GRP_1"                           , 0x000001c0, 0x00000001, 0x00000020, regs_within_SD25G_TARGET_LANE_GRP_1},
    {"LANE_GRP_2"                           , 0x000001e0, 0x00000001, 0x00000005, regs_within_SD25G_TARGET_LANE_GRP_2},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_SD25G_CFG_TARGET_SD_RESET[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_SER_RST"                           , 0x00000000, 0x00000001, 0x00000001},
    {"SD_DES_RST"                           , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD25G_CFG_TARGET_SD_LANE_CFG_STAT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_LANE_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"SD_LANE_CFG2"                         , 0x00000001, 0x00000001, 0x00000001},
    {"SD_LANE_STAT"                         , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD25G_CFG_TARGET_SD_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_CFG"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD25G_CFG_TARGET_SD_CLK_GATE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_CLK_GATE"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD25G_CFG_TARGET_SD_PWR_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"NORMAL_MODE"                          , 0x00000000, 0x00000001, 0x00000001},
    {"QUIET_MODE_6G"                        , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD25G_CFG_TARGET_SD_ANEG_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_KR_ANEG_MODE"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD25G_CFG_TARGET_SD_EXTCFG_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_EXTCFG_CFG"                        , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD25G_CFG_TARGET_SD_FIFO_DELAY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_DELAY_CFG"                         , 0x00000000, 0x00000001, 0x00000001},
    {"SD_DELAY_VAR"                         , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD25G_CFG_TARGET_SYNC_ETH_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SYNC_ETH_SD_CFG"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD25G_CFG_TARGET_HW_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"KR_DATA_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_SD25G_CFG_TARGET[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SD_RESET"                             , 0x00000000, 0x00000001, 0x00000002, regs_within_SD25G_CFG_TARGET_SD_RESET},
    {"SD_LANE_CFG_STAT"                     , 0x00000002, 0x00000001, 0x00000003, regs_within_SD25G_CFG_TARGET_SD_LANE_CFG_STAT},
    {"SD_CFG"                               , 0x00000005, 0x00000001, 0x00000001, regs_within_SD25G_CFG_TARGET_SD_CFG},
    {"SD_CLK_GATE"                          , 0x00000006, 0x00000001, 0x00000001, regs_within_SD25G_CFG_TARGET_SD_CLK_GATE},
    {"SD_PWR_CFG"                           , 0x00000007, 0x00000001, 0x00000002, regs_within_SD25G_CFG_TARGET_SD_PWR_CFG},
#ifndef VTSS_RELEASE
    {"SD_ANEG_CFG"                          , 0x00000009, 0x00000001, 0x00000001, regs_within_SD25G_CFG_TARGET_SD_ANEG_CFG},
#endif
    {"SD_EXTCFG_CFG"                        , 0x0000000a, 0x00000001, 0x00000001, regs_within_SD25G_CFG_TARGET_SD_EXTCFG_CFG},
    {"SD_FIFO_DELAY"                        , 0x0000000b, 0x00000001, 0x00000002, regs_within_SD25G_CFG_TARGET_SD_FIFO_DELAY},
    {"SYNC_ETH_CFG"                         , 0x0000000d, 0x00000001, 0x00000001, regs_within_SD25G_CFG_TARGET_SYNC_ETH_CFG},
#ifndef VTSS_RELEASE
    {"HW_CFG"                               , 0x0000000e, 0x00000001, 0x00000001, regs_within_SD25G_CFG_TARGET_HW_CFG},
#endif
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_SDPCIE_PMA_PMA_CMU_GRP_0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PMA_CMU_00"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SDPCIE_PMA_PMA_CMU_GRP_1[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PMA_CMU_05"                           , 0x00000000, 0x00000001, 0x00000001},
    {"PMA_CMU_06"                           , 0x00000001, 0x00000001, 0x00000001},
    {"PMA_CMU_07"                           , 0x00000002, 0x00000001, 0x00000001},
    {"PMA_CMU_08"                           , 0x00000003, 0x00000001, 0x00000001},
    {"PMA_CMU_09"                           , 0x00000004, 0x00000001, 0x00000001},
    {"PMA_CMU_0A"                           , 0x00000005, 0x00000001, 0x00000001},
    {"PMA_CMU_0B"                           , 0x00000006, 0x00000001, 0x00000001},
    {"PMA_CMU_0C"                           , 0x00000007, 0x00000001, 0x00000001},
    {"PMA_CMU_0D"                           , 0x00000008, 0x00000001, 0x00000001},
    {"PMA_CMU_0E"                           , 0x00000009, 0x00000001, 0x00000001},
    {"PMA_CMU_0F"                           , 0x0000000a, 0x00000001, 0x00000001},
    {"PMA_CMU_10"                           , 0x0000000b, 0x00000001, 0x00000001},
    {"PMA_CMU_11"                           , 0x0000000c, 0x00000001, 0x00000001},
    {"PMA_CMU_12"                           , 0x0000000d, 0x00000001, 0x00000001},
    {"PMA_CMU_13"                           , 0x0000000e, 0x00000001, 0x00000001},
    {"PMA_CMU_14"                           , 0x0000000f, 0x00000001, 0x00000001},
    {"PMA_CMU_15"                           , 0x00000010, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SDPCIE_PMA_PMA_CMU_GRP_2[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PMA_CMU_17"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SDPCIE_PMA_PMA_CMU_GRP_3[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PMA_CMU_1A"                           , 0x00000000, 0x00000001, 0x00000001},
    {"PMA_CMU_1B"                           , 0x00000001, 0x00000001, 0x00000001},
    {"PMA_CMU_1C"                           , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SDPCIE_PMA_PMA_CMU_GRP_4[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PMA_CMU_1F"                           , 0x00000000, 0x00000001, 0x00000001},
    {"PMA_CMU_20"                           , 0x00000001, 0x00000001, 0x00000001},
    {"PMA_CMU_21"                           , 0x00000002, 0x00000001, 0x00000001},
    {"PMA_CMU_22"                           , 0x00000003, 0x00000001, 0x00000001},
    {"PMA_CMU_23"                           , 0x00000004, 0x00000001, 0x00000001},
    {"PMA_CMU_24"                           , 0x00000005, 0x00000001, 0x00000001},
    {"PMA_CMU_25"                           , 0x00000006, 0x00000001, 0x00000001},
    {"PMA_CMU_26"                           , 0x00000007, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SDPCIE_PMA_PMA_CMU_GRP_5[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PMA_CMU_30"                           , 0x00000000, 0x00000001, 0x00000001},
    {"PMA_CMU_31"                           , 0x00000001, 0x00000001, 0x00000001},
    {"PMA_CMU_32"                           , 0x00000002, 0x00000001, 0x00000001},
    {"PMA_CMU_33"                           , 0x00000003, 0x00000001, 0x00000001},
    {"PMA_CMU_34"                           , 0x00000004, 0x00000001, 0x00000001},
    {"PMA_CMU_35"                           , 0x00000005, 0x00000001, 0x00000001},
    {"PMA_CMU_36"                           , 0x00000006, 0x00000001, 0x00000001},
    {"PMA_CMU_37"                           , 0x00000007, 0x00000001, 0x00000001},
    {"PMA_CMU_38"                           , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SDPCIE_PMA_PMA_CMU_GRP_6[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PMA_CMU_40"                           , 0x00000000, 0x00000001, 0x00000001},
    {"PMA_CMU_41"                           , 0x00000001, 0x00000001, 0x00000001},
    {"PMA_CMU_42"                           , 0x00000002, 0x00000001, 0x00000001},
    {"PMA_CMU_43"                           , 0x00000003, 0x00000001, 0x00000001},
    {"PMA_CMU_44"                           , 0x00000004, 0x00000001, 0x00000001},
    {"PMA_CMU_45"                           , 0x00000005, 0x00000001, 0x00000001},
    {"PMA_CMU_46"                           , 0x00000006, 0x00000001, 0x00000001},
    {"PMA_CMU_47"                           , 0x00000007, 0x00000001, 0x00000001},
    {"PMA_CMU_48"                           , 0x00000008, 0x00000001, 0x00000001},
    {"PMA_CMU_49"                           , 0x00000009, 0x00000001, 0x00000001},
    {"PMA_CMU_4A"                           , 0x0000000a, 0x00000001, 0x00000001},
    {"PMA_CMU_4B"                           , 0x0000000b, 0x00000001, 0x00000001},
    {"PMA_CMU_4C"                           , 0x0000000c, 0x00000001, 0x00000001},
    {"PMA_CMU_4D"                           , 0x0000000d, 0x00000001, 0x00000001},
    {"PMA_CMU_4E"                           , 0x0000000e, 0x00000001, 0x00000001},
    {"PMA_CMU_4F"                           , 0x0000000f, 0x00000001, 0x00000001},
    {"PMA_CMU_50"                           , 0x00000010, 0x00000001, 0x00000001},
    {"PMA_CMU_51"                           , 0x00000011, 0x00000001, 0x00000001},
    {"PMA_CMU_52"                           , 0x00000012, 0x00000001, 0x00000001},
    {"PMA_CMU_53"                           , 0x00000013, 0x00000001, 0x00000001},
    {"PMA_CMU_54"                           , 0x00000014, 0x00000001, 0x00000001},
    {"PMA_CMU_55"                           , 0x00000015, 0x00000001, 0x00000001},
    {"PMA_CMU_56"                           , 0x00000016, 0x00000001, 0x00000001},
    {"PMA_CMU_57"                           , 0x00000017, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SDPCIE_PMA_PMA_CMU_GRP_7[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PMA_CMU_E0"                           , 0x00000000, 0x00000001, 0x00000001},
    {"PMA_CMU_E1"                           , 0x00000001, 0x00000001, 0x00000001},
    {"PMA_CMU_E2"                           , 0x00000002, 0x00000001, 0x00000001},
    {"PMA_CMU_E3"                           , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SDPCIE_PMA_PMA_CMU_GRP_8[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PMA_CMU_FF"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SDPCIE_PMA_PMA_LANE_GRP_0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PMA_LANE_00"                          , 0x00000000, 0x00000001, 0x00000001},
    {"PMA_LANE_01"                          , 0x00000001, 0x00000001, 0x00000001},
    {"PMA_LANE_02"                          , 0x00000002, 0x00000001, 0x00000001},
    {"PMA_LANE_03"                          , 0x00000003, 0x00000001, 0x00000001},
    {"PMA_LANE_04"                          , 0x00000004, 0x00000001, 0x00000001},
    {"PMA_LANE_05"                          , 0x00000005, 0x00000001, 0x00000001},
    {"PMA_LANE_06"                          , 0x00000006, 0x00000001, 0x00000001},
    {"PMA_LANE_07"                          , 0x00000007, 0x00000001, 0x00000001},
    {"PMA_LANE_08"                          , 0x00000008, 0x00000001, 0x00000001},
    {"PMA_LANE_09"                          , 0x00000009, 0x00000001, 0x00000001},
    {"PMA_LANE_0A"                          , 0x0000000a, 0x00000001, 0x00000001},
    {"PMA_LANE_0B"                          , 0x0000000b, 0x00000001, 0x00000001},
    {"PMA_LANE_0C"                          , 0x0000000c, 0x00000001, 0x00000001},
    {"PMA_LANE_0D"                          , 0x0000000d, 0x00000001, 0x00000001},
    {"PMA_LANE_0E"                          , 0x0000000e, 0x00000001, 0x00000001},
    {"PMA_LANE_0F"                          , 0x0000000f, 0x00000001, 0x00000001},
    {"PMA_LANE_10"                          , 0x00000010, 0x00000001, 0x00000001},
    {"PMA_LANE_11"                          , 0x00000011, 0x00000001, 0x00000001},
    {"PMA_LANE_12"                          , 0x00000012, 0x00000001, 0x00000001},
    {"PMA_LANE_13"                          , 0x00000013, 0x00000001, 0x00000001},
    {"PMA_LANE_14"                          , 0x00000014, 0x00000001, 0x00000001},
    {"PMA_LANE_15"                          , 0x00000015, 0x00000001, 0x00000001},
    {"PMA_LANE_16"                          , 0x00000016, 0x00000001, 0x00000001},
    {"PMA_LANE_17"                          , 0x00000017, 0x00000001, 0x00000001},
    {"PMA_LANE_18"                          , 0x00000018, 0x00000001, 0x00000001},
    {"PMA_LANE_19"                          , 0x00000019, 0x00000001, 0x00000001},
    {"PMA_LANE_1A"                          , 0x0000001a, 0x00000001, 0x00000001},
    {"PMA_LANE_1B"                          , 0x0000001b, 0x00000001, 0x00000001},
    {"PMA_LANE_1C"                          , 0x0000001c, 0x00000001, 0x00000001},
    {"PMA_LANE_1D"                          , 0x0000001d, 0x00000001, 0x00000001},
    {"PMA_LANE_1E"                          , 0x0000001e, 0x00000001, 0x00000001},
    {"PMA_LANE_1F"                          , 0x0000001f, 0x00000001, 0x00000001},
    {"PMA_LANE_20"                          , 0x00000020, 0x00000001, 0x00000001},
    {"PMA_LANE_21"                          , 0x00000021, 0x00000001, 0x00000001},
    {"PMA_LANE_22"                          , 0x00000022, 0x00000001, 0x00000001},
    {"PMA_LANE_23"                          , 0x00000023, 0x00000001, 0x00000001},
    {"PMA_LANE_24"                          , 0x00000024, 0x00000001, 0x00000001},
    {"PMA_LANE_25"                          , 0x00000025, 0x00000001, 0x00000001},
    {"PMA_LANE_26"                          , 0x00000026, 0x00000001, 0x00000001},
    {"PMA_LANE_27"                          , 0x00000027, 0x00000001, 0x00000001},
    {"PMA_LANE_28"                          , 0x00000028, 0x00000001, 0x00000001},
    {"PMA_LANE_29"                          , 0x00000029, 0x00000001, 0x00000001},
    {"PMA_LANE_2A"                          , 0x0000002a, 0x00000001, 0x00000001},
    {"PMA_LANE_2B"                          , 0x0000002b, 0x00000001, 0x00000001},
    {"PMA_LANE_2C"                          , 0x0000002c, 0x00000001, 0x00000001},
    {"PMA_LANE_2D"                          , 0x0000002d, 0x00000001, 0x00000001},
    {"PMA_LANE_2E"                          , 0x0000002e, 0x00000001, 0x00000001},
    {"PMA_LANE_2F"                          , 0x0000002f, 0x00000001, 0x00000001},
    {"PMA_LANE_30"                          , 0x00000030, 0x00000001, 0x00000001},
    {"PMA_LANE_31"                          , 0x00000031, 0x00000001, 0x00000001},
    {"PMA_LANE_32"                          , 0x00000032, 0x00000001, 0x00000001},
    {"PMA_LANE_33"                          , 0x00000033, 0x00000001, 0x00000001},
    {"PMA_LANE_34"                          , 0x00000034, 0x00000001, 0x00000001},
    {"PMA_LANE_35"                          , 0x00000035, 0x00000001, 0x00000001},
    {"PMA_LANE_36"                          , 0x00000036, 0x00000001, 0x00000001},
    {"PMA_LANE_37"                          , 0x00000037, 0x00000001, 0x00000001},
    {"PMA_LANE_38"                          , 0x00000038, 0x00000001, 0x00000001},
    {"PMA_LANE_39"                          , 0x00000039, 0x00000001, 0x00000001},
    {"PMA_LANE_3A"                          , 0x0000003a, 0x00000001, 0x00000001},
    {"PMA_LANE_3B"                          , 0x0000003b, 0x00000001, 0x00000001},
    {"PMA_LANE_3C"                          , 0x0000003c, 0x00000001, 0x00000001},
    {"PMA_LANE_3D"                          , 0x0000003d, 0x00000001, 0x00000001},
    {"PMA_LANE_3E"                          , 0x0000003e, 0x00000001, 0x00000001},
    {"PMA_LANE_3F"                          , 0x0000003f, 0x00000001, 0x00000001},
    {"PMA_LANE_40"                          , 0x00000040, 0x00000001, 0x00000001},
    {"PMA_LANE_41"                          , 0x00000041, 0x00000001, 0x00000001},
    {"PMA_LANE_42"                          , 0x00000042, 0x00000001, 0x00000001},
    {"PMA_LANE_43"                          , 0x00000043, 0x00000001, 0x00000001},
    {"PMA_LANE_44"                          , 0x00000044, 0x00000001, 0x00000001},
    {"PMA_LANE_45"                          , 0x00000045, 0x00000001, 0x00000001},
    {"PMA_LANE_46"                          , 0x00000046, 0x00000001, 0x00000001},
    {"PMA_LANE_47"                          , 0x00000047, 0x00000001, 0x00000001},
    {"PMA_LANE_48"                          , 0x00000048, 0x00000001, 0x00000001},
    {"PMA_LANE_49"                          , 0x00000049, 0x00000001, 0x00000001},
    {"PMA_LANE_4A"                          , 0x0000004a, 0x00000001, 0x00000001},
    {"PMA_LANE_4B"                          , 0x0000004b, 0x00000001, 0x00000001},
    {"PMA_LANE_4C"                          , 0x0000004c, 0x00000001, 0x00000001},
    {"PMA_LANE_4D"                          , 0x0000004d, 0x00000001, 0x00000001},
    {"PMA_LANE_4E"                          , 0x0000004e, 0x00000001, 0x00000001},
    {"PMA_LANE_4F"                          , 0x0000004f, 0x00000001, 0x00000001},
    {"PMA_LANE_50"                          , 0x00000050, 0x00000001, 0x00000001},
    {"PMA_LANE_51"                          , 0x00000051, 0x00000001, 0x00000001},
    {"PMA_LANE_52"                          , 0x00000052, 0x00000001, 0x00000001},
    {"PMA_LANE_53"                          , 0x00000053, 0x00000001, 0x00000001},
    {"PMA_LANE_54"                          , 0x00000054, 0x00000001, 0x00000001},
    {"PMA_LANE_55"                          , 0x00000055, 0x00000001, 0x00000001},
    {"PMA_LANE_56"                          , 0x00000056, 0x00000001, 0x00000001},
    {"PMA_LANE_57"                          , 0x00000057, 0x00000001, 0x00000001},
    {"PMA_LANE_58"                          , 0x00000058, 0x00000001, 0x00000001},
    {"PMA_LANE_59"                          , 0x00000059, 0x00000001, 0x00000001},
    {"PMA_LANE_5A"                          , 0x0000005a, 0x00000001, 0x00000001},
    {"PMA_LANE_5B"                          , 0x0000005b, 0x00000001, 0x00000001},
    {"PMA_LANE_5C"                          , 0x0000005c, 0x00000001, 0x00000001},
    {"PMA_LANE_5D"                          , 0x0000005d, 0x00000001, 0x00000001},
    {"PMA_LANE_5E"                          , 0x0000005e, 0x00000001, 0x00000001},
    {"PMA_LANE_5F"                          , 0x0000005f, 0x00000001, 0x00000001},
    {"PMA_LANE_60"                          , 0x00000060, 0x00000001, 0x00000001},
    {"PMA_LANE_61"                          , 0x00000061, 0x00000001, 0x00000001},
    {"PMA_LANE_62"                          , 0x00000062, 0x00000001, 0x00000001},
    {"PMA_LANE_63"                          , 0x00000063, 0x00000001, 0x00000001},
    {"PMA_LANE_64"                          , 0x00000064, 0x00000001, 0x00000001},
    {"PMA_LANE_65"                          , 0x00000065, 0x00000001, 0x00000001},
    {"PMA_LANE_66"                          , 0x00000066, 0x00000001, 0x00000001},
    {"PMA_LANE_67"                          , 0x00000067, 0x00000001, 0x00000001},
    {"PMA_LANE_68"                          , 0x00000068, 0x00000001, 0x00000001},
    {"PMA_LANE_69"                          , 0x00000069, 0x00000001, 0x00000001},
    {"PMA_LANE_6A"                          , 0x0000006a, 0x00000001, 0x00000001},
    {"PMA_LANE_6B"                          , 0x0000006b, 0x00000001, 0x00000001},
    {"PMA_LANE_6C"                          , 0x0000006c, 0x00000001, 0x00000001},
    {"PMA_LANE_6D"                          , 0x0000006d, 0x00000001, 0x00000001},
    {"PMA_LANE_6E"                          , 0x0000006e, 0x00000001, 0x00000001},
    {"PMA_LANE_6F"                          , 0x0000006f, 0x00000001, 0x00000001},
    {"PMA_LANE_70"                          , 0x00000070, 0x00000001, 0x00000001},
    {"PMA_LANE_71"                          , 0x00000071, 0x00000001, 0x00000001},
    {"PMA_LANE_72"                          , 0x00000072, 0x00000001, 0x00000001},
    {"PMA_LANE_73"                          , 0x00000073, 0x00000001, 0x00000001},
    {"PMA_LANE_74"                          , 0x00000074, 0x00000001, 0x00000001},
    {"PMA_LANE_75"                          , 0x00000075, 0x00000001, 0x00000001},
    {"PMA_LANE_76"                          , 0x00000076, 0x00000001, 0x00000001},
    {"PMA_LANE_77"                          , 0x00000077, 0x00000001, 0x00000001},
    {"PMA_LANE_78"                          , 0x00000078, 0x00000001, 0x00000001},
    {"PMA_LANE_79"                          , 0x00000079, 0x00000001, 0x00000001},
    {"PMA_LANE_7A"                          , 0x0000007a, 0x00000001, 0x00000001},
    {"PMA_LANE_7B"                          , 0x0000007b, 0x00000001, 0x00000001},
    {"PMA_LANE_7C"                          , 0x0000007c, 0x00000001, 0x00000001},
    {"PMA_LANE_7D"                          , 0x0000007d, 0x00000001, 0x00000001},
    {"PMA_LANE_7E"                          , 0x0000007e, 0x00000001, 0x00000001},
    {"PMA_LANE_7F"                          , 0x0000007f, 0x00000001, 0x00000001},
    {"PMA_LANE_80"                          , 0x00000080, 0x00000001, 0x00000001},
    {"PMA_LANE_81"                          , 0x00000081, 0x00000001, 0x00000001},
    {"PMA_LANE_82"                          , 0x00000082, 0x00000001, 0x00000001},
    {"PMA_LANE_83"                          , 0x00000083, 0x00000001, 0x00000001},
    {"PMA_LANE_84"                          , 0x00000084, 0x00000001, 0x00000001},
    {"PMA_LANE_85"                          , 0x00000085, 0x00000001, 0x00000001},
    {"PMA_LANE_86"                          , 0x00000086, 0x00000001, 0x00000001},
    {"PMA_LANE_87"                          , 0x00000087, 0x00000001, 0x00000001},
    {"PMA_LANE_88"                          , 0x00000088, 0x00000001, 0x00000001},
    {"PMA_LANE_89"                          , 0x00000089, 0x00000001, 0x00000001},
    {"PMA_LANE_8A"                          , 0x0000008a, 0x00000001, 0x00000001},
    {"PMA_LANE_8B"                          , 0x0000008b, 0x00000001, 0x00000001},
    {"PMA_LANE_8C"                          , 0x0000008c, 0x00000001, 0x00000001},
    {"PMA_LANE_8D"                          , 0x0000008d, 0x00000001, 0x00000001},
    {"PMA_LANE_8E"                          , 0x0000008e, 0x00000001, 0x00000001},
    {"PMA_LANE_8F"                          , 0x0000008f, 0x00000001, 0x00000001},
    {"PMA_LANE_90"                          , 0x00000090, 0x00000001, 0x00000001},
    {"PMA_LANE_91"                          , 0x00000091, 0x00000001, 0x00000001},
    {"PMA_LANE_92"                          , 0x00000092, 0x00000001, 0x00000001},
    {"PMA_LANE_93"                          , 0x00000093, 0x00000001, 0x00000001},
    {"PMA_LANE_94"                          , 0x00000094, 0x00000001, 0x00000001},
    {"PMA_LANE_95"                          , 0x00000095, 0x00000001, 0x00000001},
    {"PMA_LANE_96"                          , 0x00000096, 0x00000001, 0x00000001},
    {"PMA_LANE_97"                          , 0x00000097, 0x00000001, 0x00000001},
    {"PMA_LANE_98"                          , 0x00000098, 0x00000001, 0x00000001},
    {"PMA_LANE_99"                          , 0x00000099, 0x00000001, 0x00000001},
    {"PMA_LANE_9A"                          , 0x0000009a, 0x00000001, 0x00000001},
    {"PMA_LANE_9B"                          , 0x0000009b, 0x00000001, 0x00000001},
    {"PMA_LANE_9C"                          , 0x0000009c, 0x00000001, 0x00000001},
    {"PMA_LANE_9D"                          , 0x0000009d, 0x00000001, 0x00000001},
    {"PMA_LANE_9E"                          , 0x0000009e, 0x00000001, 0x00000001},
    {"PMA_LANE_9F"                          , 0x0000009f, 0x00000001, 0x00000001},
    {"PMA_LANE_A0"                          , 0x000000a0, 0x00000001, 0x00000001},
    {"PMA_LANE_A1"                          , 0x000000a1, 0x00000001, 0x00000001},
    {"PMA_LANE_A2"                          , 0x000000a2, 0x00000001, 0x00000001},
    {"PMA_LANE_A3"                          , 0x000000a3, 0x00000001, 0x00000001},
    {"PMA_LANE_A4"                          , 0x000000a4, 0x00000001, 0x00000001},
    {"PMA_LANE_A5"                          , 0x000000a5, 0x00000001, 0x00000001},
    {"PMA_LANE_A6"                          , 0x000000a6, 0x00000001, 0x00000001},
    {"PMA_LANE_A7"                          , 0x000000a7, 0x00000001, 0x00000001},
    {"PMA_LANE_A8"                          , 0x000000a8, 0x00000001, 0x00000001},
    {"PMA_LANE_A9"                          , 0x000000a9, 0x00000001, 0x00000001},
    {"PMA_LANE_AA"                          , 0x000000aa, 0x00000001, 0x00000001},
    {"PMA_LANE_AB"                          , 0x000000ab, 0x00000001, 0x00000001},
    {"PMA_LANE_AC"                          , 0x000000ac, 0x00000001, 0x00000001},
    {"PMA_LANE_AD"                          , 0x000000ad, 0x00000001, 0x00000001},
    {"PMA_LANE_AE"                          , 0x000000ae, 0x00000001, 0x00000001},
    {"PMA_LANE_AF"                          , 0x000000af, 0x00000001, 0x00000001},
    {"PMA_LANE_B0"                          , 0x000000b0, 0x00000001, 0x00000001},
    {"PMA_LANE_B1"                          , 0x000000b1, 0x00000001, 0x00000001},
    {"PMA_LANE_B2"                          , 0x000000b2, 0x00000001, 0x00000001},
    {"PMA_LANE_B3"                          , 0x000000b3, 0x00000001, 0x00000001},
    {"PMA_LANE_B4"                          , 0x000000b4, 0x00000001, 0x00000001},
    {"PMA_LANE_B5"                          , 0x000000b5, 0x00000001, 0x00000001},
    {"PMA_LANE_B6"                          , 0x000000b6, 0x00000001, 0x00000001},
    {"PMA_LANE_B7"                          , 0x000000b7, 0x00000001, 0x00000001},
    {"PMA_LANE_B8"                          , 0x000000b8, 0x00000001, 0x00000001},
    {"PMA_LANE_B9"                          , 0x000000b9, 0x00000001, 0x00000001},
    {"PMA_LANE_BA"                          , 0x000000ba, 0x00000001, 0x00000001},
    {"PMA_LANE_BB"                          , 0x000000bb, 0x00000001, 0x00000001},
    {"PMA_LANE_BC"                          , 0x000000bc, 0x00000001, 0x00000001},
    {"PMA_LANE_BD"                          , 0x000000bd, 0x00000001, 0x00000001},
    {"PMA_LANE_BE"                          , 0x000000be, 0x00000001, 0x00000001},
    {"PMA_LANE_BF"                          , 0x000000bf, 0x00000001, 0x00000001},
    {"PMA_LANE_C0"                          , 0x000000c0, 0x00000001, 0x00000001},
    {"PMA_LANE_C1"                          , 0x000000c1, 0x00000001, 0x00000001},
    {"PMA_LANE_C2"                          , 0x000000c2, 0x00000001, 0x00000001},
    {"PMA_LANE_C3"                          , 0x000000c3, 0x00000001, 0x00000001},
    {"PMA_LANE_C4"                          , 0x000000c4, 0x00000001, 0x00000001},
    {"PMA_LANE_C5"                          , 0x000000c5, 0x00000001, 0x00000001},
    {"PMA_LANE_C6"                          , 0x000000c6, 0x00000001, 0x00000001},
    {"PMA_LANE_C7"                          , 0x000000c7, 0x00000001, 0x00000001},
    {"PMA_LANE_C8"                          , 0x000000c8, 0x00000001, 0x00000001},
    {"PMA_LANE_C9"                          , 0x000000c9, 0x00000001, 0x00000001},
    {"PMA_LANE_CA"                          , 0x000000ca, 0x00000001, 0x00000001},
    {"PMA_LANE_CB"                          , 0x000000cb, 0x00000001, 0x00000001},
    {"PMA_LANE_CC"                          , 0x000000cc, 0x00000001, 0x00000001},
    {"PMA_LANE_CD"                          , 0x000000cd, 0x00000001, 0x00000001},
    {"PMA_LANE_CE"                          , 0x000000ce, 0x00000001, 0x00000001},
    {"PMA_LANE_CF"                          , 0x000000cf, 0x00000001, 0x00000001},
    {"PMA_LANE_D0"                          , 0x000000d0, 0x00000001, 0x00000001},
    {"PMA_LANE_D1"                          , 0x000000d1, 0x00000001, 0x00000001},
    {"PMA_LANE_D2"                          , 0x000000d2, 0x00000001, 0x00000001},
    {"PMA_LANE_D3"                          , 0x000000d3, 0x00000001, 0x00000001},
    {"PMA_LANE_D4"                          , 0x000000d4, 0x00000001, 0x00000001},
    {"PMA_LANE_D5"                          , 0x000000d5, 0x00000001, 0x00000001},
    {"PMA_LANE_D6"                          , 0x000000d6, 0x00000001, 0x00000001},
    {"PMA_LANE_D7"                          , 0x000000d7, 0x00000001, 0x00000001},
    {"PMA_LANE_D8"                          , 0x000000d8, 0x00000001, 0x00000001},
    {"PMA_LANE_D9"                          , 0x000000d9, 0x00000001, 0x00000001},
    {"PMA_LANE_DA"                          , 0x000000da, 0x00000001, 0x00000001},
    {"PMA_LANE_DB"                          , 0x000000db, 0x00000001, 0x00000001},
    {"PMA_LANE_DC"                          , 0x000000dc, 0x00000001, 0x00000001},
    {"PMA_LANE_DD"                          , 0x000000dd, 0x00000001, 0x00000001},
    {"PMA_LANE_DE"                          , 0x000000de, 0x00000001, 0x00000001},
    {"PMA_LANE_DF"                          , 0x000000df, 0x00000001, 0x00000001},
    {"PMA_LANE_E0"                          , 0x000000e0, 0x00000001, 0x00000001},
    {"PMA_LANE_E1"                          , 0x000000e1, 0x00000001, 0x00000001},
    {"PMA_LANE_E2"                          , 0x000000e2, 0x00000001, 0x00000001},
    {"PMA_LANE_E3"                          , 0x000000e3, 0x00000001, 0x00000001},
    {"PMA_LANE_E4"                          , 0x000000e4, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SDPCIE_PMA_PMA_LANE_GRP_1[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PMA_LANE_F0"                          , 0x00000000, 0x00000001, 0x00000001},
    {"PMA_LANE_F1"                          , 0x00000001, 0x00000001, 0x00000001},
    {"PMA_LANE_F2"                          , 0x00000002, 0x00000001, 0x00000001},
    {"PMA_LANE_F3"                          , 0x00000003, 0x00000001, 0x00000001},
    {"PMA_LANE_F4"                          , 0x00000004, 0x00000001, 0x00000001},
    {"PMA_LANE_F5"                          , 0x00000005, 0x00000001, 0x00000001},
    {"PMA_LANE_F6"                          , 0x00000006, 0x00000001, 0x00000001},
    {"PMA_LANE_F7"                          , 0x00000007, 0x00000001, 0x00000001},
    {"PMA_LANE_F8"                          , 0x00000008, 0x00000001, 0x00000001},
    {"PMA_LANE_F9"                          , 0x00000009, 0x00000001, 0x00000001},
    {"PMA_LANE_FA"                          , 0x0000000a, 0x00000001, 0x00000001},
    {"PMA_LANE_FB"                          , 0x0000000b, 0x00000001, 0x00000001},
    {"PMA_LANE_FC"                          , 0x0000000c, 0x00000001, 0x00000001},
    {"PMA_LANE_FD"                          , 0x0000000d, 0x00000001, 0x00000001},
    {"PMA_LANE_FE"                          , 0x0000000e, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_SDPCIE_PMA[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"PMA_CMU_GRP_0"                        , 0x00000000, 0x00000001, 0x00000005, regs_within_SDPCIE_PMA_PMA_CMU_GRP_0},
    {"PMA_CMU_GRP_1"                        , 0x00000005, 0x00000001, 0x00000012, regs_within_SDPCIE_PMA_PMA_CMU_GRP_1},
    {"PMA_CMU_GRP_2"                        , 0x00000017, 0x00000001, 0x00000003, regs_within_SDPCIE_PMA_PMA_CMU_GRP_2},
    {"PMA_CMU_GRP_3"                        , 0x0000001a, 0x00000001, 0x00000005, regs_within_SDPCIE_PMA_PMA_CMU_GRP_3},
    {"PMA_CMU_GRP_4"                        , 0x0000001f, 0x00000001, 0x00000011, regs_within_SDPCIE_PMA_PMA_CMU_GRP_4},
    {"PMA_CMU_GRP_5"                        , 0x00000030, 0x00000001, 0x00000010, regs_within_SDPCIE_PMA_PMA_CMU_GRP_5},
    {"PMA_CMU_GRP_6"                        , 0x00000040, 0x00000001, 0x000000a0, regs_within_SDPCIE_PMA_PMA_CMU_GRP_6},
    {"PMA_CMU_GRP_7"                        , 0x000000e0, 0x00000001, 0x0000001f, regs_within_SDPCIE_PMA_PMA_CMU_GRP_7},
    {"PMA_CMU_GRP_8"                        , 0x000000ff, 0x00000001, 0x00000001, regs_within_SDPCIE_PMA_PMA_CMU_GRP_8},
    {"PMA_LANE_GRP_0"                       , 0x00000100, 0x00000001, 0x000000f0, regs_within_SDPCIE_PMA_PMA_LANE_GRP_0},
    {"PMA_LANE_GRP_1"                       , 0x000001f0, 0x00000001, 0x0000000f, regs_within_SDPCIE_PMA_PMA_LANE_GRP_1},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES0_VCAP_CORE_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_UPDATE_CTRL"                     , 0x00000000, 0x00000001, 0x00000001},
    {"VCAP_MV_CFG"                          , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES0_VCAP_CORE_CACHE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_ENTRY_DAT"                       , 0x00000000, 0x00000040, 0x00000001},
    {"VCAP_MASK_DAT"                        , 0x00000040, 0x00000040, 0x00000001},
    {"VCAP_ACTION_DAT"                      , 0x00000080, 0x00000040, 0x00000001},
    {"VCAP_CNT_DAT"                         , 0x000000c0, 0x00000020, 0x00000001},
    {"VCAP_CNT_FW_DAT"                      , 0x000000e0, 0x00000001, 0x00000001},
    {"VCAP_TG_DAT"                          , 0x000000e1, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES0_VCAP_CORE_MAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_CORE_IDX"                        , 0x00000000, 0x00000001, 0x00000001},
    {"VCAP_CORE_MAP"                        , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES0_VCAP_CORE_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_STICKY"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES0_VCAP_CONST[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_VER"                             , 0x00000000, 0x00000001, 0x00000001},
    {"ENTRY_WIDTH"                          , 0x00000001, 0x00000001, 0x00000001},
    {"ENTRY_CNT"                            , 0x00000002, 0x00000001, 0x00000001},
    {"ENTRY_SWCNT"                          , 0x00000003, 0x00000001, 0x00000001},
    {"ENTRY_TG_WIDTH"                       , 0x00000004, 0x00000001, 0x00000001},
    {"ACTION_DEF_CNT"                       , 0x00000005, 0x00000001, 0x00000001},
    {"ACTION_WIDTH"                         , 0x00000006, 0x00000001, 0x00000001},
    {"CNT_WIDTH"                            , 0x00000007, 0x00000001, 0x00000001},
    {"CORE_CNT"                             , 0x00000008, 0x00000001, 0x00000001},
    {"IF_CNT"                               , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES0_TCAM_BIST[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"TCAM_CTRL"                            , 0x00000001, 0x00000001, 0x00000001},
    {"BIST_CTRL"                            , 0x00000002, 0x00000001, 0x00000001},
    {"BIST_CFG"                             , 0x00000003, 0x00000001, 0x00000001},
    {"BIST_STAT"                            , 0x00000004, 0x00000001, 0x00000001},
    {"BIST_FAIL_STAT"                       , 0x00000005, 0x00000010, 0x00000001},
    {"BIST_DIAG_CTRL"                       , 0x00000015, 0x00000001, 0x00000001},
    {"BIST_DIAG_STAT"                       , 0x00000016, 0x00000001, 0x00000001},
    {"BIST_DIAG_BITMAPA_STAT"               , 0x00000017, 0x00000002, 0x00000001},
    {"BIST_DIAG_BITMAPB_STAT"               , 0x00000019, 0x00000002, 0x00000001},
    {"RCR_CTRL"                             , 0x0000001b, 0x00000001, 0x00000001},
    {"RCR_STAT"                             , 0x0000001c, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES0_ECC_CHK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ECC_CTRL"                             , 0x00000000, 0x00000001, 0x00000001},
    {"ECC_STAT"                             , 0x00000001, 0x00000001, 0x00000001},
    {"ECC_BLK_DLY"                          , 0x00000002, 0x00000001, 0x00000001},
    {"ECC_INV"                              , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES0_MEMITGR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MEMITGR_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"MEMITGR_STAT"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MEMITGR_INFO"                         , 0x00000002, 0x00000001, 0x00000001},
    {"MEMITGR_IDX"                          , 0x00000003, 0x00000001, 0x00000001},
    {"MEMITGR_DIV"                          , 0x00000004, 0x00000001, 0x00000001},
    {"MEMITGR_DBG"                          , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_VCAP_ES0[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"VCAP_CORE_CFG"                        , 0x00000000, 0x00000001, 0x00000002, regs_within_VCAP_ES0_VCAP_CORE_CFG},
    {"VCAP_CORE_CACHE"                      , 0x00000002, 0x00000001, 0x000000e2, regs_within_VCAP_ES0_VCAP_CORE_CACHE},
    {"VCAP_CORE_MAP"                        , 0x000000e4, 0x00000001, 0x00000002, regs_within_VCAP_ES0_VCAP_CORE_MAP},
#ifndef VTSS_RELEASE
    {"VCAP_CORE_STICKY"                     , 0x000000e6, 0x00000001, 0x00000001, regs_within_VCAP_ES0_VCAP_CORE_STICKY},
#endif
#ifndef VTSS_RELEASE
    {"VCAP_CONST"                           , 0x000000e7, 0x00000001, 0x0000000a, regs_within_VCAP_ES0_VCAP_CONST},
#endif
    {"TCAM_BIST"                            , 0x000000f1, 0x00000001, 0x0000001d, regs_within_VCAP_ES0_TCAM_BIST},
    {"ECC_CHK"                              , 0x0000010e, 0x00000001, 0x00000004, regs_within_VCAP_ES0_ECC_CHK},
    {"MEMITGR"                              , 0x00000112, 0x00000001, 0x00000006, regs_within_VCAP_ES0_MEMITGR},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES2_VCAP_CORE_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_UPDATE_CTRL"                     , 0x00000000, 0x00000001, 0x00000001},
    {"VCAP_MV_CFG"                          , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES2_VCAP_CORE_CACHE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_ENTRY_DAT"                       , 0x00000000, 0x00000040, 0x00000001},
    {"VCAP_MASK_DAT"                        , 0x00000040, 0x00000040, 0x00000001},
    {"VCAP_ACTION_DAT"                      , 0x00000080, 0x00000040, 0x00000001},
    {"VCAP_CNT_DAT"                         , 0x000000c0, 0x00000020, 0x00000001},
    {"VCAP_CNT_FW_DAT"                      , 0x000000e0, 0x00000001, 0x00000001},
    {"VCAP_TG_DAT"                          , 0x000000e1, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES2_VCAP_CORE_MAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_CORE_IDX"                        , 0x00000000, 0x00000001, 0x00000001},
    {"VCAP_CORE_MAP"                        , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES2_VCAP_CORE_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_STICKY"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES2_VCAP_CONST[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_VER"                             , 0x00000000, 0x00000001, 0x00000001},
    {"ENTRY_WIDTH"                          , 0x00000001, 0x00000001, 0x00000001},
    {"ENTRY_CNT"                            , 0x00000002, 0x00000001, 0x00000001},
    {"ENTRY_SWCNT"                          , 0x00000003, 0x00000001, 0x00000001},
    {"ENTRY_TG_WIDTH"                       , 0x00000004, 0x00000001, 0x00000001},
    {"ACTION_DEF_CNT"                       , 0x00000005, 0x00000001, 0x00000001},
    {"ACTION_WIDTH"                         , 0x00000006, 0x00000001, 0x00000001},
    {"CNT_WIDTH"                            , 0x00000007, 0x00000001, 0x00000001},
    {"CORE_CNT"                             , 0x00000008, 0x00000001, 0x00000001},
    {"IF_CNT"                               , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES2_TCAM_BIST[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"TCAM_CTRL"                            , 0x00000001, 0x00000001, 0x00000001},
    {"BIST_CTRL"                            , 0x00000002, 0x00000001, 0x00000001},
    {"BIST_CFG"                             , 0x00000003, 0x00000001, 0x00000001},
    {"BIST_STAT"                            , 0x00000004, 0x00000001, 0x00000001},
    {"BIST_FAIL_STAT"                       , 0x00000005, 0x00000010, 0x00000001},
    {"BIST_DIAG_CTRL"                       , 0x00000015, 0x00000001, 0x00000001},
    {"BIST_DIAG_STAT"                       , 0x00000016, 0x00000001, 0x00000001},
    {"BIST_DIAG_BITMAPA_STAT"               , 0x00000017, 0x00000002, 0x00000001},
    {"BIST_DIAG_BITMAPB_STAT"               , 0x00000019, 0x00000002, 0x00000001},
    {"RCR_CTRL"                             , 0x0000001b, 0x00000001, 0x00000001},
    {"RCR_STAT"                             , 0x0000001c, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES2_ECC_CHK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ECC_CTRL"                             , 0x00000000, 0x00000001, 0x00000001},
    {"ECC_STAT"                             , 0x00000001, 0x00000001, 0x00000001},
    {"ECC_BLK_DLY"                          , 0x00000002, 0x00000001, 0x00000001},
    {"ECC_INV"                              , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES2_MEMITGR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MEMITGR_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"MEMITGR_STAT"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MEMITGR_INFO"                         , 0x00000002, 0x00000001, 0x00000001},
    {"MEMITGR_IDX"                          , 0x00000003, 0x00000001, 0x00000001},
    {"MEMITGR_DIV"                          , 0x00000004, 0x00000001, 0x00000001},
    {"MEMITGR_DBG"                          , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_VCAP_ES2[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"VCAP_CORE_CFG"                        , 0x00000000, 0x00000001, 0x00000002, regs_within_VCAP_ES2_VCAP_CORE_CFG},
    {"VCAP_CORE_CACHE"                      , 0x00000002, 0x00000001, 0x000000e2, regs_within_VCAP_ES2_VCAP_CORE_CACHE},
    {"VCAP_CORE_MAP"                        , 0x000000e4, 0x00000001, 0x00000002, regs_within_VCAP_ES2_VCAP_CORE_MAP},
#ifndef VTSS_RELEASE
    {"VCAP_CORE_STICKY"                     , 0x000000e6, 0x00000001, 0x00000001, regs_within_VCAP_ES2_VCAP_CORE_STICKY},
#endif
#ifndef VTSS_RELEASE
    {"VCAP_CONST"                           , 0x000000e7, 0x00000001, 0x0000000a, regs_within_VCAP_ES2_VCAP_CONST},
#endif
    {"TCAM_BIST"                            , 0x000000f1, 0x00000001, 0x0000001d, regs_within_VCAP_ES2_TCAM_BIST},
    {"ECC_CHK"                              , 0x0000010e, 0x00000001, 0x00000004, regs_within_VCAP_ES2_ECC_CHK},
    {"MEMITGR"                              , 0x00000112, 0x00000001, 0x00000006, regs_within_VCAP_ES2_MEMITGR},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_VCAP_IP6PFX_VCAP_CORE_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_UPDATE_CTRL"                     , 0x00000000, 0x00000001, 0x00000001},
    {"VCAP_MV_CFG"                          , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_IP6PFX_VCAP_CORE_CACHE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_ENTRY_DAT"                       , 0x00000000, 0x00000040, 0x00000001},
    {"VCAP_MASK_DAT"                        , 0x00000040, 0x00000040, 0x00000001},
    {"VCAP_ACTION_DAT"                      , 0x00000080, 0x00000040, 0x00000001},
    {"VCAP_CNT_DAT"                         , 0x000000c0, 0x00000020, 0x00000001},
    {"VCAP_CNT_FW_DAT"                      , 0x000000e0, 0x00000001, 0x00000001},
    {"VCAP_TG_DAT"                          , 0x000000e1, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_IP6PFX_VCAP_CORE_MAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_CORE_IDX"                        , 0x00000000, 0x00000001, 0x00000001},
    {"VCAP_CORE_MAP"                        , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_IP6PFX_VCAP_CORE_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_STICKY"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_IP6PFX_VCAP_CONST[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_VER"                             , 0x00000000, 0x00000001, 0x00000001},
    {"ENTRY_WIDTH"                          , 0x00000001, 0x00000001, 0x00000001},
    {"ENTRY_CNT"                            , 0x00000002, 0x00000001, 0x00000001},
    {"ENTRY_SWCNT"                          , 0x00000003, 0x00000001, 0x00000001},
    {"ENTRY_TG_WIDTH"                       , 0x00000004, 0x00000001, 0x00000001},
    {"ACTION_DEF_CNT"                       , 0x00000005, 0x00000001, 0x00000001},
    {"ACTION_WIDTH"                         , 0x00000006, 0x00000001, 0x00000001},
    {"CNT_WIDTH"                            , 0x00000007, 0x00000001, 0x00000001},
    {"CORE_CNT"                             , 0x00000008, 0x00000001, 0x00000001},
    {"IF_CNT"                               , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_IP6PFX_TCAM_BIST[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"TCAM_CTRL"                            , 0x00000001, 0x00000001, 0x00000001},
    {"BIST_CTRL"                            , 0x00000002, 0x00000001, 0x00000001},
    {"BIST_CFG"                             , 0x00000003, 0x00000001, 0x00000001},
    {"BIST_STAT"                            , 0x00000004, 0x00000001, 0x00000001},
    {"BIST_FAIL_STAT"                       , 0x00000005, 0x00000010, 0x00000001},
    {"BIST_DIAG_CTRL"                       , 0x00000015, 0x00000001, 0x00000001},
    {"BIST_DIAG_STAT"                       , 0x00000016, 0x00000001, 0x00000001},
    {"BIST_DIAG_BITMAPA_STAT"               , 0x00000017, 0x00000002, 0x00000001},
    {"BIST_DIAG_BITMAPB_STAT"               , 0x00000019, 0x00000002, 0x00000001},
    {"RCR_CTRL"                             , 0x0000001b, 0x00000001, 0x00000001},
    {"RCR_STAT"                             , 0x0000001c, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_IP6PFX_ECC_CHK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ECC_CTRL"                             , 0x00000000, 0x00000001, 0x00000001},
    {"ECC_STAT"                             , 0x00000001, 0x00000001, 0x00000001},
    {"ECC_BLK_DLY"                          , 0x00000002, 0x00000001, 0x00000001},
    {"ECC_INV"                              , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_IP6PFX_MEMITGR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MEMITGR_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"MEMITGR_STAT"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MEMITGR_INFO"                         , 0x00000002, 0x00000001, 0x00000001},
    {"MEMITGR_IDX"                          , 0x00000003, 0x00000001, 0x00000001},
    {"MEMITGR_DIV"                          , 0x00000004, 0x00000001, 0x00000001},
    {"MEMITGR_DBG"                          , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_VCAP_IP6PFX[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"VCAP_CORE_CFG"                        , 0x00000000, 0x00000001, 0x00000002, regs_within_VCAP_IP6PFX_VCAP_CORE_CFG},
    {"VCAP_CORE_CACHE"                      , 0x00000002, 0x00000001, 0x000000e2, regs_within_VCAP_IP6PFX_VCAP_CORE_CACHE},
    {"VCAP_CORE_MAP"                        , 0x000000e4, 0x00000001, 0x00000002, regs_within_VCAP_IP6PFX_VCAP_CORE_MAP},
#ifndef VTSS_RELEASE
    {"VCAP_CORE_STICKY"                     , 0x000000e6, 0x00000001, 0x00000001, regs_within_VCAP_IP6PFX_VCAP_CORE_STICKY},
#endif
#ifndef VTSS_RELEASE
    {"VCAP_CONST"                           , 0x000000e7, 0x00000001, 0x0000000a, regs_within_VCAP_IP6PFX_VCAP_CONST},
#endif
    {"TCAM_BIST"                            , 0x000000f1, 0x00000001, 0x0000001d, regs_within_VCAP_IP6PFX_TCAM_BIST},
    {"ECC_CHK"                              , 0x0000010e, 0x00000001, 0x00000004, regs_within_VCAP_IP6PFX_ECC_CHK},
    {"MEMITGR"                              , 0x00000112, 0x00000001, 0x00000006, regs_within_VCAP_IP6PFX_MEMITGR},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_VCAP_CORE_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_UPDATE_CTRL"                     , 0x00000000, 0x00000001, 0x00000001},
    {"VCAP_MV_CFG"                          , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_VCAP_CORE_CACHE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_ENTRY_DAT"                       , 0x00000000, 0x00000040, 0x00000001},
    {"VCAP_MASK_DAT"                        , 0x00000040, 0x00000040, 0x00000001},
    {"VCAP_ACTION_DAT"                      , 0x00000080, 0x00000040, 0x00000001},
    {"VCAP_CNT_DAT"                         , 0x000000c0, 0x00000020, 0x00000001},
    {"VCAP_CNT_FW_DAT"                      , 0x000000e0, 0x00000001, 0x00000001},
    {"VCAP_TG_DAT"                          , 0x000000e1, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_VCAP_CORE_MAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_CORE_IDX"                        , 0x00000000, 0x00000001, 0x00000001},
    {"VCAP_CORE_MAP"                        , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_VCAP_CORE_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_STICKY"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_VCAP_CONST[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_VER"                             , 0x00000000, 0x00000001, 0x00000001},
    {"ENTRY_WIDTH"                          , 0x00000001, 0x00000001, 0x00000001},
    {"ENTRY_CNT"                            , 0x00000002, 0x00000001, 0x00000001},
    {"ENTRY_SWCNT"                          , 0x00000003, 0x00000001, 0x00000001},
    {"ENTRY_TG_WIDTH"                       , 0x00000004, 0x00000001, 0x00000001},
    {"ACTION_DEF_CNT"                       , 0x00000005, 0x00000001, 0x00000001},
    {"ACTION_WIDTH"                         , 0x00000006, 0x00000001, 0x00000001},
    {"CNT_WIDTH"                            , 0x00000007, 0x00000001, 0x00000001},
    {"CORE_CNT"                             , 0x00000008, 0x00000001, 0x00000001},
    {"IF_CNT"                               , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_TCAM_BIST[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"TCAM_CTRL"                            , 0x00000001, 0x00000001, 0x00000001},
    {"BIST_CTRL"                            , 0x00000002, 0x00000001, 0x00000001},
    {"BIST_CFG"                             , 0x00000003, 0x00000001, 0x00000001},
    {"BIST_STAT"                            , 0x00000004, 0x00000001, 0x00000001},
    {"BIST_FAIL_STAT"                       , 0x00000005, 0x00000010, 0x00000001},
    {"BIST_DIAG_CTRL"                       , 0x00000015, 0x00000001, 0x00000001},
    {"BIST_DIAG_STAT"                       , 0x00000016, 0x00000001, 0x00000001},
    {"BIST_DIAG_BITMAPA_STAT"               , 0x00000017, 0x00000002, 0x00000001},
    {"BIST_DIAG_BITMAPB_STAT"               , 0x00000019, 0x00000002, 0x00000001},
    {"RCR_CTRL"                             , 0x0000001b, 0x00000001, 0x00000001},
    {"RCR_STAT"                             , 0x0000001c, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_ECC_CHK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ECC_CTRL"                             , 0x00000000, 0x00000001, 0x00000001},
    {"ECC_STAT"                             , 0x00000001, 0x00000001, 0x00000001},
    {"ECC_BLK_DLY"                          , 0x00000002, 0x00000001, 0x00000001},
    {"ECC_INV"                              , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_MEMITGR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MEMITGR_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"MEMITGR_STAT"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MEMITGR_INFO"                         , 0x00000002, 0x00000001, 0x00000001},
    {"MEMITGR_IDX"                          , 0x00000003, 0x00000001, 0x00000001},
    {"MEMITGR_DIV"                          , 0x00000004, 0x00000001, 0x00000001},
    {"MEMITGR_DBG"                          , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_RAM_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RAM_INIT"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_COREMEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CM_ADDR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CM_DATA_WR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"CM_DATA_RD"                           , 0x00000002, 0x00000001, 0x00000001},
    {"CM_OP"                                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_VCAP_SUPER[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"VCAP_CORE_CFG"                        , 0x00000000, 0x00000001, 0x00000002, regs_within_VCAP_SUPER_VCAP_CORE_CFG},
    {"VCAP_CORE_CACHE"                      , 0x00000002, 0x00000001, 0x000000e2, regs_within_VCAP_SUPER_VCAP_CORE_CACHE},
    {"VCAP_CORE_MAP"                        , 0x000000e4, 0x00000001, 0x00000002, regs_within_VCAP_SUPER_VCAP_CORE_MAP},
#ifndef VTSS_RELEASE
    {"VCAP_CORE_STICKY"                     , 0x000000e6, 0x00000001, 0x00000001, regs_within_VCAP_SUPER_VCAP_CORE_STICKY},
#endif
#ifndef VTSS_RELEASE
    {"VCAP_CONST"                           , 0x000000e7, 0x00000001, 0x0000000a, regs_within_VCAP_SUPER_VCAP_CONST},
#endif
    {"TCAM_BIST"                            , 0x000000f1, 0x00000001, 0x0000001d, regs_within_VCAP_SUPER_TCAM_BIST},
    {"ECC_CHK"                              , 0x0000010e, 0x00000001, 0x00000004, regs_within_VCAP_SUPER_ECC_CHK},
    {"MEMITGR"                              , 0x00000112, 0x00000001, 0x00000006, regs_within_VCAP_SUPER_MEMITGR},
    {"RAM_CTRL"                             , 0x00000118, 0x00000001, 0x00000001, regs_within_VCAP_SUPER_RAM_CTRL},
#ifndef VTSS_RELEASE
    {"COREMEM"                              , 0x00000119, 0x00000001, 0x00000004, regs_within_VCAP_SUPER_COREMEM},
#endif
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_VOP_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VOP_CTRL"                             , 0x00000000, 0x00000001, 0x00000001},
    {"CPU_EXTR_CFG"                         , 0x00000001, 0x00000001, 0x00000001},
    {"CPU_EXTR_CFG_1"                       , 0x00000002, 0x00000001, 0x00000001},
    {"CPU_EXTR_CFG_2"                       , 0x00000003, 0x00000001, 0x00000001},
    {"CPU_EXTR_MPLS"                        , 0x00000004, 0x00000001, 0x00000001},
    {"CPU_EXTR_L3"                          , 0x00000005, 0x00000001, 0x00000001},
    {"VERSION_CTRL"                         , 0x00000006, 0x00000001, 0x00000001},
    {"VERSION_CTRL_2"                       , 0x00000007, 0x00000001, 0x00000001},
    {"VERSION_CTRL_3"                       , 0x00000008, 0x00000001, 0x00000001},
    {"VERSION_CTRL_MPLS"                    , 0x00000009, 0x00000001, 0x00000001},
    {"OAM_GENERIC_CFG"                      , 0x0000000a, 0x00000010, 0x00000001},
    {"MPLS_GENERIC_CODEPOINT"               , 0x0000001a, 0x00000010, 0x00000001},
    {"SAM_SEQ_TS_CFG"                       , 0x0000002a, 0x00000001, 0x00000001},
    {"SAM_SEQ_TS_CFG_2"                     , 0x0000002b, 0x00000001, 0x00000001},
    {"LOC_CTRL"                             , 0x0000002c, 0x00000001, 0x00000001},
    {"LOC_PERIOD_CFG"                       , 0x0000002d, 0x00000007, 0x00000001},
    {"HMO_PERIOD_CFG"                       , 0x00000034, 0x00000002, 0x00000001},
    {"HMO_FORCE_SLOT_CFG"                   , 0x00000036, 0x00000002, 0x00000001},
    {"HMO_TIMER_CFG"                        , 0x00000038, 0x00000001, 0x00000001},
    {"LOC_SCAN_STICKY"                      , 0x00000039, 0x00000001, 0x00000001},
    {"MASTER_INTR_CTRL"                     , 0x0000003a, 0x00000001, 0x00000001},
    {"VOE32_INTR"                           , 0x0000003b, 0x00000002, 0x00000001},
    {"INTR"                                 , 0x0000003d, 0x00000023, 0x00000001},
    {"COMMON_MEP_MC_MAC_LSB"                , 0x00000060, 0x00000001, 0x00000001},
    {"COMMON_MEP_MC_MAC_MSB"                , 0x00000061, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_VOE_CONF_REG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VOE_MISC_CONFIG"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_VOE_CONF[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VOE_COMMON_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"VOE_CTRL"                             , 0x00000001, 0x00000001, 0x00000001},
    {"VOE_MEPID_CFG"                        , 0x00000002, 0x00000001, 0x00000001},
    {"PEER_MEPID_CFG"                       , 0x00000003, 0x00000001, 0x00000001},
    {"SAM_COSID_SEQ_CFG"                    , 0x00000004, 0x00000001, 0x00000001},
    {"SAM_NON_OAM_SEQ_CFG"                  , 0x00000005, 0x00000001, 0x00000001},
    {"OAM_CPU_COPY_CTRL"                    , 0x00000006, 0x00000001, 0x00000001},
    {"OAM_CPU_COPY_CTRL_2"                  , 0x00000007, 0x00000001, 0x00000001},
    {"PDU_VOE_PASS"                         , 0x00000008, 0x00000001, 0x00000001},
    {"OAM_CNT_OAM_CTRL"                     , 0x00000009, 0x00000001, 0x00000001},
    {"OAM_CNT_DATA_CTRL"                    , 0x0000000a, 0x00000001, 0x00000001},
    {"OAM_CNT_DATA_CTRL_2"                  , 0x0000000b, 0x00000001, 0x00000001},
    {"MEP_UC_MAC_LSB"                       , 0x0000000c, 0x00000001, 0x00000001},
    {"MEP_UC_MAC_MSB"                       , 0x0000000d, 0x00000001, 0x00000001},
    {"OAM_HW_CTRL"                          , 0x0000000e, 0x00000001, 0x00000001},
    {"LOOPBACK_ENA"                         , 0x0000000f, 0x00000001, 0x00000001},
    {"LOOPBACK_CFG"                         , 0x00000010, 0x00000001, 0x00000001},
    {"TX_TRANSID_UPDATE"                    , 0x00000011, 0x00000001, 0x00000001},
    {"CCM_CFG"                              , 0x00000012, 0x00000001, 0x00000001},
    {"CCM_MEGID_CFG"                        , 0x00000013, 0x0000000c, 0x00000001},
    {"SLM_CONFIG"                           , 0x0000001f, 0x00000001, 0x00000001},
    {"SLM_TEST_ID"                          , 0x00000020, 0x00000001, 0x00000001},
    {"SLM_PEER_LIST"                        , 0x00000021, 0x00000008, 0x00000001},
    {"G_8113_1_CFG"                         , 0x00000029, 0x00000001, 0x00000001},
    {"G_8113_1_REMOTE_MIPID"                , 0x0000002a, 0x00000001, 0x00000001},
    {"G_8113_1_REMOTE_MIPID1"               , 0x0000002b, 0x00000001, 0x00000001},
    {"G_8113_1_REMOTE_MIPID2"               , 0x0000002c, 0x00000001, 0x00000001},
    {"G_8113_1_REMOTE_MIPID3"               , 0x0000002d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_VOE_STAT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RX_SEL_OAM_CNT"                       , 0x00000000, 0x00000001, 0x00000001},
    {"RX_OAM_FRM_CNT"                       , 0x00000001, 0x00000001, 0x00000001},
    {"TX_SEL_OAM_CNT"                       , 0x00000002, 0x00000001, 0x00000001},
    {"TX_OAM_FRM_CNT"                       , 0x00000003, 0x00000001, 0x00000001},
    {"CCM_RX_FRM_CNT"                       , 0x00000004, 0x00000001, 0x00000001},
    {"CCM_TX_SEQ_CFG"                       , 0x00000005, 0x00000001, 0x00000001},
    {"CCM_RX_SEQ_CFG"                       , 0x00000006, 0x00000001, 0x00000001},
    {"CCM_RX_WARNING"                       , 0x00000007, 0x00000001, 0x00000001},
    {"CCM_ERR"                              , 0x00000008, 0x00000001, 0x00000001},
    {"CCM_RX_ERR_1"                         , 0x00000009, 0x00000001, 0x00000001},
    {"LBM_TX_TRANSID_CFG"                   , 0x0000000a, 0x00000001, 0x00000001},
    {"LBR_TX_FRM_CNT"                       , 0x0000000b, 0x00000001, 0x00000001},
    {"LBR_RX_TRANSID_CFG"                   , 0x0000000c, 0x00000001, 0x00000001},
    {"LBR_RX_FRM_CNT"                       , 0x0000000d, 0x00000001, 0x00000001},
    {"LBR_RX_TRANSID_ERR_CNT"               , 0x0000000e, 0x00000001, 0x00000001},
    {"DM_PDU_CNT"                           , 0x0000000f, 0x00000001, 0x00000001},
    {"LM_PDU_CNT"                           , 0x00000010, 0x00000001, 0x00000001},
    {"TX_OAM_DISCARD"                       , 0x00000011, 0x00000001, 0x00000001},
    {"RX_OAM_DISCARD"                       , 0x00000012, 0x00000001, 0x00000001},
    {"PDU_EXTRACT"                          , 0x00000013, 0x00000001, 0x00000001},
    {"AUTO_HIT_ME_ONCE"                     , 0x00000014, 0x00000001, 0x00000001},
    {"SYNLM_EXTRACT"                        , 0x00000015, 0x00000001, 0x00000001},
    {"OAM_TX_STICKY"                        , 0x00000016, 0x00000001, 0x00000001},
    {"OAM_RX_STICKY"                        , 0x00000017, 0x00000001, 0x00000001},
    {"OAM_RX_STICKY2"                       , 0x00000018, 0x00000001, 0x00000001},
    {"CCM_STAT"                             , 0x00000019, 0x00000001, 0x00000001},
    {"CCM_STAT_2"                           , 0x0000001a, 0x00000001, 0x00000001},
    {"CCM_RX_LAST"                          , 0x0000001b, 0x00000001, 0x00000001},
    {"AIS_STAT"                             , 0x0000001c, 0x00000001, 0x00000001},
    {"AIS_RX_LAST"                          , 0x0000001d, 0x00000001, 0x00000001},
    {"LCK_STAT"                             , 0x0000001e, 0x00000001, 0x00000001},
    {"LCK_RX_LAST"                          , 0x0000001f, 0x00000001, 0x00000001},
    {"CSF_STAT"                             , 0x00000020, 0x00000001, 0x00000001},
    {"CSF_RX_LAST"                          , 0x00000021, 0x00000001, 0x00000001},
    {"INTR_STICKY"                          , 0x00000022, 0x00000001, 0x00000001},
    {"INTR_ENA"                             , 0x00000023, 0x00000001, 0x00000001},
    {"SLM_TX_FRM_CNT"                       , 0x00000024, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_VOE_STAT_REG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"BLK_STICKY"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_VOE_CCM_LM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CCM_TX_FCB_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"CCM_RX_FCB_CFG"                       , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_VOE_CONTEXT_ANA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CT_OAM_COMMON_ANA"                    , 0x00000000, 0x00000001, 0x00000001},
    {"CT_OAM_COMMON1_ANA"                   , 0x00000001, 0x00000001, 0x00000001},
    {"CT_OAM_INFO_ANA"                      , 0x00000002, 0x00000001, 0x00000001},
    {"CT_OAM_INFO1_ANA"                     , 0x00000003, 0x00000001, 0x00000001},
    {"CT_OAM_CCM_TLV_INFO_ANA"              , 0x00000004, 0x00000001, 0x00000001},
    {"CT_OAM_MPLS_INFO_ANA"                 , 0x00000005, 0x00000001, 0x00000001},
    {"CT_OAM_L3_INFO_ANA"                   , 0x00000006, 0x00000001, 0x00000001},
    {"CT_OAM_DATA_ANA"                      , 0x00000007, 0x00000001, 0x00000001},
    {"CT_OAM_DATA1_ANA"                     , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_VOE_CONTEXT_REW[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CT_OAM_COMMON_REW"                    , 0x00000000, 0x00000001, 0x00000001},
    {"CT_OAM_COMMON1_REW"                   , 0x00000001, 0x00000001, 0x00000001},
    {"CT_OAM_INFO_REW"                      , 0x00000002, 0x00000001, 0x00000001},
    {"CT_OAM_INTO1_REW"                     , 0x00000003, 0x00000001, 0x00000001},
    {"CT_OAM_CCM_TLV_INFO_REW"              , 0x00000004, 0x00000001, 0x00000001},
    {"CT_OAM_MPLS_INFO_REW"                 , 0x00000005, 0x00000001, 0x00000001},
    {"CT_OAM_L3_INFO_REW"                   , 0x00000006, 0x00000001, 0x00000001},
    {"CT_OAM_DATA_REW"                      , 0x00000007, 0x00000001, 0x00000001},
    {"CT_OAM_DATA1_REW"                     , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_VOE_CRC_ERR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LBR_CRC_ERR_CNT"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_ANA_COSID_MAP_CONF[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"COSID_MAP_TABLE_ANA"                  , 0x00000000, 0x00000001, 0x00000001},
    {"COSID_MAP_CFG_ANA"                    , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_REW_COSID_MAP_CONF[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"COSID_MAP_TABLE_REW"                  , 0x00000000, 0x00000001, 0x00000001},
    {"COSID_MAP_CFG_REW"                    , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_PORT_COSID_MAP_CONF[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PORT_RX_COSID_MAP"                    , 0x00000000, 0x00000001, 0x00000001},
    {"PORT_RX_COSID_MAP1"                   , 0x00000001, 0x00000001, 0x00000001},
    {"PORT_TX_COSID_MAP"                    , 0x00000002, 0x00000001, 0x00000001},
    {"PORT_TX_COSID_MAP1"                   , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_SAM_COSID_SEQ_CNT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SAM_LBM_TX_TRANSID"                   , 0x00000000, 0x00000007, 0x00000001},
    {"SAM_LBR_TX_FRM_CNT"                   , 0x00000007, 0x00000007, 0x00000001},
    {"SAM_LBR_RX_FRM_CNT"                   , 0x0000000e, 0x00000007, 0x00000001},
    {"SAM_LBR_RX_TRANSID"                   , 0x00000015, 0x00000007, 0x00000001},
    {"SAM_LBR_RX_TRANSID_ERR_CNT"           , 0x0000001c, 0x00000007, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_RAM_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RAM_INIT"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_COREMEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CM_ADDR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CM_DATA_WR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"CM_DATA_RD"                           , 0x00000002, 0x00000001, 0x00000001},
    {"CM_OP"                                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_VOP[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"COMMON"                               , 0x00011040, 0x00000001, 0x00000062, regs_within_VOP_COMMON},
    {"VOE_CONF_REG"                         , 0x00016800, 0x00000441, 0x00000001, regs_within_VOP_VOE_CONF_REG},
    {"VOE_CONF"                             , 0x00000000, 0x00000441, 0x00000040, regs_within_VOP_VOE_CONF},
    {"VOE_STAT"                             , 0x00020000, 0x00000441, 0x00000040, regs_within_VOP_VOE_STAT},
    {"VOE_STAT_REG"                         , 0x00017000, 0x00000441, 0x00000001, regs_within_VOP_VOE_STAT_REG},
    {"VOE_CCM_LM"                           , 0x00014000, 0x00000441, 0x00000002, regs_within_VOP_VOE_CCM_LM},
#ifndef VTSS_RELEASE
    {"VOE_CONTEXT_ANA"                      , 0x00012000, 0x00000109, 0x00000010, regs_within_VOP_VOE_CONTEXT_ANA},
#endif
#ifndef VTSS_RELEASE
    {"VOE_CONTEXT_REW"                      , 0x00015000, 0x00000087, 0x00000010, regs_within_VOP_VOE_CONTEXT_REW},
#endif
    {"VOE_CRC_ERR"                          , 0x00017800, 0x00000441, 0x00000001, regs_within_VOP_VOE_CRC_ERR},
    {"ANA_COSID_MAP_CONF"                   , 0x00011800, 0x00000400, 0x00000002, regs_within_VOP_ANA_COSID_MAP_CONF},
    {"REW_COSID_MAP_CONF"                   , 0x00013800, 0x00000400, 0x00000002, regs_within_VOP_REW_COSID_MAP_CONF},
    {"PORT_COSID_MAP_CONF"                  , 0x00011200, 0x00000041, 0x00000004, regs_within_VOP_PORT_COSID_MAP_CONF},
    {"SAM_COSID_SEQ_CNT"                    , 0x00016000, 0x00000020, 0x00000040, regs_within_VOP_SAM_COSID_SEQ_CNT},
    {"RAM_CTRL"                             , 0x000110a2, 0x00000001, 0x00000001, regs_within_VOP_RAM_CTRL},
#ifndef VTSS_RELEASE
    {"COREMEM"                              , 0x000110a3, 0x00000001, 0x00000004, regs_within_VOP_COREMEM},
#endif
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_VOP_L3_VOE_CONF_L3[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VOE_COMMON_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"VOE_CTRL_L3"                          , 0x00000001, 0x00000001, 0x00000001},
    {"VOE_MAC_CFG"                          , 0x00000002, 0x00000001, 0x00000001},
    {"VOE_MAC_CFG1"                         , 0x00000003, 0x00000001, 0x00000001},
    {"VOE_IP_CFG"                           , 0x00000004, 0x00000001, 0x00000001},
    {"VOE_IP_CFG1"                          , 0x00000005, 0x00000001, 0x00000001},
    {"VOE_IP_CFG2"                          , 0x00000006, 0x00000001, 0x00000001},
    {"VOE_IP_CFG3"                          , 0x00000007, 0x00000001, 0x00000001},
    {"PEER_IP_SESSION_CFG"                  , 0x00000008, 0x00000003, 0x00000001},
    {"PEER_IP_SESSION_CFG1"                 , 0x0000000b, 0x00000003, 0x00000001},
    {"PEER_IP_SESSION_CFG2"                 , 0x0000000e, 0x00000003, 0x00000001},
    {"PEER_IP_SESSION_CFG3"                 , 0x00000011, 0x00000003, 0x00000001},
    {"UDP_SESSION_CFG"                      , 0x00000014, 0x00000003, 0x00000001},
    {"TCP_CFG"                              , 0x00000017, 0x00000001, 0x00000001},
    {"TWAMP_CFG"                            , 0x00000018, 0x00000001, 0x00000001},
    {"TWAMP_SESSION_CFG"                    , 0x00000019, 0x00000003, 0x00000001},
    {"LOOPBACK_SESSION_CFG"                 , 0x0000001c, 0x00000003, 0x00000001},
    {"LOOPBACK_SESSION_CFG1"                , 0x0000001f, 0x00000003, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_L3_VOE_STAT_L3[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCP_RX_CNT"                           , 0x00000000, 0x00000001, 0x00000001},
    {"TCP_TX_CNT"                           , 0x00000001, 0x00000001, 0x00000001},
    {"UDP_SESSION_RX_CNT"                   , 0x00000002, 0x00000003, 0x00000001},
    {"UDP_SESSION_TX_CNT"                   , 0x00000005, 0x00000003, 0x00000001},
    {"INTR_STICKY_L3"                       , 0x00000008, 0x00000001, 0x00000001},
    {"INTR_ENA_L3"                          , 0x00000009, 0x00000001, 0x00000001},
    {"EXTRACT_L3"                           , 0x0000000a, 0x00000001, 0x00000001},
    {"INTR_STICKY_SESSION_L3"               , 0x0000000b, 0x00000003, 0x00000001},
    {"INTR_ENA_SESSION_L3"                  , 0x0000000e, 0x00000003, 0x00000001},
    {"EXTRACT_SESSION_L3"                   , 0x00000011, 0x00000003, 0x00000001},
    {"TWAMP_RX_SEQ_NUM"                     , 0x00000014, 0x00000003, 0x00000001},
    {"TWAMP_TX_SEQ_NUM"                     , 0x00000017, 0x00000003, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_VOP_L3[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"VOE_CONF_L3"                          , 0x00000000, 0x00000441, 0x00000040, regs_within_VOP_L3_VOE_CONF_L3},
    {"VOE_STAT_L3"                          , 0x00020000, 0x00000441, 0x00000020, regs_within_VOP_L3_VOE_STAT_L3},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_VOP_MPLS_VOE_CONF_MPLS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VOE_COMMON_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"CPU_COPY_CTRL_MPLS"                   , 0x00000001, 0x00000001, 0x00000001},
    {"OAM_HW_CTRL_MPLS"                     , 0x00000002, 0x00000001, 0x00000001},
    {"OAM_CNT_SEL_MPLS"                     , 0x00000003, 0x00000001, 0x00000001},
    {"OAM_CNT_DATA_MPLS"                    , 0x00000004, 0x00000001, 0x00000001},
    {"BFD_CONFIG"                           , 0x00000005, 0x00000001, 0x00000001},
    {"BFD_LOCAL_DISCR_SRC"                  , 0x00000006, 0x00000001, 0x00000001},
    {"BFD_REMOTE_DISCR_SRC"                 , 0x00000007, 0x00000001, 0x00000001},
    {"BFD_LOCAL_DISCR_SINK"                 , 0x00000008, 0x00000001, 0x00000001},
    {"BFD_REMOTE_DISCR_SINK"                , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_MPLS_VOE_STAT_MPLS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RX_CNT_SEL_OAM_MPLS"                  , 0x00000000, 0x00000001, 0x00000001},
    {"RX_CNT_NON_SEL_OAM_MPLS"              , 0x00000001, 0x00000001, 0x00000001},
    {"TX_CNT_SEL_OAM_MPLS"                  , 0x00000002, 0x00000001, 0x00000001},
    {"TX_CNT_NON_SEL_OAM_MPLS"              , 0x00000003, 0x00000001, 0x00000001},
    {"BFD_SRC_INFO"                         , 0x00000004, 0x00000001, 0x00000001},
    {"BFD_SINK_INFO"                        , 0x00000005, 0x00000001, 0x00000001},
    {"BFD_STAT"                             , 0x00000006, 0x00000001, 0x00000001},
    {"BFD_RX_LAST"                          , 0x00000007, 0x00000001, 0x00000001},
    {"INTR_STICKY_MPLS"                     , 0x00000008, 0x00000001, 0x00000001},
    {"INTR_ENA_MPLS"                        , 0x00000009, 0x00000001, 0x00000001},
    {"CPT_RX_STICKY_MPLS"                   , 0x0000000a, 0x00000001, 0x00000001},
    {"PDU_EXTRACT_MPLS"                     , 0x0000000b, 0x00000001, 0x00000001},
    {"BFD_RX_STICKY"                        , 0x0000000c, 0x00000001, 0x00000001},
    {"BFD_TX_STICKY"                        , 0x0000000d, 0x00000001, 0x00000001},
    {"BFD_CC_TX_CNT_REG"                    , 0x0000000e, 0x00000001, 0x00000001},
    {"BFD_CV_TX_CNT_REG"                    , 0x0000000f, 0x00000001, 0x00000001},
    {"BFD_CC_RX_VLD_CNT_REG"                , 0x00000010, 0x00000001, 0x00000001},
    {"BFD_CV_RX_VLD_CNT_REG"                , 0x00000011, 0x00000001, 0x00000001},
    {"BFD_CC_RX_INVLD_CNT_REG"              , 0x00000012, 0x00000001, 0x00000001},
    {"BFD_CV_RX_INVLD_CNT_REG"              , 0x00000013, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_VOP_MPLS[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"VOE_CONF_MPLS"                        , 0x00010000, 0x00000441, 0x00000010, regs_within_VOP_MPLS_VOE_CONF_MPLS},
    {"VOE_STAT_MPLS"                        , 0x00000000, 0x00000441, 0x00000020, regs_within_VOP_MPLS_VOE_STAT_MPLS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_XQS_SYSTEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_CNT_CFG"                         , 0x00000000, 0x00000001, 0x00000001},
    {"MAP_CFG_CFG"                          , 0x00000001, 0x00000001, 0x00000001},
    {"FWD_CTRL"                             , 0x00000002, 0x00000001, 0x00000001},
    {"FWD_DROP_EVENTS"                      , 0x00000003, 0x00000046, 0x00000001},
    {"FWD_STAT_CNT"                         , 0x00000049, 0x00000005, 0x00000001},
    {"FWD_CPU_DROP_CNT"                     , 0x0000004e, 0x00000001, 0x00000001},
    {"FWD_CT_CFG"                           , 0x0000004f, 0x00000041, 0x00000001},
    {"QMAP_PORT_MODE"                       , 0x00000090, 0x00000046, 0x00000001},
    {"QMAP_EACL"                            , 0x000000d6, 0x00000001, 0x00000001},
    {"STAT_CFG"                             , 0x000000d7, 0x00000001, 0x00000001},
    {"MIRROR_CFG"                           , 0x000000d8, 0x00000001, 0x00000001},
    {"CPUQ_DISCARD"                         , 0x000000d9, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_QMAP_VPORT_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QMAP_VPORT_TBL"                       , 0x00000000, 0x00000046, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_QMAP_SE_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QMAP_SE_TBL"                          , 0x00000000, 0x00000001, 0x00000001},
    {"QMAP_CT_ESP"                          , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_QMAP_QOS_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QMAP_QOS_TBL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"QMAP_QOS_SIZE"                        , 0x00000001, 0x00000001, 0x00000001},
    {"DROP_STAT_CTRL"                       , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_QLIMIT_QUEUE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QUEUE_SIZE"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_QLIMIT_SE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QLIMIT_SE_CFG"                        , 0x00000000, 0x00000001, 0x00000001},
    {"QLIMIT_SE_USE"                        , 0x00000001, 0x00000009, 0x00000001},
    {"QLIMIT_CONG_CNT"                      , 0x0000000a, 0x00000009, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_QLIMIT_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QLIMIT_PORT_CFG"                      , 0x00000000, 0x00000046, 0x00000001},
    {"QLIMIT_DP_CFG"                        , 0x00000046, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_QLIMIT_SHR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QLIMIT_SHR_TOP_CFG"                   , 0x00000000, 0x00000001, 0x00000001},
    {"QLIMIT_SHR_ATOP_CFG"                  , 0x00000001, 0x00000001, 0x00000001},
    {"QLIMIT_SHR_CTOP_CFG"                  , 0x00000002, 0x00000001, 0x00000001},
    {"QLIMIT_SHR_QLIM_CFG"                  , 0x00000003, 0x00000001, 0x00000001},
    {"QLIMIT_SHR_QDIV_CFG"                  , 0x00000004, 0x00000001, 0x00000001},
    {"QLIMIT_QUE_CONG_CFG"                  , 0x00000005, 0x00000001, 0x00000001},
    {"QLIMIT_SE_CONG_CFG"                   , 0x00000006, 0x00000001, 0x00000001},
    {"QLIMIT_SHR_QDIVMAX_CFG"               , 0x00000007, 0x00000001, 0x00000001},
    {"QLIMIT_SE_EIR_CFG"                    , 0x00000008, 0x00000001, 0x00000001},
    {"QLIMIT_CONG_CNT_STAT"                 , 0x00000009, 0x00000001, 0x00000001},
    {"QLIMIT_SHR_FILL_STAT"                 , 0x0000000a, 0x00000001, 0x00000001},
    {"QLIMIT_SHR_WM_STAT"                   , 0x0000000b, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_QLIMIT_MON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QLIMIT_MON_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"QLIMIT_CONG_CNT_MAX_STAT"             , 0x00000001, 0x00000001, 0x00000001},
    {"QLIMIT_SHR_FILL_MAX_STAT"             , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_STAT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CNT"                                  , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_XQS[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SYSTEM"                               , 0x0000069c, 0x00000001, 0x000000da, regs_within_XQS_SYSTEM},
    {"QMAP_VPORT_TBL"                       , 0x00000400, 0x00000004, 0x00000080, regs_within_XQS_QMAP_VPORT_TBL},
    {"QMAP_SE_TBL"                          , 0x00000690, 0x00000004, 0x00000002, regs_within_XQS_QMAP_SE_TBL},
    {"QMAP_QOS_TBL"                         , 0x00000680, 0x00000004, 0x00000004, regs_within_XQS_QMAP_QOS_TBL},
    {"QLIMIT_QUEUE"                         , 0x00000698, 0x00000004, 0x00000001, regs_within_XQS_QLIMIT_QUEUE},
    {"QLIMIT_SE"                            , 0x00000600, 0x00000004, 0x00000020, regs_within_XQS_QLIMIT_SE},
    {"QLIMIT_CFG"                           , 0x00000776, 0x00000001, 0x0000004a, regs_within_XQS_QLIMIT_CFG},
    {"QLIMIT_SHR"                           , 0x000007c0, 0x00000004, 0x0000000c, regs_within_XQS_QLIMIT_SHR},
    {"QLIMIT_MON"                           , 0x000007f0, 0x00000004, 0x00000003, regs_within_XQS_QLIMIT_MON},
    {"STAT"                                 , 0x00000000, 0x00000400, 0x00000001, regs_within_XQS_STAT},
    {NULL, 0, 0, 0, NULL}
};
const vtss_symreg_target_t vtss_symreg_targets[] = {
    //target name         , repl, tgt_id    , base_addr                  , register group list
    {"AFI"                ,   -1, 0x00000490, VTSS_IO_OFFSET1(0x01240000), reggrps_within_AFI},
    {"ANA_AC"             ,   -1, 0x00000640, VTSS_IO_OFFSET1(0x01900000), reggrps_within_ANA_AC},
    {"ANA_AC_OAM_MOD"     ,   -1, 0x0000041c, VTSS_IO_OFFSET1(0x01070000), reggrps_within_ANA_AC_OAM_MOD},
    {"ANA_AC_POL"         ,   -1, 0x00000480, VTSS_IO_OFFSET1(0x01200000), reggrps_within_ANA_AC_POL},
    {"ANA_AC_SDLB"        ,   -1, 0x00000540, VTSS_IO_OFFSET1(0x01500000), reggrps_within_ANA_AC_SDLB},
    {"ANA_ACL"            ,   -1, 0x00000414, VTSS_IO_OFFSET1(0x01050000), reggrps_within_ANA_ACL},
    {"ANA_CL"             ,   -1, 0x00000500, VTSS_IO_OFFSET1(0x01400000), reggrps_within_ANA_CL},
    {"ANA_L2"             ,   -1, 0x00000600, VTSS_IO_OFFSET1(0x01800000), reggrps_within_ANA_L2},
    {"ANA_L3"             ,   -1, 0x00000520, VTSS_IO_OFFSET1(0x01480000), reggrps_within_ANA_L3},
    {"ASM"                ,   -1, 0x00000180, VTSS_IO_OFFSET1(0x00600000), reggrps_within_ASM},
    {"CHIP_TOP"           ,   -1, 0x00000408, VTSS_IO_OFFSET1(0x01020000), reggrps_within_CHIP_TOP},
    {"CLKGEN"             ,   -1, 0x00000440, VTSS_IO_OFFSET1(0x01100000), reggrps_within_CLKGEN},
    {"DEV10G"             ,    0, 0x0000001d, VTSS_IO_OFFSET1(0x00074000), reggrps_within_DEV10G},
    {"DEV10G"             ,    1, 0x0000010b, VTSS_IO_OFFSET1(0x0042c000), reggrps_within_DEV10G},
    {"DEV10G"             ,    2, 0x00000020, VTSS_IO_OFFSET1(0x00080000), reggrps_within_DEV10G},
    {"DEV10G"             ,    3, 0x00000023, VTSS_IO_OFFSET1(0x0008c000), reggrps_within_DEV10G},
    {"DEV10G"             ,    4, 0x00000116, VTSS_IO_OFFSET1(0x00458000), reggrps_within_DEV10G},
    {"DEV10G"             ,    5, 0x00000119, VTSS_IO_OFFSET1(0x00464000), reggrps_within_DEV10G},
    {"DEV10G"             ,    6, 0x0000011c, VTSS_IO_OFFSET1(0x00470000), reggrps_within_DEV10G},
    {"DEV10G"             ,    7, 0x0000011f, VTSS_IO_OFFSET1(0x0047c000), reggrps_within_DEV10G},
    {"DEV10G"             ,    8, 0x00000122, VTSS_IO_OFFSET1(0x00488000), reggrps_within_DEV10G},
    {"DEV10G"             ,    9, 0x00000125, VTSS_IO_OFFSET1(0x00494000), reggrps_within_DEV10G},
    {"DEV10G"             ,   10, 0x00000128, VTSS_IO_OFFSET1(0x004a0000), reggrps_within_DEV10G},
    {"DEV10G"             ,   11, 0x0000012b, VTSS_IO_OFFSET1(0x004ac000), reggrps_within_DEV10G},
    {"DEV25G"             ,    0, 0x0000012e, VTSS_IO_OFFSET1(0x004b8000), reggrps_within_DEV10G},
    {"DEV25G"             ,    1, 0x0000003e, VTSS_IO_OFFSET1(0x000f8000), reggrps_within_DEV10G},
    {"DEV25G"             ,    2, 0x00000132, VTSS_IO_OFFSET1(0x004c8000), reggrps_within_DEV10G},
    {"DEV25G"             ,    3, 0x00000042, VTSS_IO_OFFSET1(0x00108000), reggrps_within_DEV10G},
    {"DEV25G"             ,    4, 0x00000046, VTSS_IO_OFFSET1(0x00118000), reggrps_within_DEV10G},
    {"DEV25G"             ,    5, 0x00000136, VTSS_IO_OFFSET1(0x004d8000), reggrps_within_DEV10G},
    {"DEV25G"             ,    6, 0x0000013a, VTSS_IO_OFFSET1(0x004e8000), reggrps_within_DEV10G},
    {"DEV25G"             ,    7, 0x0000013e, VTSS_IO_OFFSET1(0x004f8000), reggrps_within_DEV10G},
    {"DEV2G5"             ,    0, 0x00000001, VTSS_IO_OFFSET1(0x00004000), reggrps_within_DEV1G},
    {"DEV2G5"             ,    1, 0x00000004, VTSS_IO_OFFSET1(0x00010000), reggrps_within_DEV1G},
    {"DEV2G5"             ,    2, 0x00000007, VTSS_IO_OFFSET1(0x0001c000), reggrps_within_DEV1G},
    {"DEV2G5"             ,    3, 0x00000101, VTSS_IO_OFFSET1(0x00404000), reggrps_within_DEV1G},
    {"DEV2G5"             ,    4, 0x00000104, VTSS_IO_OFFSET1(0x00410000), reggrps_within_DEV1G},
    {"DEV2G5"             ,    5, 0x00000107, VTSS_IO_OFFSET1(0x0041c000), reggrps_within_DEV1G},
    {"DEV2G5"             ,    6, 0x0000000a, VTSS_IO_OFFSET1(0x00028000), reggrps_within_DEV1G},
    {"DEV2G5"             ,    7, 0x0000000d, VTSS_IO_OFFSET1(0x00034000), reggrps_within_DEV1G},
    {"DEV2G5"             ,    8, 0x00000010, VTSS_IO_OFFSET1(0x00040000), reggrps_within_DEV1G},
    {"DEV2G5"             ,    9, 0x00000013, VTSS_IO_OFFSET1(0x0004c000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   10, 0x00000016, VTSS_IO_OFFSET1(0x00058000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   11, 0x00000019, VTSS_IO_OFFSET1(0x00064000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   12, 0x0000001c, VTSS_IO_OFFSET1(0x00070000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   13, 0x0000010a, VTSS_IO_OFFSET1(0x00428000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   14, 0x0000001f, VTSS_IO_OFFSET1(0x0007c000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   15, 0x00000022, VTSS_IO_OFFSET1(0x00088000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   16, 0x00000025, VTSS_IO_OFFSET1(0x00094000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   17, 0x00000026, VTSS_IO_OFFSET1(0x00098000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   18, 0x00000027, VTSS_IO_OFFSET1(0x0009c000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   19, 0x00000028, VTSS_IO_OFFSET1(0x000a0000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   20, 0x00000029, VTSS_IO_OFFSET1(0x000a4000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   21, 0x0000002a, VTSS_IO_OFFSET1(0x000a8000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   22, 0x0000002b, VTSS_IO_OFFSET1(0x000ac000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   23, 0x0000002c, VTSS_IO_OFFSET1(0x000b0000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   24, 0x0000010d, VTSS_IO_OFFSET1(0x00434000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   25, 0x0000010e, VTSS_IO_OFFSET1(0x00438000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   26, 0x0000010f, VTSS_IO_OFFSET1(0x0043c000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   27, 0x00000110, VTSS_IO_OFFSET1(0x00440000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   28, 0x00000111, VTSS_IO_OFFSET1(0x00444000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   29, 0x00000112, VTSS_IO_OFFSET1(0x00448000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   30, 0x00000113, VTSS_IO_OFFSET1(0x0044c000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   31, 0x00000114, VTSS_IO_OFFSET1(0x00450000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   32, 0x0000002d, VTSS_IO_OFFSET1(0x000b4000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   33, 0x0000002e, VTSS_IO_OFFSET1(0x000b8000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   34, 0x0000002f, VTSS_IO_OFFSET1(0x000bc000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   35, 0x00000030, VTSS_IO_OFFSET1(0x000c0000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   36, 0x00000031, VTSS_IO_OFFSET1(0x000c4000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   37, 0x00000032, VTSS_IO_OFFSET1(0x000c8000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   38, 0x00000033, VTSS_IO_OFFSET1(0x000cc000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   39, 0x00000034, VTSS_IO_OFFSET1(0x000d0000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   40, 0x00000035, VTSS_IO_OFFSET1(0x000d4000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   41, 0x00000036, VTSS_IO_OFFSET1(0x000d8000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   42, 0x00000037, VTSS_IO_OFFSET1(0x000dc000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   43, 0x00000038, VTSS_IO_OFFSET1(0x000e0000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   44, 0x00000039, VTSS_IO_OFFSET1(0x000e4000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   45, 0x0000003a, VTSS_IO_OFFSET1(0x000e8000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   46, 0x0000003b, VTSS_IO_OFFSET1(0x000ec000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   47, 0x0000003c, VTSS_IO_OFFSET1(0x000f0000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   48, 0x00000115, VTSS_IO_OFFSET1(0x00454000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   49, 0x00000118, VTSS_IO_OFFSET1(0x00460000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   50, 0x0000011b, VTSS_IO_OFFSET1(0x0046c000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   51, 0x0000011e, VTSS_IO_OFFSET1(0x00478000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   52, 0x00000121, VTSS_IO_OFFSET1(0x00484000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   53, 0x00000124, VTSS_IO_OFFSET1(0x00490000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   54, 0x00000127, VTSS_IO_OFFSET1(0x0049c000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   55, 0x0000012a, VTSS_IO_OFFSET1(0x004a8000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   56, 0x0000012d, VTSS_IO_OFFSET1(0x004b4000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   57, 0x0000003d, VTSS_IO_OFFSET1(0x000f4000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   58, 0x00000131, VTSS_IO_OFFSET1(0x004c4000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   59, 0x00000041, VTSS_IO_OFFSET1(0x00104000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   60, 0x00000045, VTSS_IO_OFFSET1(0x00114000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   61, 0x00000135, VTSS_IO_OFFSET1(0x004d4000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   62, 0x00000139, VTSS_IO_OFFSET1(0x004e4000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   63, 0x0000013d, VTSS_IO_OFFSET1(0x004f4000), reggrps_within_DEV1G},
    {"DEV2G5"             ,   64, 0x00000049, VTSS_IO_OFFSET1(0x00124000), reggrps_within_DEV1G},
    {"DEV5G"              ,    0, 0x00000002, VTSS_IO_OFFSET1(0x00008000), reggrps_within_DEV10G},
    {"DEV5G"              ,    1, 0x00000005, VTSS_IO_OFFSET1(0x00014000), reggrps_within_DEV10G},
    {"DEV5G"              ,    2, 0x00000008, VTSS_IO_OFFSET1(0x00020000), reggrps_within_DEV10G},
    {"DEV5G"              ,    3, 0x00000102, VTSS_IO_OFFSET1(0x00408000), reggrps_within_DEV10G},
    {"DEV5G"              ,    4, 0x00000105, VTSS_IO_OFFSET1(0x00414000), reggrps_within_DEV10G},
    {"DEV5G"              ,    5, 0x00000108, VTSS_IO_OFFSET1(0x00420000), reggrps_within_DEV10G},
    {"DEV5G"              ,    6, 0x0000000b, VTSS_IO_OFFSET1(0x0002c000), reggrps_within_DEV10G},
    {"DEV5G"              ,    7, 0x0000000e, VTSS_IO_OFFSET1(0x00038000), reggrps_within_DEV10G},
    {"DEV5G"              ,    8, 0x00000011, VTSS_IO_OFFSET1(0x00044000), reggrps_within_DEV10G},
    {"DEV5G"              ,    9, 0x00000014, VTSS_IO_OFFSET1(0x00050000), reggrps_within_DEV10G},
    {"DEV5G"              ,   10, 0x00000017, VTSS_IO_OFFSET1(0x0005c000), reggrps_within_DEV10G},
    {"DEV5G"              ,   11, 0x0000001a, VTSS_IO_OFFSET1(0x00068000), reggrps_within_DEV10G},
    {"DEV5G"              ,   64, 0x0000004a, VTSS_IO_OFFSET1(0x00128000), reggrps_within_DEV10G},
    {"DEVCPU_GCB"         ,   -1, 0x00000404, VTSS_IO_OFFSET1(0x01010000), reggrps_within_DEVCPU_GCB},
    {"DEVCPU_ORG0"        ,   -1, 0x00000000, VTSS_IO_OFFSET1(0x00000000), reggrps_within_DEVCPU_ORG},
    {"DEVCPU_ORG1"        ,   -1, 0x00000100, VTSS_IO_OFFSET1(0x00400000), reggrps_within_DEVCPU_ORG},
    {"DEVCPU_ORG2"        ,   -1, 0x00000200, VTSS_IO_OFFSET1(0x00800000), reggrps_within_DEVCPU_ORG},
    {"DEVCPU_ORG3"        ,   -1, 0x00000300, VTSS_IO_OFFSET1(0x00c00000), reggrps_within_DEVCPU_ORG},
    {"DEVCPU_ORG4"        ,   -1, 0x00000400, VTSS_IO_OFFSET1(0x01000000), reggrps_within_DEVCPU_ORG},
    {"DEVCPU_PTP"         ,   -1, 0x00000410, VTSS_IO_OFFSET1(0x01040000), reggrps_within_DEVCPU_PTP},
    {"DEVCPU_QS"          ,   -1, 0x0000040c, VTSS_IO_OFFSET1(0x01030000), reggrps_within_DEVCPU_QS},
    {"DSM"                ,   -1, 0x00000141, VTSS_IO_OFFSET1(0x00504000), reggrps_within_DSM},
    {"EACL"               ,   -1, 0x000004b0, VTSS_IO_OFFSET1(0x012c0000), reggrps_within_EACL},
    {"HSCH"               ,   -1, 0x00000560, VTSS_IO_OFFSET1(0x01580000), reggrps_within_HSCH},
    {"HSIOWRAP"           ,   -1, 0x00000142, VTSS_IO_OFFSET1(0x00508000), reggrps_within_HSIOWRAP},
    {"LCPLL28"            ,    1, 0x0000043c, VTSS_IO_OFFSET1(0x010f0000), reggrps_within_LCPLL28},
    {"LRN"                ,   -1, 0x00000418, VTSS_IO_OFFSET1(0x01060000), reggrps_within_LRN},
    {"PCIEPHYWRAP"        ,   -1, 0x00000376, VTSS_IO_OFFSET1(0x00dd8000), reggrps_within_PCIEPHYWRAP},
    {"PCS10G_BR"          ,    0, 0x0000001e, VTSS_IO_OFFSET1(0x00078000), reggrps_within_PCS_10GBASE_R},
    {"PCS10G_BR"          ,    1, 0x0000010c, VTSS_IO_OFFSET1(0x00430000), reggrps_within_PCS_10GBASE_R},
    {"PCS10G_BR"          ,    2, 0x00000021, VTSS_IO_OFFSET1(0x00084000), reggrps_within_PCS_10GBASE_R},
    {"PCS10G_BR"          ,    3, 0x00000024, VTSS_IO_OFFSET1(0x00090000), reggrps_within_PCS_10GBASE_R},
    {"PCS10G_BR"          ,    4, 0x00000117, VTSS_IO_OFFSET1(0x0045c000), reggrps_within_PCS_10GBASE_R},
    {"PCS10G_BR"          ,    5, 0x0000011a, VTSS_IO_OFFSET1(0x00468000), reggrps_within_PCS_10GBASE_R},
    {"PCS10G_BR"          ,    6, 0x0000011d, VTSS_IO_OFFSET1(0x00474000), reggrps_within_PCS_10GBASE_R},
    {"PCS10G_BR"          ,    7, 0x00000120, VTSS_IO_OFFSET1(0x00480000), reggrps_within_PCS_10GBASE_R},
    {"PCS10G_BR"          ,    8, 0x00000123, VTSS_IO_OFFSET1(0x0048c000), reggrps_within_PCS_10GBASE_R},
    {"PCS10G_BR"          ,    9, 0x00000126, VTSS_IO_OFFSET1(0x00498000), reggrps_within_PCS_10GBASE_R},
    {"PCS10G_BR"          ,   10, 0x00000129, VTSS_IO_OFFSET1(0x004a4000), reggrps_within_PCS_10GBASE_R},
    {"PCS10G_BR"          ,   11, 0x0000012c, VTSS_IO_OFFSET1(0x004b0000), reggrps_within_PCS_10GBASE_R},
    {"PCS25G_BR"          ,    0, 0x0000012f, VTSS_IO_OFFSET1(0x004bc000), reggrps_within_PCS_10GBASE_R},
    {"PCS25G_BR"          ,    1, 0x0000003f, VTSS_IO_OFFSET1(0x000fc000), reggrps_within_PCS_10GBASE_R},
    {"PCS25G_BR"          ,    2, 0x00000133, VTSS_IO_OFFSET1(0x004cc000), reggrps_within_PCS_10GBASE_R},
    {"PCS25G_BR"          ,    3, 0x00000043, VTSS_IO_OFFSET1(0x0010c000), reggrps_within_PCS_10GBASE_R},
    {"PCS25G_BR"          ,    4, 0x00000047, VTSS_IO_OFFSET1(0x0011c000), reggrps_within_PCS_10GBASE_R},
    {"PCS25G_BR"          ,    5, 0x00000137, VTSS_IO_OFFSET1(0x004dc000), reggrps_within_PCS_10GBASE_R},
    {"PCS25G_BR"          ,    6, 0x0000013b, VTSS_IO_OFFSET1(0x004ec000), reggrps_within_PCS_10GBASE_R},
    {"PCS25G_BR"          ,    7, 0x0000013f, VTSS_IO_OFFSET1(0x004fc000), reggrps_within_PCS_10GBASE_R},
    {"PCS25G_RSFEC"       ,    0, 0x00000130, VTSS_IO_OFFSET1(0x004c0000), reggrps_within_PCS25G_RSFEC},
    {"PCS25G_RSFEC"       ,    1, 0x00000040, VTSS_IO_OFFSET1(0x00100000), reggrps_within_PCS25G_RSFEC},
    {"PCS25G_RSFEC"       ,    2, 0x00000134, VTSS_IO_OFFSET1(0x004d0000), reggrps_within_PCS25G_RSFEC},
    {"PCS25G_RSFEC"       ,    3, 0x00000044, VTSS_IO_OFFSET1(0x00110000), reggrps_within_PCS25G_RSFEC},
    {"PCS25G_RSFEC"       ,    4, 0x00000048, VTSS_IO_OFFSET1(0x00120000), reggrps_within_PCS25G_RSFEC},
    {"PCS25G_RSFEC"       ,    5, 0x00000138, VTSS_IO_OFFSET1(0x004e0000), reggrps_within_PCS25G_RSFEC},
    {"PCS25G_RSFEC"       ,    6, 0x0000013c, VTSS_IO_OFFSET1(0x004f0000), reggrps_within_PCS25G_RSFEC},
    {"PCS25G_RSFEC"       ,    7, 0x00000140, VTSS_IO_OFFSET1(0x00500000), reggrps_within_PCS25G_RSFEC},
    {"PCS5G_BR"           ,    0, 0x00000003, VTSS_IO_OFFSET1(0x0000c000), reggrps_within_PCS_10GBASE_R},
    {"PCS5G_BR"           ,    1, 0x00000006, VTSS_IO_OFFSET1(0x00018000), reggrps_within_PCS_10GBASE_R},
    {"PCS5G_BR"           ,    2, 0x00000009, VTSS_IO_OFFSET1(0x00024000), reggrps_within_PCS_10GBASE_R},
    {"PCS5G_BR"           ,    3, 0x00000103, VTSS_IO_OFFSET1(0x0040c000), reggrps_within_PCS_10GBASE_R},
    {"PCS5G_BR"           ,    4, 0x00000106, VTSS_IO_OFFSET1(0x00418000), reggrps_within_PCS_10GBASE_R},
    {"PCS5G_BR"           ,    5, 0x00000109, VTSS_IO_OFFSET1(0x00424000), reggrps_within_PCS_10GBASE_R},
    {"PCS5G_BR"           ,    6, 0x0000000c, VTSS_IO_OFFSET1(0x00030000), reggrps_within_PCS_10GBASE_R},
    {"PCS5G_BR"           ,    7, 0x0000000f, VTSS_IO_OFFSET1(0x0003c000), reggrps_within_PCS_10GBASE_R},
    {"PCS5G_BR"           ,    8, 0x00000012, VTSS_IO_OFFSET1(0x00048000), reggrps_within_PCS_10GBASE_R},
    {"PCS5G_BR"           ,    9, 0x00000015, VTSS_IO_OFFSET1(0x00054000), reggrps_within_PCS_10GBASE_R},
    {"PCS5G_BR"           ,   10, 0x00000018, VTSS_IO_OFFSET1(0x00060000), reggrps_within_PCS_10GBASE_R},
    {"PCS5G_BR"           ,   11, 0x0000001b, VTSS_IO_OFFSET1(0x0006c000), reggrps_within_PCS_10GBASE_R},
    {"PCS5G_BR"           ,   64, 0x0000004b, VTSS_IO_OFFSET1(0x0012c000), reggrps_within_PCS_10GBASE_R},
    {"PORT_CONF"          ,   -1, 0x0000004c, VTSS_IO_OFFSET1(0x00130000), reggrps_within_PORT_CONF},
    {"QFWD"               ,   -1, 0x0000042c, VTSS_IO_OFFSET1(0x010b0000), reggrps_within_QFWD},
    {"QRES"               ,   -1, 0x000004a0, VTSS_IO_OFFSET1(0x01280000), reggrps_within_QRES},
    {"QSYS"               ,   -1, 0x00000428, VTSS_IO_OFFSET1(0x010a0000), reggrps_within_QSYS},
    {"REW"                ,   -1, 0x00000580, VTSS_IO_OFFSET1(0x01600000), reggrps_within_REW},
    {"SD_CMU"             ,    0, 0x00000202, VTSS_IO_OFFSET1(0x00808000), reggrps_within_SD10G_CMU_TARGET},
    {"SD_CMU_CFG"         ,    0, 0x00000214, VTSS_IO_OFFSET1(0x00850000), reggrps_within_SD_CMU_NONTERM_TARGET},
    {"SD_CMU"             ,    1, 0x00000204, VTSS_IO_OFFSET1(0x00810000), reggrps_within_SD10G_CMU_TARGET},
    {"SD_CMU_CFG"         ,    1, 0x00000216, VTSS_IO_OFFSET1(0x00858000), reggrps_within_SD_CMU_NONTERM_TARGET},
    {"SD_CMU"             ,    2, 0x00000206, VTSS_IO_OFFSET1(0x00818000), reggrps_within_SD10G_CMU_TARGET},
    {"SD_CMU_CFG"         ,    2, 0x00000218, VTSS_IO_OFFSET1(0x00860000), reggrps_within_SD_CMU_NONTERM_TARGET},
    {"SD_CMU"             ,    3, 0x00000208, VTSS_IO_OFFSET1(0x00820000), reggrps_within_SD10G_CMU_TARGET},
    {"SD_CMU_CFG"         ,    3, 0x0000021a, VTSS_IO_OFFSET1(0x00868000), reggrps_within_SD_CMU_NONTERM_TARGET},
    {"SD_CMU"             ,    4, 0x0000020a, VTSS_IO_OFFSET1(0x00828000), reggrps_within_SD10G_CMU_TARGET},
    {"SD_CMU_CFG"         ,    4, 0x0000021c, VTSS_IO_OFFSET1(0x00870000), reggrps_within_SD_CMU_NONTERM_TARGET},
    {"SD_CMU"             ,    5, 0x0000020c, VTSS_IO_OFFSET1(0x00830000), reggrps_within_SD10G_CMU_TARGET},
    {"SD_CMU_CFG"         ,    5, 0x0000021e, VTSS_IO_OFFSET1(0x00878000), reggrps_within_SD_CMU_NONTERM_TARGET},
    {"SD_CMU"             ,    6, 0x0000020e, VTSS_IO_OFFSET1(0x00838000), reggrps_within_SD10G_CMU_TARGET},
    {"SD_CMU_CFG"         ,    6, 0x00000220, VTSS_IO_OFFSET1(0x00880000), reggrps_within_SD_CMU_NONTERM_TARGET},
    {"SD_CMU"             ,    7, 0x00000210, VTSS_IO_OFFSET1(0x00840000), reggrps_within_SD10G_CMU_TARGET},
    {"SD_CMU_CFG"         ,    7, 0x00000222, VTSS_IO_OFFSET1(0x00888000), reggrps_within_SD_CMU_NONTERM_TARGET},
    {"SD_CMU"             ,    8, 0x00000212, VTSS_IO_OFFSET1(0x00848000), reggrps_within_SD10G_CMU_TARGET},
    {"SD_CMU_CFG"         ,    8, 0x00000224, VTSS_IO_OFFSET1(0x00890000), reggrps_within_SD_CMU_TERM_TARGET},
    {"SD_CMU"             ,    9, 0x00000302, VTSS_IO_OFFSET1(0x00c08000), reggrps_within_SD10G_CMU_TARGET},
    {"SD_CMU_CFG"         ,    9, 0x0000030c, VTSS_IO_OFFSET1(0x00c30000), reggrps_within_SD_CMU_TERM_TARGET},
    {"SD_CMU"             ,   10, 0x00000304, VTSS_IO_OFFSET1(0x00c10000), reggrps_within_SD10G_CMU_TARGET},
    {"SD_CMU_CFG"         ,   10, 0x0000030e, VTSS_IO_OFFSET1(0x00c38000), reggrps_within_SD_CMU_NONTERM_TARGET},
    {"SD_CMU"             ,   11, 0x00000306, VTSS_IO_OFFSET1(0x00c18000), reggrps_within_SD10G_CMU_TARGET},
    {"SD_CMU_CFG"         ,   11, 0x00000310, VTSS_IO_OFFSET1(0x00c40000), reggrps_within_SD_CMU_NONTERM_TARGET},
    {"SD_CMU"             ,   12, 0x00000308, VTSS_IO_OFFSET1(0x00c20000), reggrps_within_SD10G_CMU_TARGET},
    {"SD_CMU_CFG"         ,   12, 0x00000312, VTSS_IO_OFFSET1(0x00c48000), reggrps_within_SD_CMU_NONTERM_TARGET},
    {"SD_CMU"             ,   13, 0x0000030a, VTSS_IO_OFFSET1(0x00c28000), reggrps_within_SD10G_CMU_TARGET},
    {"SD_CMU_CFG"         ,   13, 0x00000314, VTSS_IO_OFFSET1(0x00c50000), reggrps_within_SD_CMU_NONTERM_TARGET},
    {"SD6G_LANE"          ,    0, 0x00000226, VTSS_IO_OFFSET1(0x00898000), reggrps_within_SD10G_LANE_TARGET},
    {"SD6G_LANE"          ,    1, 0x00000228, VTSS_IO_OFFSET1(0x008a0000), reggrps_within_SD10G_LANE_TARGET},
    {"SD6G_LANE"          ,    2, 0x0000022a, VTSS_IO_OFFSET1(0x008a8000), reggrps_within_SD10G_LANE_TARGET},
    {"SD6G_LANE"          ,    3, 0x0000022c, VTSS_IO_OFFSET1(0x008b0000), reggrps_within_SD10G_LANE_TARGET},
    {"SD6G_LANE"          ,    4, 0x0000022e, VTSS_IO_OFFSET1(0x008b8000), reggrps_within_SD10G_LANE_TARGET},
    {"SD6G_LANE"          ,    5, 0x00000230, VTSS_IO_OFFSET1(0x008c0000), reggrps_within_SD10G_LANE_TARGET},
    {"SD6G_LANE"          ,    6, 0x00000232, VTSS_IO_OFFSET1(0x008c8000), reggrps_within_SD10G_LANE_TARGET},
    {"SD6G_LANE"          ,    7, 0x00000234, VTSS_IO_OFFSET1(0x008d0000), reggrps_within_SD10G_LANE_TARGET},
    {"SD6G_LANE"          ,    8, 0x00000236, VTSS_IO_OFFSET1(0x008d8000), reggrps_within_SD10G_LANE_TARGET},
    {"SD6G_LANE"          ,    9, 0x00000238, VTSS_IO_OFFSET1(0x008e0000), reggrps_within_SD10G_LANE_TARGET},
    {"SD6G_LANE"          ,   10, 0x0000023a, VTSS_IO_OFFSET1(0x008e8000), reggrps_within_SD10G_LANE_TARGET},
    {"SD6G_LANE"          ,   11, 0x0000023c, VTSS_IO_OFFSET1(0x008f0000), reggrps_within_SD10G_LANE_TARGET},
    {"SD6G_LANE"          ,   12, 0x0000023e, VTSS_IO_OFFSET1(0x008f8000), reggrps_within_SD10G_LANE_TARGET},
    {"SD10G_LANE"         ,    0, 0x00000240, VTSS_IO_OFFSET1(0x00900000), reggrps_within_SD10G_LANE_TARGET},
    {"SD10G_LANE"         ,    1, 0x00000242, VTSS_IO_OFFSET1(0x00908000), reggrps_within_SD10G_LANE_TARGET},
    {"SD10G_LANE"         ,    2, 0x00000244, VTSS_IO_OFFSET1(0x00910000), reggrps_within_SD10G_LANE_TARGET},
    {"SD10G_LANE"         ,    3, 0x00000246, VTSS_IO_OFFSET1(0x00918000), reggrps_within_SD10G_LANE_TARGET},
    {"SD6G_KR"            ,    0, 0x00000248, VTSS_IO_OFFSET1(0x00920000), reggrps_within_IP_KRANEG},
    {"SD6G_KR"            ,    1, 0x0000024a, VTSS_IO_OFFSET1(0x00928000), reggrps_within_IP_KRANEG},
    {"SD6G_KR"            ,    2, 0x0000024c, VTSS_IO_OFFSET1(0x00930000), reggrps_within_IP_KRANEG},
    {"SD6G_KR"            ,    3, 0x0000024e, VTSS_IO_OFFSET1(0x00938000), reggrps_within_IP_KRANEG},
    {"SD6G_KR"            ,    4, 0x00000250, VTSS_IO_OFFSET1(0x00940000), reggrps_within_IP_KRANEG},
    {"SD6G_KR"            ,    5, 0x00000252, VTSS_IO_OFFSET1(0x00948000), reggrps_within_IP_KRANEG},
    {"SD6G_KR"            ,    6, 0x00000254, VTSS_IO_OFFSET1(0x00950000), reggrps_within_IP_KRANEG},
    {"SD6G_KR"            ,    7, 0x00000256, VTSS_IO_OFFSET1(0x00958000), reggrps_within_IP_KRANEG},
    {"SD6G_KR"            ,    8, 0x00000258, VTSS_IO_OFFSET1(0x00960000), reggrps_within_IP_KRANEG},
    {"SD6G_KR"            ,    9, 0x0000025a, VTSS_IO_OFFSET1(0x00968000), reggrps_within_IP_KRANEG},
    {"SD6G_KR"            ,   10, 0x0000025c, VTSS_IO_OFFSET1(0x00970000), reggrps_within_IP_KRANEG},
    {"SD6G_KR"            ,   11, 0x0000025e, VTSS_IO_OFFSET1(0x00978000), reggrps_within_IP_KRANEG},
    {"SD6G_KR"            ,   12, 0x00000260, VTSS_IO_OFFSET1(0x00980000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,    0, 0x00000262, VTSS_IO_OFFSET1(0x00988000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,    1, 0x00000264, VTSS_IO_OFFSET1(0x00990000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,    2, 0x00000266, VTSS_IO_OFFSET1(0x00998000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,    3, 0x00000268, VTSS_IO_OFFSET1(0x009a0000), reggrps_within_IP_KRANEG},
    {"SD_LANE"            ,    0, 0x0000026a, VTSS_IO_OFFSET1(0x009a8000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,    1, 0x0000026c, VTSS_IO_OFFSET1(0x009b0000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,    2, 0x0000026e, VTSS_IO_OFFSET1(0x009b8000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,    3, 0x00000270, VTSS_IO_OFFSET1(0x009c0000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,    4, 0x00000272, VTSS_IO_OFFSET1(0x009c8000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,    5, 0x00000274, VTSS_IO_OFFSET1(0x009d0000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,    6, 0x00000276, VTSS_IO_OFFSET1(0x009d8000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,    7, 0x00000278, VTSS_IO_OFFSET1(0x009e0000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,    8, 0x0000027a, VTSS_IO_OFFSET1(0x009e8000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,    9, 0x0000027c, VTSS_IO_OFFSET1(0x009f0000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,   10, 0x0000027e, VTSS_IO_OFFSET1(0x009f8000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,   11, 0x00000280, VTSS_IO_OFFSET1(0x00a00000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,   12, 0x00000282, VTSS_IO_OFFSET1(0x00a08000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,   13, 0x00000284, VTSS_IO_OFFSET1(0x00a10000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,   14, 0x00000286, VTSS_IO_OFFSET1(0x00a18000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,   15, 0x00000288, VTSS_IO_OFFSET1(0x00a20000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,   16, 0x0000028a, VTSS_IO_OFFSET1(0x00a28000), reggrps_within_SD_LANE_TARGET},
    {"SD10G_LANE"         ,    4, 0x00000316, VTSS_IO_OFFSET1(0x00c58000), reggrps_within_SD10G_LANE_TARGET},
    {"SD10G_LANE"         ,    5, 0x00000318, VTSS_IO_OFFSET1(0x00c60000), reggrps_within_SD10G_LANE_TARGET},
    {"SD10G_LANE"         ,    6, 0x0000031a, VTSS_IO_OFFSET1(0x00c68000), reggrps_within_SD10G_LANE_TARGET},
    {"SD10G_LANE"         ,    7, 0x0000031c, VTSS_IO_OFFSET1(0x00c70000), reggrps_within_SD10G_LANE_TARGET},
    {"SD10G_LANE"         ,    8, 0x0000031e, VTSS_IO_OFFSET1(0x00c78000), reggrps_within_SD10G_LANE_TARGET},
    {"SD10G_LANE"         ,    9, 0x00000320, VTSS_IO_OFFSET1(0x00c80000), reggrps_within_SD10G_LANE_TARGET},
    {"SD10G_LANE"         ,   10, 0x00000322, VTSS_IO_OFFSET1(0x00c88000), reggrps_within_SD10G_LANE_TARGET},
    {"SD10G_LANE"         ,   11, 0x00000324, VTSS_IO_OFFSET1(0x00c90000), reggrps_within_SD10G_LANE_TARGET},
    {"SD10G_KR"           ,    4, 0x00000336, VTSS_IO_OFFSET1(0x00cd8000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,    5, 0x00000338, VTSS_IO_OFFSET1(0x00ce0000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,    6, 0x0000033a, VTSS_IO_OFFSET1(0x00ce8000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,    7, 0x0000033c, VTSS_IO_OFFSET1(0x00cf0000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,    8, 0x0000033e, VTSS_IO_OFFSET1(0x00cf8000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,    9, 0x00000340, VTSS_IO_OFFSET1(0x00d00000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,   10, 0x00000342, VTSS_IO_OFFSET1(0x00d08000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,   11, 0x00000344, VTSS_IO_OFFSET1(0x00d10000), reggrps_within_IP_KRANEG},
    {"SD_LANE"            ,   17, 0x00000356, VTSS_IO_OFFSET1(0x00d58000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,   18, 0x00000358, VTSS_IO_OFFSET1(0x00d60000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,   19, 0x0000035a, VTSS_IO_OFFSET1(0x00d68000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,   20, 0x0000035c, VTSS_IO_OFFSET1(0x00d70000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,   21, 0x0000035e, VTSS_IO_OFFSET1(0x00d78000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,   22, 0x00000360, VTSS_IO_OFFSET1(0x00d80000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,   23, 0x00000362, VTSS_IO_OFFSET1(0x00d88000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,   24, 0x00000364, VTSS_IO_OFFSET1(0x00d90000), reggrps_within_SD_LANE_TARGET},
    {"SD25G_LANE"         ,    0, 0x00000326, VTSS_IO_OFFSET1(0x00c98000), reggrps_within_SD25G_TARGET},
    {"SD25G_LANE"         ,    1, 0x00000328, VTSS_IO_OFFSET1(0x00ca0000), reggrps_within_SD25G_TARGET},
    {"SD25G_LANE"         ,    2, 0x0000032a, VTSS_IO_OFFSET1(0x00ca8000), reggrps_within_SD25G_TARGET},
    {"SD25G_LANE"         ,    3, 0x0000032c, VTSS_IO_OFFSET1(0x00cb0000), reggrps_within_SD25G_TARGET},
    {"SD25G_LANE"         ,    4, 0x0000032e, VTSS_IO_OFFSET1(0x00cb8000), reggrps_within_SD25G_TARGET},
    {"SD25G_LANE"         ,    5, 0x00000330, VTSS_IO_OFFSET1(0x00cc0000), reggrps_within_SD25G_TARGET},
    {"SD25G_LANE"         ,    6, 0x00000332, VTSS_IO_OFFSET1(0x00cc8000), reggrps_within_SD25G_TARGET},
    {"SD25G_LANE"         ,    7, 0x00000334, VTSS_IO_OFFSET1(0x00cd0000), reggrps_within_SD25G_TARGET},
    {"SD10G_KR"           ,   12, 0x00000346, VTSS_IO_OFFSET1(0x00d18000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,   13, 0x00000348, VTSS_IO_OFFSET1(0x00d20000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,   14, 0x0000034a, VTSS_IO_OFFSET1(0x00d28000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,   15, 0x0000034c, VTSS_IO_OFFSET1(0x00d30000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,   16, 0x0000034e, VTSS_IO_OFFSET1(0x00d38000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,   17, 0x00000350, VTSS_IO_OFFSET1(0x00d40000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,   18, 0x00000352, VTSS_IO_OFFSET1(0x00d48000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,   19, 0x00000354, VTSS_IO_OFFSET1(0x00d50000), reggrps_within_IP_KRANEG},
    {"SD_LANE"            ,   25, 0x00000366, VTSS_IO_OFFSET1(0x00d98000), reggrps_within_SD25G_CFG_TARGET},
    {"SD_LANE"            ,   26, 0x00000368, VTSS_IO_OFFSET1(0x00da0000), reggrps_within_SD25G_CFG_TARGET},
    {"SD_LANE"            ,   27, 0x0000036a, VTSS_IO_OFFSET1(0x00da8000), reggrps_within_SD25G_CFG_TARGET},
    {"SD_LANE"            ,   28, 0x0000036c, VTSS_IO_OFFSET1(0x00db0000), reggrps_within_SD25G_CFG_TARGET},
    {"SD_LANE"            ,   29, 0x0000036e, VTSS_IO_OFFSET1(0x00db8000), reggrps_within_SD25G_CFG_TARGET},
    {"SD_LANE"            ,   30, 0x00000370, VTSS_IO_OFFSET1(0x00dc0000), reggrps_within_SD25G_CFG_TARGET},
    {"SD_LANE"            ,   31, 0x00000372, VTSS_IO_OFFSET1(0x00dc8000), reggrps_within_SD25G_CFG_TARGET},
    {"SD_LANE"            ,   32, 0x00000374, VTSS_IO_OFFSET1(0x00dd0000), reggrps_within_SD25G_CFG_TARGET},
    {"SDPCIE_PMA"         ,   -1, 0x00000378, VTSS_IO_OFFSET1(0x00de0000), reggrps_within_SDPCIE_PMA},
    {"VCAP_ES0"           ,   -1, 0x00000438, VTSS_IO_OFFSET1(0x010e0000), reggrps_within_VCAP_ES0},
    {"VCAP_ES2"           ,   -1, 0x00000434, VTSS_IO_OFFSET1(0x010d0000), reggrps_within_VCAP_ES2},
    {"VCAP_IP6PFX"        ,   -1, 0x00000424, VTSS_IO_OFFSET1(0x01090000), reggrps_within_VCAP_IP6PFX},
    {"VCAP_SUPER"         ,   -1, 0x00000420, VTSS_IO_OFFSET1(0x01080000), reggrps_within_VCAP_SUPER},
    {"VOP"                ,   -1, 0x00000680, VTSS_IO_OFFSET1(0x01a00000), reggrps_within_VOP},
    {"VOP_L3"             ,   -1, 0x000006c0, VTSS_IO_OFFSET1(0x01b00000), reggrps_within_VOP_L3},
    {"VOP_MPLS"           ,   -1, 0x000005a0, VTSS_IO_OFFSET1(0x01680000), reggrps_within_VOP_MPLS},
    {"XQS"                ,   -1, 0x00000430, VTSS_IO_OFFSET1(0x010c0000), reggrps_within_XQS},
};

#define SYMREG_REPL_CNT_MAX 8192
#define SYMREG_NAME_LEN_MAX 33

int symreg_targets_cnt = sizeof(vtss_symreg_targets) / sizeof(vtss_symreg_targets[0]);
