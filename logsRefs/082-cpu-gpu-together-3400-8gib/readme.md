<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 082 — CPU and GPU on the memory together at 3400 MT/s, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** what 3400 MT/s adds to 3200 when the CPU and the GPU use the memory together, and whether 3400 holds under that load.
- **Hypothesis / claim tested:** 3400, the highest rate with a clean pair of voltages (log 071), also runs with the GPU at 1 GHz, which needs a core of 1.10 V.
- **Configuration:** as in log 081: BPI-F3, 8 GiB, core 1.10 V, CCI-550 at 819.2 MHz, GPU at 1 GHz, CPU at 1.6 GHz, CL32, DMI centred. **3400: VDD1 1.95 V. 3200: VDD1 1.90 V.**

> A core voltage of 1.10 V is above the maximum of the K1 datasheet, and VDD1 is above its normal 1.80 V.

## Procedure

The test of log 081, in the order 3400, 3200, 3400 (`shared.sh B 3400 3200; shared.sh C 3400`). Each boot has its own training. With the boot at 3200 of log 081 there are two boots per rate, so a change can be compared with the difference between two boots of the same rate.

At 3400 the pair 1.05 + 1.95 V had three clean boots in log 071, and 1.10 + 1.95 V only one. The second was used because the GPU makes errors at 1 GHz with 1.05 V.

## Result

**No wrong word and no hang:** 3 × `bench-shared` and 120 runs of vkmark scenes ended normally. `bench-shared` checks what the CPU and the GPU read and write; the pictures of vkmark were not checked. The windows after training were 8 steps in all three boots.

One value per boot.

GB/s:

| | 3200 (log 081, this log) | 3400 (two boots) | Change of the means |
|---|---|---|---|
| CPU reads, alone | 10.70, 10.65 | 10.98, 11.02 | +3.0 % |
| CPU writes, alone | 9.78, 9.81 | 10.37, 10.35 | +5.8 % |
| GPU reads, alone | 7.25, 7.22 | 7.31, 7.32 | +1.0 % |
| GPU writes, alone | 2.51, 2.62 | 2.68, 2.64 | +3.8 % |
| GPU reads, CPU reads: GPU | 3.25, 3.25 | 3.42, 3.41 | +5.1 % |
| — CPU | 8.25, 8.24 | 8.57, 8.60 | +4.1 % |
| GPU reads, CPU writes: GPU | 1.43, 1.43 | 1.48, 1.49 | +3.9 % |
| — CPU | 6.46, 6.46 | 6.72, 6.73 | +4.1 % |
| GPU writes, CPU reads: GPU | 1.47, 1.56 | 1.61, 1.56 | +4.4 % |
| — CPU | 5.32, 5.56 | 5.69, 5.56 | +3.5 % |
| GPU writes, CPU writes: GPU | 1.54, 1.66 | 1.70, 1.66 | +4.9 % |
| — CPU | 4.24, 4.37 | 4.57, 4.48 | +5.1 % |

Latency of one read in 64 MiB, ns (lower is better):

| | 3200 (log 081, this log) | 3400 (two boots) | Change of the means |
|---|---|---|---|
| CPU, GPU idle | 236, 241 | 236, 231 | -2.1 % |
| CPU, GPU reads | 256, 261 | 252, 248 | -3.4 % |
| CPU, GPU writes | 382, 380 | 363, 363 | -4.8 % |
| GPU, CPU idle | 658, 665 | 657, 650 | -1.2 % |
| GPU, CPU reads | 942, 942 | 909, 909 | -3.5 % |
| GPU, CPU writes | 814, 822 | 806, 800 | -1.9 % |

### vkmark, FPS

| | 3200 (log 081, this log) | 3400 (two boots) | Change of the means |
|---|---|---|---|
| `clear`, alone | 676.0, 676.4 | 681.2, 681.0 | +0.7 % |
| `clear`, CPU reads | 301.8, 303.2 | 312.3, 313.6 | +3.4 % |
| `clear`, CPU writes | 392.8, 390.9 | 406.0, 407.5 | +3.8 % |
| `cube`, alone | 253.3, 252.4 | 254.4, 254.1 | +0.5 % |
| `cube`, CPU reads | 159.6, 160.0 | 165.3, 165.4 | +3.5 % |
| `cube`, CPU writes | 193.8, 192.9 | 198.4, 199.4 | +2.9 % |
| `vertex`, alone | 231.1, 229.6 | 231.7, 231.8 | +0.6 % |
| `vertex`, CPU reads | 147.2, 147.1 | 151.3, 151.6 | +2.9 % |
| `vertex`, CPU writes | 167.7, 167.2 | 172.8, 173.3 | +3.4 % |
| `desktop`, alone | 51.5, 51.4 | 51.5, 51.5 | +0.1 % |
| `desktop`, CPU reads | 44.8, 44.8 | 45.3, 45.3 | +1.2 % |
| `desktop`, CPU writes | 47.0, 46.8 | 47.2, 47.3 | +0.8 % |
| `effect2d:kernel=blur`, alone | 23.8, 23.8 | 23.9, 23.9 | +0.3 % |
| `effect2d:kernel=blur`, CPU reads | 21.1, 21.1 | 21.4, 21.4 | +1.4 % |
| `effect2d:kernel=blur`, CPU writes | 22.4, 22.4 | 22.4, 22.5 | +0.4 % |

- **Together, 3400 gives the GPU 5 % and the CPU 4 % more reads than 3200.** The clock is 6 % higher.
- **vkmark gains 1 to 4 % while the CPU loads the memory**, and at most 0.7 % alone.
- **One boot is not enough for the GPU's writes:** 2.51 and 2.62 GB/s in two boots at 3200 with the same settings. The change of the rows with a writing GPU is about as large as that and is not certain.
- The other values of two boots at one rate differ by 2.1 % at most, those of vkmark by 0.7 %.

## Conclusion

The hypothesis is **confirmed for two trainings**: 3400 ran at 1.10 + 1.95 V under a load of both sides without an error. With log 071 this pair is clean in three boots, two of them of about four minutes. It is a small step: 3200 to 3400 gives a quarter to a half of what 2666 to 3200 gives (log 081), for 0.05 V more of VDD1 and less margin.

Not covered: hours of load, the temperature, the GPU at 819.2 MHz with a core of 1.05 V, all eight cores busy, and the 16 GiB board.

## Files

- `runs.log` — all results; `terminal.log.gz` — serial log of these three boots
- `shared.sh` — script on the PC; the test and the CPU load are in log 081

## Documentation updated

- `docs/overclocking/`
