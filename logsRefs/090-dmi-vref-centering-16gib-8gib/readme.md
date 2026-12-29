<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 090 — Centring of the DMI lines, RX Vref and TX Vref in the normal training, 16 and 8 GiB boards

- **Date:** 2026-12-29
- **Goal:** the open points of logs 064 and 068 at the supported rates: the margin of the DMI delays at 2666, and the Vref step taken from a plateau.
- **Hypothesis / claim tested:** the hardware leaves the DMI delays near an edge, and the software search takes the first Vref step of the plateau, not its middle.
- **Configuration:** two Banana Pi BPI-F3, 8 GiB Samsung and 16 GiB Micron, LPDDR4X x8 dual rank. U-Boot driver with `CENTERING_DMI`, `CENTERING_RXVREF` and `CENTERING_TXVREF`, SPL started from the eMMC. 2666 at normal voltages; 3200 with CL32, `rxodt=5 rxdrv=5 socodt=6`, core 1.05 V, VDD1 1.90 V.

## Procedure

`center.py`, in the shell, with an SPL that prints the details of the training: 8 x `native 2666`, 2 x `train rate=2666` with `dm=0` and with `dm=1`, 5 x 3200. The `dm=` of this SPL is now `cendmi=`. In this SPL the middle was that of the first run of equal steps. The rule was then changed (see below); its values are computed from the same measured widths. `fin.py` checks the final SPL: 8 trainings, then Linux and the memory test of log 064 for 60 s.

## Result

All 34 trainings passed.

**DMI**, 80 lines on each board at 2666 and 40 at 3200. Distance from the delay left by the hardware to the nearest edge of the window, and the change made by the centring, in delay steps:

| | 8 GiB, 2666 | 16 GiB, 2666 | 8 GiB, 3200 | 16 GiB, 3200 |
|---|---|---|---|---|
| RX, nearest edge | 2 to 4 | 2 to 4 | **1** to 3 | 2 to 4 |
| RX, change | -1 to 2 | 0 to 2 | 0 to 2 | 0 to 2 |
| TX, nearest edge | 2 to 4 | 3 to 5 | 2 to 4 | 3 to 4 |
| TX, change | 0 to 2 | -1 to 2 | 0 to 2 | 0 to 2 |

- The training takes 3.76 to 3.79 s with the DMI and 3.34 to 3.37 s without: **0.41 s more**. By the number of accesses in the code nearly all of it is the TX part (`[inferred]`).

**Vref**, step of the first widest window and the mean of all the widest:

| | 8 GiB, 2666 | 16 GiB, 2666 | 8 GiB, 3200 | 16 GiB, 3200 |
|---|---|---|---|---|
| MR14, first | 27 to 28 | 28 to 30 | 22 to 29 | 27 to 29 |
| MR14, mean | 29 to 30 | 32 to 34 | 28 to 29 | 28 to 30 |
| RX Vref, first | 4 to 7 | 4 to 6 | 4 to 5 | 3 to 4 |
| RX Vref, mean | 6 to 7 | 5 to 6 | 4 to 5 | 3 to 4 |

- **The plateau of MR14 goes past 36 on the 16 GiB board**, to 36 to 39 at 2666. The search used to end at 36. On the 8 GiB board it ends at 31 to 34.
- **The plateau can have a gap**, as in `10 9 10 10 10`. The first version took the middle of the first run, and once chose 29 on the 16 GiB board instead of 33. The mean of all the widest steps does not have this problem.

## Switches in the shell

`ceneye=`, `cendmi=`, `cenrxv=` and `centxv=` turn each centring off (0) or on (1) for one `native` or `train`. `cen.py` checks on the printed details that a 0 turns off its own centring and no other: 19 trainings and 7 refused lines on each board, all as expected. One value each of a 2666 `native`:

| | 8 GiB, time | 8 GiB, MR14 | 16 GiB, time | 16 GiB, MR14 |
|---|---|---|---|---|
| all on | 3.77 s | 31 | 3.81 s | 32 |
| `cendmi=0` | 3.35 s | 30 | 3.36 s | 32 |
| `cenrxv=0` | 3.76 s | 30 | 3.79 s | 32 |
| `centxv=0` | 3.76 s | 27 | 3.76 s | 29 |
| `ceneye=0` | 1.69 s | - | 1.69 s | - |

The times include the check of 1 MiB in each rank.

## Final SPL

Mean of the widest steps, switches, no printed details; written to the eMMC of both boards, read back, and started from there. All 8 trainings of `native 2666` and one at 3200 (8 MiB checked in each rank) passed on each board. Then `quit` and Linux at 2666, with 8 threads for 61 s:

| | 8 GiB | 16 GiB |
|---|---|---|
| MR14 in 8 trainings | 29 to 31 | 32 to 34 |
| Memory in Linux | 35 passes of 6000 MiB | 16 passes of 13000 MiB |
| Wrong words | 0 | 0 |

Not run: Linux after a training with a centring turned off, or above 2666 with this version.

## Conclusion

Confirmed for both Vref. For the DMI, the hardware does not centre it, but at 2666 it never was at an edge, so there was no error to correct. No difference in errors was measured here: both ways work at 2666.

## Documentation updated

- `docs/uboot-driver/configuration.rst` — options
- `docs/uboot-driver/index.rst` — switches of the shell
- `docs/overclocking/memory.rst` — both centrings are in the U-Boot driver
- `docs/firmware/notes.rst` — DMI delays, Vref plateau
