<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 076 — GPU bandwidth with the bus clock at 245.76 and 307.2 MHz, 3200 MT/s, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** find out whether the bus clock `pmua_aclk` limits the GPU's memory bandwidth (logs 074 and 075).
- **Hypothesis / claim tested:** the GPU reaches the DDR controller through a bus clocked by `pmua_aclk`, so a faster `pmua_aclk` raises its bandwidth.
- **Configuration:** as in log 075: BPI-F3, 8 GiB, 3200 MT/s, CL32, core 1.10 V, VDD1 1.90 V, CCI-550 at 819.2 MHz, GPU firmware v1.2, same test program.

> A core voltage of 1.10 V is above the maximum of the K1 datasheet.

## Procedure

One boot and one training (`gpuaclk.sh B`). With the GPU at 1 GHz and then at 819.2 MHz, `pmua_aclk` (`0xd4282b88` bit 0) went 245.76 → 307.2 → 245.76 → 307.2 MHz. At each step: `bench-bandwidth` and `bench-memlat`, 4 samples each. As a control, `reglat.c` timed single uncached CPU reads of an APMU register and of the GPU's `CORE_ID`.

Linux showed no user of `pll1_d8_307p2`, the source of 307.2 MHz, so in theory it could close the gate (the trap of log 074). The gate was open at every check, and nothing hung. A first run (A) stopped before the GPU tests because of a stricter check of mine; its CPU control ran.

## Result

All 16 GPU tests passed: no wrong word. Medians of the two rounds, GB/s (10⁹ bytes); copy and texture add the bytes read and written:

| | 245.76 MHz | 307.2 MHz |
|---|---|---|
| GPU 1 GHz, read | 4.78 / 4.93 | 4.81 / 4.87 |
| GPU 1 GHz, write | 2.55 / 2.60 | 2.53 / 2.55 |
| GPU 1 GHz, copy | 2.67 / 2.74 | 2.73 / 2.67 |
| GPU 1 GHz, texture | 0.95 / 0.95 | 0.95 / 0.95 |
| GPU 1 GHz, latency at 64 MiB | 663 / 663 ns | 663 / 663 ns |
| GPU 819 MHz, read | 4.52 / 4.65 | 4.58 / 4.54 |
| GPU 819 MHz, write | 2.30 / 2.27 | 2.29 / 2.29 |
| GPU 819 MHz, copy | 2.67 / 2.72 | 2.67 / 2.71 |
| GPU 819 MHz, texture | 0.78 / 0.78 | 0.78 / 0.78 |
| GPU 819 MHz, latency at 64 MiB | 757 / 757 ns | 757 / 757 ns |
| CPU, 8 threads, read | 10.61 | 10.76 |
| CPU, 8 threads, write | 9.84 | 10.02 |
| **Control: CPU reads an APMU register** | **89.5 ns** | **78.3 ns** |
| **Control: CPU reads a GPU register, GPU 1 GHz** | **85.5 ns** | **82.7 ns** |
| **Control: CPU reads a GPU register, GPU 819 MHz** | **93.6 ns** | **86.5 ns** |

- **`pmua_aclk` makes no difference to the GPU's memory traffic**, in bandwidth or in latency.
- The control shows that the change was real, and that the CPU's way to the GPU registers does use this clock.
- The latency differs by 1 % from log 075 (663 and 656 ns). That is another training, so compare only inside one boot.

## Conclusion

The hypothesis is **refuted**. With log 075, neither the CCI-550 nor `pmua_aclk` limits the GPU. The memory rate and the GPU clock each change its reads by about 5 to 11 % only (log 074).

A remark on the numbers of log 074: up to 16 KiB one read costs 369 ns at 1 GHz and 450 ns at 819.2 MHz, which is **369 GPU cycles** in both cases. That part of the latency is in the GPU and in the loop of the test.

What is left: how many requests the GPU keeps open at a time, the shaders and Mesa, or a bus whose clock is not known. None of them was tested.

## Files

- `runs.log` — all results of run B
- `terminal.log.gz` — serial log of runs A and B
- `gpuaclk.sh`, `reglat.c`, `cci.c` — script, register timer, and the tool that sets the clocks

## Documentation updated

- `docs/hardware/clocks-and-pmu.rst`
