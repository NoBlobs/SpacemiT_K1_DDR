<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 088 — GPU at 819.2 MHz and 1 GHz with the memory at 3200 and 3400 MT/s, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** the missing entries of the table of working settings: the GPU at 3200 and 3400 MT/s with the core at 1.05 V, and both GPU clocks at 1.10 V.
- **Hypothesis / claim tested:** the GPU at its normal 819.2 MHz works with the core at 1.05 V, the lowest voltage that the memory needs at these rates (log 071).
- **Configuration:** Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank. fp2, CL32, timings scaled, `rxodt=5 rxdrv=5 socodt=6`, DMI centred, RX Vref step 4, VDD2 1.10 V. **Reference at 2666:** CL26, VDD1 1.80 V, the settings of log 081. CCI-550 at 819.2 MHz, CPU at 1.6 GHz, Linux 7.4.0 from RAM with a device tree that holds the core voltage. Free GPU firmware.

> A core voltage of 1.10 V is above the maximum of the K1 datasheet, and VDD1 is above its normal 1.80 V.

**1 GHz was not run at 1.05 V:** the GPU project of the same author has already measured wrong bits there (`Imagination_Rogue`, logs E091 and E094).

## Procedure

`gpuset.sh`: one boot for each pair of voltages, with its own training. At 1.10 V both GPU clocks run in the same boot, 1 GHz first. For each clock (`gpuset-on-board.sh`, about 4 minutes):

1. all tests of `testGpuFwVulkan`, which compare the results of the GPU with the expected ones;
2. `xfer` and `image-copy`, 50 times each: the two tests that found the errors at 1.05 V and 1 GHz;
3. the memory test of the CPU, 6000 MiB for 25 s, with the GPU powered on but idle;
4. `bench-shared` twice: CPU and GPU on the memory alone and together, with a check of what both read and write.

The pairs with 1.05 V at 3200 and 3400 ran in a second boot (`gpuset.sh B`). 2666 was measured last, as the reference (`gpuset.sh C`).

The GPU at 819.2 MHz and the CCI use the same clock, `pll1_d3`, and Linux stops it when the GPU goes idle (log 074). **The tests kept the GPU powered on, so they do not show that an unchanged Linux works with these settings.**

## Result

**No error, no hang, in 8 trainings.**

| DDR | Core | VDD1 | GPU | Boots | GPU tests | `xfer`, `image-copy` | Memory test | `bench-shared` |
|---|---|---|---|---|---|---|---|---|
| 2666 | 1.05 V | 1.80 V | 819.2 MHz | 1 | 62 passed, 0 failed | 100 of 100 | 0 wrong words in 16 passes | 0 errors |
| 2666 | 1.10 V | 1.80 V | 819.2 MHz | 1 | 62 passed, 0 failed | 100 of 100 | 0 wrong words in 16 passes | 0 errors |
| 2666 | 1.10 V | 1.80 V | 1000 MHz | 1 | 62 passed, 0 failed | 100 of 100 | 0 wrong words in 16 passes | 0 errors |
| 3200 | 1.05 V | 1.90 V | 819.2 MHz | 2 | 124 passed, 0 failed | 200 of 200 | 0 wrong words in 36 passes | 0 errors |
| 3200 | 1.10 V | 1.90 V | 819.2 MHz | 1 | 62 passed, 0 failed | 100 of 100 | 0 wrong words in 18 passes | 0 errors |
| 3200 | 1.10 V | 1.90 V | 1000 MHz | 1 | 62 passed, 0 failed | 100 of 100 | 0 wrong words in 18 passes | 0 errors |
| 3400 | 1.05 V | 1.95 V | 819.2 MHz | 2 | 124 passed, 0 failed | 200 of 200 | 0 wrong words in 38 passes | 0 errors |
| 3400 | 1.10 V | 1.95 V | 819.2 MHz | 1 | 62 passed, 0 failed | 100 of 100 | 0 wrong words in 19 passes | 0 errors |
| 3400 | 1.10 V | 1.95 V | 1000 MHz | 1 | 62 passed, 0 failed | 100 of 100 | 0 wrong words in 19 passes | 0 errors |

Two of the 64 GPU tests were skipped in every run.

Each value is the mean of the two rounds of one boot; a second value is the second boot.

| | 2666, 1.05 V, 819.2 MHz | 2666, 1.10 V, 819.2 MHz | 2666, 1.10 V, 1 GHz | 3200, 1.05 V, 819.2 MHz | 3200, 1.10 V, 819.2 MHz | 3200, 1.10 V, 1 GHz | 3400, 1.05 V, 819.2 MHz | 3400, 1.10 V, 819.2 MHz | 3400, 1.10 V, 1 GHz |
|---|---|---|---|---|---|---|---|---|---|
| GPU reads, alone, GB/s | 6.03 | 6.03 | 7.00 | 6.05, 6.05 | 6.05 | 7.22 | 6.08, 6.08 | 6.10 | 7.32 |
| GPU writes, alone, GB/s | 2.31 | 2.23 | 2.52 | 2.27, 2.43 | 2.33 | 2.65 | 2.27, 2.35 | 2.30 | 2.72 |
| GPU latency, alone, ns | 765 | 769 | 671 | 750, 755 | 754 | 664 | 745, 744 | 745 | 650 |
| CPU reads, alone, GB/s | 9.34 | 9.23 | 9.35 | 10.71, 10.65 | 10.84 | 10.66 | 11.02, 11.02 | 11.39 | 11.05 |
| CPU writes, alone, GB/s | 8.40 | 8.39 | 8.40 | 10.03, 9.97 | 9.98 | 10.02 | 10.60, 10.58 | 10.57 | 10.67 |
| CPU latency, alone, ns | 247 | 248 | 245 | 236, 240 | 241 | 239 | 231, 231 | 233 | 231 |
| Both read: GPU, GB/s | 2.63 | 2.45 | 2.69 | 3.17, 3.17 | 2.96 | 3.25 | 3.32, 3.32 | 3.07 | 3.40 |
| Both read: CPU, GB/s | 7.14 | 7.09 | 7.11 | 8.33, 8.30 | 8.39 | 8.25 | 8.67, 8.66 | 8.84 | 8.61 |
| CPU latency, GPU reads, ns | 271 | 267 | 281 | 253, 256 | 257 | 257 | 244, 245 | 247 | 245 |
| GPU latency, CPU reads, ns | 1174 | 1160 | 1085 | 1012, 1017 | 1021 | 909 | 964, 968 | 997 | 863 |

- **The GPU clock is worth far more to the GPU than the DDR rate.** From 819.2 MHz to 1 GHz, in the same boot, it reads 16 % more alone at 2666, 19 % at 3200 and 20 % at 3400.
- **Against 2666, the GPU alone reads 0 % more at 3200 and 1 % more at 3400 with 819.2 MHz; with 1 GHz it is 3 and 5 %.** The CPU alone reads 14 to 23 % more.
- **With the CPU reading too, the GPU gains 21 % from 2666 to 3200 and 26 % to 3400**, at either clock of the GPU, comparing boots with the same core voltage.
- **With the CPU reading too, the GPU gains less, and how much is not certain.** In the same boot 1 GHz gives 10 to 11 % more than 819.2 MHz, but against the boots at 1.05 V only 2 to 3 %. The step at 819.2 MHz ran second in those boots, after the GPU driver was loaded again, and the order was not changed to test this.
- Alone, neither the reads of the GPU nor the writes of the CPU depend on the core voltage. The writes of the GPU differ by up to 7 % between two boots with equal settings, as in log 082.
- In the boot at 3200 and 1.10 V, Linux printed `i2c-k1 d4012000.i2c: i2c transfer failed` once, 1.5 s after its start and before the GPU was used. That is the bus of the EEPROM, not that of the PMIC. The tests of that boot passed.

## Conclusion

The hypothesis is **confirmed for two boots at 3200 and at 3400**: with the core at 1.05 V the GPU at 819.2 MHz worked at 3200 (VDD1 1.90 V) and at 3400 (VDD1 1.95 V) without an error. The core can then stay inside the design guide with the GPU in use. Only the GPU at 1 GHz asks for 1.10 V.

Not covered: Linux without the GPU held on, 1 GHz between 1.05 and 1.10 V, hours of load, the temperature, and the 16 GiB board with the GPU.

## Files

- `runs.log` — all results
- `terminal.log.gz` — serial log of these boots: the trainings with all windows, U-Boot and Linux. Transfers and private names are left out
- `gpuset.sh`, `gpuset-on-board.sh` — the scripts; `gpuload.sh` is in log 074 and `bench-shared` in log 081

## Documentation updated

- `docs/overclocking/index.rst`, `gpu.rst`, `method.rst`
