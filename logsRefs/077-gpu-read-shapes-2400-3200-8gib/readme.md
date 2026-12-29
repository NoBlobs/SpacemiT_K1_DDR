<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 077 — GPU reads in 20 shapes at 2400 and 3200 MT/s, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** find out whether the shader of the test, and not the GPU, limited the 4.9 GB/s of logs 074 to 076.
- **Hypothesis / claim tested:** another shape of the read shader goes well above 4.9 GB/s.
- **Configuration:** as in log 074: BPI-F3, 8 GiB, core 1.10 V, CCI-550 at 819.2 MHz, GPU firmware v1.2, same Mesa. 3200: CL32, VDD1 1.90 V. 2400: VDD1 1.80 V.

> A core voltage of 1.10 V is above the maximum of the K1 datasheet.

## Procedure

New test `bench-read` of testGpuFwVulkan (commit `f3415d6` plus uncommitted work; the shader is `mem_readv.comp`), compiled on the board. Every shape reads 64 MiB, 6 samples of about 100 ms, medians. One boot and one training per rate (`gpuread.sh B 3200 2400`), with the GPU at 1 GHz and at 819.2 MHz. The sums of every invocation are compared with those of the CPU. On a PC the test caught 13 of 14 injected errors; the other one changed a constant in a way that cancels out in the sum.

- **apart** (when the name says nothing): each invocation reads a piece of its own, one after the other. With 65536 invocations a piece has 1 KiB.
- **in turns**: the invocations of a group take the steps of the group's piece in turn, so those that run together read neighbouring addresses. *All in turns*: all invocations, over the whole 64 MiB.

A first version of the test (`first-version.log`, 3200 only) mixed the number of invocations with the distance between their addresses. Its data are right, but its shapes are not the ones below.

## Result

All runs passed: no wrong word. GB/s (10⁹ bytes):

| Shape | 819 MHz, 2400 | 819 MHz, 3200 | 1 GHz, 2400 | 1 GHz, 3200 | 2400 → 3200 at 1 GHz |
|---|---|---|---|---|---|
| 1 KiB per step | 4.55 | 4.92 | 4.77 | 5.99 | +26 % |
| 256 bytes per step | 4.55 | 4.91 | 4.77 | 5.98 | +25 % |
| 64 bytes per step | 4.55 | 4.84 | 4.74 | 5.85 | +23 % |
| 16 bytes per step | 2.34 | 2.64 | 2.29 | 2.77 | +21 % |
| 4 bytes per step | 0.71 | 0.80 | 0.70 | 0.81 | +15 % |
| 256 bytes, half the sums | 4.56 | 4.91 | 4.76 | 5.95 | +25 % |
| 256 bytes, twice the sums | 4.51 | 4.69 | 4.76 | 5.61 | +18 % |
| 256 bytes, in turns | 5.58 | 5.89 | 6.06 | 6.66 | +10 % |
| 64 bytes, in turns | 5.68 | 5.92 | 6.31 | 6.85 | +9 % |
| 256 bytes, groups of 128 | 4.56 | 4.91 | 4.77 | 5.98 | +25 % |
| 8 KiB again and again | 8.11 | 8.13 | 9.85 | 9.88 | +0 % |
| 8 KiB, half the sums | 8.11 | 8.13 | 9.84 | 9.88 | +0 % |
| 1 invocation | 0.12 | 0.12 | 0.14 | 0.14 | +4 % |
| 4 invocations, all in turns | 0.44 | 0.46 | 0.51 | 0.54 | +6 % |
| 16 invocations, all in turns | 1.42 | 1.46 | 1.63 | 1.71 | +5 % |
| 32 invocations, all in turns | 2.21 | 2.29 | 2.57 | 2.70 | +5 % |
| 64 invocations, all in turns | 4.37 | 4.50 | 5.06 | 5.33 | +5 % |
| 128 invocations, all in turns | 5.94 | 6.05 | 6.81 | 7.22 | +6 % |
| 512 invocations, all in turns | 5.95 | 6.07 | 6.54 | 7.06 | +8 % |
| 512 invocations, 128 KiB apart | 0.96 | 0.97 | 0.95 | 0.97 | +1 % |

- **The shader was part of the limit.** The best shape reads 7.22 GB/s at 3200 and 1 GHz, 48 % more than the 4.88 GB/s of log 074, and 68 % of what the CPU reads.
- **The best shape follows the clock of the GPU, not the memory:** +19 % for a 22 % faster GPU, +6 % for a 33 % faster memory. It gives 7.2 to 7.4 bytes per GPU cycle at 3200.
- **From the caches (8 KiB) it is 9.9 bytes per GPU cycle at both clocks and both rates.** That is the ceiling of this way of reading, whatever the memory.
- **The arithmetic is not the limit:** half the sums change nothing.
- **About 128 invocations are enough.** 64 give 5.33 GB/s, 128 give 7.22 and 512 no more.
- **Reads that are apart gain more from the memory:** 256 bytes per step, apart, gains 25 % at 1 GHz, as much as the CPU. At 819.2 MHz it gains 8 %.
- **Many distant pieces are very slow:** 512 invocations 128 KiB apart read 0.97 GB/s, and neither the memory rate nor the GPU clock changes that. Address translation or changes of DRAM row can cause it; the test does not separate them.
- Steps of 16 or 4 bytes are 2 to 7 times slower than steps of 64 bytes.

## Conclusion

**Confirmed in part.** The shader hid about a third of what the GPU can read. With the best shape the limit is in the GPU, because it follows its clock and nears the rate of its caches. How much a program gains from a faster memory depends on how it reads: 6 to 26 % between 2400 and 3200 at 1 GHz.

This corrects log 074: its "9 to 11 %" holds for the one shader used there. The results of logs 075 and 076 stay (same latency at both clocks), but their bandwidth was measured with that shader too.

Not explained: why the shader of log 074 is slower than *1 KiB per step*, which reads the same addresses in the same order. The machine code was not looked at. Not covered: other shapes of writes, copies and textures, 2666, and one boot per rate only.

## Files

- `runs.log` — all results; `first-version.log` — the first version of the test
- `terminal.log.gz` — serial log
- `gpuread.sh`, `mem_readv.comp` — script and shader

## Documentation updated

- `docs/hardware/clocks-and-pmu.rst`, log 074
