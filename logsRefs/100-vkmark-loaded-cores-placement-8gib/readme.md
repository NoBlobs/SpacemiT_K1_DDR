<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 100 — vkmark while one to eight cores load the memory, by cluster, 8 GiB board

- **Date:** 2026-12-30
- **Goal:** what graphics loses to a CPU that uses the memory, by the number of cores and their cluster, with the normal and the raised clocks of GPU (819.2 MHz, 1 GHz), CPU (1600, 1800 MHz) and DDR (2666, 3200).
- **Configuration:** as in log 099: Banana Pi BPI-F3 8 GiB, core 1.10 V, CCI-550 at 819.2 MHz (read after every loaded step), DDR 2666 CL26 VDD1 1.80 V, 3200 CL32 VDD1 1.90 V. One boot and one training per DDR rate.
- **Status:** partial: one board, one boot per rate.

> 1.10 V is above the absolute maximum of the core supply in the K1 datasheet (1.035 V).

## Procedure

Cluster 0 has the cores 0 to 3, cluster 1 the cores 4 to 7. vkmark always runs on the cores 0 and 1, five scenes of log 098, 1920x1080, 2 s each. The load (`cpuset.c`) is one thread per core that reads or writes 64 MiB of its own without pause and checks the data.

| Name | Loaded cores |
|---|---|
| 1, cluster 0 / 1 | 3 / 7 |
| 2, 3, 4 in one cluster | 6-7 / 5-7 / 4-7 |
| 2, 3, 4 in both | 3+7 / 2,3+7 / 2,3+6,7 |
| all | 0 to 7, so vkmark shares the cores 0 and 1 with the load |

Reading and no load: two rounds. Writing: one round.

## Result

232 of 232 steps ended normally, no error in the data of the CPU, highest temperature 51 C (CPU).

Mean change of FPS over the five scenes, against the same clocks without load. "Normal": GPU 819.2 MHz, CPU 1600 MHz, DDR 2666. "Raised": 1 GHz, 1800 MHz, 3200. FPS is the mean of the five scenes. CPU: GB/s while vkmark runs.

| Cores reading | Normal: FPS | Change | CPU | Raised: FPS | Change | CPU | Raised against normal |
|---|---|---|---|---|---|---|---|
| none | 209.6 | | | 247.5 | | | +19.1 % |
| 1, cluster 0 | 160.9 | −13.4 % | 4.51 | 180.3 | −15.3 % | 4.88 | +16.1 % |
| 1, cluster 1 | 166.6 | −12.0 % | 4.56 | 188.0 | −13.6 % | 4.89 | +16.7 % |
| 2, one cluster | 159.9 | −14.0 % | 5.38 | 181.5 | −15.4 % | 5.63 | +16.9 % |
| **2, both clusters** | 123.3 | **−27.9 %** | 7.61 | 141.9 | **−28.4 %** | 8.64 | +17.8 % |
| 3, one cluster | 160.1 | −14.0 % | 5.07 | 179.8 | −15.9 % | 5.29 | +16.2 % |
| 3, both clusters | 123.2 | −27.6 % | 7.55 | 140.6 | −28.4 % | 8.44 | +17.2 % |
| 4, one cluster | 156.3 | −15.2 % | 5.64 | 175.4 | −17.1 % | 5.92 | +16.0 % |
| 4, both clusters | 123.0 | −27.6 % | 7.61 | 139.8 | −28.6 % | 8.45 | +17.0 % |
| all | 87.7 | −39.0 % | 8.56 | 98.7 | −40.3 % | 9.71 | +15.5 % |

| Cores writing | Normal: FPS | Change | CPU | Raised: FPS | Change | CPU | Raised against normal |
|---|---|---|---|---|---|---|---|
| 1, cluster 0 | 165.0 | −12.7 % | 6.83 | 184.6 | −15.6 % | 7.35 | +15.0 % |
| 1, cluster 1 | 167.5 | −11.7 % | 6.90 | 187.4 | −14.6 % | 7.50 | +15.0 % |
| 2, one cluster | 161.6 | −13.8 % | 6.68 | 182.1 | −16.0 % | 7.61 | +15.8 % |
| 2, both clusters | 159.6 | −14.5 % | 6.72 | 178.8 | −17.0 % | 7.64 | +15.3 % |
| 3, one cluster | 158.3 | −15.1 % | 6.59 | 176.3 | −17.9 % | 7.43 | +14.9 % |
| 3, both clusters | 156.5 | −15.5 % | 6.66 | 174.9 | −18.2 % | 7.55 | +15.0 % |
| 4, one cluster | 155.8 | −15.9 % | 6.51 | 172.8 | −19.0 % | 7.31 | +14.3 % |
| 4, both clusters | 154.1 | −16.6 % | 6.59 | 170.0 | −19.9 % | 7.38 | +14.0 % |
| all (uncertain) | 130.8 | −23.8 % | 6.88 | 128.6 | −31.3 % | 7.81 | |

Gain of each clock alone with the same load, reading, against normal:

| Cores reading | GPU 1 GHz | CPU 1800 MHz | DDR 3200 |
|---|---|---|---|
| none | +18.0 % | +0.2 % | +0.5 % |
| one cluster (1 to 4 cores) | +13.2 to +14.4 % | −0.1 to +0.8 % | +2.3 to +2.6 % |
| both clusters (2 to 4 cores) | +10.7 to +11.2 % | −0.6 to +1.4 % | +5.3 to +8.7 % |
| all | +10.8 % | +1.4 % | +5.6 % |

- **Reading: the number of clusters counts, not the number of cores.** One core costs nearly as much as four of the same cluster; two cores in two clusters cost 1.7 to 2 times as much as two in one, at all eight clock settings.
- The reason fits the bandwidth: with vkmark running, one cluster reads 4.4 to 6.1 GB/s, two read 7.4 to 8.8 GB/s. This points to a limit per cluster; which part sets it was not examined.
- **Writing: the placement hardly counts.** One core writes as much as four, and the loss is 10 to 22 % for 1 to 4 cores.
- `clear` loses the most, up to 75 %; `effect2d` blur the least, 17 % at most.
- One core on cluster 0, where vkmark runs, costs 1 to 2 points more than one on cluster 1.
- The raised clocks lose a little more in percent, but are always faster in FPS, except with all cores writing.

## Certainty

- One scene differs between the two rounds by up to 5 % when both clusters read, 6.7 % once, and 9.3 % with all cores. Differences of 1 to 2 points there mean nothing.
- **All cores writing** ran once, and vkmark had to share its cores: at one setting `cube` changes from 136 to 169 FPS by the CPU clock alone. No gain of a clock can be read from it.
- "One cluster" with 2 to 4 cores was always cluster 1, and "3 in both" always two cores in cluster 0.
- Threads that do nothing but use the memory are a worst case.

## Files

- `ddr-2666.txt`, `ddr-3200.txt`: results; `table.py`, `table.txt`: all 80 load and clock combinations for each kind of access, by scene
- The bandwidth of CPU and GPU with the same cores is in log 101
- `vkcores.sh`, `cpuset.c`: on the board (`cpuload.h` is in log 081, `gpuload.sh` and `ocl.c` in log 099, the script on the PC in log 098)
