<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 099 — vkmark: does the gain of the GPU clock depend on the DDR and CPU clocks? 8 GiB board

- **Date:** 2026-12-30
- **Goal:** see if the step of the GPU from 819.2 MHz to 1 GHz gives more or less with the DDR at 3200 and with the CPU at 1800 MHz.
- **Configuration:** Banana Pi BPI-F3 8 GiB, large heatsink and fan. Core 1.10 V, CCI-550 at 819.2 MHz (read in every step). DDR 2666: CL26, VDD1 1.80 V; 3200: CL32, VDD1 1.90 V. Free GPU firmware v1.2, own Mesa build, the vkmark build of log 080, Linux 7.4.0. One boot and one training per DDR rate.
- **Status:** partial: one board, one boot per rate.

> 1.10 V is above the absolute maximum of the core supply in the K1 datasheet (1.035 V).

## Procedure

In each boot, twice: GPU at 819.2 MHz, then at 1 GHz; at each, CPU at 1600, then 1800 MHz. In each step five scenes of vkmark, 1920x1080, 2 s, on the cores 0 and 1: with the other cores idle, then with the cores 2 to 7 reading memory. The CPU clock was checked by measurement in every step.

## Result

160 of 160 runs ended normally; two runs of one step differ by 2.0 % at most. No error in the data read by the CPU. Highest temperature: CPU 42 C, GPU 41 C.

Gain from 819.2 MHz to 1 GHz, **cores 2 to 7 idle**:

| DDR | CPU, MHz | `clear` | `cube` | `vertex` | `desktop` | `effect2d` blur | Mean |
|---|---|---|---|---|---|---|---|
| 2666 | 1600 | +14.3 % | +17.2 % | +16.9 % | +20.6 % | +20.3 % | **+17.9 %** |
| 2666 | 1800 | +14.2 % | +17.0 % | +17.0 % | +20.7 % | +20.3 % | **+17.9 %** |
| 3200 | 1600 | +16.0 % | +17.3 % | +17.4 % | +20.6 % | +20.2 % | **+18.3 %** |
| 3200 | 1800 | +16.2 % | +17.3 % | +17.3 % | +20.6 % | +20.2 % | **+18.3 %** |

The same with **six cores reading memory**:

| DDR | CPU, MHz | `clear` | `cube` | `vertex` | `desktop` | `effect2d` blur | Mean |
|---|---|---|---|---|---|---|---|
| 2666 | 1600 | +2.1 % | +7.8 % | +8.7 % | +16.6 % | +17.2 % | **+10.5 %** |
| 2666 | 1800 | +3.6 % | +9.5 % | +10.3 % | +17.5 % | +17.7 % | **+11.7 %** |
| 3200 | 1600 | +1.1 % | +10.5 % | +9.8 % | +17.6 % | +17.9 % | **+11.4 %** |
| 3200 | 1800 | −0.4 % | +9.9 % | +9.4 % | +17.5 % | +18.5 % | **+11.0 %** |

What each overclock gives alone, and all three together, mean of the five scenes, from GPU 819.2 MHz, CPU 1600 MHz, DDR 2666:

| | Cores idle | Six cores reading |
|---|---|---|
| GPU 1 GHz | +17.9 % | +10.5 % |
| DDR 3200 | +0.9 % | +6.4 % |
| CPU 1800 MHz | +0.3 % | −1.3 % |
| All three | +19.8 % | +17.6 % |

- The DDR rate changes the gain of the GPU clock by 0.4 points, mostly in `clear`; the CPU clock does not change it.
- With the memory busy the GPU clock gives less, and nothing in `clear`, which then waits for memory.
- With the memory busy, the differences between the four rows (about 1 point) are within the spread of the runs: no effect of the DDR or CPU clock on the gain is shown.
- FPS of all steps: `table.txt`.

## Invalid first run

In the first run the CCI was at 491.52 MHz in every step at 1 GHz. The GPU at 819.2 MHz and the CCI share `pll1_d3`. When the GPU leaves it, Linux closes its gate, and the CCI tool then refuses to go back to 819.2 MHz. It showed as a CPU that read 7.25 instead of 9.55 GB/s. The results are kept in `invalid-cci-491-ddr-*.txt` and are not used.

A second try opened only the gate in the MPMU (`0xd4051024` bit 14) and hung the SoC in both boots, because the one of the PLL (`0xd4090104` bit 2) was closed too. With both opened, PLL first, it works (`ocl d3on`). Its two logs were not kept.

Earlier logs with both GPU clocks (080, 088) ran 1 GHz first, so this did not happen there.

## Not covered

Programs limited by the CPU, a display in use, other boards. vkmark does little work on the CPU, so a game can gain more from 1800 MHz than shown here.

## Files

- `ddr-2666.txt`, `ddr-3200.txt`: results; `table.py`, `table.txt`: means and gains
- `vkcpu.sh`, `gpuload.sh`, `ocl.c`: on the board; `cpuload.c` is in log 081, the vkmark build in log 080, the script on the PC in log 098
