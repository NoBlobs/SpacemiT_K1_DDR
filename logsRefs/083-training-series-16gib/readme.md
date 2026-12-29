<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 083 — The training series of the 8 GiB board on the 16 GiB board

- **Date:** 2026-12-28
- **Goal:** see whether the 16 GiB board trains like the 8 GiB one, from 733 to 4266 MT/s.
- **Hypothesis / claim tested:** both boards have the same limits, because they share the SoC, the board and the timings.
- **Configuration:** Banana Pi BPI-F3, 16 GiB LPDDR4X x8 dual rank. The test terminal of the 8 GiB runs (image v3, the same file), started from the eMMC of the board. All timings scaled from the fp2 bank, VDD2 1.10 V.

> Core voltages of 1.10 V and more are above the maximum of the K1 datasheet. They were set for these tests only.

## Procedure

Complete trainings, each with the independent eye, the centring of the DMI line, a write and check of 1 or 4 MiB per rank and a pointer chase in each rank. One try per point in the first part, three in the others. The high-voltage parts use `rxodt=5 rxdrv=5 socodt=6`, and all but the last also RX Vref step 4. The comparison is with logs 060, 063, 066, 067 and 070; those have up to five tries per point, and the part above 3600 (log 063) ran before the DMI centring existed.

**Every training of this log ran without the centring of the RX DQ delays**, because of the defect below. On the 8 GiB board that step works.

## Result

### Normal voltages (core 0.90 V, VDD1 1.80 V)

| | 16 GiB | 8 GiB |
|---|---|---|
| 733 to 2666, fp0 to fp3 (fp0 and fp1 up to 1600) | 36 of 36 points | all points (log 060) |
| 2666, CL10 | 0/3 | 0/5 |
| 2666, CL16 | 3/3, window **10** | 5/5, window **7** |
| 2666, CL22 to CL40 | 15/15, window 10 | 25/25, window 10 |
| 2700, CL16 | 3/3 | 5/5 |
| 2800, CL16 | **3/3** | **0/5** |
| 2900 to 3200, CL16 | 0/12 | 0/20 |
| 2700 to 3200, CL22, 26, 32, 40 | **63/72**, window 8 to 10 | **120/120**, window 7 to 10 |

The 9 failures of the last line by rate: 2700: 0, 2800: 6 of 12, 2900: 1, 3000: 1, 3100: 0, 3200: 1.

### Higher voltages, 3200 to 3600, CL26, 32 and 40

| Core | VDD1 | 16 GiB | 8 GiB (3300 to 3600, log 070) |
|---|---|---|---|
| 1.16 V | 1.95 V | 45/45, window 8 to 9 | all pass, 7 to 9 |
| 1.05 V | 1.95 V | 45/45, window 8 to 9 | all pass, 7 to 9 |
| 1.05 V | 1.80 V | 45/45, window 6 to 8 | all pass, 6 to 7 |
| 0.95 V | 1.95 V | 40/45: **3500 fails 5 of 9**, 3600 passes 9 of 9 | 3500 passes, **3600 hangs 10 of 10** |

The failures at 3500 and 0.95 V are wrong bits 3 and 7 in the memory check.

### 3700 to 4266, core 1.16 V, VDD1 1.95 V, CL40, fp2

| Rate | 16 GiB | 8 GiB (log 063) |
|---|---|---|
| 3700, 3800, 3866 | 9/9 | 3800 and 3866: 3/5 each |
| 3900 | 2/3 | 5/5 |
| 3933 | 3/3 | 5/5 |
| 3966 | 3/3 | 4/5 |
| 4000 | **2/3** | **0/5** |
| 4133 | 0/3, no window | 0/5 |
| 4266 | hangs, 2 of 2 | mostly hangs |

The latency of the pointer chase agrees with the 8 GiB board: 282 ns at 2666 CL26, 273 ns at 3200 CL32, 257 ns at 4000 CL40.

## A defect in the independent eye

In 360 of the 362 trainings of this log that reached the step, the RX DQ search found **no window for any line, in both ranks** (`centre 255`, `width 0`), also at 2400 and 2666. The code then keeps the delays of the hardware training and reports nothing.

- **The code:** `k1_eye_train_byte()` fills `words` (64) words and confirms the edges with `K1_EYE_FINE_W` (1024) words without writing again. The other 960 words are there only because the write-leveling step, earlier, wrote the same pattern to the same place. `[measured]` from the source.
- **Why only here** `[inferred]`: between the two steps the Vref search writes MR14. On 16 GiB, any mode register write after MR21 changes the addressing of the DRAM (log 057), so the 960 words are no longer found. Logs 040 to 057, made before MR21 was sent last, show normal widths on this board.
- **Where:** the same lines are in the firmware 1.0.1 (`src/lib/k1_ddr_eye.c`) and in the U-Boot driver. Whether those also skip the step on 16 GiB was not run.
- **Effect:** the board trains and ran Linux at 2400 and 2666 without it; the margin that is lost was not measured.

A terminal that fills all the words it checks, and counts the wrong ones before that, is `edit_rxfill.py`. It ran in log 084 and corrects this.

## Conclusion

**Mostly confirmed:** the limits are close, and this board even trains at 4000 in two of three tries. The difference is at normal voltages above 2700, where it fails now and then and the 8 GiB board does not. In 7 of those 9 failures both ranks lose every pattern and the MR14 check fails too, so the link breaks as a whole and it is not a narrow window. **Log 084 explains them:** the RX Vref search chose a false window. It is a second defect of the software.

A training that passes does not prove a rate: on the 8 GiB board 3600 trained every time and gave wrong data in Linux.

Not covered: Linux above 2666 on this board, the corrected eye, fp3 above 2666, and more than three tries per point.

## Files

- `results/*.txt` — one line per point with the result of every try
- `terminal.log.gz` — commands and results of the serial log
- `series16.sh` — the script; `edit_rxfill.py` — the correction for the next image

## Documentation updated

- `docs/firmware/notes.rst` — the RX DQ search and its unfilled words
- `docs/overclocking/` — the 16 GiB board trains above 2666
