/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Copyright (C) 2026 Thalles Campagnani */
#ifndef K1_DDRT_IO_H
#define K1_DDRT_IO_H

#include "k1_compat.h"

#ifdef K1_DDRT_MOCK

u32 k1_mock_read32(uintptr_t addr);
void k1_mock_write32(uintptr_t addr, u32 val);

static inline void k1_io_fence(void)
{
}

static inline u32 k1_r32(uintptr_t addr)
{
	return k1_mock_read32(addr);
}

static inline void k1_w32(uintptr_t addr, u32 val)
{
	k1_mock_write32(addr, val);
}

static inline void k1_rmw32(uintptr_t addr, u32 keep, u32 set)
{
	k1_w32(addr, (k1_r32(addr) & keep) | set);
}

static inline u32 k1_dram_r32(u32 *base, u32 idx)
{
	return base[idx];
}

static inline void k1_dram_w32(u32 *base, u32 idx, u32 val)
{
	base[idx] = val;
}

#elif defined(__UBOOT__)

static inline void k1_io_fence(void)
{
	/* Order DRAM pattern writes before subsequent reads/verifies */
	mb();
}

static inline u32 k1_r32(uintptr_t addr)
{
	return readl((void __iomem *)addr);
}

static inline void k1_w32(uintptr_t addr, u32 val)
{
	writel(val, (void __iomem *)addr);
}

static inline void k1_rmw32(uintptr_t addr, u32 keep, u32 set)
{
	clrsetbits_le32((void __iomem *)addr, ~keep, set);
}

static inline u32 k1_dram_r32(u32 *base, u32 idx)
{
	return readl((void __iomem *)(base + idx));
}

static inline void k1_dram_w32(u32 *base, u32 idx, u32 val)
{
	writel(val, (void __iomem *)(base + idx));
}

#else

static inline void k1_io_fence(void)
{
#if defined(__riscv)
	__asm__ volatile("fence iorw, iorw" ::: "memory");
#else
	__atomic_thread_fence(__ATOMIC_SEQ_CST);
#endif
}

/* fully ordered: training is latency-bound by the PI, never by MMIO */
static inline u32 k1_r32(uintptr_t addr)
{
	u32 v = *(const volatile u32 *)addr;

	k1_io_fence();
	return v;
}

static inline void k1_w32(uintptr_t addr, u32 val)
{
	k1_io_fence();
	*(volatile u32 *)addr = val;
	k1_io_fence();
}

static inline void k1_rmw32(uintptr_t addr, u32 keep, u32 set)
{
	k1_w32(addr, (k1_r32(addr) & keep) | set);
}

static inline u32 k1_dram_r32(u32 *base, u32 idx)
{
	return *(const volatile u32 *)(base + idx);
}

static inline void k1_dram_w32(u32 *base, u32 idx, u32 val)
{
	*(volatile u32 *)(base + idx) = val;
}

#endif

#endif /* K1_DDRT_IO_H */
