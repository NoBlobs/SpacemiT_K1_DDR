<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# 055 — Vendor SPL calling GPL `k1_ddr_fw.bin` at 2400 MT/s (16 GiB Micron)

## Goal
Run the decisive A/B isolation: embed our open GPL `k1_ddr_fw.bin` (2400 MT/s, PI mode, `20 760` bytes) inside the vendor SPL (`u-boot_SpacemiT_K1`) in place of the closed vendor `ddr_fw.bin`, and boot the board's exact eMMC vendor OpenSBI + vendor U-Boot + GRUB + Bianbu 2.3.5 Linux `6.6.63`.

## Setup
- Board: 16 GiB Micron (`MT53E2G32D4DE-046` x8 dual-rank)
- Boot chain: vendor SPL (FDL-staged `FSBL.bin`) calling GPL `k1_ddr_fw.bin` at `0xc0831000` → eMMC vendor OpenSBI → vendor U-Boot → GRUB → Linux `6.6.63 #2.2.9.2` (`15 965 MiB` total RAM).
- Logs: `uart-boot.log`, `membench-soak.txt`, `membench-8gib.txt`

## Results
- GPL DDR init: `k1-ddr: rc 0 (none) in 603 ms: 4 passes, MR5 0xff MR8 0x58 x8, 16384 MB, fp2`.
- `membench -j 1 -m 256`: write **6.272 GB/s**, read **1.628 GB/s**, copy **2.827 GB/s**, chase **213.41 ns** (matches vendor `051`: `6.383 GB/s`, `212.83 ns`).
- `membench -j 1 -m 2048 -s 10`: **PASS** (`9 loops, 0 errors`, `RC1=0`).
- `membench -j 4 -m 512 -s 30`: **PASS** (`48 / 56 / 48 / 41 loops, 0 errors`, `RC4=0`).
- `membench -j 4 -m 2048 -s 30` (**8 GiB total**, 52 full 2 GiB passes = 104 GiB verified): **PASS** (`12 / 12 / 14 / 14 loops, 0 errors`, `RC8G=0`).

## Conclusion
**Decisive proof:** our open GPL DDR firmware (`src/`, `build/blob/k1_ddr_fw.bin`) initializes the 16 GiB Micron DRAM cleanly at 2400 MT/s and passes up to 8 GiB multi-core Linux memory soaks with **0 errors**. The `1408 MiB` freeze observed in `047`–`054` is strictly caused by the mainline U-Boot proper (`booti`) test vehicle environment, not by our DDR firmware.

