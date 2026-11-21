/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Copyright (C) 2026 Thalles Campagnani */
/*
 * SpacemiT K1 LPDDR4/4X controller, PHY, PI engine and DDR PMU register map.
 * Every value below is taken from cleanroom/docs (03..08, 20, 25..31).
 */
#ifndef K1_DDRT_REGS_H
#define K1_DDRT_REGS_H

#include <stdint.h>

/* MC, offsets from ddr */
#define K1_MC_STATUS ((uint32_t)(0x0008))
#define K1_MC_USER0 ((uint32_t)(0x0020))	/* init, ZQCAL, SR */
#define K1_MC_CA_CMD ((uint32_t)(0x0024))	/* MR read/write */
#define K1_MC_MISC ((uint32_t)(0x0028))	/* CA on/off port */
#define K1_MC_CTL0 ((uint32_t)(0x0044))
#define K1_MC_TBL_INDEX ((uint32_t)(0x0070))	/* DFC table port */
#define K1_MC_TBL_DATA ((uint32_t)(0x0074))
#define K1_MC_TBL_ADDR ((uint32_t)(0x0078))
#define K1_MC_DFC_PRE ((uint32_t)(0x0148))
#define K1_MC_CS0_MAP ((uint32_t)(0x0200))
#define K1_MC_CS1_MAP ((uint32_t)(0x0208))
#define K1_MC_CS1_HI ((uint32_t)(0x020c))
#define K1_MC_CS0_GEOM ((uint32_t)(0x0220))
#define K1_MC_CS1_GEOM ((uint32_t)(0x0224))
#define K1_MC_IO_PU ((uint32_t)(0x02c8))
#define K1_MC_FREQ ((uint32_t)(0x0304))
#define K1_MC_FREQ_AUX ((uint32_t)(0x0308))
#define K1_MC_TXVREF ((uint32_t)(0x030c))
#define K1_MC_DS0 ((uint32_t)(0x0310))
#define K1_MC_DS1 ((uint32_t)(0x0314))
#define K1_MC_MR_DATA ((uint32_t)(0x0370))
#define K1_MC_REFRESH0 ((uint32_t)(0x0380))
#define K1_MC_REFRESH1 ((uint32_t)(0x0384))
#define K1_MC_REFRESH2 ((uint32_t)(0x0388))
#define K1_MC_WDQS ((uint32_t)(0x0400))
#define K1_MC_PI_CMD ((uint32_t)(0x13d0))
#define K1_MC_PI_CFG ((uint32_t)(0x13e0))
#define K1_MC_PI_WL_CFG ((uint32_t)(0x13e8))
#define K1_MC_PI_RD_CFG ((uint32_t)(0x13ec))
#define K1_MC_PI_WR_CFG ((uint32_t)(0x13f8))
#define K1_MC_PI_STATUS ((uint32_t)(0x13fc))

/* PHY: phy = ddr + K1_PHY_OFF, slice = phy + (boot_pp << K1_PHY_SLICE_SHIFT) */
#define K1_PHY_OFF ((uint32_t)(0x40000))
#define K1_PHY_SLICE_SHIFT ((uint32_t)(14))
#define K1_PHY_CS_SHIFT ((uint32_t)(8))
#define K1_PHY_OTHER ((uint32_t)(0x10000))
#define K1_PHY_OTHER_24 ((uint32_t)(0x10024))
#define K1_PHY_INIT ((uint32_t)(0x10028))
#define K1_PHY_MARK_CMD ((uint32_t)(0x10100))	/* DFC markers */
#define K1_PHY_MARK_DATA ((uint32_t)(0x10104))
#define K1_PHY_MARK_ADDR ((uint32_t)(0x10108))
#define K1_PHY_TRAIN_STAT ((uint32_t)(0x18000))
#define K1_PHY_HARVEST_RX ((uint32_t)(0x18200))
#define K1_PHY_HARVEST_TX ((uint32_t)(0x18300))
#define K1_PHY_HARVEST_DM ((uint32_t)(0x20))	/* after the 8 DQ words */

/* per-slice: COMMON of subPHY A at +0x3000, of subPHY B at +0x3200 */
#define K1_SLICE_COMMON0 ((uint32_t)(0x3000))
#define K1_SLICE_COMMON1 ((uint32_t)(0x3200))
#define K1_SLICE_VREF0 ((uint32_t)(0x3004))
#define K1_SLICE_VREF1 ((uint32_t)(0x3204))
#define K1_PHY_COMMON_A0_30 ((uint32_t)(0x3030))	/* slice 0, subPHY A only */
#define K1_SLICE_DQ_CS0B0 ((uint32_t)(0x0064))	/* byte 0 of CS0 only */

/* per byte block (32 words) */
#define K1_BYTE_TX_DQ ((uint32_t)(0x00))
#define K1_BYTE_TX_DM ((uint32_t)(0x20))
#define K1_BYTE_WL ((uint32_t)(0x24))
#define K1_BYTE_RX_DQ ((uint32_t)(0x30))
#define K1_BYTE_GATE ((uint32_t)(0x70))

#define K1_PHY_INIT_VAL ((uint32_t)(512))

#define K1_N_BYTES ((uint32_t)(4))
#define K1_N_LANES ((uint32_t)(8))
#define K1_N_DQ ((uint32_t)(32))
#define K1_N_VREF ((uint32_t)(16))
#define K1_MAX_CS ((uint32_t)(2))
#define K1_MAX_PP ((uint32_t)(3))

#define K1_RX_DLY_MASK ((uint32_t)(31))
#define K1_TX_DLY_MASK ((uint32_t)(63))

/* PHY_STATUS (phy + 0x18000) error bits */
#define K1_ST_WL ((uint32_t)(1u << 1))
#define K1_ST_RL ((uint32_t)(1u << 2))
#define K1_ST_WDQ ((uint32_t)(1u << 3))
#define K1_ST_RGATE ((uint32_t)(1u << 4))

/* COMMON Vref word */
#define K1_VREF_BIT4 ((uint32_t)(1u << 4))
#define K1_VREF_LO_MASK ((uint32_t)(0xffff))

/* PI operations; the command is op | (cs << 24) with a 1-based cs */
#define K1_PI_OP_WL ((uint32_t)(0x10400000))
#define K1_PI_OP_RGATE ((uint32_t)(0x10100000))
#define K1_PI_OP_RD ((uint32_t)(0x10200000))
#define K1_PI_OP_WR ((uint32_t)(0x10080000))
#define K1_PI_CS_SHIFT ((uint32_t)(24))

#define K1_PI_DONE_WL ((uint32_t)(0x01))
#define K1_PI_DONE_RGATE ((uint32_t)(0x02))
#define K1_PI_DONE_RD ((uint32_t)(0x06))
#define K1_PI_DONE_WR ((uint32_t)(0x60))
#define K1_PI_GATE_MASK ((uint32_t)(0x06))
#define K1_PI_GATE_PASS ((uint32_t)(0x06))
#define K1_PI_GATE_BIT2 ((uint32_t)(0x04))	/* RGATE does not clear it */
#define K1_PI_INIT_DONE ((uint32_t)(1u << 31))

/* DFI PHY init_start through PI_CMD (doc 26) */
#define K1_DFI_INIT_START ((uint32_t)(0x10000001))
#define K1_DFI_INIT_CLEAR ((uint32_t)(0x10000100))

/* sequencer parameters (opaque magics, doc 04 / 20) */
#define K1_WL_P0 ((uint32_t)(0))
#define K1_WL_P1 ((uint32_t)(10))
#define K1_WL_P2 ((uint32_t)(100))
#define K1_WL_P3 ((uint32_t)(30))
#define K1_WL_P4 ((uint32_t)(68))
#define K1_RD_P0 ((uint32_t)(80))
#define K1_RD_P1 ((uint32_t)(112))
#define K1_RD_P2 ((uint32_t)(0))
#define K1_WR_P0 ((uint32_t)(16))
#define K1_WR_P1 ((uint32_t)(96))

#define K1_PI_WL_CFG_VAL \
	((uint32_t)(K1_WL_P4 | (K1_WL_P3 << 8) | (K1_WL_P2 << 16) | \
		    (K1_WL_P1 << 24) | (K1_WL_P0 << 31)))
#define K1_PI_RD_CFG_VAL ((uint32_t)((K1_RD_P0 << 8) | (K1_RD_P2 << 16) | K1_RD_P1))
#define K1_PI_WR_CFG_VAL ((uint32_t)((K1_WR_P1 << 6) | K1_WR_P0))

_Static_assert(K1_PI_WL_CFG_VAL == 0x0a641e44, "K1_PI_WL_CFG_VAL == 0x0a641e44");
_Static_assert(K1_PI_RD_CFG_VAL == 0x00005070, "K1_PI_RD_CFG_VAL == 0x00005070");
_Static_assert(K1_PI_WR_CFG_VAL == 0x00001810, "K1_PI_WR_CFG_VAL == 0x00001810");

/* self-refresh (doc 07) */
#define K1_SR_CMD ((uint32_t)(0x10000000))
#define K1_SR_ENTER ((uint32_t)(1u << 6))
#define K1_SR_EXIT ((uint32_t)(2u << 6))
#define K1_SR_MODE_SHIFT ((uint32_t)(24))
#define K1_SR_STAT_2CS ((uint32_t)(0x44))	/* bits 2 and 6 */
#define K1_SR_STAT_1CS ((uint32_t)(0x04))

/* USER_0 commands; the CS byte is 0x10 | cs_sel (doc 26) */
#define K1_USER0_INIT ((uint32_t)(0x10000001))
#define K1_USER0_ZQ_START ((uint32_t)(0x10002000))
#define K1_USER0_ZQ_LATCH ((uint32_t)(0x10001000))
#define K1_CS_SEL_SHIFT ((uint32_t)(24))
#define K1_INIT_DONE_1CS ((uint32_t)(0x01))	/* STATUS bits 0 / 4 */
#define K1_INIT_DONE_2CS ((uint32_t)(0x11))

/* mode registers (doc 08, 28) */
#define K1_CA_MR_WRITE ((uint32_t)(0x10020000))
#define K1_MR21_16G ((uint32_t)(0x95))	/* MR21, bit 7 RFU */
#define K1_CA_MR_READ ((uint32_t)(0x10010000))
#define K1_CA_MR_CS_SHIFT ((uint32_t)(24))
#define K1_CA_MR_CH_SHIFT ((uint32_t)(18))
#define K1_MR_DATA_VALID ((uint32_t)(1u << 31))
#define K1_CA_OP_TXVREF ((uint32_t)(0x1302000e)) /* k1_ca_mr14(2) */
#define K1_TXVREF_MASK ((uint32_t)(0xffc0ffff))
#define K1_TXVREF_SHIFT ((uint32_t)(16))
#define K1_TXVREF_FIELD ((uint32_t)(0x3f))
#define K1_TX_VREF_SEED0 ((uint32_t)(21))
#define K1_TX_FALLBACK_IDX ((uint32_t)(4))

/* CTL_FREQ / PI_CFG fields (doc 03, 26) */
#define K1_FREQ_PP_SHIFT ((uint32_t)(30))
#define K1_FREQ_SEL_SHIFT ((uint32_t)(28))
#define K1_FREQ_FP_MASK ((uint32_t)(0xf0000000))
#define K1_FREQ_SEL_MASK ((uint32_t)(3u << 28))
#define K1_FREQ_REST ((uint32_t)(0x00800400))
#define K1_PI_CFG_SEL_SHIFT ((uint32_t)(2))
#define K1_PI_CFG_SEL_MASK ((uint32_t)(3u << 2))

/* CTL_FREQ selecting the timing bank of fp: both fields equal */
static inline uint32_t k1_freq_bank(uint32_t fp)
{
	return (fp << K1_FREQ_PP_SHIFT) | (fp << K1_FREQ_SEL_SHIFT) |
	       K1_FREQ_REST;
}

/* CS map word: [20:16] size code, bit 0 present; CS1 start in 8 MB units */
#define K1_MAP_KEEP ((uint32_t)(0x0060ffff))
#define K1_MAP_CODE_SHIFT ((uint32_t)(16))
#define K1_MAP_PRESENT ((uint32_t)(1u << 0))
#define K1_MAP_START_SHIFT ((uint32_t)(23))
#define K1_MAP_START_LO ((uint32_t)(0x1ff))
#define K1_GEOM_KEEP ((uint32_t)(0xfffff00c))
#define K1_GEOM_BANK8 ((uint32_t)(2))
#define K1_GEOM_COL10 ((uint32_t)(3u << 4))
#define K1_GEOM_ROW_SHIFT ((uint32_t)(8))

/* DFC table: ADDR = MC offset [12:0] | flags; snapshot 0x200..0x28a (doc 30) */
#define K1_TBL_POLL ((uint32_t)(1u << 13))
#define K1_TBL_REQ_PMU ((uint32_t)(1u << 16))
#define K1_TBL_EOP ((uint32_t)(1u << 17))
#define K1_TBL_SNAPSHOT ((uint32_t)(0x200))
#define K1_TBL_SNAP_TAIL ((uint32_t)(0x27b))
#define K1_TBL_SNAP_END ((uint32_t)(0x28a))
#define K1_TBL_CTL0_BITS ((uint32_t)((1u << 2) | (1u << 12)))
#define K1_DFC_PRE_VAL ((uint32_t)(0x80ac0000))

/* DDR PMU (APMU) at 0xd4282800 (doc 25) */
#define K1_PMU_CC_AP ((uint32_t)(0x004))
#define K1_PMU_AP_IMR ((uint32_t)(0x098))
#define K1_PMU_AP_ISR ((uint32_t)(0x0a0))
#define K1_PMU_HW_SLP ((uint32_t)(0x0b0))
#define K1_PMU_MCK_CTRL ((uint32_t)(0x0e8))
#define K1_PMU_PHY_LDO ((uint32_t)(0x398))
#define K1_PMU_PLL1_CTL1 ((uint32_t)(0x39c))
#define K1_PMU_PLL1_CTL2 ((uint32_t)(0x3a0))
#define K1_PMU_PHY_BIAS ((uint32_t)(0x3a4))
#define K1_PMU_PLL2_CTL1 ((uint32_t)(0x3a8))
#define K1_PMU_PLL2_CTL2 ((uint32_t)(0x3ac))
#define K1_PMU_CLKSEL ((uint32_t)(0x3b4))

#define K1_CC_SWFC_KICK ((uint32_t)(1u << 26))
#define K1_CC_DFC_KICK ((uint32_t)(1u << 22))
#define K1_IMR_DCLK_FC ((uint32_t)(1u << 4))
#define K1_HW_SLP_RESET ((uint32_t)(1u << 21))	/* 1 = out of reset */
#define K1_HW_SLP_SWFC ((uint32_t)(0x40600400))
#define K1_HW_SLP_DFC ((uint32_t)(0x40200200))
#define K1_HW_SLP_FP_SHIFT ((uint32_t)(3))
#define K1_MCK_ON ((uint32_t)(3))

#define K1_PLL1_2666 ((uint32_t)(0x203c5555))
#define K1_PLL1_ANALOG ((uint32_t)(0x50dd6538))
#define K1_PLL1_2400_KEEP ((uint32_t)(0xffff00ff))
#define K1_PLL1_2400_BYTE ((uint32_t)(0x3b))
/* leftover at ddr_init entry on this SoC, then 2400 RMW of [15:8] */
#define K1_PLL1_BOOTROM ((uint32_t)(0x2a200000))
#define K1_PLL1_BOOTROM_ANALOG ((uint32_t)(0x50dd6432))
#define K1_PLL1_2400 ((uint32_t)(0x2a203b00))
#define K1_PLL2_VCO ((uint32_t)(0x20238000))
#define K1_PLL2_ANALOG ((uint32_t)(0x50dd632c))

#define K1_CLKSEL_PLL2_EN ((uint32_t)(1u << 8))
#define K1_CLKSEL_PLL1_EN ((uint32_t)(1u << 9))
#define K1_CLKSEL_EXTRA_EN ((uint32_t)(1u << 11))
#define K1_CLKSEL_LOCK ((uint32_t)(0x30000))	/* PLL2 | PLL1 */

#define K1_PHY_BIAS_KEEP ((uint32_t)(0xffff00ff))
#define K1_PHY_BIAS_VAL ((uint32_t)(0x0fu << 8))
#define K1_LDO_4X ((uint32_t)(3u << 10))
#define K1_LDO_4 ((uint32_t)(2u << 10))
#define K1_LDO_4_KEEP ((uint32_t)(0xffffcfff))
#define K1_LDO_4_088V ((uint32_t)(3u << 12))

/* byte b (DQ[8b+7:8b]) inside a slice: DATAPHY0 A, DATAPHY1 A, DATAPHY0 B, DATAPHY1 B */
static const uint32_t K1_BYTE_OFF[K1_N_BYTES] = {
	0x0000, 0x1000, 0x0200, 0x1200,
};

static inline uint32_t k1_cs_sel(uint32_t cs_num)
{
	return cs_num == 1 ? 1 : 3;
}

/* MR14 write: 0x1102000e (one rank) or 0x1302000e (two ranks). */
static inline uint32_t k1_ca_mr14(uint32_t cs_num)
{
	return K1_CA_MR_WRITE | (k1_cs_sel(cs_num) << K1_CS_SEL_SHIFT) | 14;
}

static inline uint32_t k1_pack_vref(uint32_t step)
{
	return (step << 28) | (step << 24) | (step << 20) | (step << 16);
}

#endif /* K1_DDRT_REGS_H */
