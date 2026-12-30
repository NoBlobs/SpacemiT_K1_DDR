<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 098 — GPU above 1 GHz, 8 GiB board

- **Date:** 2026-12-29
- **Goal:** see if the GPU of the K1 can run above 1 GHz, at which voltage, and what it gives.
- **Configuration:** Banana Pi BPI-F3 8 GiB, large heatsink and fan, no air conditioner. CPU at 1600 MHz, CCI-550 at 819.2 MHz. DDR 2666 (CL26) for the limits, 3200 (CL32) for the gains; VDD1 1.80 V, and 1.90 V for 3200 at 1.10 V. Free GPU firmware v1.2, own Mesa build, Linux 7.4.0 with a fixed core voltage. One boot and one training for each file section.
- **Status:** partial: one board, minutes of load.

> CPU and GPU share the core supply. Its absolute maximum in the K1 datasheet is 1.035 V: 1.10, 1.16 and 1.20 V are all above it and can damage the chip.

## Where the clock comes from

The GPU can use PLL1 (up to 819.2 MHz, also feeds most of the SoC), PLL3 / 6, or PLL2 / 3, 4 or 5. 1 GHz is PLL2 / 3 with PLL2 at 3000 MHz, the only rate for it in the Linux table. In this Linux nothing else used PLL2, so it can be raised for the GPU alone.

The new rate is written while the GPU driver is not loaded and PLL2 is off; Linux then turns it on and still shows 1 GHz. PLL value as in log 096: `SWCR1 = 0x0050dd67`, `SWCR3` = 48 MHz x value.

The PLL is not the limit: PLL3, with the same registers, locked at every rate tried from 3200 to 3750 MHz (1250 MHz for the GPU). The CPU at half of it measured 1600 to 1871 MHz.

## Limits

Each step: all tests of `testGpuFwVulkan` (62 run, 2 skipped), `xfer` and `image-copy` repeated, and `bench-shared` where noted. The tests compare the results with the expected ones.

| Core | GPU, MHz | Result |
|---|---|---|
| 1.10 V | 1000 | clean (`bench-shared`; more in logs 081 and 088) |
| | 1025 | tests clean 6 of 6, but **1 wrong bit in `bench-shared`** |
| | 1050 | many tests fail, `xfer` 25 of 40, `image-copy` 31 of 40 |
| 1.16 V | 1000 | clean |
| | **1050** | **clean: tests 6 of 6, repeats 280 of 280, `bench-shared` 4 rounds** |
| | 1065 | clean once; then 1 wrong bit in `bench-shared` and 1 wrong pixel in 1 of 2 test runs |
| | 1075 | 6 wrong pixels in one test |
| | 1100 | most tests fail, `xfer` and `image-copy` 0 of 40 |
| 1.20 V | 1060 | `bench-shared` clean; tests not run |
| | **1075** | **clean: tests 4 of 4, repeats 160 of 160, `bench-shared` 4 rounds** |
| | 1090 | 1 wrong bit in `bench-shared`, 3 wrong pixels in one test |

- `bench-shared` finds the limit first. In all three failures (1025, 1065 and 1090 MHz) the wrong bit is bit 31 of a sum read by the GPU.
- `bench-shared` was not run at 1050 and 1075 MHz in the first two boots.
- The highest GPU temperature was 41 C: heat is not the limit.
- 1100 MHz was not tried at 1.20 V, because 1090 failed.

## Gain, DDR at 3200

vkmark, 1920x1080, FPS, means. 1000 and 1050 MHz: 1.16 V, four runs. 1075 MHz: 1.20 V, two runs, against 1000 MHz in the same boot.

| Scene | 1000 MHz | 1050 MHz | Gain | 1075 MHz | Gain |
|---|---|---|---|---|---|
| `clear` | 678 | 697 | +2.7 % | 710 | +4.4 % |
| `cube` | 253 | 263 | +3.9 % | 268 | +5.7 % |
| `vertex` | 231 | 239 | +3.5 % | 244 | +5.7 % |
| `desktop` | 51.5 | 53.9 | +4.6 % | 55.1 | +6.9 % |
| `effect2d` blur | 23.8 | 24.9 | +4.6 % | 25.5 | +7.1 % |

Memory at 1.16 V, `bench-shared`, four values each:

| | 1000 MHz | 1050 MHz | Change |
|---|---|---|---|
| GPU reads, alone, GB/s | 7.25 | 7.35 | +1.5 % |
| GPU reads, CPU reads: GPU, GB/s | 3.25 | 3.27 | +0.5 % |
| — CPU | 8.26 | 8.24 | −0.2 % |
| GPU writes, alone, GB/s | 2.60 | 2.68 | +3.2 % |
| GPU latency, alone, ns | 658 | 637 | −3.2 % |

## Conclusion

The GPU runs above 1 GHz, but only a little: 1050 MHz at 1.16 V and 1075 MHz at 1.20 V. At 1.10 V, 1 GHz stays the limit. 1.1 GHz was not reached.

Not covered: hours of load, other boards, power, the CPU above 1600 MHz at the same time.

## Files

- `runs.txt`: results of all boots (VKM: vkmark; two boots ran without it, because the file did not reach the board)
- `gclk.sh`, `gclk-on-board.sh`, `ggain.sh`: scripts; `table.py`: means
- `ocl.c`: program that sets the clocks and reads the temperature
