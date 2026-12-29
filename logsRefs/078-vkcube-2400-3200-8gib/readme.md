<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 078 — vkcube at 2400, 2666 and 3200 MT/s, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** what a faster memory gives a real Vulkan program, next to the synthetic tests of logs 074 to 077.
- **Hypothesis / claim tested:** none. Larger pictures were expected to gain more, because they move more memory.
- **Configuration:** as in log 077: BPI-F3, 8 GiB, core 1.10 V, CCI-550 at 819.2 MHz, GPU firmware v1.2, own Mesa build. 2400 and 2666: CL26, VDD1 1.80 V. 3200: CL32, VDD1 1.90 V.

> A core voltage of 1.10 V is above the maximum of the K1 datasheet.

## Procedure

This kernel has no display driver, and `vkcube` needs a window. `novideo.c`, loaded with `LD_PRELOAD`, answers its few X calls and gives it a `VK_EXT_headless_surface`. The `vkcube` program (vulkan-tools 1.4.363) is the unchanged one of the distribution. So the figures leave out the display and the desktop: they are how fast the frames are made, without waiting for a screen (mailbox mode, 4 images).

One boot and one training per rate (`vkcube.sh A 2400 2666 3200`). Each size ran three times, in turns; the frames are counted from the 100th to the last. Frame 50 is read back and hashed. `bench-throughput` of testGpuFwVulkan (short jobs) ran after them.

## Result

FPS, medians of three runs (they differ by 1.3 % at most):

| GPU | Size | 2400 | 2666 | 3200 | 2400 → 2666 | 2666 → 3200 | 2400 → 3200 |
|---|---|---|---|---|---|---|---|
| 1 GHz | 500×500 | 272.5 | 286.9 | 296.2 | +5.3 % | +3.2 % | +8.7 % |
| 1 GHz | 1920×1080 | 129.7 | 134.4 | 136.3 | +3.6 % | +1.4 % | +5.1 % |
| 1 GHz | 3840×2160 | 44.7 | 46.0 | 46.0 | +2.9 % | none | +2.9 % |
| 819.2 MHz | 500×500 | 253.9 | 263.7 | 272.2 | +3.9 % | +3.2 % | +7.2 % |
| 819.2 MHz | 1920×1080 | 115.6 | 118.3 | 119.7 | +2.3 % | +1.2 % | +3.5 % |
| 819.2 MHz | 3840×2160 | 38.6 | 39.1 | 39.3 | +1.3 % | +0.5 % | +1.8 % |

`bench-throughput`, µs per job (lower is better), GPU at 1 GHz: dispatch 363.8 / 349.3 / 331.5, render 1150 / 1085 / 1023, copy 402.6 / 384.7 / 362.9. That is 9 to 11 % less time at 3200 than at 2400.

- **A faster memory gives `vkcube` 2 to 9 %.** The larger the picture, the *smaller* the gain, against what was expected.
- **The GPU clock gives more in large pictures:** 819.2 MHz to 1 GHz at 3200 is +17 % at 3840×2160 and +9 % at 500×500.
- **Every frame 50 is the same** for its size at the three rates and both clocks (one hash per size in 54 runs), and it looks right (`frame50-1920x1080.png`).

A likely reason, not tested: at 500×500 much of the time goes to starting each frame (CPU, firmware, GPU set-up), which consists of many small dependent accesses and follows the memory latency, as in `bench-throughput`. At 3840×2160 it goes to making pixels, which follows the GPU clock.

## Conclusion

For a light program such as `vkcube` the memory matters little: 2666 to 3200 gives at most 3 %. The GPU clock is worth more in large pictures. Not covered: heavy programs with many textures or layers, the display reading the memory at the same time, and a desktop. One boot per rate.

## Files

- `runs.log` — all results; `terminal.log.gz` — serial log
- `vkcube.sh`, `novideo.c` — script and the display-less helper; `gpuload.sh` is in log 074
- `frame50-1920x1080.png` — the frame that is compared, from a trial at 2666 with the same hash

## Documentation updated

- `docs/hardware/clocks-and-pmu.rst`
