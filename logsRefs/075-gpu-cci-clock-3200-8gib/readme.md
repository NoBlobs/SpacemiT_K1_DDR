<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 075 — GPU bandwidth with the CCI-550 at 491 and 819 MHz, 3200 MT/s, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** find out whether the CCI-550 clock is what limits the GPU's memory bandwidth (log 074).
- **Hypothesis / claim tested:** the GPU goes through the CCI-550, so a slower CCI lowers its bandwidth.
- **Configuration:** as in log 074 at 3200 MT/s: BPI-F3, 8 GiB, CL32, core 1.10 V, VDD1 1.90 V, GPU firmware v1.2, same test program.

> A core voltage of 1.10 V is above the maximum of the K1 datasheet.

## Procedure

One boot and one training (`gpucci.sh`). With the GPU at 1 GHz and then at 819.2 MHz, the CCI went 819.2 → 491.52 → 819.2 → 491.52 MHz. At each step: `bench-bandwidth` and `bench-memlat`, 4 samples each. The CPU was measured at both CCI clocks at the end, as a control. The GPU stayed on, because of the shared clock source (log 074).

## Result

All 16 GPU tests passed: no wrong word. Medians of the two rounds, GB/s (10⁹ bytes); copy and texture add the bytes read and written:

| | CCI 491 MHz | CCI 819 MHz |
|---|---|---|
| GPU 1 GHz, read | 4.82 / 4.79 | 4.83 / 4.93 |
| GPU 1 GHz, write | 2.58 / 2.62 | 2.52 / 2.52 |
| GPU 1 GHz, copy | 2.67 / 2.68 | 2.68 / 2.69 |
| GPU 1 GHz, texture | 0.95 / 0.95 | 0.95 / 0.95 |
| GPU 1 GHz, latency at 64 MiB | 657 / 657 ns | 656 / 657 ns |
| GPU 819 MHz, read | 4.55 / 4.66 | 4.53 / 4.59 |
| GPU 819 MHz, write | 2.37 / 2.27 | 2.28 / 2.33 |
| GPU 819 MHz, copy | 2.74 / 2.69 | 2.69 / 2.67 |
| GPU 819 MHz, texture | 0.78 / 0.78 | 0.78 / 0.78 |
| GPU 819 MHz, latency at 64 MiB | 750 / 750 ns | 750 / 750 ns |
| **CPU, 8 threads, read (control)** | **7.61** | **10.70** |
| CPU, 8 threads, write (control) | 7.82 | 9.79 |

- **The CCI clock makes no difference to the GPU.** The changes are up to 4 %, in both directions, and as large as those between two rounds at the same clock.
- The control shows that the change of clock was real: the CPU reads 41 % more with the CCI at 819.2 MHz.
- The latency is the clearest sign: a clock 40 % slower in the path would add time to each read, and the difference is below 1 ns at 64 MiB.

## Conclusion

The hypothesis is **refuted**: the CCI-550 clock does not limit the GPU. The equal latency suggests that GPU accesses do not pass through the CCI-550 at all, but the test does not show the path itself.

Still open: what does limit the GPU. Candidates are the GPU itself (its memory interface and outstanding requests), the shaders and Mesa, and the bus between the GPU and the DDR controller, whose clock was not changed here. Not covered: CPU and GPU at the same time.

## Files

- `runs.log` — all results
- `terminal.log.gz` — serial log
- `gpucci.sh` — the script; the others are in log 074

## Documentation updated

- `docs/hardware/clocks-and-pmu.rst`
