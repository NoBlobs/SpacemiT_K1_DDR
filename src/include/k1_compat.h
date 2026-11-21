/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Copyright (C) 2026 Thalles Campagnani */
#ifndef K1_COMPAT_H
#define K1_COMPAT_H

#ifdef __UBOOT__
#include <asm/io.h>
#include <linux/bitops.h>
#include <linux/compiler.h>
#include <linux/build_bug.h>
#include <linux/kernel.h>
#include <linux/types.h>
#else
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int32_t s32;
typedef int64_t s64;

#ifndef BIT
#define BIT(nr)			(1U << (nr))
#endif

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x)		(sizeof(x) / sizeof((x)[0]))
#endif

#ifndef __printf
#define __printf(a, b)		__attribute__((format(printf, a, b)))
#endif

#ifndef __must_check
#define __must_check		__attribute__((warn_unused_result))
#endif

#ifndef fallthrough
#define fallthrough		__attribute__((fallthrough))
#endif

#ifndef static_assert
#define static_assert(expr, msg)	_Static_assert(expr, msg)
#endif

#ifndef __iomem
#define __iomem
#endif
#endif /* __UBOOT__ */

#endif /* K1_COMPAT_H */

