/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Copyright (C) 2026 Thalles Campagnani */
/* Helpers shared by the training pass and the controller bring-up. */
#ifndef K1_DDRT_PRIV_H
#define K1_DDRT_PRIV_H

#include "k1_ddrt.h"

__printf(2, 3)
void k1_log(const struct k1_ddrt_env *env, const char *fmt, ...);

/* 0 without env->now_us */
u64 k1_now(const struct k1_ddrt_env *env);

/* poll until (reg & mask) == want; budget needs now_us, the poll cap does not */
int k1_wait_n(const struct k1_ddrt_env *env, uintptr_t addr, u32 mask,
	      u32 want, u32 budget_us, u32 *last,
	      u32 *polls);
int k1_wait(const struct k1_ddrt_env *env, uintptr_t addr, u32 mask,
	    u32 want, u32 budget_us, u32 *last);

/* busy wait on now_us; a no-op without it */
void k1_udelay(const struct k1_ddrt_env *env, u32 us);

#endif /* K1_DDRT_PRIV_H */
