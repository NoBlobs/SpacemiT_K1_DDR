<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 093 — CPU and CCI clocks and `stress` with up to 8 cores in the DDR shell, 16 and 8 GiB boards

- **Date:** 2026-12-29
- **Goal:** load the DRAM in SPL as much as Linux does, and see whether `stress` then finds the same highest data rate.
- **Hypothesis / claim tested:** with 8 cores, a fast CPU and a fast CCI, a rate that is clean in `stress` is clean in Linux.
- **Configuration:** two Banana Pi BPI-F3, 8 GiB Samsung and 16 GiB Micron, LPDDR4X x8, 2 ranks. U-Boot driver with the shell, SPL started from the eMMC (`FSBL-emmc-v11` to `v16`). The Linux results are the ones of logs 086 and 087; Linux was not run at these rates now.

> Core voltages above 1.05 V are above the maximum of the K1 datasheet. They were set for these tests only.

## Result

### CPU clock

**SPL runs the CPU at 307 MHz, not at 614.** The cycle counter shows it; the selector in `0xd4282b8c` says 614.4 MHz. After the first change request (bit 12) the same value gives 614 MHz. No register that was read tells the two states apart, and no way back to 307 was found.

`stress` with one core at 2666, the same on both boards within 1 %:

| CPU | 307 | 819 | 1000 | 1228 | 1600 |
|---|---|---|---|---|---|
| GB/s | 1.17 | 3.08 | 3.77 | 4.59 | 5.7 |

At 1600 MHz a training takes 1.9 s instead of 3.5 s. A restart by the watchdog at 1600 MHz comes back at 307 MHz.

### More cores

The driver starts the cores itself: reset vector (`0xd4282db0`, `0xd4282eb0`), power-down register of the core, then its bit in `0xd428292c`. At the end each core writes its caches back and powers off. After `stress core=8`, Linux started all 8 cores and its memory test had 0 wrong words, on both boards.

GB/s at 2666, CCI at 491 MHz:

| Cores | CPU 614 MHz | CPU 1600 MHz |
|---|---|---|
| 1 | 2.3 | 5.7 |
| 2 | 4.1 | – |
| 4 | 5.7 to 5.8 | 7.4 |
| 5 | 6.9 to 7.1 | – |
| 8 | 7.6 to 7.7 | 7.7 to 7.8 |

- **Found and fixed:** cores 4 to 6 did not start when cluster 1 had not been used before. Its first core powers the cluster up, and requests for the others are lost until then. The driver now waits for each core.
- A core made to never stop is reported, and the watchdog restarts the board.
- 60 s with 8 cores took the K1 of the 16 GiB board from 38 to 52 C. MR4 did not change and the oscillator changed by 1 to 4 counts, on both boards.

### CCI clock needs voltage

| CCI | 0.95 V | 1.05 V | 1.10 V | 1.13 and 1.16 V |
|---|---|---|---|---|
| 614 MHz | works | works (8 GiB) | – | – |
| 819 MHz | **hangs**, CPU at 307, 614 and 1228 MHz | works, CPU at 307, 1228 and 1600 MHz | – | works (1.16 V) |
| 1000 MHz | – | **hangs** at the change (8 GiB) | **hangs** at the change, 2 of 2 (8 GiB) | changes, then **hangs** in `stress core=8`, 12 of 12 (8 GiB) |

- **0.95 V is not enough for 819 MHz here**, on both boards. Linux ran with it in two boots of log 069. `[open]`
- **1000 MHz did not survive one `stress core=8`.** Linux ran with it in 5 of 7 boots of log 065, with the same register values. `[open]`
- **No supply changed on its own**, unlike in the two hangs of log 065: SPL found all of them in range in each of the 24 starts of these tests.
- One hang at 0.95 V left the 16 GiB board without a restart: the command ended with a damaged CPU state, and the shell had just turned the watchdog off.
- With 8 cores at 1600 MHz and 819 MHz: 8.1 GB/s at 2666, 9.7 at 3400, 10.1 at 3600, against 7.8, 8.9 and 9.2 with 491 MHz.

### Limits of `stress` and of Linux

CL32, `rxodt=5 rxdrv=5 socodt=6`, 1.16 + 1.95 V, CPU at 1600 MHz. Wrong words in 40 s with 8 cores, one entry per training. Linux: 40 s, 8 threads, CCI at 819 MHz, one entry per boot.

| 8 GiB | `stress`, CCI 491 | `stress`, CCI 819 | Linux |
|---|---|---|---|
| 3300 | 0, 0 | 0, 0 | 0 |
| **3400** | **0, 0** | **0, 0** | **0** (limit) |
| 3450 | 0, 0 | 0, 0 | – |
| 3500 | 1, 0 | 0, 0 | 0, 3, 1 |
| 3600 | 227, 84 | 20 with one core; 131 | 42, 120, 104 |
| 3700 | 1 and 13 with one core | – | – |

| 16 GiB | `stress`, CCI 491 | `stress`, CCI 819 | Linux |
|---|---|---|---|
| 3600 | 0, 0 | 0, 0 | 0 |
| **3633** | 0, 0 | 0, 0 | **0, 0** (limit) |
| 3666 | 0, 0 | 0, 0 | 2, 8, and 0 with a fixed write Vref |
| 3700 | 0, 0 | 0, 0 | wrong words, then a hang or no result, 4 of 4 |
| 3750 | – | 6 with one core; hang | – |
| 3800 | hang; 128 with one core | 31 and 554 with one core | hang while the kernel starts |
| 3866 | hang, hang | – | hang before U-Boot |

- **8 GiB: about the same limit.** At 3500 both fail only sometimes, and the wrong byte is again byte 4.
- **16 GiB: `stress` is clean up to 3700, Linux only up to 3633.**
- With one core, 3500 and one of the trainings at 3600 looked clean, and 8 cores found errors.
- At 3800 most wrong words have the whole bytes 3 and 7 inverted: the sign of the DMI line. At 3750 the errors are in byte 6.
- **The CCI is not the reason:** with 819 MHz the load rises to 10.4 GB/s at 3700, and the limit stays the same on both boards.

Differences to the Linux runs: 256 MiB are tested instead of 6.8 or 13.6 GiB, and the training now centres DMI and Vref (log 090), which the ones of logs 086 and 087 did not do in the same way. Neither explains the 16 GiB board: the order of the pages and the temperature of the K1 do (log 094).

## Conclusion

**Partial.** With 8 cores `stress` finds the limit of the 8 GiB board, and is about 70 MT/s too optimistic on the 16 GiB one (3700 against 3633). A rate that `stress` rejects was never reliable in Linux. A clean `stress` is still no replacement for Linux.

**Not run:** the 16 GiB board with the CCI at 1000 MHz, and Linux at these rates with the training of now.

## Documentation updated

- `docs/uboot-driver/index.rst` — commands `cpu` and `cci`, `core=`, limits of `stress`
- `docs/overclocking/cci.rst` — voltage for each clock
