/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Copyright (C) 2026 Thalles Campagnani */
/*
 * SpacemiT K1 LPDDR4X bring-up from a cold controller (docs 25..31):
 *
 *   PLL + SW-FC to fp0 -> Device_Init -> train(pp0) -> MR5/MR8
 *   -> [MC reset + Device_Init with x8 overlays] -> address map
 *   -> DFC table -> train(pp0) -> DFC(1) train(pp1) -> DFC(2) train(pp2)
 *   -> [MR21 if 16 GiB] -> DFC(final)
 *
 * LPDDR4 (non-X) adds DFC(3) train(pp3) between pp1 and pp2.
 */
#ifndef K1_DDR_BOOT_H
#define K1_DDR_BOOT_H

#include "k1_ddrt.h"

enum k1_ddr_type {
	K1_DDR_LPDDR4X,
	K1_DDR_LPDDR4,
};

enum k1_ddr_step {
	K1_STEP_NONE,
	K1_STEP_ARGS,
	K1_STEP_PLL,		/* PLL lock */
	K1_STEP_SWFC,		/* software frequency change to fp0 */
	K1_STEP_MC,		/* MC does not hold a write (no clock) */
	K1_STEP_DFI_INIT,	/* PHY init_start never reported done */
	K1_STEP_DRAM_INIT,	/* JEDEC init never reported done */
	K1_STEP_TRAIN,
	K1_STEP_MR_READ,
	K1_STEP_MAP,		/* MR8 density / width not supported */
	K1_STEP_DFC,
};

struct k1_ddr_boot_cfg {
	uintptr_t ddr;		/* 0xc0000000 */
	uintptr_t pmu;		/* 0xd4282800 */
	uintptr_t dfc_win;	/* 0xf0000000, where the DFC table is filled */
	u32 cs_num;	/* 1 or 2 */
	u32 data_rate;	/* MT/s as passed by the SPL */
	enum k1_ddr_type type;
	/*
	 * optional observer, called after every training pass; a non-zero
	 * return fails that pass (and the boot) once PI itself succeeded
	 */
	int (*on_pass)(void *ctx, const struct k1_ddrt_result *res,
		       u32 pp);
	void *pass_ctx;
};

struct k1_ddr_pass_summary {
	s32 rc;
	u8 boot_pp;
	u8 rx_vref_idx;
	u8 tx_vref_dq;
	u8 fail_stage;
	u32 phy_status;
	u32 gate_cs0_b0;
};

struct k1_ddr_boot_report {
	s32 rc;
	enum k1_ddr_step fail_step;
	u8 final_pp;
	u8 mr5, mr8;
	bool byte_mode;
	u32 size_mb;	/* all ranks */
	u32 n_pass;
	struct k1_ddr_pass_summary pass[5];
	u32 status;	/* MC STATUS on return */
	u32 ctl_freq;
	u32 clksel;	/* PMU+0x3b4 on return */
	u32 total_us;
};

/*
 * Full bring-up. env->now_us is required: resets, ZQCAL and MR writes are
 * timed. Returns K1_DDRT_OK with DRAM usable at the final frequency point.
 */
__must_check int k1_ddr_boot(const struct k1_ddr_boot_cfg *cfg,
			     const struct k1_ddrt_env *env,
			     struct k1_ddr_boot_report *rep);

/* next safer data_rate, or 0 when this request has no fallback */
u32 k1_ddr_fallback_rate(u32 data_rate);

/* EINVAL / ENOSYS / PLL and SW-FC timeouts are not retried */
bool k1_ddr_can_fallback(int rc, enum k1_ddr_step step);

/*
 * k1_ddr_boot() at cfg->data_rate, then the rate ladder on a retryable
 * failure (2666→2400→1066, 1333→1200→1066, 2400/1200→1066). prepare()
 * runs before each attempt; after() runs only when that attempt's boot
 * returned 0 (final independent eye lives here). On a retryable after()
 * failure the ladder continues. cfg->data_rate becomes the rate of the
 * last attempt. MC is reset between attempts.
 */
__must_check int k1_ddr_boot_fallback(struct k1_ddr_boot_cfg *cfg, const struct k1_ddrt_env *env,
				      struct k1_ddr_boot_report *rep,
	void (*prepare)(void *ctx, u32 data_rate),
	int (*after)(void *ctx, const struct k1_ddr_boot_cfg *cfg,
		     const struct k1_ddrt_env *env,
		     struct k1_ddr_boot_report *rep),
	void *ctx);

/* data_rate -> fp left running at the end (doc 30) */
u32 k1_ddr_final_fp(enum k1_ddr_type type, u32 data_rate);

/* fps trained after the second pp0, in order; returns how many */
u32 k1_ddr_dfc_plan(enum k1_ddr_type type, u8 fps[3]);

const char *k1_ddr_step_name(enum k1_ddr_step step);

#endif /* K1_DDR_BOOT_H */
