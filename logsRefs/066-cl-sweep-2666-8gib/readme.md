<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 066 — every read latency at 2666 MT/s, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** find which read latencies train at 2666 MT/s; until now only CL26 had been tried at this rate.
- **Hypothesis / claim tested:** CL26 WL12 is the lowest latency that works at 2666, and CL16 fails from 2600 up (log 061).
- **Firmware:** the test-only training terminal of log 063, loaded into RAM over FDL. No rate or timing was changed in this firmware or in the driver.
- **Configuration:** Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank (`MR8=0x52`). fp2 and fp3 with the fp2 bank; only the read and write latencies change. Normal voltages: core 0.90 V, VDD2 1.10 V, VDD1 1.80 V.

## Procedure

Five complete trainings per point, each with the independent eye, a write and check of 4 MiB per rank and a pointer chase in each rank. The latencies are the ones of the x8 table of LPDDR4X; the terminal refuses others.

## Result

Smallest window of the independent eye, and the latency over the tries and ranks. fp2 and fp3 gave the same results, except where two values are shown.

| CL (x8) | `ddr+0x300` | fp2 | fp3 | Window | Latency |
|---|---|---|---|---|---|
| 10 | not logged | **0/5** | **0/5** | none | — |
| 16 | `0x080e` | 5/5 | 5/5 | **7** | 273–279 ns |
| 22 | `0x0a14` | 5/5 | 5/5 | 10 | 279–282 ns |
| 26 (used by the firmware) | `0x0c18` | 5/5 | 5/5 | 10 | 282–289 ns |
| 32 | `0x0e1c` | 5/5 | 5/5 | 10 | 289 ns |
| 36 | `0x1020` | 5/5 | 5/5 | 10 | 289–294, 289 ns |
| 40 | `0x1224` | 5/5 | 5/5 | 10 | 289–297 ns |

- **CL22 trains with the same window as CL26** and is about 3 to 7 ns faster.
- **CL16 trains too, with less margin:** the window falls from 10 to 7, and the smallest write window of the hardware training from 8 to 5.
- CL10 finds no window in the independent eye. The hardware training itself reports no error.
- CL32 to CL40 only add latency.

In log 061 CL16 failed at 2600 and 2633, in write training, with the banks of fp0 and fp1 or the timings of fp3 and at fp0 and fp1. Here it passes at fp2 and fp3 with the whole fp2 bank. What makes the difference was not isolated.

## Conclusion

The hypothesis is **refuted for training**: CL22 and CL16 pass the SPL checks at 2666. This does not make them usable. Both are below what LPDDR4X specifies for this rate (limit quoted from memory), and log 064 shows that SPL checks do not prove stability.

Not covered: Linux with any CL other than 26 at 2666, the 16 GiB board, and other temperatures.

## Files

- `scan.json` — the result of every try
- `terminal.log` — commands and result lines of the serial log

## Documentation updated

- `docs/firmware/notes.rst` — limits of a bank
