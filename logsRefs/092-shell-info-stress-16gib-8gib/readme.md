<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 092 — `info` and `stress` of the DDR shell, 16 and 8 GiB boards

- **Date:** 2026-12-29
- **Goal:** show in the shell what tells the quality of a training, and load the DRAM without a restart at the end.
- **Hypothesis / claim tested:** `stress` finds errors that the check of `train` does not; the caches can be turned off again, so that `continue` works after it.
- **Configuration:** two Banana Pi BPI-F3, 8 GiB Samsung and 16 GiB Micron, LPDDR4X x8, 2 ranks. U-Boot driver with the shell, SPL started from the eMMC. The DRAM and the K1 have separate heatsinks.

## Procedure

`diag.py` runs both commands after trainings at 2666 and 3200, and with `ceneye=0`. `diag2.py` runs the final `stress`, with a faster loop, for 150 s, then at rates that failed before. Both end with `stress`, `continue`, and the memory test of log 064 in Linux at 2666 for one minute.

## Result

- **`continue` after `stress` works:** Linux tested 6000 and 13000 MiB, twice on each board, with 0 wrong words and no kernel error. This is also the first Linux with a training of this shell.
- **Speed:** 1140 to 1155 MB/s with the final loop, 507 MB/s with the first one. A key stops it.
- Both commands are refused without a good training.

Narrowest lines in `info` at 2666, in delay steps (one training of each board):

| | 8 GiB | 16 GiB |
|---|---|---|
| Read | 7: rank 0 byte 2 DQ3; rank 1 byte 0 DQ0, DQ1, DQ4 | 8: rank 1 byte 0 DQ0 to DQ3 and DMI; rank 1 byte 3 DQ0 |
| Write | 8: rank 0 byte 2, DMI | 9: rank 0 byte 1 DQ4; rank 1 byte 1 DQ4, byte 2 DQ0, DQ1 |

**`stress` finds errors.** 10 s at each point, `rxodt=5 rxdrv=5 socodt=6`, VDD1 1.95 V. Every training passed, with 0 wrong words in its own check of 1 MiB:

| Board | Rate, CL, core | `stress` |
|---|---|---|
| 8 GiB | 3500, 32, 1.10 V | 0 |
| 8 GiB | 3600, 36, 1.10 V | **2 wrong words**, rank 1, byte 4 |
| 8 GiB | 3600, 40, 1.16 V | 0 |
| 8 GiB | 3700, 40, 1.16 V | **2 wrong words**, rank 1, byte 4 |
| 16 GiB | 3600, 32, 1.05 V | 0 |
| 16 GiB | 3700, 32, 1.16 V | 0 |
| 16 GiB | 3800, 36, 1.16 V | 0 |
| 16 GiB | 3866, 40, 1.16 V | hang, the watchdog restarted the board |

Byte 4 is the one that failed in Linux on the 8 GiB board (logs 064, 068). After wrong words, `continue` asked for a new training.

**A clean `stress` does not prove a rate.** 3600 with CL40 on the 8 GiB board and 3700 on the 16 GiB one had 0 wrong words here and failed in Linux before (logs 064, 087). Those boots used the training without the centring of log 090, so the comparison is not exact; Linux was not run at these rates now.

**Temperature and drift.** After 150 s of `stress`, with no restart in between:

| | 8 GiB, before | after | 16 GiB, before | after |
|---|---|---|---|---|
| MR4 | 1 | 1 | 2 | 2 |
| Oscillator, die 0, highest of 256 | 1303 | 1305 | 1078 | 1080 |
| SoC sensors, C | 35 to 36 | 34 to 35 | 44 to 46 | 41 to 42 |

- The highest of 256 counts repeats within 1 to 3, unlike a single count (log 091). A rise of 2 is not enough to say that the temperature moved it.
- The SoC sensors say nothing direct about the DRAM.
- The read gate codes differ by 1 or 2 between two `info` with no training between them. `[open]`

## Conclusion

Confirmed. The commands work, and `stress` is a quick filter before Linux, not a replacement for its test.

## Documentation updated

- `docs/uboot-driver/index.rst` — commands and how to read `info`
- `docs/hardware/mode-registers.rst` — highest count of the oscillator
