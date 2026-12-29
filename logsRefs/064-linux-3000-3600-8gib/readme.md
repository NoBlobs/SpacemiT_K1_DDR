<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 064 — Linux from 2666 to 3600 MT/s, 8 GiB board

- **Date:** 2026-12-27
- **Goal:** find which of the rates that train (logs 062 and 063) keep data intact in Linux, and what they gain.
- **Hypothesis / claim tested:** a rate that passes the training checks in the SPL is stable.
- **Firmware:** the test-only training terminal of log 063, loaded into RAM over FDL. No rate, timing or voltage was changed in this firmware or in the driver.
- **Configuration:** Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank. Linux 7.4.0 with the root file system read-only, the CPU at 1.6 GHz and a device tree that holds the core voltage. fp2 unless stated. Above 2666: VDD1 1.95 V, `rxodt=5 rxdrv=5 socodt=6`, all timings scaled.

> The core voltages of 1.10 V and 1.16 V are above the maximum of the K1 datasheet. They were set for these tests only.

## Procedure

`mt.c` writes and checks 6800 MiB with 8 threads for about 42 s and reads every wrong word again, to tell read errors from write errors. `bw.c` measures bandwidth and pointer-chase latency. Each line is one boot unless stated. The interconnect clock is the one after boot, except where log 065 is named.

## Result

### Errors by rate and core voltage

Wrong 64-bit words / passes of 6.8 GB. 3000 and 3200 use CL32 and RX Vref step 4, and add the runs with the CCI at 819 MHz and 1 GHz of log 065, which does not change the error rate.

| Core | 2666 (VDD1 1.80 V) | 3000 | 3200 | 3600 |
|---|---|---|---|---|
| 1.16 V | see log 065 | 1 / 85 | 8 / 21 | 305 / 21 (CL40); CL36 and fp3: programs crash |
| 1.10 V | see log 065 | 12 / 39 | 18 / 45 | errors in the first pass (CL36) |
| 1.05 V | **0 / 27** | **0 / 46** | 441 / 21 | Linux did not start |
| 1.00 V | not run | not run | not run | hang before U-Boot |

- **3600 is not usable** at any voltage tried, although the SPL passes it every time. Three later boots at 3600 with CL40 did not reach a shell.
- **3200 always shows errors.** At 1.10 V one run gave 1 wrong word in 21 passes and another gave 8 in 11, so a single run does not rank close settings.
- **3000 is not proven stable.** It gave no error at 1.05 V and 1 in 85 passes at 1.16 V, but 12 in 39 in the only boot at 1.10 V. A voltage between two good ones being worse points to a difference from one training to the next, not to the voltage.
- 3400 and 3200 with CL36 at 1.05 V hung in training, once each.

### The errors at 3200

All are read errors: the second read is correct. With the read DBI on, every one inverts a whole byte, always byte 4 of the 64-bit word. With the read DBI off they become single bits. Core 1.10 V, one run each:

| RX Vref step | DBI on | DBI off |
|---|---|---|
| 3 (chosen by the training) | 67 / 21 | 1267 / 19, all 0 read as 1 |
| 4 | 1 / 21, then 8 / 11 | 24 / 19, all 0 read as 1 |
| 5 | 157 / 19 | 11 / 19, all 1 read as 0 |

- **The training picks a low RX Vref.** The widths over the steps form a plateau, for example `6 7 7 8 8 8 7 6 5` at 3200, and `k1_eye_train_rx_vref()` keeps its first step. The direction of the errors changes between steps 4 and 5, so the best level is between them. This firmware uses the same rule. At 2666 it causes no known error.
- **`ddr+0x30c` bit 9 enables the read DBI** (`0x200` of the fixed field `0x314`). With the bit clear, the RX delay of the DMI line (`byte+0x50`) passes at all 32 codes, so the line is no longer used.

### DMI delays at 3600

The independent eye moves the DQ lanes and leaves the DMI delays (TX `byte+0x20`, RX `byte+0x50`) where the hardware training put them. Centring them as well did not help: a 30 s cached test in the SPL gave 5, 7 and 3 wrong words with it, and 1, 6 and 8 without. 2666 gave 0 in a shorter run.

### Speed with the CCI clock of the boot

8 threads, GB/s, and latency over 1 GiB:

| Rate | Read | Write | Copy | Latency |
|---|---|---|---|---|
| 2666, 1.05 V | 7.53 | 7.82 | 3.76 | 415 ns |
| 3000, 1.05 V | 7.55 | 7.82 | 3.90 | 410 ns |
| 3200, 1.10 V | 7.53 | 7.83 | 4.03 | 400 ns |
| 3600, 1.16 V, CL40 | 7.60 | 7.91 | 4.20 | 391 ns |

Read and write do not follow the DDR rate. The interconnect limits them (log 065).

## Conclusion

The hypothesis is **refuted**: training checks in the SPL do not prove a rate. On this board 3000 MT/s had no errors in the one boot at 1.05 V and some in others, 3200 always has errors and 3600 corrupts data. 2666 stays the highest rate of the firmware.

Not covered: long runs (hours), other temperatures, the 16 GiB board, 3000 below 1.05 V, several boots per setting, and the middle of the RX Vref plateau as a training rule.

## Files

- `linux-runs.json` — one line per boot, failed ones included
- `terminal-linux.log` — commands, training and test result lines of the serial logs
- `spl-stress.txt` — cached memory test in the SPL
- `mt.c`, `bw.c` — the test programs

## Documentation updated

- `docs/firmware/notes.rst` — rates above 3200, RX Vref plateau
- `docs/firmware/training-pass.rst` — RX Vref rule
- `docs/hardware/phy.rst` — read DBI and DMI delays
