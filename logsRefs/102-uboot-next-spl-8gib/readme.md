<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 102 — U-Boot driver series v2 on the `next` branch, 8 GiB board

- **Date:** 2026-12-30
- **Goal:** check that the SPL still works after the series was moved from v2027.01-rc5 to `next` (`1f8da958b8a0`), where a DDR driver for the K3 is in the same directory.
- **Configuration:** Banana Pi BPI-F3 8 GiB. SPL of `next` with the series and the board patches of `NoBlobs/u-boot`, `spacemit_k1_defconfig` plus `SHELL=3` and `SHOW_TIMINGS=y`, written to eMMC boot0 from Linux and read back. U-Boot proper stayed the older build on v2027.01-rc5.
- **Status:** passed, one board.

| Check | Result |
|---|---|
| Default boot, no key | 2666 MT/s, 8192 MB, CL26, first attempt; Linux starts |
| Linux, 6000 MiB, 8 processes, 61 s | 0 wrong words, 0 kernel errors |
| Shell, 3200 MT/s (CL32, core 1.05 V, VDD1 1.90 V) | trained; narrowest window 8 (read) and 9 (write) steps |
| `stress`, 8 cores, 10 s at 3200 | 0 wrong words |
| Shell, back to 2666 and `stress` 10 s | 0 wrong words |
| `continue` to Linux, the same memory test | 0 wrong words, 0 kernel errors |

Not covered: U-Boot proper built from `next`, the 16 GiB board, the legacy blob on hardware, Linux at 3200 with this SPL.

Files: `runs.txt` (output), `nextcheck.py` (script).
