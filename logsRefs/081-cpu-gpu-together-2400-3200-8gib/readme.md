<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 081 — CPU and GPU on the memory together at 2400, 2666 and 3200 MT/s, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** what each side loses when both load the memory, and whether a faster memory helps the GPU more then. Logs 074 to 080 loaded it from one side at a time.
- **Hypothesis / claim tested:** 3200 MT/s gives little to graphics alone (log 080); it should give more when the CPU uses the memory too.
- **Configuration:** as in log 080: BPI-F3, 8 GiB, core 1.10 V, CCI-550 at 819.2 MHz, GPU at 1 GHz, GPU firmware v1.2, own Mesa build. 2400 and 2666: CL26, VDD1 1.80 V. 3200: CL32, VDD1 1.90 V. CPU at 1.6 GHz.

> A core voltage of 1.10 V is above the maximum of the K1 datasheet.

## Procedure

One boot and one training per rate (`shared.sh A 2400 2666 3200`), everything twice, in two rounds.

1. **`bench-shared`**, built by `build.sh` in a copy of testGpuFwVulkan with the GPU jobs of its `bench-bandwidth` (read, write) and `bench-memlat` (one dependent read at a time). Seven threads on the cores 1 to 7 read, write or follow pointers, each in 64 MiB of its own; core 0 submits the GPU jobs. 2 s per pair.
2. **Five scenes of vkmark** (the build of log 080, 1920×1080, 2 s) on the cores 0 and 1, with six loaded cores.

**Why not eight cores:** the GPU needs the CPU to submit its jobs. With all cores loaded, a slower GPU could be waiting for a core instead of the memory. As a control, everything also ran with the same cores *computing* without memory. Six, seven and eight cores (log 074, another program) reach the same bandwidth, so the memory is at its limit in all cases.

The data of both sides is checked. With a word spoiled on purpose, in the reads and in the writes of the CPU, the check reported it (on the PC).

## Result

No error in any of the runs: 3 × `bench-shared`, 120 runs of vkmark scenes.

### Raw accesses (means of two rounds, which differ by 1.4 % at most)

GB/s:

| | 2400 | 2666 | 3200 | 2400 → 2666 | 2666 → 3200 |
|---|---|---|---|---|---|
| GPU reads, alone | 6.78 | 7.00 | 7.25 | +3.2 % | +3.6 % |
| GPU reads, CPU computes | 6.79 | 7.00 | 7.25 | +3.2 % | +3.6 % |
| CPU reads, alone | 8.51 | 9.34 | 10.70 | +9.7 % | +14.6 % |
| GPU writes, alone | 2.24 | 2.43 | 2.51 | +8.4 % | +3.0 % |
| CPU writes, alone | 7.52 | 8.31 | 9.78 | +10.5 % | +17.7 % |
| **GPU reads, CPU reads:** GPU | 2.44 | 2.71 | 3.25 | +10.9 % | +20.2 % |
| — CPU | 6.45 | 7.09 | 8.25 | +9.8 % | +16.4 % |
| — sum | 8.89 | 9.79 | 11.50 | +10.1 % | +17.5 % |
| **GPU reads, CPU writes:** GPU | 1.19 | 1.32 | 1.43 | +10.5 % | +8.4 % |
| — CPU | 5.30 | 5.95 | 6.46 | +12.3 % | +8.5 % |
| — sum | 6.50 | 7.27 | 7.89 | +11.9 % | +8.4 % |
| **GPU writes, CPU reads:** GPU | 1.26 | 1.38 | 1.47 | +9.2 % | +7.0 % |
| — CPU | 4.50 | 4.88 | 5.32 | +8.4 % | +8.9 % |
| — sum | 5.76 | 6.26 | 6.79 | +8.6 % | +8.5 % |
| **GPU writes, CPU writes:** GPU | 1.34 | 1.45 | 1.54 | +8.4 % | +6.1 % |
| — CPU | 3.62 | 3.94 | 4.24 | +8.9 % | +7.6 % |
| — sum | 4.96 | 5.39 | 5.78 | +8.8 % | +7.2 % |

Latency of one read in 64 MiB, ns (lower is better):

| | 2400 | 2666 | 3200 | 2400 → 2666 | 2666 → 3200 |
|---|---|---|---|---|---|
| CPU, GPU idle | 259 | 247 | 236 | -4.8 % | -4.2 % |
| CPU, GPU reads | 289 | 271 | 256 | -6.1 % | -5.7 % |
| CPU, GPU writes | 435 | 401 | 382 | -8.0 % | -4.7 % |
| GPU, CPU idle | 694 | 674 | 658 | -2.9 % | -2.4 % |
| GPU, CPU reads | 1128 | 1049 | 942 | -7.0 % | -10.2 % |
| GPU, CPU writes | 877 | 842 | 814 | -4.0 % | -3.3 % |

### vkmark, FPS (means of two rounds, which differ by 1.5 % at most)

| Scene | Six cores | 2400 | 2666 | 3200 | 2400 → 2666 | 2666 → 3200 | Loss against idle, 2400 / 2666 / 3200 |
|---|---|---|---|---|---|---|---|
| `clear` | idle | 629.3 | 657.5 | 676.0 | +4.5 % | +2.8 % |  |
| `clear` | compute | 629.0 | 655.5 | 673.7 | +4.2 % | +2.8 % |  |
| `clear` | read | 243.6 | 271.6 | 301.8 | +11.5 % | +11.1 % | 61 % / 59 % / 55 % |
| `clear` | write | 347.1 | 372.8 | 392.8 | +7.4 % | +5.4 % | 45 % / 43 % / 42 % |
| `cube` | idle | 244.9 | 249.4 | 253.3 | +1.8 % | +1.5 % |  |
| `cube` | compute | 245.5 | 249.2 | 253.9 | +1.5 % | +1.9 % |  |
| `cube` | read | 138.4 | 148.3 | 159.6 | +7.1 % | +7.6 % | 43 % / 41 % / 37 % |
| `cube` | write | 177.9 | 188.0 | 193.8 | +5.7 % | +3.1 % | 27 % / 25 % / 23 % |
| `vertex` | idle | 222.6 | 226.8 | 231.1 | +1.9 % | +1.9 % |  |
| `vertex` | compute | 223.3 | 226.6 | 230.9 | +1.5 % | +1.9 % |  |
| `vertex` | read | 126.6 | 135.3 | 147.2 | +6.9 % | +8.8 % | 43 % / 40 % / 36 % |
| `vertex` | write | 152.1 | 159.9 | 167.7 | +5.2 % | +4.9 % | 32 % / 29 % / 27 % |
| `desktop` | idle | 51.0 | 51.2 | 51.5 | +0.4 % | +0.6 % |  |
| `desktop` | compute | 51.0 | 51.2 | 51.5 | +0.5 % | +0.5 % |  |
| `desktop` | read | 41.8 | 43.2 | 44.8 | +3.1 % | +3.8 % | 18 % / 16 % / 13 % |
| `desktop` | write | 45.2 | 46.1 | 47.0 | +2.1 % | +1.8 % | 11 % / 10 % / 9 % |
| `effect2d:kernel=blur` | idle | 23.5 | 23.7 | 23.8 | +0.9 % | +0.4 % |  |
| `effect2d:kernel=blur` | compute | 23.6 | 23.7 | 23.8 | +0.4 % | +0.4 % |  |
| `effect2d:kernel=blur` | read | 19.9 | 20.4 | 21.1 | +2.5 % | +3.4 % | 15 % / 14 % / 11 % |
| `effect2d:kernel=blur` | write | 22.0 | 22.2 | 22.4 | +0.9 % | +0.9 % | 6 % / 6 % / 6 % |

The six cores meanwhile, GB/s at 2400 / 2666 / 3200 (median over the five scenes): reading alone 8.61 / 9.46 / 10.91; with vkmark 7.59 / 8.31 / 9.55; writing alone 7.51 / 8.35 / 9.87; with vkmark 6.16 / 6.87 / 7.94.

- **The GPU loses more than the CPU.** With both reading, the GPU keeps 36 to 45 % of its bandwidth and the CPU 76 to 77 %. Against a writing CPU the GPU's reads fall to 18 to 20 %.
- **It is the memory, not busy cores:** with the same cores computing, the raw figures of the GPU change by less than 1 % and vkmark by less than 1 %.
- **Together, 3200 is worth more:** from 2666 the reading GPU gains 20 % (alone 4 %), and the vkmark scenes 3 to 11 % against a reading CPU (alone 0.4 to 2.8 %). Against a writing CPU it is less: 0.9 to 5.4 %.
- **It does not make up for the loss.** With the CPU reading, `clear` at 3200 (302 FPS) is still far below 2400 without load (629).
- **The heavy scenes are hit least:** `desktop` and `blur` lose 11 to 18 % against a reading CPU, `clear` 55 to 61 %.
- **A writing GPU delays the CPU:** 259 to 435 ns at 2400, 236 to 382 ns at 3200.

Why the CPU gets more than the GPU was not examined: the priorities of the memory controller and of the bus were neither read nor changed.

## Conclusion

The claim holds: with the CPU and the GPU on the memory at the same time, 2666 to 3200 gives graphics 3 to 11 % against a reading CPU, a few times what it gives alone. The load here is a worst case, six or seven cores that do nothing but access memory; ordinary programs lie between it and no load. Not covered: all eight cores busy, where graphics also waits for a core; a display reading the memory; one training per rate.

## Files

- `runs.log` — all results; `terminal.log.gz` — serial log
- `shared.sh` — script on the PC; `vkload.sh` — on the board; `gpuload.sh` is in log 074, the vkmark build in log 080
- `t_shared.c`, `cpuload.h`, `cpuload.c`, `build.sh` — the test and the CPU load

## Documentation updated

- `docs/hardware/clocks-and-pmu.rst`
