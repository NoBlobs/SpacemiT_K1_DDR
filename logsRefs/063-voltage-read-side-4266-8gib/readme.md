<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 063 — training from 3266 to 4266 MT/s with other voltages, 8 GiB board

- **Date:** 2026-12-27
- **Goal:** find how far fp2 and fp3 go above 3200 MT/s, and which setting moves the limit.
- **Hypothesis / claim tested:** the core voltage, the DRAM supplies or the drive and termination codes stop the training above the 3200 of log 062.
- **Firmware:** a test-only training terminal inside the **mainline U-Boot SPL driver** (U-Boot 2027.01-rc5), which takes rate, fp, latency, timings, codes and voltages from the serial line. No rate, timing or voltage was changed in this firmware or in the driver.
- **Configuration:** Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank (`MR8=0x52`). All timings scaled from the fp2 bank, as in the last set of log 062. The images ran from RAM over FDL or from the eMMC boot area of this board.

## Voltages

> The core voltages of 1.10 V and 1.16 V are above the maximum of the K1 datasheet. They were set for these tests only. They are not a recommendation.

| Supply | Regulator | Normal | Tried |
|---|---|---|---|
| `vdd_core` | BUCK1 | 0.90 V in the SPL | 0.90 to 1.16 V |
| VDD2 | BUCK6 | 1.10 V | 1.06 to 1.17 V |
| VDD1 | DLDO4 | 1.80 V | 1.80, 1.90, 1.95 V |

The supply names come from the schematic of another K1 board (Milk-V Jupiter); the one of the BPI-F3 was not checked.

## Procedure

Each try is a complete training with the independent eye, then a write and check of a small area in each rank (1 MiB, or 4 MiB in the 1.16 V runs) and a pointer chase. A try fails in one of four ways: hardware training status `0xc`, no window in the independent eye, wrong data ("bad"), or a hang, from which the SoC watchdog recovers the board. Higher voltages were tried first.

## Result

### Core voltage only, CL36

One try per point from 3266, then three tries per point from 3500. VDD1 1.80 V, codes unchanged.

| Core | What was seen |
|---|---|
| 0.90 V | 3266 passes at fp2 only; 3300 hangs |
| 0.95 V | passes up to 3500 (fp2) and 3466 (fp3), with one failure at 3433; hangs above |
| 1.00 V | 3/3 up to 3633 (fp2) and 3566 (fp3) |
| 1.05 V | 3/3 up to 3600 at both, isolated passes up to 3766 |
| 1.10 V | 3/3 at 3600 (fp2) and 3566 (fp3); nothing passes at 3700 (fp2) or 3633 (fp3) |

Isolated failures occur at any of these rates, so one try is not enough.

### Read side, core 1.10 V

At 3800 with CL40, 28 settings were tried twice each. Only four passed both times: `rxodt=5`, `rxodt=6`, `rxdrv=5` and `rxdrv=6` (codes of the test terminal for the read termination and drive). Write drive and termination, gate offset, CA Vref and VDD2 did not help.

| Rate (4 tries) | fp2 CL36 `rxdrv=6` | fp2 CL40 `rxodt=5 rxdrv=5 socodt=6` | fp3 CL40 `rxodt=6` |
|---|---|---|---|
| 3800 | 4 | 2 | 3 |
| 3833 | 2 | 4 | 2 |
| 3866 | 1 | 2 | 2 |
| 3900 to 4266 | 0 | 0 | 0 |

At 1.05 V none of the five read-side sets tried passes from 3833 to 3966. VDD2 from 1.08 to 1.12 V gave 5, 3 and 4 passes in 8: no difference that these counts can show.

### VDD1 at 1.95 V

fp2, CL40, `rxodt=5 rxdrv=5 socodt=6`:

| Core | 3600 | 3733 | 3866 | 3900 | 3933, 4000 |
|---|---|---|---|---|---|
| 1.10 V | — | — | 5/5 | 0/5, wrong data | 0/5, no window |
| 1.05 V | 4/4 | 4/4 | 0/4 | — | — |
| 1.00 V | 4/4 | hang | hang | — | — |
| 0.95, 0.90 V | hang | hang | hang | — | — |

With VDD1 at 1.80 V the 3866 point of the first row passes 4/5.

### Core 1.16 V, VDD1 1.95 V

Same settings, 5 tries, 4 MiB per rank:

| Rate | fp2 | fp3 |
|---|---|---|
| 3600, 3666, 3733 | 5, 5, 5 | — |
| 3800 | 3 | — |
| 3866 | 3 | 5 |
| 3900 | 5 | 5 |
| 3933 | 5 | 5 |
| 3966 | 4 | 1 |
| 4000, 4066 | 0, 0 | 0, 0 |
| 4033, 4100, 4133 | 0, 0, 0 | — |
| 4200, 4266 | hang in 5 of 6 tries | — |

The failures at 3800 and 3866 are in data bits 32 and 34, the ones at 3966 in bit 12.

### Latency setting at 3600

fp2, VDD1 1.95 V, 5 tries: at a core of 1.00 V, CL22, 26, 32, 36 and 40 pass; CL16 and CL10 fail. One of 8 tries at CL40 hung. At 1.10 V CL22 passes 3 of 5. The latency was about 258 ns at CL22 and 269 to 273 ns at CL40, against 281 ns at 2666 CL26. CL22 to CL32 are below what LPDDR4X specifies for this rate (limit quoted from memory).

## Conclusion

- **4266 MT/s was not reached.** The highest rate that passed every try is 3933, at a core of 1.16 V with VDD1 at 1.95 V.
- Three things raise the limit: the core voltage, the read-side termination or drive, and VDD1.
- **A pass here does not make a rate usable.** 3600 passes every try and then corrupts data in Linux (log 064).

Not covered: the 16 GiB board, the standalone firmware, temperature, and long memory tests at these rates.

## Files

- `scans.json` — every try. Keys are the settings; `T8` or `stage` is the failing training stage, `E` or `eye` no window, `b` or `bad` wrong words, `H` a hang.
- `terminal.log` — commands and result lines of the serial logs, without the boot messages.

## Documentation updated

- `docs/firmware/notes.rst` — rates above 3200
- `docs/hardware/clocks-and-pmu.rst` — supplies
