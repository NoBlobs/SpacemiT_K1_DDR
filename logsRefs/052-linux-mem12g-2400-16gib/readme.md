<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# 052 — Linux 6.6.63 `mem=12G` PA[34] test at 2400 MT/s (16 GiB Micron)

## Goal
Test whether the `1408 MiB` freeze in the mainline U-Boot vehicle (`050`) is caused by crossing `PA[34]` (`0x4_0000_0000`) or the CS0→CS1 rank boundary (`0x2_8000_0000`).

## Setup
- Board: 16 GiB Micron (`Muse Pi Pro`)
- Boot chain: mainline SPL + GPL `k1_ddr_fw.bin` (2400 MT/s) + mainline OpenSBI + mainline U-Boot (`booti`) + Linux `6.6.63` with `mem=12G` on the kernel command line (capping physical memory below `0x4_0000_0000`).
- Logs: `serial.log`, `linux-boot.log`, `membench-soak.txt`

## Results
- U-Boot `mtest 0x3ff000000 0x401000000 0xaa55aa55 1` (32 MiB crossing `0x4_0000_0000`): **0 errors**.
- U-Boot `mtest 0x27f000000 0x281000000 0xaa55aa55 1` (32 MiB crossing `0x2_8000_0000` CS0→CS1): **0 errors**.
- Linux `membench -j 1 -m 2048 -s 10` with `mem=12G`: **still froze at `1408/2048 MiB`**.

## Conclusion
Eliminates `PA[34]` (`0x4_0000_0000`) and the CS0→CS1 boundary (`0x2_8000_0000`) as root causes of the freeze.

