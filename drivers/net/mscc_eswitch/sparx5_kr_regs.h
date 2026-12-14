/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Sparx5 clause-73 autonegotiation / clause-72 KR training block (IP_KRANEG)
 *
 * Copyright (c) 2026 Microchip Technology Inc.
 *
 * One block per KR-capable serdes; chip ports 56-63 use instances 12-19.
 * Offsets are byte offsets from the block base. The register file is two
 * groups: the clause-45 style registers from 0x0000, and the vendor registers
 * from 0x4000.
 */

#ifndef _SPARX5_KR_REGS_H_
#define _SPARX5_KR_REGS_H_

#include <linux/bitfield.h>

/* Clause-45 style group */
#define KR_AN_CFG0			0x0000
#define KR_AN_CFG0_AN_RESET		BIT(15)
#define KR_AN_CFG0_NPCTL		BIT(13)
#define KR_AN_CFG0_AN_ENABLE		BIT(12)
#define KR_AN_CFG0_AN_RESTART		BIT(9)

#define KR_AN_STS0			0x0004
#define KR_AN_STS0_PARDETFLT		BIT(9)
#define KR_AN_STS0_NPSTAT		BIT(7)
#define KR_AN_STS0_PG_RCVD		BIT(6)
#define KR_AN_STS0_AN_COMPLETE		BIT(5)
#define KR_AN_STS0_REM_FLT		BIT(4)
#define KR_AN_STS0_AN_ABLE		BIT(3)
#define KR_AN_STS0_LINKSTAT		BIT(2)
#define KR_AN_STS0_AN_LP_ABLE		BIT(0)

/* Local base page, three 16-bit words */
#define KR_LD_ADV0			0x0040
#define KR_LD_ADV1			0x0044
#define KR_LD_ADV2			0x0048

/* Link partner base page */
#define KR_LP_BP0			0x004c
#define KR_LP_BP1			0x0050
#define KR_LP_BP2			0x0054

/* Resolved abilities of the negotiated base page */
#define KR_BP_ETH_STS			0x00c0
#define KR_BP_ETH_STS_25G_KR		BIT(13)
#define KR_BP_ETH_STS_25G_KR_S		BIT(12)
#define KR_BP_ETH_STS_RS_FEC		BIT(7)
#define KR_BP_ETH_STS_R_FEC		BIT(4)
#define KR_BP_ETH_STS_10G_KR		BIT(3)
#define KR_BP_ETH_STS_1G_KX		BIT(1)

#define KR_PMD_CTRL			0x0658
#define KR_PMD_CTRL_TR_ENABLE		BIT(1)
#define KR_PMD_CTRL_TR_RESTART		BIT(0)

#define KR_PMD_STS			0x065c
#define KR_PMD_STS_TR_FAIL		BIT(3)
#define KR_PMD_STS_STPROT		BIT(2)
#define KR_PMD_STS_FRLOCK		BIT(1)
#define KR_PMD_STS_RCVR_RDY		BIT(0)

/* Clause-72 training frames */
#define KR_LP_COEF_UPD			0x0660
#define KR_LP_STS_RPT			0x0664
#define KR_LD_COEF_UPD			0x0668
#define KR_LD_STS_RPT			0x066c
#define KR_LD_STS_RCVR_RDY		BIT(15)		/* in a status report */

/* Vendor group */
#define KR_AN_CFG1			0x4000
#define KR_AN_CFG1_TMR_DVDR		GENMASK(13, 10)
#define KR_AN_CFG1_ABDET_CLR		BIT(9)
#define KR_AN_CFG1_AN_SM_HIST_CLR	BIT(8)
#define KR_AN_CFG1_TR_DISABLE		BIT(6)
#define KR_AN_CFG1_RATE			GENMASK(3, 0)

#define KR_LP_TMR			0x4060
#define KR_WT_TMR			0x4090
#define KR_MW_TMR			0x4098
#define KR_GEN0_TMR			0x40a0

/*
 * Neither AN_HIST nor the AN_SM state field is in the published register
 * description; both are used by the reference software and read back
 * sensibly. Diagnostic use only.
 */
#define KR_AN_HIST			0x40c0

#define KR_AN_SM			0x40c4
#define KR_AN_SM_ABDET_CNT		GENMASK(7, 4)
#define KR_AN_SM_STATE			GENMASK(3, 0)

#define KR_AN_STS1			0x40c8
#define KR_AN_STS1_KR_ACTV		BIT(8)
#define KR_AN_STS1_SYNC8B10B		BIT(7)
#define KR_AN_STS1_SYNC10G		BIT(6)
#define KR_AN_STS1_NONCE_MATCH		BIT(5)
#define KR_AN_STS1_INCP_LINK		BIT(4)
#define KR_AN_STS1_LINK_HCD		GENMASK(3, 0)

#define KR_FW_MSG			0x4100
#define KR_FW_MSG_TR_DONE		BIT(4)
#define KR_FW_MSG_LDCOEF_VLD		BIT(3)
#define KR_FW_MSG_LDSTAT_VLD		BIT(2)
#define KR_FW_MSG_NP_LOADED		BIT(1)
#define KR_FW_MSG_RATE_DONE		BIT(0)

#define KR_FW_REQ			0x4104
#define KR_FW_REQ_BER_EN		BIT(12)
#define KR_FW_REQ_GEN0_TMR_START	BIT(10)
#define KR_FW_REQ_WT_START		BIT(9)
#define KR_FW_REQ_MW_START		BIT(8)

/* Event vector and its mask; write a vector back to clear those bits */
#define KR_IRQ_VEC			0x4108
#define KR_IRQ_MASK			0x410c
#define KR_IRQ_NP_REQ			BIT(31)
#define KR_IRQ_ACK_FINISH		BIT(30)
#define KR_IRQ_ACTV			BIT(29)
#define KR_IRQ_LPSVALID			BIT(28)
#define KR_IRQ_LPCVALID			BIT(27)
#define KR_IRQ_WT_DONE			BIT(26)
#define KR_IRQ_MW_DONE			BIT(25)
#define KR_IRQ_BER_BUSY_0		BIT(24)
#define KR_IRQ_BER_BUSY_1		BIT(23)
#define KR_IRQ_REM_RDY_0		BIT(22)
#define KR_IRQ_REM_RDY_1		BIT(21)
#define KR_IRQ_FRLOCK_0			BIT(20)
#define KR_IRQ_FRLOCK_1			BIT(19)
#define KR_IRQ_DME_VIOL_0		BIT(18)
#define KR_IRQ_DME_VIOL_1		BIT(17)
#define KR_IRQ_AN_XMIT_DISABLE		BIT(16)
#define KR_IRQ_TRAIN			BIT(15)
#define KR_IRQ_RATE_DET			BIT(14)
#define KR_IRQ_CMPL_ACK			BIT(13)
#define KR_IRQ_AN_GOOD			BIT(12)
#define KR_IRQ_LINK_FAIL		BIT(11)
#define KR_IRQ_ABD_FAIL			BIT(10)
#define KR_IRQ_ACK_FAIL			BIT(9)
#define KR_IRQ_NP_FAIL			BIT(8)
#define KR_IRQ_NP_RX			BIT(7)
#define KR_IRQ_INCP_LINK		BIT(6)
#define KR_IRQ_GEN0_DONE		BIT(5)
#define KR_IRQ_GEN1_DONE		BIT(4)
/* Low nibble: the rate the state machine has resolved, KR_RATE_* below */
#define KR_IRQ_AN_RATE			GENMASK(3, 0)

#define KR_CLK_EN			0x4400

/* Bit 8 holds the link-break timer while the port changes rate */
#define KR_TMR_HOLD			0x4404
#define KR_TMR_HOLD_LINK_BREAK		BIT(8)

#define KR_TR_CFG0			0x4408
#define KR_TR_CFG0_PRBS_SEL		GENMASK(19, 17)
#define KR_TR_CFG0_PRBS_SEED		GENMASK(16, 6)

#define KR_FRCNT_BER			0x440c
#define KR_TR_ERRCNT			0x4414

/* AN_CFG1.RATE and the IRQ_VEC rate nibble */
#define KR_RATE_25G			7
#define KR_RATE_25G_S			8
#define KR_RATE_10G			9
#define KR_RATE_1G			13

#endif /* _SPARX5_KR_REGS_H_ */
