<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 094 — `stress` and Linux have the same limit when the K1 is hot, 16 and 8 GiB boards

- **Date:** 2026-12-29
- **Goal:** find why `stress` was clean up to 3700 on the 16 GiB board and Linux only up to 3633 (log 093).
- **Hypothesis / claim tested:** with the same training, both find the same highest data rate.
- **Configuration:** two Banana Pi BPI-F3, 16 GiB Micron and 8 GiB Samsung, LPDDR4X x8, 2 ranks. CL32, `rxodt=5 rxdrv=5 socodt=6`, 1.16 + 1.95 V, CPU at 1600 MHz, CCI at 819 MHz. SPL from the eMMC (`FSBL-emmc-v17` to `v23`, and the test builds `x1` to `x3`). For each point: restart, training, `stress` (10 s with one core, 40 s with 8), then `continue` to Linux with that same training and 40 s of `mt.c` with 8 threads.

- **Cooling:** the K1 and the DRAM have separate heatsinks on both boards. On the 8 GiB board a fan cools both of them, the 16 GiB board has no fan.

> The core voltage is above the maximum of the K1 datasheet. It was set for these tests only.

## Result

### Linux, 16 GiB board

| Rate | Boots | Linux, wrong words in 13.6 GiB |
|---|---|---|
| 3600 | 6 | 0 in all |
| **3633** | 6 | **0 in all** (limit) |
| 3650 | 6 | 2, 3, 5, 5, 11, 0 |
| 3666 | 6 | hang in all |
| 3683, 3700 | 2 each | hang in all |

`stress` had 0 wrong words before **every one** of these boots, with three versions of it.

### The errors are blocks of 16 bytes in the wrong place

In 102 of the 103 wrong words that `mt.c` printed, the value is the right one of the word 16 bytes before or after, in the same cache line. Often two blocks are exchanged. The other word is from random data, where the tool cannot tell. The errors of logs 086 and 087 on this board that could be checked are of the same kind, from 3400 to 3700 (`swap.py`).

- **They are not errors of a data line.** The whole word moves, also bits of different bytes. Logs 086 and 087 called them errors of byte 0: neighbour addresses differ only there.
- They are read errors: the DRAM had the right data when it was read again.
- `[inference]` The order of the blocks is lost in the digital part of the K1, whose clock follows the data rate, and not in the DRAM or on the data lines.

The 8 GiB board has none of them. Its errors are wrong bits, nearly all in byte 4.

### What did not explain the difference

| Tried | Result |
|---|---|
| the older training of logs 086 and 087 | same limit in Linux with the training of now |
| amount of memory | Linux with only 256 MiB failed in 3 of 4 boots at 3650 and 3666 |
| data | addresses, a walking bit and others added to `stress`: clean at 3650 and 3666, hangs at 3700 |
| cores that write and read at the same time | clean at 3650 and 3666 |

### What did

**1. Scattered pages, at full speed.** `stress` went through its 16 MiB in order. With 4 KiB pages in a scattered order, as in Linux, it fails at 3666. Both are needed:

| At 3666, 8 cores | GB/s | Runs with errors or a hang |
|---|---|---|
| in order | 9.6 to 11.4 | 0 of 4 |
| scattered, a rank change at each page | 7.0 | 0 of 4 |
| scattered, one rank after the other | 11.7 | 3 of 4 |
| scattered, half of the cores in each rank | 11.9 | 2 of 4 |

An earlier build with a rank change at each page, at 10.0 GB/s, had 20 and 880 wrong words.

**2. The K1 must be hot.** One training, `stress` for 20 s again and again, K1 temperature from `info` (soc sensor):

| 3666 | first run | second run |
|---|---|---|
| up to 68 C | 0 | 0 |
| 69 to 70 C | 0, 8, 16 | 4 |
| 71 C | 80 | 8 |
| 72 to 73 C | 456 | 88, then a hang |

At 3650, right after the first run, at 73 to 77 C: 0, 4, 12, 8, 24, 52, 116, 164, 328. The code of MR4, the temperature range of the DRAM, did not change. After a restart the K1 needs one to two minutes to get there; the test in Linux starts that late, `stress` did not.

Then without a pause, 3 minutes each:

| Rate | K1 | Wrong words, 9 runs of 20 s |
|---|---|---|
| 3633 | 69 to 76 C | 0 |
| 3600 | 75 to 78 C | 0 |
| 3500 | 77 to 78 C | 0 |

### Limits

| | `stress`, K1 hot | Linux |
|---|---|---|
| 16 GiB, last clean rate | **3633** | **3633** |
| 16 GiB, first with errors | 3650 | 3650 |

8 GiB board, `stress` for 40 s with 8 cores, K1 not heated first, two trainings; Linux from log 086:

| Rate | `stress` | Linux |
|---|---|---|
| 3300, 3400 | 0, 0 | 0 |
| 3450 | 0, 0 | – |
| 3500 | 0, 248 | 0, 3, 1 |
| 3600 | 18, 16 | 42, 120, 104 |

## Conclusion

**Verified on the 16 GiB board:** `stress` finds the limit of Linux, if the pages are scattered, the clocks are high and the K1 is hot. **On the 8 GiB board both begin to fail at 3500**, compared with earlier boots of Linux.

- Use `cpu 1600`, `cci 819` and `stress` for 3 minutes or more with `core=8`, and look at the temperature in `info`.
- **3633 has no margin.** 3650, 17 MT/s above, fails. The limit moves with the temperature of the K1, so better or worse cooling can change it. `[open]`: not measured with another cooler.
- `continue` no longer refuses to start after errors in `stress`. From `v24` on it warns and asks first. Tested on the 8 GiB board: Enter, `n` and `Yes?` go back to the shell, `y` starts U-Boot with that training, and after a new training there is no question.

- **The two boards are not compared at the same temperature.** The fan keeps the K1 of the 8 GiB board cooler, so blocks in the wrong place could appear there too when it is hot, and the 16 GiB board could go above 3633 with a fan. `[open]`

**Not run:** the 8 GiB board with a hot K1, and Linux on it with the training of now; the 16 GiB board above 78 C; other core voltages with a hot K1.

## Documentation updated

- `docs/uboot-driver/index.rst` — `stress`, and how to find a limit
- `docs/overclocking/voltages.rst` — kind of the errors and temperature
- `logsRefs/086` and `087` — note on the errors of byte 0
