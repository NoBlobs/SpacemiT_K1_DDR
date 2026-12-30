<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 101 — Bandwidth of CPU and GPU together, by the loaded cores, 8 GiB board

- **Date:** 2026-12-30
- **Goal:** the bandwidth behind log 100. vkmark gives only FPS, so the GPU side was measured here with a bandwidth test, with the same loaded cores and clocks.
- **Configuration:** as in log 100: Banana Pi BPI-F3 8 GiB, core 1.10 V, CCI-550 at 819.2 MHz (read before and after each step), DDR 2666 CL26 VDD1 1.80 V, 3200 CL32 VDD1 1.90 V. GPU 819.2 MHz and 1 GHz, CPU 1600 and 1800 MHz. One boot and one training per DDR rate.
- **Status:** partial: one board, one boot per rate.

> 1.10 V is above the absolute maximum of the core supply in the K1 datasheet (1.035 V).

## Procedure

`bench-shared` of log 081, changed so that the loaded cores can be chosen. The GPU reads or writes without pause, core 0 submits its jobs, and the chosen cores read or write 64 MiB each. 1 s per phase, two rounds. All data is checked. Cores as in log 100.

**This is not the traffic of vkmark**, but a GPU that does nothing but use the memory. The CPU's bandwidth next to vkmark is in log 100.

## Result

608 phases, no wrong data, highest temperature 46 C (CPU). GB/s, means of two rounds. "Normal": GPU 819.2 MHz, CPU 1600 MHz, DDR 2666. "Raised": 1 GHz, 1800 MHz, 3200.

**GPU reads:**

| Loaded cores | Normal, CPU reads: GPU | CPU | Raised, CPU reads: GPU | CPU | Normal, CPU writes: GPU | CPU | Raised, CPU writes: GPU | CPU |
|---|---|---|---|---|---|---|---|---|
| none | 6.03 | — | 7.24 | — | 6.03 | — | 7.24 | — |
| 1, cluster 0 | 4.11 | 4.65 | 5.00 | 5.30 | 1.49 | 5.96 | 1.69 | 6.68 |
| 1, cluster 1 | 4.11 | 4.68 | 5.00 | 5.34 | 1.50 | 5.97 | 1.69 | 6.69 |
| 2, one cluster | 4.26 | 4.44 | 4.98 | 5.15 | 1.33 | 5.93 | 1.62 | 6.61 |
| 2, both clusters | 2.29 | 7.16 | 2.76 | 8.53 | 1.31 | 5.94 | 1.61 | 6.61 |
| 3, one cluster | 4.29 | 4.40 | 5.04 | 4.93 | 1.31 | 5.96 | 1.56 | 6.59 |
| 3, both clusters | 2.63 | 6.83 | 3.20 | 8.00 | 1.31 | 5.95 | 1.56 | 6.59 |
| 4, one cluster | 3.84 | 5.25 | 4.58 | 5.95 | 1.31 | 5.95 | 1.52 | 6.54 |
| 4, both clusters | 2.92 | 6.56 | 3.52 | 7.62 | 1.32 | 5.96 | 1.53 | 6.54 |
| all | 2.49 | 7.41 | 3.00 | 8.68 | 1.27 | 5.98 | 1.37 | 6.49 |

**GPU writes:**

| Loaded cores | Normal, CPU reads: GPU | CPU | Raised, CPU reads: GPU | CPU | Normal, CPU writes: GPU | CPU | Raised, CPU writes: GPU | CPU |
|---|---|---|---|---|---|---|---|---|
| none | 2.30 | — | 2.55 | — | 2.30 | — | 2.55 | — |
| 1, cluster 0 | 1.71 | 2.62 | 1.87 | 2.81 | 1.63 | 4.27 | 1.75 | 4.68 |
| 1, cluster 1 | 1.70 | 2.61 | 1.88 | 2.82 | 1.63 | 4.28 | 1.77 | 4.71 |
| 2, one cluster | 1.74 | 2.50 | 1.87 | 2.63 | 1.59 | 4.19 | 1.72 | 4.59 |
| 2, both clusters | 1.37 | 4.83 | 1.50 | 5.37 | 1.59 | 4.20 | 1.71 | 4.58 |
| 3, one cluster | 1.71 | 2.46 | 1.85 | 2.52 | 1.55 | 4.13 | 1.68 | 4.50 |
| 3, both clusters | 1.44 | 4.53 | 1.57 | 4.89 | 1.57 | 4.15 | 1.67 | 4.50 |
| 4, one cluster | 1.65 | 2.94 | 1.76 | 3.07 | 1.53 | 4.07 | 1.64 | 4.41 |
| 4, both clusters | 1.47 | 4.38 | 1.61 | 4.69 | 1.52 | 4.07 | 1.65 | 4.43 |
| all | 1.27 | 5.46 | 1.40 | 5.95 | 1.46 | 4.06 | 1.54 | 4.32 |

All eight clock combinations are in `table.txt`.

- **Both read:** with one cluster loaded the GPU keeps 64 to 71 % of its own rate at normal clocks, with both 38 to 48 %.
- **Both read, more cores in both clusters give the GPU more,** not less: 2.29, 2.63 and 2.92 GB/s with 2, 3 and 4 cores at normal clocks. The same at every clock setting; the reason was not examined.
- **CPU writes:** the GPU's reads fall to 19 to 25 %, already with one core, wherever it is.
- **GPU writes, both clusters reading:** the CPU gets 4.4 to 4.8 GB/s, from one cluster 2.5 to 2.9 (normal clocks).
- The sum of both is the highest with both reading: 9.5 to 9.9 GB/s at 2666 and 11.1 to 11.7 at 3200 with both clusters or all cores.
- The GPU clock gives the GPU alone 16 % more reads at 2666 and 20 % at 3200, but at most 7 % more with cores loaded. DDR 3200 gives a reading GPU 12 to 23 % more with reading cores, and nothing alone at 819.2 MHz.

## Certainty

- Two rounds differ by up to 5.8 % (GPU writes), so small differences there mean nothing.
- The GPU's rate is counted over the time it works, 85 % of the time or more. The sums are therefore a little too high.
- With all cores loaded, core 0 also submits the jobs of the GPU.

## Files

- `ddr-2666.txt`, `ddr-3200.txt`: results; `table.py`, `table.txt`: means
- `bwcores.sh`: on the board; `t_shared.c`, `cpuload.h`: the changed test, built as in log 081; `gpuload.sh` and `ocl.c` are in log 099
