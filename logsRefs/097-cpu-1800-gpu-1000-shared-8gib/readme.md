<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 097 — CPU at 1800 MHz and GPU at 1 GHz on the memory together, 8 GiB board

- **Date:** 2026-12-29
- **Goal:** memory bandwidth and latency of the CPU at 1800 MHz while the GPU at 1 GHz uses the memory too, with the DDR at 3200.
- **Hypothesis / claim tested:** a faster CPU gets more bandwidth, alone or against the GPU.
- **Configuration:** Banana Pi BPI-F3 8 GiB, large heatsink and fan, no air conditioner. Core 1.10 V (shared by CPU and GPU), CCI-550 at 819.2 MHz, GPU at 1 GHz from `pll2_d3`. 3200: CL32, VDD1 1.90 V. **Reference at 2666:** CL26, VDD1 1.80 V. One training and one boot for each rate.

> 1.10 V is above the absolute maximum of the core supply in the K1 datasheet, 1.035 V.

## Procedure

`bench-shared` of log 081: seven threads on the cores 1 to 7, core 0 submits the jobs of the GPU, 2 s per pair, two rounds. Both sides check their data. At 3200 the CPU clock went 1600, 1800, 1600, 1800 MHz in the same boot; at 2666 1600, 1800 MHz. The speed of `cpu compute` confirms the clocks: 1.864 and 2.097 Gstep/s, +12.5 %.

After it, at 3200 and 1800 MHz: all tests of `testGpuFwVulkan`, and `xfer` and `image-copy` 50 times each.

## Result

**No error in 204 measurements.** GPU tests: 62 passed, 2 skipped as in log 088, 0 failed; `xfer` and `image-copy` 100 of 100. Highest temperatures: CPU 46 C, GPU 39 C.

Means; all values with their range are in `table.txt`. The last column is 3200 with 1800 MHz against 2666 with 1600 MHz.

| | 2666, 1600 | 2666, 1800 | 3200, 1600 | 3200, 1800 | Gain |
|---|---|---|---|---|---|
| CPU reads, alone, GB/s | 9.34 | 9.36 | 10.67 | 10.72 | +15 % |
| CPU writes, alone, GB/s | 8.32 | 8.32 | 9.81 | 9.81 | +18 % |
| GPU reads, alone, GB/s | 7.02 | 7.00 | 7.21 | 7.22 | +3 % |
| **Both read:** CPU, GB/s | 7.09 | 7.12 | 8.26 | 8.29 | +17 % |
| — GPU | 2.71 | 2.68 | 3.24 | 3.21 | +19 % |
| — sum | 9.80 | 9.80 | 11.50 | 11.51 | +17 % |
| **GPU reads, CPU writes:** CPU, GB/s | 5.95 | 5.95 | 6.46 | 6.46 | +8 % |
| — GPU | 1.32 | 1.32 | 1.42 | 1.43 | +8 % |
| CPU latency, alone, ns | 246.6 | 239.5 | 239.4 | 234.7 | −5 % |
| CPU latency, GPU reads, ns | 271.4 | 264.0 | 258.7 | 253.9 | −6 % |
| GPU latency, alone, ns | 674 | 674 | 665 | 665 | −1 % |
| GPU latency, CPU reads, ns | 1049 | 1060 | 943 | 952 | −9 % |

- **1800 MHz gives no more bandwidth**, alone or together with the GPU: at most 0.5 % at the same DDR rate. The gain comes from the DDR.
- **The latency of the CPU falls by 2 to 3 %** with 1800 MHz.
- The GPU loses about 1 % of its reads when the CPU at 1800 MHz reads too. This is seen at both rates, but is close to the spread.
- Together at 3200 they read 11.5 GB/s, 90 % of the 12.8 GB/s of the 32-bit bus.
- While the CPU reads too, the GPU keeps 45 % of its own bandwidth and the CPU 77 %, as in log 081.

The writes of the GPU differ by up to 6 % between rounds with equal settings, as in logs 082 and 088, so no effect of the CPU clock can be read from them.

## The first try hung

Both boots of the first try hung before the first measurement (`hang.txt`), at 1600 MHz. The script had moved the CPU to the 1228 MHz source while Linux was at 1600 MHz; its gate was probably closed. With Linux moved to 1228 MHz first, both boots ran to the end. This was an error of the test script, not a limit of the hardware.

## Conclusion

The hypothesis is **refuted** for bandwidth: at 1600 MHz the CPU already fills what the memory path gives.

Not covered: hours of load, other trainings, graphics programs with a loaded CPU at 1800 MHz, the 16 GiB board.

## Files

- `runs.txt`, `hang.txt`: results of the good run and of the first try
- `table.py`, `table.txt`: grouping of the results, mean, range and count
- `ocshared.sh`, `shared-on-board.sh`: scripts on the PC and on the board
- `ocl.c`: CPU clock, load and temperature program
