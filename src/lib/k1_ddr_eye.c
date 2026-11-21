// SPDX-License-Identifier: GPL-2.0-or-later
/* Copyright (C) 2026 Thalles Campagnani */
/*
 * Independent data-eye training by memory-pattern sweep. See k1_ddr_eye.h.
 *
 * After PI bring-up (WL + DQS gate; the gate cannot be positioned by software,
 * phy.md), this trains RX/TX Vref and then re-centres every DQ delay from a
 * pattern moved through DRAM, without the PI harvest (eye-training.md).
 *
 * Order: coarse Vref (window width) then fine delay. Edges: binary search
 * on a short pattern, then confirm the two edges with a longer pattern.
 *
 * F6.2 cache flush is not used: Zicbom `cbo.flush` traps in the SPL, and
 * T-Head `dcache.cipa` is an illegal instruction from this image (FDL
 * logsRefs after FSBL-eye-f6.bin, TVAL 0x02b5000b) even after THEADISAEE
 * and MHCR.DE. With D-cache off a short pattern already hits DRAM.
 */
#include "k1_ddr_eye.h"
#include "k1_ddrt_io.h"
#include "k1_ddrt_priv.h"
#include "k1_ddrt_regs.h"

#ifdef K1_DDRT_MOCK
bool k1_mock_eye_fail(u32 fp);
#endif

#define K1_EYE_RANK_OFF ((uintptr_t)(0x08000000))	/* 128 MiB into the rank */
#define K1_CPU_HOLE ((u64)(0x80000000))	/* 2–4 GiB MMIO */
#define K1_EYE_COARSE_W ((u32)(16))		/* 64 B, Vref metric */
#define K1_EYE_RX_W ((u32)(64))		/* 256 B, delay search */
#define K1_EYE_TX_W ((u32)(32))		/* 128 B */
#define K1_EYE_FINE_W ((u32)(1024))		/* 4 KiB, edge confirm */
#define K1_EYE_VFY_W ((u32)(2048))		/* 8 KiB */
#define K1_EYE_MRW_US ((u32)(1))

#ifdef K1_DDRT_MOCK
static u32 k1_mock_rank[2][K1_EYE_VFY_W];
static u32 k1_mock_fp;
#endif

static inline u32 k1_eye_pat(u32 i, u32 salt)
{
	u32 x = i ^ (salt * 0x9e3779b9u);

	x *= 2654435761u;
	x ^= x >> 15;
	return x;
}

static void k1_eye_fill(u32 *p, u32 nwords, u32 salt)
{
	for (u32 i = 0; i < nwords; i++)
		k1_dram_w32(p, i, k1_eye_pat(i, salt));
	k1_io_fence();
}

static u32 k1_eye_bad(u32 *p, u32 nwords, u32 salt)
{
#ifdef K1_DDRT_MOCK
	if (k1_mock_eye_fail(k1_mock_fp))
		return 1;
#endif
	for (u32 i = 0; i < nwords; i++)
		if (k1_dram_r32(p, i) != k1_eye_pat(i, salt))
			return 1;
	return 0;
}

u64 k1_eye_cs1_cpu(u32 cs1_hi, u32 map)
{
	const u32 start_8mb = (cs1_hi << 9) |
		((map >> K1_MAP_START_SHIFT) & K1_MAP_START_LO);
	u64 dram = (u64)start_8mb << 23;

	if (dram >= K1_CPU_HOLE)
		dram += K1_CPU_HOLE;
	return dram + K1_EYE_RANK_OFF;
}

/* CS1 CPU base: map start (8 MB units) plus the 2–4 GiB hole (address-map.md). */
static uintptr_t k1_eye_rank_buf(uintptr_t ddr, u32 cs)
{
#ifdef K1_DDRT_MOCK
	(void)ddr;
	if (cs > 1)
		cs = 1;
	return (uintptr_t)k1_mock_rank[cs];
#else
	if (cs == 0)
		return K1_EYE_RANK_OFF;
	return (uintptr_t)k1_eye_cs1_cpu(k1_r32(ddr + K1_MC_CS1_HI),
					 k1_r32(ddr + K1_MC_CS1_MAP));
#endif
}

static uintptr_t k1_eye_slice(uintptr_t ddr, u32 fp)
{
	return ddr + K1_PHY_OFF + ((uintptr_t)fp << K1_PHY_SLICE_SHIFT);
}

static uintptr_t k1_eye_lane(uintptr_t ddr, u32 fp, u32 cs,
			     u32 b, u32 reg, u32 l)
{
	return k1_eye_slice(ddr, fp) + K1_BYTE_OFF[b] +
	       ((uintptr_t)cs << K1_PHY_CS_SHIFT) + reg + 4u * l;
}

static u32 k1_eye_probe(u32 *mem, uintptr_t a, u32 mask,
			u32 code, u32 words, bool rewrite)
{
	k1_rmw32(a, ~mask, code & mask);
	if (rewrite)
		k1_eye_fill(mem, words, 0);
	return k1_eye_bad(mem, words, 0);
}

/* Widest 0-error run in pass[0..ncode). Width 0 if none. */
static u32 k1_eye_window(const u8 *pass, u32 ncode, int *lo)
{
	int best_lo = -1, best_w = 0, cur = -1;

	for (u32 c = 0; c < ncode; c++) {
		if (pass[c]) {
			if (cur < 0)
				cur = (int)c;
			if ((int)c - cur + 1 > best_w) {
				best_w = (int)c - cur + 1;
				best_lo = cur;
			}
		} else {
			cur = -1;
		}
	}
	*lo = best_lo;
	return (u32)best_w;
}

/* Linear fallback when the PI seed is already outside the window. */
static u32 k1_eye_linear(u32 *mem, uintptr_t a, u32 mask,
			 u32 ncode, u32 words, bool rewrite,
			      int *lo)
{
	u8 pass[64];

	for (u32 c = 0; c < ncode; c++)
		pass[c] = k1_eye_probe(mem, a, mask, c, words, rewrite) ? 0 : 1;
	return k1_eye_window(pass, ncode, lo);
}

/*
 * Window containing `seed`: binary-search the left and right 0-error edges
 * with `words`, then confirm/expand those two edges with `fine` (F6.3).
 * Restores nothing; the caller writes the centre or the saved tap.
 */
static u32 k1_eye_edges(u32 *mem, uintptr_t a, u32 mask,
			u32 ncode, u32 seed, u32 words,
			     u32 fine, bool rewrite, int *lo)
{
	u32 left, right, l, h;

	if (seed >= ncode)
		seed = ncode / 2;
	if (k1_eye_probe(mem, a, mask, seed, words, rewrite))
		return k1_eye_linear(mem, a, mask, ncode, words, rewrite, lo);

	l = 0;
	h = seed;
	while (l < h) {
		const u32 mid = l + (h - l) / 2;

		if (k1_eye_probe(mem, a, mask, mid, words, rewrite) == 0)
			h = mid;
		else
			l = mid + 1;
	}
	left = l;

	l = seed;
	h = ncode - 1;
	while (l < h) {
		const u32 mid = l + (h - l + 1) / 2;

		if (k1_eye_probe(mem, a, mask, mid, words, rewrite) == 0)
			l = mid;
		else
			h = mid - 1;
	}
	right = l;

	if (fine > words) {
		while (left > 0 &&
		       k1_eye_probe(mem, a, mask, left - 1, fine, rewrite) == 0)
			left--;
		while (right + 1 < ncode &&
		       k1_eye_probe(mem, a, mask, right + 1, fine, rewrite) == 0)
			right++;
		while (left <= right &&
		       k1_eye_probe(mem, a, mask, left, fine, rewrite))
			left++;
		while (left <= right &&
		       k1_eye_probe(mem, a, mask, right, fine, rewrite))
			right--;
		if (left > right) {
			*lo = -1;
			return 0;
		}
	}
	*lo = (int)left;
	return right - left + 1;
}

static u32 k1_eye_min_width(u32 *mem, uintptr_t ddr,
			    u32 fp, u32 cs, u32 b0,
				 u32 nb, u32 reg, u32 mask,
				 u32 ncode, u32 words, bool rewrite)
{
	u32 worst = ~0u;

	if (!rewrite)
		k1_eye_fill(mem, words, 0);
	for (u32 b = b0; b < b0 + nb; b++) {
		for (u32 l = 0; l < K1_N_LANES; l++) {
			const uintptr_t a = k1_eye_lane(ddr, fp, cs, b, reg, l);
			const u32 save = k1_r32(a);
			const u32 seed = save & mask;
			int lo;
			const u32 w = k1_eye_edges(mem, a, mask, ncode, seed,
							words, words, rewrite, &lo);

			k1_w32(a, save);
			if (w < worst)
				worst = w;
		}
	}
	return worst == ~0u ? 0 : worst;
}

static void k1_eye_train_byte(u32 *mem,
			      const struct k1_ddrt_env *env, uintptr_t ddr,
			      u32 fp, u32 cs, u32 b,
			      const char *tag, u32 reg, u32 mask,
			      u32 ncode, u32 words, bool rewrite)
{
	u8 centre[K1_N_LANES];
	u8 width[K1_N_LANES];

	if (!rewrite)
		k1_eye_fill(mem, words, 0);
	for (u32 l = 0; l < K1_N_LANES; l++) {
		const uintptr_t a = k1_eye_lane(ddr, fp, cs, b, reg, l);
		const u32 save = k1_r32(a);
		int lo;
		const u32 w = k1_eye_edges(mem, a, mask, ncode, save & mask,
						words, K1_EYE_FINE_W, rewrite, &lo);

		if (w) {
			const u32 c = (u32)lo + w / 2;

			k1_rmw32(a, ~mask, c & mask);
			centre[l] = (u8)c;
			width[l] = (u8)w;
		} else {
			k1_w32(a, save);
			centre[l] = 0xff;
			width[l] = 0;
		}
	}
	k1_log(env, "indep: fp%u cs%u %s b%u centre %u %u %u %u %u %u %u %u\n",
	       fp, cs, tag, b, centre[0], centre[1], centre[2], centre[3],
	       centre[4], centre[5], centre[6], centre[7]);
	k1_log(env, "indep: fp%u cs%u %s b%u width  %u %u %u %u %u %u %u %u\n",
	       fp, cs, tag, b, width[0], width[1], width[2], width[3],
	       width[4], width[5], width[6], width[7]);
}

static void k1_eye_set_rx_vref(uintptr_t slice, u32 sub, u32 step)
{
	const uintptr_t a = slice + (sub ? K1_SLICE_VREF1 : K1_SLICE_VREF0);
	const u32 packed = (k1_r32(a) & K1_VREF_LO_MASK) |
				k1_pack_vref(step);

	k1_w32(a, packed);
}

static void k1_eye_set_mr14(uintptr_t ddr, u32 cs_num, u32 vref_dq,
			    const struct k1_ddrt_env *env)
{
	k1_rmw32(ddr + K1_MC_TXVREF, K1_TXVREF_MASK,
		 (vref_dq & K1_TXVREF_FIELD) << K1_TXVREF_SHIFT);
	k1_w32(ddr + K1_MC_CA_CMD, k1_ca_mr14(cs_num));
	k1_udelay(env, K1_EYE_MRW_US);
}

/* Sub-PHY A = bytes 0/1 (VREF0), B = bytes 2/3 (VREF1). */
static u32 k1_eye_train_rx_vref(u32 *mem,
				const struct k1_ddrt_env *env,
				     uintptr_t ddr, u32 fp)
{
	const uintptr_t slice = k1_eye_slice(ddr, fp);
	const uintptr_t v0 = slice + K1_SLICE_VREF0;
	u32 best[2] = { 0, 0 };

	k1_rmw32(v0, ~K1_VREF_BIT4, 0);
	for (u32 sub = 0; sub < 2; sub++) {
		u32 width[K1_N_VREF];
		u32 win_best = 0, step_best = 0;
		const u32 b0 = sub * 2;

		for (u32 step = 0; step < K1_N_VREF; step++) {
			k1_eye_set_rx_vref(slice, sub, step);
			width[step] = k1_eye_min_width(mem, ddr, fp, 0, b0, 2,
						       K1_BYTE_RX_DQ,
						       K1_RX_DLY_MASK, 32,
						       K1_EYE_COARSE_W, false);
			if (width[step] > win_best) {
				win_best = width[step];
				step_best = step;
			}
		}
		best[sub] = step_best;
		k1_eye_set_rx_vref(slice, sub, step_best);
		k1_log(env,
		       "indep: fp%u rx vref %c best %u (min window %u) widths %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u\n",
		       fp, sub ? 'B' : 'A', step_best, win_best,
		       width[0], width[1], width[2], width[3],
		       width[4], width[5], width[6], width[7],
		       width[8], width[9], width[10], width[11],
		       width[12], width[13], width[14], width[15]);
	}
	k1_rmw32(v0, ~0u, K1_VREF_BIT4);
	return (best[0] << 8) | best[1];
}

static u32 k1_eye_train_tx_vref(u32 *mem,
				const struct k1_ddrt_env *env,
				     uintptr_t ddr, u32 cs_num, u32 fp)
{
	u32 width[K1_N_VREF];
	u32 win_best = 0, step_best = 0;
	u32 mr14;

	for (u32 i = 0; i < K1_N_VREF; i++) {
		const u32 v = K1_TX_VREF_SEED0 + i;

		k1_eye_set_mr14(ddr, cs_num, v, env);
		width[i] = k1_eye_min_width(mem, ddr, fp, 0, 0, K1_N_BYTES,
					    K1_BYTE_TX_DQ, K1_TX_DLY_MASK, 48,
					    K1_EYE_COARSE_W, true);
		if (width[i] > win_best) {
			win_best = width[i];
			step_best = i;
		}
	}
	mr14 = K1_TX_VREF_SEED0 + step_best;
	k1_eye_set_mr14(ddr, cs_num, mr14, env);
	k1_log(env,
	       "indep: fp%u tx mr14 best %u (min window %u) widths %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u\n",
	       fp, mr14, win_best,
	       width[0], width[1], width[2], width[3],
	       width[4], width[5], width[6], width[7],
	       width[8], width[9], width[10], width[11],
	       width[12], width[13], width[14], width[15]);
	return mr14;
}

/* One WL code per byte (5-bit field at +0x24; bit 5 is ignored, phy.md). */
static void k1_eye_train_wl(u32 *mem, const struct k1_ddrt_env *env,
			    uintptr_t ddr, u32 fp, u32 cs)
{
	u8 centre[K1_N_BYTES];
	u8 width[K1_N_BYTES];

	for (u32 b = 0; b < K1_N_BYTES; b++) {
		const uintptr_t a = k1_eye_lane(ddr, fp, cs, b, K1_BYTE_WL, 0);
		const u32 save = k1_r32(a);
		int lo;
		const u32 w = k1_eye_edges(mem, a, 31, 32, save & 31,
						K1_EYE_TX_W, K1_EYE_FINE_W,
						true, &lo);

		if (w) {
			const u32 c = (u32)lo + w / 2;

			k1_rmw32(a, ~31u, c);
			centre[b] = (u8)c;
			width[b] = (u8)w;
		} else {
			k1_w32(a, save);
			centre[b] = 0xff;
			width[b] = 0;
		}
	}
	k1_log(env, "indep: fp%u cs%u wl centre %u %u %u %u width %u %u %u %u\n",
	       fp, cs, centre[0], centre[1], centre[2], centre[3],
	       width[0], width[1], width[2], width[3]);
}

static u32 k1_eye_train_rank(u32 *mem,
			     const struct k1_ddrt_env *env, uintptr_t ddr,
				  u32 fp, u32 cs)
{
	u32 bad = 0;

	k1_log(env, "indep: fp%u cs%u buf 0x%lx\n", fp, cs,
	       (unsigned long)(uintptr_t)mem);
	for (u32 b = 0; b < K1_N_BYTES; b++)
		k1_eye_train_byte(mem, env, ddr, fp, cs, b, "rx", K1_BYTE_RX_DQ,
				  K1_RX_DLY_MASK, 32, K1_EYE_RX_W, false);
	for (u32 b = 0; b < K1_N_BYTES; b++)
		k1_eye_train_byte(mem, env, ddr, fp, cs, b, "tx", K1_BYTE_TX_DQ,
				  K1_TX_DLY_MASK, 48, K1_EYE_TX_W, true);
	for (u32 s = 1; s <= 3; s++) {
		k1_eye_fill(mem, K1_EYE_VFY_W, s);
		bad += k1_eye_bad(mem, K1_EYE_VFY_W, s);
	}
	k1_log(env, "indep: fp%u cs%u verify %s (%u/3 patterns bad)\n",
	       fp, cs, bad ? "FAIL" : "OK", bad);
	return bad;
}

int k1_ddr_eye_measure(uintptr_t ddr, u32 cs_num, u32 fp,
		       const struct k1_ddrt_env *env)
{
	const u64 t0 = k1_now(env);
	const struct k1_ddrt_cfg mc = { .ddr = ddr, .cs_num = cs_num };
	u32 *mem0;
	u32 bad = 0;
	int mr14_rc;

	if (cs_num < 1)
		cs_num = 1;
	mem0 = (u32 *)k1_eye_rank_buf(ddr, 0);
#ifdef K1_DDRT_MOCK
	k1_mock_fp = fp;
#endif
	k1_log(env, "indep: eye training at fp%u, %u rank(s)\n", fp, cs_num);

	for (u32 cs = 0; cs < cs_num; cs++) {
		u32 *mem =
			(u32 *)k1_eye_rank_buf(ddr, cs);

		k1_eye_train_wl(mem, env, ddr, fp, cs);
	}
	k1_eye_train_rx_vref(mem0, env, ddr, fp);
	k1_eye_train_tx_vref(mem0, env, ddr, cs_num, fp);

	for (u32 cs = 0; cs < cs_num; cs++) {
		u32 *mem =
			(u32 *)k1_eye_rank_buf(ddr, cs);

		bad += k1_eye_train_rank(mem, env, ddr, fp, cs);
	}

	mr14_rc = k1_ddrt_check_mr14(&mc, env);
	k1_log(env,
	       "indep: eye training done in %u us, verify %s (%u rank-fails), MR14 check rc %d\n",
	       (u32)(k1_now(env) - t0), bad ? "FAIL" : "OK", bad, mr14_rc);
	if (bad)
		return K1_DDRT_EIO;
	return mr14_rc;
}
