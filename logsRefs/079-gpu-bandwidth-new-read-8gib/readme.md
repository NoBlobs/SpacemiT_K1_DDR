<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 079 — bench-bandwidth with the faster read shader at 2400, 2666 and 3200 MT/s, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** the GPU's memory bandwidth at the three rates with the best read shape of log 077, which was not measured at 2666.
- **Configuration:** as in log 078: BPI-F3, 8 GiB, core 1.10 V, CCI-550 at 819.2 MHz, GPU firmware v1.2, own Mesa build. 2400 and 2666: CL26, VDD1 1.80 V. 3200: CL32, VDD1 1.90 V.

> A core voltage of 1.10 V is above the maximum of the K1 datasheet.

## Procedure

`bench-bandwidth` of testGpuFwVulkan now reads with 128 invocations that take steps of 256 bytes in turns. Write, copy and texture are as in log 074. 10 samples of about 100 ms, medians. `bench-read` (4 samples) ran after it. One boot and one training per rate (`gpubw.sh A 2400 2666 3200`), the test compiled on the board. On a PC the new version caught all 9 injected errors.

## Result

All 12 runs passed: no wrong word. GB/s (10⁹ bytes); copy and texture add the bytes read and written:

| GPU | | 2400 | 2666 | 3200 | 2400 → 2666 | 2666 → 3200 | 2400 → 3200 |
|---|---|---|---|---|---|---|---|
| 1 GHz | write | 2.30 | 2.42 | 2.59 | +5 % | +7 % | +12 % |
| 1 GHz | read | 6.81 | 7.02 | 7.27 | +3 % | +4 % | +7 % |
| 1 GHz | copy | 2.60 | 2.69 | 2.67 | +3 % | -1 % | +3 % |
| 1 GHz | texture to render target, 2048x2048 | 0.94 | 0.94 | 0.95 | +0 % | +0 % | +1 % |
| 819.2 MHz | write | 2.14 | 2.19 | 2.27 | +3 % | +4 % | +6 % |
| 819.2 MHz | read | 5.93 | 6.03 | 6.06 | +2 % | +0 % | +2 % |
| 819.2 MHz | copy | 2.61 | 2.70 | 2.67 | +4 % | -1 % | +2 % |
| 819.2 MHz | texture to render target, 2048x2048 | 0.78 | 0.78 | 0.78 | +0 % | +0 % | +0 % |

The CPU, for comparison (8 threads, log 074): read 8.49 / 9.26 / 10.66, write 7.61 / 8.42 / 9.92.

- **The GPU reads 6.8 to 7.3 GB/s at 1 GHz.** From 2666 to 3200 it gains 4 %, the CPU 15 %.
- **Writes gain the most:** 12 % from 2400 to 3200 at 1 GHz. Copy gains 3 % at most, texture nothing.
- **The GPU clock is worth more for reads:** +20 % from 819.2 MHz to 1 GHz at 3200.
- The read repeats log 077 within 1 %.

Shapes of `bench-read` that log 077 did not measure at 2666:

| GPU | | 2400 | 2666 | 3200 | 2400 → 2666 | 2666 → 3200 | 2400 → 3200 |
|---|---|---|---|---|---|---|---|
| 1 GHz | 256 bytes per step | 4.78 | 5.79 | 6.08 | +21 % | +5 % | +27 % |
| 1 GHz | 64 bytes, in turns | 6.30 | 6.64 | 6.91 | +5 % | +4 % | +10 % |
| 1 GHz | 512 invocations, all in turns | 6.53 | 6.81 | 7.13 | +4 % | +5 % | +9 % |
| 1 GHz | 512 invocations, 128 KiB apart | 0.95 | 0.98 | 1.01 | +3 % | +3 % | +6 % |
| 1 GHz | 8 KiB again and again | 9.84 | 9.88 | 9.90 | +0 % | +0 % | +1 % |
| 819.2 MHz | 256 bytes per step | 4.55 | 4.59 | 5.11 | +1 % | +11 % | +12 % |
| 819.2 MHz | 64 bytes, in turns | 5.67 | 5.82 | 5.97 | +3 % | +2 % | +5 % |
| 819.2 MHz | 512 invocations, all in turns | 5.95 | 6.05 | 6.11 | +2 % | +1 % | +3 % |
| 819.2 MHz | 512 invocations, 128 KiB apart | 0.96 | 0.98 | 0.96 | +2 % | -2 % | +1 % |
| 819.2 MHz | 8 KiB again and again | 8.11 | 8.12 | 8.13 | +0 % | +0 % | +0 % |

- With each invocation on a piece of its own (*256 bytes per step*) most of the gain at 1 GHz comes between 2400 and 2666 (+21 %), and at 819.2 MHz between 2666 and 3200 (+11 %). Not explained.
- From one boot to another some shapes change more than the best one: *16 bytes per step* by up to 11 %, *256 bytes per step* by up to 4 % against log 077.

## Conclusion

With a read shader that keeps the GPU busy, the limit is in the GPU: a third more memory speed gives 7 % more read and 12 % more write. 2666 is close to 3200 for this GPU (4 to 7 %), while the CPU still gains 15 to 18 %.

Not covered: CPU and GPU at the same time, and one boot per rate only.

## Files

- `runs.log` — all results; `terminal.log.gz` — serial log
- `gpubw.sh` — script; `t_bench_mem.c`, `mem_read.comp` — the test as it ran

## Documentation updated

- `docs/hardware/clocks-and-pmu.rst`
