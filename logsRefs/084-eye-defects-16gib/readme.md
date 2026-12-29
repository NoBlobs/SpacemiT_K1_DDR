<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 084 — Two defects of the independent eye, 16 GiB board

- **Date:** 2026-12-28
- **Goal:** find why the RX DQ search finds no window on the 16 GiB board (log 083), and why trainings at normal voltages fail from 2700 to 3200.
- **Hypothesis / claim tested:** the RX DQ search fails because it checks words it did not write, and the failed trainings come from the missing centring.
- **Configuration:** Banana Pi BPI-F3, 16 GiB LPDDR4X x8 dual rank. Test terminal v4 = v3 of log 083 plus `edit_rxfill.py`, started from the eMMC. fp2, timings scaled, normal voltages (core 0.90 V, VDD2 1.10 V, VDD1 1.80 V).

## Procedure

1. The corrected image counts the wrong words among those that the search checks and did not write, then writes all of them.
2. The trainings of log 083 from 2700 to 3200 with CL22, 26, 32 and 40, three tries each, and nine more tries at 2800 with CL22 and CL32.
3. 24 trainings at 2800 with the RX Vref step fixed (`rxfix=4`).

## Result

### Defect 1: the RX DQ search checks words it did not write

**960 of 960 words were wrong** before the first byte of each rank, in every training. With all words written the search finds a window for every line: widths 8 to 12 at 2400 and 2666. In log 083 it found none.

That the MR14 writes in between undo MR21 and move the data is still `[inferred]`.

### Defect 2: the RX Vref search accepts a false window

| | Trainings, 2700 to 3200 | Failures | With a false window chosen |
|---|---|---|---|
| Log 083, defect 1 present | 72 | 9 | 7 |
| Defect 1 corrected | 90 | 6 | 6 |
| Defect 1 corrected, RX Vref step fixed at 4 | 24, all at 2800 | **0** | 0 |

In every one of those 13 failures the line reads like this one, at 2800:

```
rx vref A best 13 (min window 32) widths 7 7 8 8 8 9 9 9 9 8 7 7 6 32 32 32
```

The window shrinks as the step rises, and from step 13 on **all 32 delays pass**. That cannot be a real window: normally those steps give 0. The search takes the widest one, so the training goes on at a Vref where nothing can be read. Both ranks then lose every pattern and the MR14 check fails.

- **With the step fixed, the false width still appears and does no harm.**
- `[inferred]` The Vref search reads the same 64 bytes again and again. When no read strobe is recognised, the PHY or the controller may return the last good data.
- **It is not only this board:** log 062 has one case on the 8 GiB board, at 2833 and fp3, sub-PHY B. That training failed and its second try passed.
- **Not seen at the supported rates:** none in 57 trainings at 2400 and 2666 on this board.
- The trainings of log 083 with raised voltages used the fixed step, so their full pass rate says nothing about this defect.

## Conclusion

The first half is **confirmed**, the second **refuted**: the missing centring does not explain the failures, 13 of 15 come from defect 2. The other two, at 2900 and 3200 with CL40, did not come back in the 60 trainings outside 2800 after the first correction, which is too few to say that it cured them.

So the difference to the 8 GiB board at normal voltages is mostly the software. What stays different is that this board shows the false window more often.

Both defects are in the firmware 1.0.1 (`src/lib/k1_ddr_eye.c`) and in the U-Boot driver, from the source; they were not run here. At 2666 the first one means that a 16 GiB board probably runs with the delays of the hardware training. A false window would fail the check of the eye, and the driver would go to the next lower rate.

**Corrections** (made and tested in [085](../085-eye-corrections-16gib-8gib/readme.md), the second one in another way). The proposal here was: write as many words as are checked; and in the Vref search refuse a step where every delay passes, or that is not joined to the plateau below it.

Not covered: Linux, the proposed second correction, the cause of the false data, and why it is more frequent at 2800.

## Files

- `results.txt` — one line per point; `terminal.log.gz` — serial log, commands and results
- `series16.sh`, `edit_rxfill.py` — the script and the first correction

## Documentation updated

- `docs/firmware/notes.rst` — both defects
- `docs/overclocking/memory.rst` — the 16 GiB board
- `logsRefs/083-training-series-16gib/readme.md` — pointer to this log
