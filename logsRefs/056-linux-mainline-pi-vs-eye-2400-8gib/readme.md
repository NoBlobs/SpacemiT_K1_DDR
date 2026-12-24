# 056 — Linux 6.6.63 on the mainline boot chain, PI-only vs independent eye, 2400 MT/s (8 GiB Samsung)

## Setup
- Board: Banana Pi BPI-F3, 8 GiB LPDDR4X x8 dual rank (`MR5=0x01 MR8=0x52`).
- Boot chain (both runs): mainline SPL 2027.01-rc3 + open DDR firmware at 2400 MT/s, then OpenSBI v1.9 and U-Boot 2027.01-rc3 over ymodem, then `booti`. Everything is staged into RAM; the eMMC is only read.
- Kernel: `/boot/vmlinuz-6.6.63` (build `#2.2.7.3`), `k1-x_deb1.dtb` and `initrd.img-6.6.63` from the board, plus an appended cpio with `membench` and `k1soak.c` as `rdinit`.
- The only difference between the runs is the DDR firmware build: `BLOB_DEFS=` (PI only) or the default `-DK1_INDEP_EYE`.

## Results

| `membench` | PI only | Independent eye |
|---|---|---|
| `-j 1 -m 256 -s 5` | 0 errors | 0 errors |
| `-j 4 -m 256 -s 10` | 0 errors | 0 errors |
| `-j 1 -m 2048 -s 10` | 0 errors | 0 errors |
| `-j 4 -m 512 -s 15` | 0 errors | 0 errors |
| `ddr_init` time | 0.57 s | 3.37 s |

Third run, `*-v2-driver.*`: the U-Boot RFC v2 series itself (`CONFIG_SPL_SPACEMIT_K1_DDR=y`, branch `k1-ddr-v2`, SPL and U-Boot 2027.01-rc5 from `next`) in place of the standalone firmware. The test copy had one extra line, so that the SPL loads U-Boot over the UART. Same kernel and same four `membench` tests: 0 errors.

Fourth run, `*-v2-driver-mainline-linux.*`: same v2 image with the mainline kernel from the board's eMMC (`7.4.0-rc7-next-20261218`), the upstream `k1-bananapi-f3.dtb` built by U-Boot `next`, and only the test cpio as initramfs. Same four `membench` tests: 0 errors.

Fifth run, `*-v2-driver-heavy.*`: v2 image, vendor 6.6.63, heavier load. All 0 errors:

| `membench` | In use | Loops (sum) |
|---|---|---|
| `-j 8 -m 128 -s 15` | 1 GiB | 396 |
| `-j 2 -m 1024 -s 20` | 2 GiB | 60 |
| `-j 4 -m 1536 -s 40` | 6 GiB | 87 |
| `-j 8 -m 768 -s 60` | 6 GiB | 271 |

Every freeze logged so far (040-054 and the 16 GiB Milk-V Jupiter report) was with a vendor kernel (6.6.36 or 6.6.63); a mainline kernel has not been tried on a 16 GiB board.

## What it shows
- The freeze of 040–054 (16 GiB board) does not reproduce here with either training mode, at 2 GiB total from one or four processes.
- So neither the mainline boot chain nor the independent eye is enough on its own to cause it on every board.
- It does not settle the 16 GiB case: the board, DRAM, DTB and kernel build all differ from 040–054. The same pair of runs is still needed on a 16 GiB board. 055 changed the training mode, SPL and U-Boot together, so it does not settle it either.
- Short runs, one of each. The standalone firmware was run with at most 2 GiB in use, the v2 driver with up to 6 GiB.

An earlier PI-only attempt without the board's initrd stalled at 7.9 s, before any memory test; it did not recur with the initrd and MAC addresses in place, and the cause was not found.
