/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Copyright (C) 2026 Thalles Campagnani */
/*
 * Silicon tables of the K1 DDR bring-up (docs 25, 26, 27, 30, 31).
 * Kept apart from the code so test/check_tables.py can diff them against
 * the documentation.
 */
#ifndef K1_DDR_TABLES_H
#define K1_DDR_TABLES_H

#include <stddef.h>
#include <stdbool.h>
#include "k1_compat.h"

struct k1_reg_val {
	u16 off;
	u32 val;
};

/* one MC word per frequency point; io rows are computed from k1_io_cfg */
struct k1_bank_row {
	u16 off;
	bool io;
	u32 fp[4];
};

struct k1_tbl_entry {
	u32 data;
	u32 addr;		/* MC offset | flags */
	u16 idx;
};

/* resistance encodings 1=240 2=120 3=80 4=60 5=48 6=40 ohm */
struct k1_io_cfg {
	u8 ca_vref;	/* ddr+0x30c[31:24], MR12 */
	u8 tx_vref;	/* ddr+0x30c[23:16], MR14 seed */
	u8 soc_odt;	/* ddr+0x30c[15:12] */
	u8 tx_odt;		/* ddr+0x310/314[22:20] */
	u8 rx_drv;		/* ddr+0x310/314[19:16] */
	u8 tx_pdrv;	/* COMMON+0xc[15:13] */
	u8 tx_ndrv;	/* COMMON+0xc[12:10] */
	u8 rx_odt;		/* COMMON+0xc[21:16], twice */
	u8 rx_vref;	/* COMMON+0x4[31:16], twice */
	u8 rx_pu_cal;	/* ddr+0x2c8[17], VOH */
};

#define K1_N_MC_GLOBALS ((size_t)(20))
#define K1_N_MC_TIMING ((size_t)(24))
#define K1_N_X8_OVERLAY ((size_t)(2))
#define K1_N_DFC_FLOW ((size_t)(29))
#define K1_N_DFC_EXIT ((size_t)(15))
#define K1_N_SNAP_GLOBALS ((size_t)(22))
#define K1_N_SNAP_BANK ((size_t)(25))
#define K1_N_SNAP_TAIL ((size_t)(15))
#define K1_N_MR_INIT1 ((size_t)(5))
#define K1_N_MR_INIT2 ((size_t)(4))
#define K1_N_DFC_MARKS ((size_t)(3))

/* where MR21 goes in each command sequence when the part is 16 GiB */
#define K1_DFC_FLOW_MR21_AFTER ((u16)(0x18))
#define K1_DFC_FLOW_RUN_END ((u16)(0x1b))
#define K1_DFC_EXIT_MR21_AFTER ((u16)(0x18b))
#define K1_DFC_EXIT_RUN_END ((u16)(0x18e))

extern const struct k1_reg_val k1_mc_globals[K1_N_MC_GLOBALS];
extern const struct k1_bank_row k1_mc_timing[K1_N_MC_TIMING];
extern const struct k1_bank_row k1_mc_x8_overlay[K1_N_X8_OVERLAY];
extern const u32 k1_mc_wdqs[4];
extern const struct k1_reg_val k1_mc_refresh[3];
extern const u32 k1_clksel[4];
extern const struct k1_io_cfg k1_io_lpddr4x;
extern const struct k1_io_cfg k1_io_lpddr4;
extern const u8 k1_mr_init1[K1_N_MR_INIT1];
extern const u8 k1_mr_init2[K1_N_MR_INIT2];
extern const struct k1_tbl_entry k1_dfc_flow[K1_N_DFC_FLOW];
extern const struct k1_tbl_entry k1_dfc_exit[K1_N_DFC_EXIT];
extern const u16 k1_dfc_snap_globals[K1_N_SNAP_GLOBALS];
extern const u16 k1_dfc_snap_bank[K1_N_SNAP_BANK];
extern const struct k1_tbl_entry k1_dfc_snap_tail[K1_N_SNAP_TAIL];
extern const u32 k1_dfc_marks[K1_N_DFC_MARKS][3];	/* +0x10104, +0x10108, +0x10100 */

#endif /* K1_DDR_TABLES_H */
