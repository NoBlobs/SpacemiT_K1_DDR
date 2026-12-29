<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 080 — vkmark at 2400, 2666 and 3200 MT/s, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** what a faster memory gives a heavier Vulkan benchmark than `vkcube` (log 078).
- **Hypothesis / claim tested:** the scenes that read many textures (`desktop`, `effect2d`) were expected to gain the most.
- **Configuration:** as in log 078: BPI-F3, 8 GiB, core 1.10 V, CCI-550 at 819.2 MHz, GPU firmware v1.2, own Mesa build. 2400 and 2666: CL26, VDD1 1.80 V. 3200: CL32, VDD1 1.90 V.

> A core voltage of 1.10 V is above the maximum of the K1 datasheet.

## Procedure

`vkmark` 2025.01, commit `83a128d65b1adddfacb4fa2e555a7e90817a7266`, cross-compiled on the PC (release build) and run from the RAM of the board with its own `--winsys headless`: no display, mailbox mode.

**The build is not the stock one.** `glm` and `assimp` were not at hand, so `mini/` stands in for them: the matrix functions that vkmark calls, and a reader for its four models (one normal per face, vertices not shared between faces). Scenes, shaders and vkmark's own source are unchanged. The three rates used the same program, so they compare with each other; **the scores should not be compared with those of other machines.**

One boot and one training per rate (`vkmark.sh A 2400 2666 3200`). The 13 default benchmarks, 3 s each: at 1 GHz twice in 1920×1080 and once in 800×600, at 819.2 MHz once in 1920×1080. `grabvk.so` (`LD_PRELOAD`) counts the frames from the 10th to the last, because vkmark prints whole numbers only.

## Result

156 of 156 runs ended normally.

FPS, GPU at 1 GHz, 1920×1080, means of two runs (they differ by 0.5 % at most):

| Benchmark | 2400 | 2666 | 3200 | 2400 → 2666 | 2666 → 3200 | 2400 → 3200 |
|---|---|---|---|---|---|---|
| `vertex:device-local=true` | 223.5 | 228.3 | 231.7 | +2.1 % | +1.5 % | +3.6 % |
| `vertex:device-local=false` | 222.5 | 227.4 | 231.2 | +2.2 % | +1.7 % | +3.9 % |
| `texture:anisotropy=0` | 153.8 | 156.2 | 158.4 | +1.6 % | +1.4 % | +3.0 % |
| `texture:anisotropy=16` | 152.6 | 154.9 | 157.1 | +1.5 % | +1.4 % | +2.9 % |
| `shading:shading=gouraud` | 170.3 | 174.2 | 176.7 | +2.3 % | +1.4 % | +3.7 % |
| `shading:shading=blinn-phong-inf` | 136.1 | 137.7 | 139.5 | +1.1 % | +1.3 % | +2.5 % |
| `shading:shading=phong` | 105.8 | 107.0 | 107.7 | +1.1 % | +0.6 % | +1.7 % |
| `shading:shading=cel` | 106.7 | 107.7 | 108.7 | +0.9 % | +0.9 % | +1.8 % |
| `effect2d:kernel=edge` | 45.6 | 46.0 | 46.3 | +1.0 % | +0.5 % | +1.5 % |
| `effect2d:kernel=blur` | 23.6 | 23.7 | 23.8 | +0.4 % | +0.4 % | +0.8 % |
| `desktop` | 51.0 | 51.3 | 51.5 | +0.6 % | +0.4 % | +1.0 % |
| `cube` | 246.3 | 251.2 | 255.8 | +2.0 % | +1.8 % | +3.8 % |
| `clear` | 632.3 | 662.3 | 680.4 | +4.7 % | +2.7 % | +7.6 % |

The other two series, one run each, and the gain from the GPU clock (819.2 MHz to 1 GHz is +22 %):

| Benchmark | 800×600, 1 GHz: 2400 / 2666 / 3200 | 2400 → 3200 | 1920×1080, 819.2 MHz: 2400 / 2666 / 3200 | 2400 → 3200 | GPU clock, 1920×1080, 3200 |
|---|---|---|---|---|---|
| `vertex:device-local=true` | 412.1 / 426.8 / 437.6 | +6.2 % | 191.8 / 195.2 / 197.2 | +2.8 % | +17.5 % |
| `vertex:device-local=false` | 409.7 / 424.2 / 437.6 | +6.8 % | 192.5 / 195.3 / 196.7 | +2.2 % | +17.6 % |
| `texture:anisotropy=0` | 364.8 / 376.7 / 387.3 | +6.2 % | 131.1 / 132.9 / 134.3 | +2.4 % | +17.9 % |
| `texture:anisotropy=16` | 361.8 / 372.8 / 384.7 | +6.3 % | 129.9 / 131.5 / 132.7 | +2.2 % | +18.3 % |
| `shading:shading=gouraud` | 299.4 / 309.8 / 318.1 | +6.2 % | 146.2 / 148.7 / 150.5 | +2.9 % | +17.4 % |
| `shading:shading=blinn-phong-inf` | 261.0 / 266.6 / 272.6 | +4.4 % | 115.2 / 116.4 / 117.4 | +1.9 % | +18.8 % |
| `shading:shading=phong` | 208.6 / 213.5 / 216.2 | +3.6 % | 88.8 / 89.5 / 90.1 | +1.5 % | +19.5 % |
| `shading:shading=cel` | 209.0 / 212.9 / 216.6 | +3.6 % | 89.5 / 90.1 / 90.8 | +1.5 % | +19.7 % |
| `effect2d:kernel=edge` | 161.6 / 165.1 / 167.6 | +3.7 % | 38.2 / 38.5 / 38.6 | +1.0 % | +19.9 % |
| `effect2d:kernel=blur` | 86.2 / 87.5 / 88.7 | +2.9 % | 19.6 / 19.7 / 19.8 | +1.0 % | +20.2 % |
| `desktop` | 168.1 / 171.0 / 172.9 | +2.9 % | 42.4 / 42.6 / 42.7 | +0.7 % | +20.6 % |
| `cube` | 554.1 / 578.3 / 598.9 | +8.1 % | 212.3 / 215.6 / 217.8 | +2.6 % | +17.4 % |
| `clear` | 1369.1 / 1451.8 / 1512.5 | +10.5 % | 569.4 / 579.2 / 584.6 | +2.7 % | +16.4 % |

- **3200 instead of 2400 (+33 % memory rate) gives 1 to 4 % more frames in 1920×1080**, 8 % in `clear`; in 800×600 3 to 8 %, 10.5 % in `clear`. From 2666 it is 0.4 to 1.8 % in 1920×1080 (`clear` 2.7 %).
- **The expectation was wrong:** `desktop` and `effect2d` gain the least (0.8 to 1.5 % in 1920×1080), `clear` and `cube` the most.
- **The GPU clock gives 16 to 21 % at 3200**, close to its own +22 %.
- The smallest differences (`blur`, `desktop` from 2666 to 3200, 0.4 %) are as large as the spread between runs, and there was one training per rate. Only their direction is supported: it is the same in all three series.
- The pictures look right (`scenes.png`, one frame of eight benchmarks at 2666). They were not compared between the rates.

A likely reason, not tested: `desktop` and `effect2d` spend their time in the shader and texture units, whose rate follows the GPU clock, with most texture reads served by the caches; `clear` does almost nothing but start frames and write pixels.

## Conclusion

Even a heavier benchmark is limited by the GPU, not by the memory: 3200 is worth at most 2.7 % over 2666 in 1920×1080. Together with logs 078 and 079, the reason to run the memory above 2666 is the CPU (+15 to 18 %), not graphics. Not covered: the CPU or a display using the memory at the same time as the GPU.

## Files

- `runs.log` — all results; `terminal.log.gz` — serial log
- `vkmark.sh` — script on the PC; `run.sh`, `grab.sh` — on the board; `gpuload.sh` is in log 074
- `mini/` — stand-ins for glm and assimp; `grabvk.c`, `novideo.c` — frame counter and capture
- `scenes.png` — vertex, texture, phong, cel / edge, blur, desktop, cube

## Documentation updated

- `docs/hardware/clocks-and-pmu.rst`
