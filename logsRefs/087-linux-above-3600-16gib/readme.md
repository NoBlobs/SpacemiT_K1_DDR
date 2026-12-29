<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 087 — Linux above 3600 MT/s, 16 GiB board

- **Date:** 2026-12-28
- **Goal:** the highest rate at which the 16 GiB board passes the Linux memory test. Log 086 stopped at 3600, clean in 7 of 7 boots.
- **Hypothesis / claim tested:** the board trains up to 3966 (log 083), so Linux may run above 3600.
- **Firmware:** the test-only training terminal of log 086, from the eMMC. No change in this firmware or in the driver.
- **Configuration:** as log 086: Banana Pi BPI-F3, 16 GiB (Micron) LPDDR4X x8 dual rank, fp2, CL32, all timings scaled, `rxodt=5 rxdrv=5 socodt=6`, DMI centred, RX Vref step 4, VDD2 1.10 V, CCI-550 at 819.2 MHz, CPU at 1.6 GHz, Linux 7.4.0-rc4 from RAM. The owner's heatsink was on the DRAM.

> Core voltages of 1.10 and 1.16 V are above the maximum of the K1 datasheet. They were set for these tests only.

## Procedure

1. SPL only: three trainings per point from 3700 to 4000, CL32 and CL40, at 1.16 + 1.95 V, 4 MiB checked per rank.
2. Linux with CL32 at 1.16 + 1.95 V, one boot per point, one training each (`linplan.py`, with `lin2.py` of log 086 and the programs of log 064: 40 s, 8 threads, 13600 MiB).
3. 3633 and 3666, and 3700 again. Then 3666 and 3700 with the write Vref fixed (`txfix=26`), because one training at 3700 had chosen MR14 = 31 and gave write errors.
4. 3633 with lower voltages.

## Result

### Training in the SPL, 1.16 + 1.95 V

| Rate | CL32 | CL40 |
|---|---|---|
| 3700, 3800, 3866, 3900 | 12/12 | 12/12 |
| 3933 | 3/3 | 2/3 |
| 3966 | 3/3 | 2/3 |
| 4000 | 1/3 | 1/3 |

Every training of this step that passed had a window of 7. At 3200 to 3600 it was 8 or 9 at the same voltages (log 086). The failures are single wrong bits in the memory check.

### Linux

Wrong 64-bit words, one entry per boot.

| Rate | Core + VDD1 | Write Vref | Result |
|---|---|---|---|
| **3633** | 1.16 + 1.95 V | chosen (28, 29) | **0, 0** |
| **3633** | 1.16 + 1.80 V | chosen (24, 30) | **0, 0** |
| 3633 | 1.10 + 1.95 V | chosen (29, 30) | wrong words, then kernel panic; wrong words, then hang |
| 3666 | 1.16 + 1.95 V | chosen (21, 29) | 2, 8 |
| 3666 | 1.16 + 1.95 V | fixed, 26 | 0 |
| 3700 | 1.16 + 1.95 V | chosen (31, 21) | 20 or more, then hang; 8 or more, then hang |
| 3700 | 1.16 + 1.95 V | fixed, 26 | 58 or more, then the test program died; 28 or more, then no result |
| 3800 | 1.16 + 1.95 V | chosen | hang while the kernel starts |
| 3866, 3900, 3933, 3966 | 1.16 + 1.95 V | chosen | hang before the U-Boot prompt, 4 of 4 |

- **3633 is the highest rate with a clean pair**, with VDD1 at its normal 1.80 V. Like 3600, it needs a core of 1.16 V.
- At 3633: writes 11.2 to 11.3 GB/s, reads 9.4 to 10.3 GB/s, latency in 1 GiB 356 to 358 ns. That is the same as at 3600 (log 086).
- **3666 is at the edge**: 1 clean boot of 3.
- **The errors are mostly reads of byte 0**, as in log 086. At 3666 and 3700 the other bytes appear too, and one boot at 3666 had errors only in bytes 1 and 2.
  - *Correction, 2026-12-29:* these are not errors of a data line. The value is the right one of the word 16 bytes before or after, and only byte 0 differs between the two addresses (log 094).
- **First write errors on this board:** 16 of the first 20 wrong words of one boot at 3700, all in byte 6. That training had chosen MR14 = 31. The two boots with 26 had read errors only. One boot does not prove that the write Vref was the cause.
- The training keeps the first of the widest MR14 steps, so its choice moved between 21 and 31 at 3666 and 3700 with nearly equal windows. A step in the middle of the plateau would vary less; the same open point exists for RX Vref.

## Conclusion

**Confirmed by one step only:** 3633 is clean, 3666 is not, and from 3866 up the board does not reach the U-Boot prompt although it trains. The training passes about 330 MT/s beyond the rate that Linux can use.

3633 is 0.9 % above 3600 with no measurable gain in speed. Two boots of 40 s per pair are a filter, not a proof.

Not covered: CL40 in Linux, a core above 1.16 V, other RX Vref steps, drive or ODT codes at these rates, fp3, longer runs, and the 8 GiB board, whose limit is 3400.

## Files

- `spl-trainings.txt` — result of every training of step 1
- `runs.json` — the 18 Linux boots: training, regulators, speeds and test result. Tag `t26` is the fixed write Vref, `o` and `o2` the others
- `linux-and-spl.log.gz` — commands and result lines of the serial log
- `linplan.py` — the series, now with CL and more settings from the environment

## Documentation updated

- `docs/overclocking/` — index, voltages, memory, results and method
