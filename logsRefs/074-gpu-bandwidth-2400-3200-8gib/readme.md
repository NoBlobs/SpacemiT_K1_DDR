<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 074 — GPU bandwidth and latency at 2400, 2666 and 3200 MT/s, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** what the GPU (BXE-2-32) gets from the memory at three rates, next to the CPU, and whether the memory or the GPU is the limit.
- **Hypothesis / claim tested:** the GPU, with only 16 KiB of system-level cache, gains more from a faster memory than the CPU does.
- **Firmware:** DDR: the test-only training terminal of log 068. GPU: the free firmware v1.2 (sha256 `86a010c618d2301d…`).
- **Configuration:** Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank, fp2, DMI centred, core 1.10 V, VDD2 1.10 V, CPU 1.6 GHz, CCI-550 at 819.2 MHz, Linux 7.4.0, own Mesa build. 2400 and 2666: CL26, VDD1 1.80 V. 3200: CL32, VDD1 1.90 V, as in log 072.

> A core voltage of 1.10 V is above the maximum of the K1 datasheet. The GPU makes errors at 1 GHz below it.

## Procedure

One boot and one training per rate (`gpuboots.sh`), and in it the GPU at 1 GHz and then at 819.2 MHz. Tests: `bw.c` of log 064 for the CPU, and `bench-hw`, `bench-bandwidth` and `bench-memlat` of testGpuFwVulkan (commit `f3415d6` plus the new `src/t_bench_mem.c`, sha256 `4814c7c93937691f…`). 10 samples of about 100 ms, medians. The tests compare all data with the expected values.

## Result

**No wrong word** in the six runs.

GB/s (10⁹ bytes). Copy and texture add the bytes read and written.

| | 2400 | 2666 | 3200 | 2400 → 3200 |
|---|---|---|---|---|
| CPU read, 8 threads | 8.49 | 9.26 | 10.66 | +26 % |
| CPU write, 8 threads | 7.61 | 8.42 | 9.92 | +30 % |
| GPU 819 MHz, read | 4.20 | 4.36 | 4.56 | +9 % |
| GPU 819 MHz, write | 2.24 | 2.29 | 2.25 | none |
| GPU 819 MHz, copy | 2.88 | 3.01 | 2.94 | none clear |
| GPU 819 MHz, texture | 0.78 | 0.78 | 0.78 | none |
| GPU 1 GHz, read | 4.42 | 4.61 | 4.89 | +11 % |
| GPU 1 GHz, write | 2.44 | 2.53 | 2.66 | +9 % |
| GPU 1 GHz, copy | 2.69 | 2.85 | 2.82 | +5 % |
| GPU 1 GHz, texture | 0.94 | 0.94 | 0.95 | none |

Latency, ns per dependent read:

| | 2400 | 2666 | 3200 |
|---|---|---|---|
| CPU, 1 GiB | 411 | 391 | 373 |
| GPU 819 MHz, 4 and 16 KiB | 450 | 450 | 450 |
| GPU 819 MHz, 64 KiB | 599 | 585 | 577 |
| GPU 819 MHz, 64 MiB | 784 | 765 | 748 |
| GPU 1 GHz, 4 and 16 KiB | 369 | 369 | 369 |
| GPU 1 GHz, 64 KiB | 511 | 502 | 494 |
| GPU 1 GHz, 64 MiB | 690 | 669 | 655 |

- **The GPU reads less than half of what the CPU does**, and a third more memory speed gives it 11 % at most.
- The clock of the GPU (+22 %) gives +5 to +7 % of read, +9 to +18 % of write and +21 % of texture.
- Up to 16 KiB the latency does not depend on the memory at all, and from 64 KiB it does. So there is a cache of at least 16 KiB and less than 64 KiB in this path. It fits the 16 KiB SLC, but the test cannot tell which cache it is.
- The copy is slower with the GPU at 1 GHz than at 819.2 MHz at all three rates. Not explained. At 819.2 MHz the GPU and the CCI have the same clock source.
- Pure compute, fragment and geometry work (`bench-hw`) does not change with the memory: 0 to 2 %.

### A hang caused by the CCI at 819.2 MHz

The first two attempts with the GPU at 819.2 MHz hung the board. Cause, confirmed by a separate boot:

1. This test sets the CCI to `pll1_d3` (819.2 MHz) without Linux knowing it. The GPU at 819.2 MHz uses `pll1_d3` too.
2. When the GPU goes idle, Linux sees no user left and closes the gate of `pll1_d3` (`MPMU ACGR`, `0xd4051024` bit 14).
3. With the CCI at 491.52 MHz nothing happens, and the gate then reads closed. With the CCI at 819.2 MHz the board hangs at once.

So **a boot loader must not leave the CCI at 819.2 MHz for a Linux that does not know it**. Linux needs the CCI clock as a user of `pll1_d3`, or the clock marked as critical. In the runs above the GPU was kept on, and the CCI was moved away during each change.

## Conclusion

> **Corrected by logs 077 and 079:** the read shader used here was not the fastest. With a better one the GPU reads 7.2 GB/s at 3200 and 1 GHz, and what it gains from 2400 to 3200 goes from 6 to 26 %, depending on how the shader reads.

The hypothesis is **refuted**. The GPU gains 9 to 11 % of read bandwidth from 2400 to 3200, and the CPU 26 %. What limits the GPU in these tests is mostly the GPU itself or its path to the memory.

Not covered: the CCI at another clock, CPU and GPU at the same time, real graphics loads, repeated trainings, 307.2 MHz at all rates, and other shaders or Mesa builds, which can ask for more. One boot per rate: differences of 1 to 3 % may be noise.

## Files

- `runs.log` — all the results of the three boots
- `terminal.log.gz` — serial log, with the two hangs and the confirmation
- `gpuboots.sh`, `gpuload.sh`, `gpurun.sh` — the scripts
- `mem_read.comp` — the read shader of this log, replaced since

## Documentation updated

- `docs/hardware/clocks-and-pmu.rst` — GPU figures and the shared clock source
