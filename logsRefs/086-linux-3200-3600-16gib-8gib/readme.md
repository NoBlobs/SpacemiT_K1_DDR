<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 086 — Linux at 3200 to 3600 MT/s, 16 GiB and 8 GiB boards

- **Date:** 2026-12-28
- **Goal:** the Linux memory test from 3200 to 3600 MT/s on both boards. For the 16 GiB board also the lowest voltages, for the 8 GiB board a repeat of log 071.
- **Hypothesis / claim tested:** the 16 GiB board trains like the 8 GiB one (log 083), so it has the same limit in Linux, 3400 MT/s.
- **Firmware:** the test-only training terminal with both corrections of log 085, started from the eMMC. No change in this firmware or in the driver.
- **Configuration:** two Banana Pi BPI-F3: 16 GiB (Micron) and 8 GiB (Samsung), LPDDR4X x8 dual rank. fp2, CL32, all timings scaled, `rxodt=5 rxdrv=5 socodt=6`, DMI centred, RX Vref step 4, VDD2 1.10 V. CCI-550 at 819.2 MHz. CPU at 1.6 GHz, or 1.23 GHz at a core of 1.00 V. Linux 7.4.0-rc4 on the 16 GiB board, 7.4.0 on the 8 GiB one, both loaded from RAM with a device tree that fixes the core voltage.

> Core voltages of 1.10 and 1.16 V are above the maximum of the K1 datasheet. They were set for these tests only.

## Procedure

`linplan.py` runs one boot per point with `lin2.py`. Each boot has its own training, then `bw.c` and `mt.c` of log 064: 40 s with 8 threads. That is 11 to 13 passes over 13600 MiB, or 25 to 27 over 6800 MiB, about 155 to 195 GB written and checked in both cases.

- **16 GiB:** at each rate the core goes down from 1.16 V with VDD1 at 1.95 V. At the lowest core that passed, VDD1 is then tried from 1.80 V up.
- **8 GiB:** every rate at 1.16 + 1.95 V, then the clean pairs of log 071 again.

**A pair counts as clean with two boots without a wrong word.** That is 80 s of test, not a proof of stability.

**Heatsink.** The owner put a heatsink on the DRAM of the 16 GiB board during the series, after 17:13. The five boots before that, one per rate at 1.16 + 1.95 V, ran without it. All others counted here ran with it. Three boots at 3200 in between (1.10, 1.05 and 1.00 V, all without errors) are **not counted**, on the owner's word, because it is not certain whether the heatsink was on. They were repeated. For the 8 GiB board no heatsink was mentioned.

## Result, 16 GiB board

Wrong 64-bit words, one number per boot. **Bold**: clean in at least two boots. † one of these boots ran without the heatsink.

| Rate | Core | VDD1 1.95 V | VDD1 1.80 V |
|---|---|---|---|
| 3200 | 1.16 V | **0, 0** † | – |
| 3200 | 1.10 V | 0 | – |
| 3200 | 1.05 V | 0 | – |
| 3200 | 1.00 V | 0 | **0, 0** |
| 3300 | 1.16 V | **0, 0** † | – |
| 3300 | 1.10 V | 0 | – |
| 3300 | 1.05 V | 0 | – |
| 3300 | 1.00 V | 0 | **0, 0** |
| 3400 | 1.16 V | **0, 0** † | – |
| 3400 | 1.10 V | 0 | – |
| 3400 | 1.05 V | 0 | **0, 0** |
| 3400 | 1.00 V | 7 or more, then hang; 76 or more, then hang | – |
| 3500 | 1.16 V | **0, 0** † | – |
| 3500 | 1.10 V | 0 | **0, 0** |
| 3500 | 1.05 V | 2, 0 | – |
| 3500 | 1.00 V | hang in U-Boot; hang while the kernel starts | – |
| 3600 | 1.16 V | **0, 0, 0, 0, 0** † | **0, 0** |
| 3600 | 1.10 V | 28 or more, then hang; 8 or more, then kernel panic | – |

| Rate | Lowest clean pair | Read, write (GB/s) | Latency, 1 GiB |
|---|---|---|---|
| 3200 | 1.00 + 1.80 V | 8.5 to 9.2, 9.8 to 10.0 | 396 to 397 ns |
| 3300 | 1.00 + 1.80 V | 7.9 to 9.2, 10.1 | 390 to 391 ns |
| 3400 | 1.05 + 1.80 V | 8.4 to 9.3, 10.5 to 10.6 | 366 to 367 ns |
| 3500 | 1.10 + 1.80 V | 9.4 to 9.7, 10.9 | 362 ns |
| 3600 | 1.16 + 1.80 V | 9.4 to 10.2, 11.1 | 360 ns |

The latency at a core of 1.00 V is higher because the CPU runs at 1.23 GHz. At 1.16 V, with the CPU at 1.6 GHz, 3600 writes 11 to 14 % faster than 3200 and its latency is about 4 % lower. The read figures of this board vary from 7.9 to 10.7 GB/s without following the rate, so they show no gain. The 8 GiB board does not vary like this; the cause was not examined.

- **3600 is clean on this board**, in 7 of 7 boots at a core of 1.16 V. Higher rates were not run in Linux.
- **VDD1 can stay at its normal 1.80 V at every rate.** The core alone sets the limit: 1.00 V up to 3300, then about 0.05 V more for each 100 MT/s.
- **All classified or printed errors are in byte 0**, bits 4 and 5. All classified ones are read errors.
  - *Correction, 2026-12-29:* these are not errors of a data line. The value is the right one of the word 16 bytes before or after, and only byte 0 differs between the two addresses (log 094).
- **The hangs in the memory test start as read errors.** In 4 of 4 such boots wrong words were printed before the silence; one ended in `Oops - illegal instruction` and a kernel panic.
- Every point trained at the first try, also those that hang. The software windows were 7 to 9 steps wide, and 8 or 9 at the points that failed.
- The fixed RX Vref step 4 was at most one step from the middle of the widest windows in every training, on both boards.
- No boot printed `Disabling IRQ #15` (log 071 had it at 0.95 V, which was not tried here).

### The heatsink

It cannot be judged from these runs. 3600 at 1.16 + 1.95 V was clean without it (one boot) and with it (four). A point that fails without it and passes with it would be needed. The temperature was not measured.

## Result, 8 GiB board

| Rate | Core + VDD1 | This log | With logs 071 and 073 |
|---|---|---|---|
| 3200 | 1.16 + 1.95 V | 0 | 2 of 2 boots clean |
| 3200 | 1.16 + 1.80 V | **0, 0** | 4 of 4 |
| 3200 | 1.05 + 1.90 V | **0, 0** | 7 of 7 |
| 3300 | 1.16 + 1.95 V | 0 | 2 of 2 |
| 3300 | 1.16 + 1.80 V | 4, 0 | **3 of 4** |
| 3300 | 1.10 + 1.85 V | **0, 0** | 4 of 4 |
| 3400 | 1.16 + 1.95 V | 0 | 2 of 2 |
| 3400 | 1.05 + 1.95 V | **0, 0** | 5 of 5 |
| 3500 | 1.16 + 1.95 V | 0, 3, 1 | 2 of 5 |
| 3600 | 1.16 + 1.95 V | 42, 120, 104 | 0 of 5 |

- **3400 stays the highest rate with a clean pair on this board.**
- **3300 at 1.16 + 1.80 V is no longer clean**: log 071 had two clean boots there, the third had 4 wrong words.
- All 274 wrong words are read errors in byte 4, as most in log 071.
- Reads 10.6 to 11.4 GB/s, writes 9.9 to 11.1 GB/s, latency 356 to 380 ns: the same as in log 071.

## Conclusion

The hypothesis is **refuted**. The boards train alike but not to the same limit in Linux: 3400 MT/s on the 8 GiB board, 3600 or more on the 16 GiB one, which also needs lower voltages. At 3200 it is clean with 1.00 + 1.80 V, where the 8 GiB board had 518 wrong words (log 071). Each board fails in one byte, and not in the same one.

One board of each size was tested, so this says nothing about the DRAM makers or sizes in general; the SoC and the board differ too.

Not covered: runs longer than 40 s, the core below 1.00 V, rates above 3600 and CL other than 32 on the 16 GiB board, the GPU on it, the temperature, and the standalone firmware at these rates.

## Files

- `runs.json` — all 62 boots: training, regulators, speeds and test result; `heatsink` on the 16 GiB runs
- `linux-16gib.log.gz`, `linux-8gib.log.gz` — commands and result lines of the serial logs, one heading per boot
- `lin2.py`, `linplan.py` — one boot, and the series

## Documentation updated

- `docs/overclocking/` — index, voltages, memory, results and method
