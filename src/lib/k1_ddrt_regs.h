/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Copyright (C) 2026 Thalles Campagnani */
/*
 * SpacemiT K1 LPDDR4/4X controller, PHY, PI engine and DDR PMU register map.
 * Every value below is taken from cleanroom/docs (03..08, 20, 25..31).
 */
#ifndef K1_DDRT_REGS_H
#define K1_DDRT_REGS_H

#include "k1_compat.h"

/* MC, offsets from ddr */
#define K1_MC_STATUS ((u32)(0x0008))
#define K1_MC_USER0 ((u32)(0x0020))	/* init, ZQCAL, SR */
#define K1_MC_CA_CMD ((u32)(0x0024))	/* MR read/write */
#define K1_MC_MISC ((u32)(0x0028))	/* CA on/off port */
#define K1_MC_CTL0 ((u32)(0x0044))
#define K1_MC_TBL_INDEX ((u32)(0x0070))	/* DFC table port */
#define K1_MC_TBL_DATA ((u32)(0x0074))
#define K1_MC_TBL_ADDR ((u32)(0x0078))
#define K1_MC_DFC_PRE ((u32)(0x0148))
#define K1_MC_CS0_MAP ((u32)(0x0200))
#define K1_MC_CS1_MAP ((u32)(0x0208))
#define K1_MC_CS1_HI ((u32)(0x020c))
#define K1_MC_CS0_GEOM ((u32)(0x0220))
#define K1_MC_CS1_GEOM ((u32)(0x0224))
#define K1_MC_IO_PU ((u32)(0x02c8))
#define K1_MC_FREQ ((u32)(0x0304))
#define K1_MC_FREQ_AUX ((u32)(0x0308))
#define K1_MC_TXVREF ((u32)(0x030c))
#define K1_MC_DS0 ((u32)(0x0310))
#define K1_MC_DS1 ((u32)(0x0314))
#define K1_MC_MR_DATA ((u32)(0x0370))
#define K1_MC_REFRESH0 ((u32)(0x0380))
#define K1_MC_REFRESH1 ((u32)(0x0384))
#define K1_MC_REFRESH2 ((u32)(0x0388))
#define K1_MC_WDQS ((u32)(0x0400))
#define K1_MC_PI_CMD ((u32)(0x13d0))
#define K1_MC_PI_CFG ((u32)(0x13e0))
#define K1_MC_PI_WL_CFG ((u32)(0x13e8))
#define K1_MC_PI_RD_CFG ((u32)(0x13ec))
#define K1_MC_PI_WR_CFG ((u32)(0x13f8))
#define K1_MC_PI_STATUS ((u32)(0x13fc))

/* PHY: phy = ddr + K1_PHY_OFF, slice = phy + (boot_pp << K1_PHY_SLICE_SHIFT) */
#define K1_PHY_OFF ((u32)(0x40000))
#define K1_PHY_SLICE_SHIFT ((u32)(14))
#define K1_PHY_CS_SHIFT ((u32)(8))
#define K1_PHY_OTHER ((u32)(0x10000))
#define K1_PHY_OTHER_24 ((u32)(0x10024))
#define K1_PHY_INIT ((u32)(0x10028))
#define K1_PHY_MARK_CMD ((u32)(0x10100))	/* DFC markers */
#define K1_PHY_MARK_DATA ((u32)(0x10104))
#define K1_PHY_MARK_ADDR ((u32)(0x10108))
#define K1_PHY_TRAIN_STAT ((u32)(0x18000))
#define K1_PHY_HARVEST_RX ((u32)(0x18200))
#define K1_PHY_HARVEST_TX ((u32)(0x18300))
#define K1_PHY_HARVEST_DM ((u32)(0x20))	/* after the 8 DQ words */

/* per-slice: COMMON of subPHY A at +0x3000, of subPHY B at +0x3200 */
#define K1_SLICE_COMMON0 ((u32)(0x3000))
#define K1_SLICE_COMMON1 ((u32)(0x3200))
#define K1_SLICE_VREF0 ((u32)(0x3004))
#define K1_SLICE_VREF1 ((u32)(0x3204))
#define K1_PHY_COMMON_A0_30 ((u32)(0x3030))	/* slice 0, subPHY A only */
#define K1_SLICE_DQ_CS0B0 ((u32)(0x0064))	/* byte 0 of CS0 only */

/* per byte block (32 words) */
#define K1_BYTE_TX_DQ ((u32)(0x00))
#define K1_BYTE_TX_DM ((u32)(0x20))
#define K1_BYTE_WL ((u32)(0x24))
#define K1_BYTE_RX_DQ ((u32)(0x30))
#define K1_BYTE_GATE ((u32)(0x70))

#define K1_PHY_INIT_VAL ((u32)(512))

#define K1_N_BYTES ((u32)(4))
#define K1_N_LANES ((u32)(8))
#define K1_N_DQ ((u32)(32))
#define K1_N_VREF ((u32)(16))
#define K1_MAX_CS ((u32)(2))
#define K1_MAX_PP ((u32)(3))

#define K1_RX_DLY_MASK ((u32)(31))
#define K1_TX_DLY_MASK ((u32)(63))

/* PHY_STATUS (phy + 0x18000) error bits */
#define K1_ST_WL ((u32)(1u << 1))
#define K1_ST_RL ((u32)(1u << 2))
#define K1_ST_WDQ ((u32)(1u << 3))
#define K1_ST_RGATE ((u32)(1u << 4))

/* COMMON Vref word */
#define K1_VREF_BIT4 ((u32)(1u << 4))
#define K1_VREF_LO_MASK ((u32)(0xffff))

/* PI operations; the command is op | (cs << 24) with a 1-based cs */
#define K1_PI_OP_WL ((u32)(0x10400000))
#define K1_PI_OP_RGATE ((u32)(0x10100000))
#define K1_PI_OP_RD ((u32)(0x10200000))
#define K1_PI_OP_WR ((u32)(0x10080000))
#define K1_PI_CS_SHIFT ((u32)(24))

#define K1_PI_DONE_WL ((u32)(0x01))
#define K1_PI_DONE_RGATE ((u32)(0x02))
#define K1_PI_DONE_RD ((u32)(0x06))
#define K1_PI_DONE_WR ((u32)(0x60))
#define K1_PI_GATE_MASK ((u32)(0x06))
#define K1_PI_GATE_PASS ((u32)(0x06))
#define K1_PI_GATE_BIT2 ((u32)(0x04))	/* RGATE does not clear it */
#define K1_PI_INIT_DONE ((u32)(1u << 31))

/* DFI PHY init_start through PI_CMD (doc 26) */
#define K1_DFI_INIT_START ((u32)(0x10000001))
#define K1_DFI_INIT_CLEAR ((u32)(0x10000100))

/* sequencer parameters (opaque magics, doc 04 / 20) */
#define K1_WL_P0 ((u32)(0))
#define K1_WL_P1 ((u32)(10))
#define K1_WL_P2 ((u32)(100))
#define K1_WL_P3 ((u32)(30))
#define K1_WL_P4 ((u32)(68))
#define K1_RD_P0 ((u32)(80))
#define K1_RD_P1 ((u32)(112))
#define K1_RD_P2 ((u32)(0))
#define K1_WR_P0 ((u32)(16))
#define K1_WR_P1 ((u32)(96))

#define K1_PI_WL_CFG_VAL \
	((u32)(K1_WL_P4 | (K1_WL_P3 << 8) | (K1_WL_P2 << 16) | \
		    (K1_WL_P1 << 24) | (K1_WL_P0 << 31)))
#define K1_PI_RD_CFG_VAL ((u32)((K1_RD_P0 << 8) | (K1_RD_P2 << 16) | K1_RD_P1))
#define K1_PI_WR_CFG_VAL ((u32)((K1_WR_P1 << 6) | K1_WR_P0))

static_assert(K1_PI_WL_CFG_VAL == 0x0a641e44, "K1_PI_WL_CFG_VAL == 0x0a641e44");
static_assert(K1_PI_RD_CFG_VAL == 0x00005070, "K1_PI_RD_CFG_VAL == 0x00005070");
static_assert(K1_PI_WR_CFG_VAL == 0x00001810, "K1_PI_WR_CFG_VAL == 0x00001810");

/* self-refresh (doc 07) */
#define K1_SR_CMD ((u32)(0x10000000))
#define K1_SR_ENTER ((u32)(1u << 6))
#define K1_SR_EXIT ((u32)(2u << 6))
#define K1_SR_MODE_SHIFT ((u32)(24))
#define K1_SR_STAT_2CS ((u32)(0x44))	/* bits 2 and 6 */
#define K1_SR_STAT_1CS ((u32)(0x04))

/* USER_0 commands; the CS byte is 0x10 | cs_sel (doc 26) */
#define K1_USER0_INIT ((u32)(0x10000001))
#define K1_USER0_ZQ_START ((u32)(0x10002000))
#define K1_USER0_ZQ_LATCH ((u32)(0x10001000))
#define K1_CS_SEL_SHIFT ((u32)(24))
#define K1_INIT_DONE_1CS ((u32)(0x01))	/* STATUS bits 0 / 4 */
#define K1_INIT_DONE_2CS ((u32)(0x11))

/* mode registers (doc 08, 28) */
#define K1_CA_MR_WRITE ((u32)(0x10020000))
#define K1_MR21_16G ((u32)(0x95))	/* MR21, bit 7 RFU */
#define K1_CA_MR_READ ((u32)(0x10010000))
#define K1_CA_MR_CS_SHIFT ((u32)(24))
#define K1_CA_MR_CH_SHIFT ((u32)(18))
#define K1_MR_DATA_VALID ((u32)(1u << 31))
#define K1_CA_OP_TXVREF ((u32)(0x1302000e)) /* k1_ca_mr14(2) */
#define K1_TXVREF_MASK ((u32)(0xffc0ffff))
#define K1_TXVREF_SHIFT ((u32)(16))
#define K1_TXVREF_FIELD ((u32)(0x3f))
#define K1_TX_VREF_SEED0 ((u32)(21))
#define K1_TX_FALLBACK_IDX ((u32)(4))

/* CTL_FREQ / PI_CFG fields (doc 03, 26) */
#define K1_FREQ_PP_SHIFT ((u32)(30))
#define K1_FREQ_SEL_SHIFT ((u32)(28))
#define K1_FREQ_FP_MASK ((u32)(0xf0000000))
#define K1_FREQ_SEL_MASK ((u32)(3u << 28))
#define K1_FREQ_REST ((u32)(0x00800400))
#define K1_PI_CFG_SEL_SHIFT ((u32)(2))
#define K1_PI_CFG_SEL_MASK ((u32)(3u << 2))

/* CTL_FREQ selecting the timing bank of fp: both fields equal */
static inline u32 k1_freq_bank(u32 fp)
{
	return (fp << K1_FREQ_PP_SHIFT) | (fp << K1_FREQ_SEL_SHIFT) |
	       K1_FREQ_REST;
}

/* CS map word: [20:16] size code, bit 0 present; CS1 start in 8 MB units */
#define K1_MAP_KEEP ((u32)(0x0060ffff))
#define K1_MAP_CODE_SHIFT ((u32)(16))
#define K1_MAP_PRESENT ((u32)(1u << 0))
#define K1_MAP_START_SHIFT ((u32)(23))
#define K1_MAP_START_LO ((u32)(0x1ff))
#define K1_GEOM_KEEP ((u32)(0xfffff00c))
#define K1_GEOM_BANK8 ((u32)(2))
#define K1_GEOM_COL10 ((u32)(3u << 4))
#define K1_GEOM_ROW_SHIFT ((u32)(8))

/* DFC table: ADDR = MC offset [12:0] | flags; snapshot 0x200..0x28a (doc 30) */
#define K1_TBL_POLL ((u32)(1u << 13))
#define K1_TBL_REQ_PMU ((u32)(1u << 16))
#define K1_TBL_EOP ((u32)(1u << 17))
#define K1_TBL_SNAPSHOT ((u32)(0x200))
#define K1_TBL_SNAP_TAIL ((u32)(0x27b))
#define K1_TBL_SNAP_END ((u32)(0x28a))
#define K1_TBL_CTL0_BITS ((u32)((1u << 2) | (1u << 12)))
#define K1_DFC_PRE_VAL ((u32)(0x80ac0000))

/* DDR PMU (APMU) at 0xd4282800 (doc 25) */
#define K1_PMU_CC_AP ((u32)(0x004))
#define K1_PMU_AP_IMR ((u32)(0x098))
#define K1_PMU_AP_ISR ((u32)(0x0a0))
#define K1_PMU_HW_SLP ((u32)(0x0b0))
#define K1_PMU_MCK_CTRL ((u32)(0x0e8))
#define K1_PMU_PHY_LDO ((u32)(0x398))
#define K1_PMU_PLL1_CTL1 ((u32)(0x39c))
#define K1_PMU_PLL1_CTL2 ((u32)(0x3a0))
#define K1_PMU_PHY_BIAS ((u32)(0x3a4))
#define K1_PMU_PLL2_CTL1 ((u32)(0x3a8))
#define K1_PMU_PLL2_CTL2 ((u32)(0x3ac))
#define K1_PMU_CLKSEL ((u32)(0x3b4))

#define K1_CC_SWFC_KICK ((u32)(1u << 26))
#define K1_CC_DFC_KICK ((u32)(1u << 22))
#define K1_IMR_DCLK_FC ((u32)(1u << 4))
#define K1_HW_SLP_RESET ((u32)(1u << 21))	/* 1 = out of reset */
#define K1_HW_SLP_SWFC ((u32)(0x40600400))
#define K1_HW_SLP_DFC ((u32)(0x40200200))
#define K1_HW_SLP_FP_SHIFT ((u32)(3))
#define K1_MCK_ON ((u32)(3))

#define K1_PLL1_2666 ((u32)(0x203c5555))
#define K1_PLL1_ANALOG ((u32)(0x50dd6538))
#define K1_PLL1_2400_KEEP ((u32)(0xffff00ff))
#define K1_PLL1_2400_BYTE ((u32)(0x3b))
/* leftover at ddr_init entry on this SoC, then 2400 RMW of [15:8] */
#define K1_PLL1_BOOTROM ((u32)(0x2a200000))
#define K1_PLL1_BOOTROM_ANALOG ((u32)(0x50dd6432))
#define K1_PLL1_2400 ((u32)(0x2a203b00))
#define K1_PLL2_VCO ((u32)(0x20238000))
#define K1_PLL2_ANALOG ((u32)(0x50dd632c))

#define K1_CLKSEL_PLL2_EN ((u32)(1u << 8))
#define K1_CLKSEL_PLL1_EN ((u32)(1u << 9))
#define K1_CLKSEL_EXTRA_EN ((u32)(1u << 11))
#define K1_CLKSEL_LOCK ((u32)(0x30000))	/* PLL2 | PLL1 */

#define K1_PHY_BIAS_KEEP ((u32)(0xffff00ff))
#define K1_PHY_BIAS_VAL ((u32)(0x0fu << 8))
#define K1_LDO_4X ((u32)(3u << 10))
#define K1_LDO_4 ((u32)(2u << 10))
#define K1_LDO_4_KEEP ((u32)(0xffffcfff))
#define K1_LDO_4_088V ((u32)(3u << 12))

/* byte b (DQ[8b+7:8b]) inside a slice: DATAPHY0 A, DATAPHY1 A, DATAPHY0 B, DATAPHY1 B */
static const u32 K1_BYTE_OFF[K1_N_BYTES] = {
	0x0000, 0x1000, 0x0200, 0x1200,
};

static inline u32 k1_cs_sel(u32 cs_num)
{
	return cs_num == 1 ? 1 : 3;
}

/* MR14 write: 0x1102000e (one rank) or 0x1302000e (two ranks). */
static inline u32 k1_ca_mr14(u32 cs_num)
{
	return K1_CA_MR_WRITE | (k1_cs_sel(cs_num) << K1_CS_SEL_SHIFT) | 14;
}

static inline u32 k1_pack_vref(u32 step)
{
	return (step << 28) | (step << 24) | (step << 20) | (step << 16);
}

#endif /* K1_DDRT_REGS_H */
