<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# 054 — Linux 6.6.63 with mainline U-Boot + vendor OpenSBI at 2400 MT/s (16 GiB Micron)

## Goal
Test whether the `1408 MiB` freeze in the mainline U-Boot vehicle is caused by mainline OpenSBI.

## Setup
- Board: 16 GiB Micron (`Muse Pi Pro`)
- Boot chain: mainline SPL + GPL `k1_ddr_fw.bin` (2400 MT/s) + **vendor OpenSBI** (extracted from Bianbu 2.3.5 `fw_dynamic.itb`, `134 928` bytes) + mainline U-Boot (`booti`) + Linux `6.6.63`.
- Logs: `serial.log`, `linux-boot.log`, `membench-soak.txt`

## Results
- Linux `6.6.63` booted cleanly under vendor OpenSBI + mainline U-Boot.
- `membench -j 1 -m 2048 -s 10` **still froze at `1408/2048 MiB`**.

## Conclusion
Eliminates OpenSBI as the root cause of the freeze. Only two variables remained between `051` (pass) and `054` (freeze): our GPL DDR firmware vs mainline U-Boot proper (`booti`).

