<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# 051 — Linux 6.6.63 vendor baseline at 2400 MT/s (16 GiB Micron)

## Goal
Establish a 100% vendor baseline on the 16 GiB Micron Muse Pi Pro (vendor SPL + vendor OpenSBI + vendor U-Boot + GRUB + Bianbu 2.3.5 Linux 6.6.63 at 2400 MT/s) to determine whether the `1408 MiB` `membench` freeze seen in `047`–`050` reproduces under vendor firmware.

## Setup
- Board: 16 GiB Micron (`MT53E2G32D4DE-046` x8 dual-rank, `Muse Pi Pro`)
- Boot chain: eMMC stock vendor FSBL (`u-boot_SpacemiT_K1`) → vendor OpenSBI → vendor U-Boot → GRUB → Linux `6.6.63 #2.2.9.2`
- Logs: `vendor-boot.log`, `vendor-linux-info.txt`, `vendor-diagnostics.txt`, `membench-vendor-soak.txt`

## Results
- `membench -j 1 -m 256`: write **6.383 GB/s**, read **1.630 GB/s**, copy **2.889 GB/s**, chase **212.83 ns** (identical to our GPL DDR firmware at 2400 MT/s in `048`).
- `membench -j 1 -m 2048 -s 10`: **PASS** (`9 loops, 0 errors`, `RC1=0`).
- `membench -j 4 -m 512 -s 30`: **PASS** (`73 / 37 / 38 / 38 loops, 0 errors`, `RC4=0`).

## Conclusion
The 16 GiB board passes >2 GiB single- and 4-core Linux soaks with 0 errors under the vendor boot stack, proving the `1408 MiB` freeze in `047`–`050` is not a board hardware or Linux kernel defect.

