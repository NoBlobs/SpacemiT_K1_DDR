<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 096 — CPU above 1.6 GHz: clock, core voltage and heat, 8 GiB board

- **Date:** 2026-12-29
- **Goal:** find the highest CPU clock without errors, and see if 2 GHz is possible.
- **Hypothesis / claim tested:** a higher core voltage allows 2 GHz.
- **Configuration:** Banana Pi BPI-F3 8 GiB, large heatsink and fan. Unless a line says otherwise, DDR 2666 MT/s (fp2, CL26), VDD1 1.80 V, CCI 819.2 MHz, 8 cores. The DDR was trained again at each voltage.
- **Status:** partial. 2 GHz failed in every run. The longest clean load is 33 minutes, at 1800 MHz with the DDR at 3200.

**Above the ratings.** The K1 datasheet (V7.1, section 5.2) and the user manual (section 4.2) give 1.035 V as the **absolute maximum** of `VCC_M1`; the manual gives 0.85 to 1.0 V for operation (section 4.1). Section 1.2 of the datasheet mentions 1.05 V, which mainline Linux uses at 1.6 GHz. Damage or a shorter life was not measured.

## Clock

Above 1600 MHz both clusters use PLL3 undivided. The change goes through 1228 MHz with PLL3 stopped. See `cpuoc.patch` (test code for the DDR shell, not in the driver) and `cpuload.c` (the same from Linux). The clock was measured in each run.

## DDR shell, `stress` with 8 cores

Wrong 64-bit words; "calc" = the integer calculation gave a wrong result too.

| Clock, MHz | 1.05 V | 1.10 V | 1.16 V | 1.18 V | 1.20 V |
|---|---|---|---|---|---|
| 1600 | 0 (12 s) | – | 0 (12 s) | – | – |
| 1632 | hang, 2 of 2 | – | – | – | – |
| 1800 | – | **0, 0 (40 s)** | 0 (12 s) | – | – |
| 1848 | – | 8, 0 (12 s) | **0, 0 (40 s)**, 0 (120 s) | – | – |
| 1872 | – | – | **0, 0 (40 s)** | – | – |
| 1896 | – | – | **0, 0 (40 s)** | 0 (12 s) | – |
| 1920 | – | hang, 2 of 2 | 8, 8 (40 s) | 0 (12 s) | 0 (12 s) |
| 1944 | – | – | – | **0, 0 (40 s)** | **0, 0 (40 s)** |
| 1968 | – | – | millions, calc | 944, 4353208 (12 s) | 0 (12 s), then 64, 48 (40 s) |
| 2000 | – | – | core 1 does not stop | – | calc wrong, 2 of 2 |

- A slower bus divider (3 or 4 instead of 2) did not help at 1920, 1968 or 2000 MHz.
- 12 s is too short: 1920 at 1.16 V and 1968 at 1.20 V were clean in 12 s and failed in 40 s.

## Linux, core voltage fixed

`cpuload`: integer, double and vector work compared with results calculated at 1228 MHz, 30 s; then `mt.c`, 20 s over 3000 MiB. Latency is a pointer chase over 256 MiB, so it does not compare with the 1 GiB and 64 MiB tables of other logs.

| Clock, MHz | Core | Wrong | Copy, GB/s | Latency, ns |
|---|---|---|---|---|
| 1600 | 1.16 V | 0 (memory only) | 7.93, 7.94 | 281.9, 283.4 |
| 1600 | 1.10 V | 0 (memory only) | 7.94 | 284.2 |
| 1800 | 1.10 V | 0 | 8.11 | 275.0 |
| 1800 | 1.16 V | 0 | 8.12 | 278.8 |
| 1848 | 1.16 V | 0 | 8.15 | 275.4 |
| 1872 | 1.16 V | 0 | 8.17 | 274.8 |
| 1896 | 1.16 V | 0 | 8.21 | 269.0 |

From 1600 to 1896 MHz the clock rises 18.5 %, the copy 3.5 %.

## Heat: `cpuload` for 5 minutes

| Clock, core | Result | Highest CPU temperature |
|---|---|---|
| 1896 MHz, 1.16 V | **hang between 210 and about 240 s**, no message | 55 C in the 30 s samples |
| 1800 MHz, 1.10 V | **0 wrong**, 100005 rounds | 52 C |

- The board was under the wind of an air conditioner in both runs. Before that, 30 s at 1896 MHz and 1.16 V reached 55 C too.
- Temperatures of the shell runs (up to 40 C) were read **after** the load and are not peaks.
- The temperature was about level when 1896 MHz hung. The cause of the hang is not known.

## CPU at 1800 MHz with the DDR at 3200

3200 MT/s CL32 (fp2), core 1.10 V, VDD1 1.90 V, the pair of log 072. One training for the shell and one for Linux, under the air conditioner. **No error in any run.**

| Where | Load | Result |
|---|---|---|
| shell | `stress`, 1600 MHz, 40 s | 0 wrong, 8.78 GB/s |
| shell | `stress`, 1800 MHz, 3 x 40 s | 0 wrong, 8.97 GB/s |
| Linux | `cpuload`, 1800 MHz, 30 s | 0 wrong |
| Linux | `mt.c`, 1800 MHz, 20 s and 4 x 30 s | 0 wrong |
| Linux | `cpuload`, 1800 MHz, 5 minutes | 0 wrong, 55 C at most (one sample; the others up to 50 C) |

Core at 1.10 V in every column, `mt.c` in Linux, 20 s:

| | 2666, 1600 MHz | 2666, 1800 MHz | 3200, 1600 MHz | 3200, 1800 MHz |
|---|---|---|---|---|
| Copy, GB/s | 7.94 | 8.11 | 9.00 | 9.38 (4 more runs: 9.29 to 9.34) |
| Latency, ns | 284.2 | 275.0 | 271.1 | 260.7 (4 more runs: 258.6 to 267.2) |

### Builds, without the air conditioner

The same settings and one new training; the air conditioner was off and the board out of its wind, with its own heatsink and fan. `gccloop.sh` of log 072: whole U-Boot builds with `make -j8` in RAM, SHA-256 of the 821 files of each.

| Load | Result | Highest temperature, read each second |
|---|---|---|
| 9 builds, 33 minutes | **9 of 9 the same as in log 072** (`89ba4d274e04170c`), no compiler or kernel fault | CPU 50 C, package 42 C |
| `cpuload` and `mt.c` together, 8 threads each, 2 minutes | 0 wrong in both | **CPU 61 C**, package 48 C |

- A build takes 190.5 to 191.7 s, against 201.2 to 202.4 s at 1600 MHz in log 072: 5.4 % less.
- The room temperature was not measured. The sensors read 31 to 35 C at the start.
- `cpuload` prints 1397 M/s for its loop here and 898 before, both at 1800 MHz: the new build of the program has a faster loop. At 1600 MHz it prints 1240, the same ratio as the clocks.

## Limits of this test

- One board. 1800 MHz at 1.10 V is not proven for hours; with the DDR at 3200 it had three trainings.
- The hang at 1896 MHz was not repeated. 1848 and 1872 MHz had no 5 minute run. No Linux run above 1.16 V.
- The hang at 1896 MHz and the first 5 minute runs were under the air conditioner. Not measured: room temperature, power, the GPU at the same time, DDR above 3200. The 5 minutes at 3200 use the memory little; the memory test alone ran 140 s in all.
- `cpu 1228` after a load above 1600 MHz sometimes reset the board. `HANG or reset` in the shell files, and the hang after 1800 MHz in the first Linux run, can be this: the load itself had ended clean. The likely cause is the closed gate of PLL3/2; after opening it first, it did not happen again.
- The first lines of the 1.05 to 1.16 V file come from test builds that set some clocks wrong (`clock not set`).

## Files

- `shell-1050-1160mv.txt`, `shell-1180-1200mv.txt`, `linux.txt`: results
- `ddr3200.txt`, `oc3200.sh`: results and sequence with the DDR at 3200
- `builds.txt`, `ocgcc.sh`, `gccloop.sh`: results, sequence and loop of the builds
- `cpuoc.patch`, `cpuoc.py`: test code and script of the shell runs
- `cpuload.c`, `mt.c`, `oclin.sh`: Linux load and script (`cpuload.c` got the temperature reading after the first Linux run)
