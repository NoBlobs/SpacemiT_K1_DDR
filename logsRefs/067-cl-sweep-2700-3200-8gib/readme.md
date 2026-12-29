<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 067 — every read latency from 2700 to 3200 MT/s, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** find which read latencies train between 2700 and 3200 MT/s.
- **Hypothesis / claim tested:** CL22 and CL16, which train at 2666 (log 066), also train at higher rates.
- **Firmware:** the test-only training terminal of log 063, loaded into RAM over FDL. No rate or timing was changed in this firmware or in the driver.
- **Configuration:** Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank (`MR8=0x52`). fp2, all timings of its bank scaled to the rate, normal voltages (core 0.90 V, VDD2 1.10 V, VDD1 1.80 V) and unchanged drive and termination codes.

## Procedure

Five complete trainings per point, 42 points. Each has the independent eye, a write and check of 1 MiB per rank (4 MiB in log 066) and a pointer chase in each rank.

## Result

Passes in 5 tries, smallest window of the independent eye over the passes, and the highest latency in ns.

| Rate | CL10 | CL16 | CL22 | CL26 | CL32 | CL36 | CL40 |
|---|---|---|---|---|---|---|---|
| 2700 | 0 | 5, w7, 279 | 5, w10, 287 | 5, w10, 289 | 5, w10, 289 | 5, w9, 296 | 5, w9, 300 |
| 2800 | 0 | **0** | 5, w9, 274 | 5, w9, 279 | 5, w9, 284 | 5, w9, 289 | 5, w9, 289 |
| 2900 | 0 | 0 | 5, w9, 273 | 5, w9, 279 | 5, w9, 281 | 5, w9, 289 | 5, w9, 289 |
| 3000 | 0 | 0 | 5, w8, 269 | 5, w8, 273 | 5, w8, 279 | 5, w8, 279 | 5, w8, 284 |
| 3100 | 0 | 0 | 5, w8, 266 | 5, w8, 269 | 5, w8, 273 | 5, w8, 279 | 5, w8, 279 |
| 3200 | 0 | 0 | 5, w7, 266 | 5, w7, 269 | 5, w8, 273 | 5, w7, 279 | 5, w8, 279 |

- **CL22 to CL40 pass every try up to 3200.** No point is partial: each passes 5 of 5 or none. No try hung.
- **The window depends on the rate, not on the CL**, from CL22 up. It falls from 10 at 2700 to 7 or 8 at 3200.
- **CL16 ends between 2700 and 2800.** It fails with no window in the independent eye, and the write window of the hardware training falls from 5 to 4.
- CL10 fails at every rate. At 2900 and 3000 the hardware training also reports status `0xc`.
- CL22 is 2 to 6 ns faster than CL26, and CL40 10 to 11 ns slower.

## Conclusion

The hypothesis is **confirmed for CL22 and refuted for CL16**, which stops above 2700. A higher CL than needed does not widen the window, so it does not help these trainings. SPL checks do not prove a rate: with CL32, 3000 and 3200 show read errors in Linux (log 064).

Not covered: fp3, Linux with any CL other than 32 at these rates, CL16 between 2700 and 2800, and the 16 GiB board.

## Files

- `scan.json` — the result of every try
- `terminal.log.gz` — commands and result lines of the serial log

## Documentation updated

- `docs/firmware/notes.rst` — limits of a bank
