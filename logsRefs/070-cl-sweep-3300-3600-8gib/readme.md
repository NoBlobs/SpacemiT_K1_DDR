<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 070 — every read latency from 3300 to 3600 MT/s, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** find which read latencies train between 3300 and 3600 MT/s with the DMI delays centred, and how low the voltages can go.
- **Hypothesis / claim tested:** CL22 to CL40, which train up to 3200 (log 067), also train up to 3600.
- **Firmware:** the test-only training terminal of log 068, loaded into RAM over FDL. No change in this firmware or in the driver.
- **Configuration:** Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank. fp2, all timings scaled to the rate, `rxodt=5 rxdrv=5 socodt=6`, DMI centred, RX Vref step 4, VDD2 1.10 V.

> Core voltages of 1.10 and 1.16 V are above the maximum of the K1 datasheet. They were set for these tests only.

## Procedure

Complete trainings, highest voltage first: 5 per point at 1.16 V and 3 per point below. Each has the independent eye, the centring of the DMI line, a write and check of 4 MiB per rank and a pointer chase in each rank. A point is left after two hangs in a row. 435 trainings in all.

## Result

Passes / tries. CL10 and CL16 ran only at 1.16 V.

| Core | VDD1 | Rate | CL10, CL16 | CL22 | CL26 | CL32 | CL36 | CL40 | Window |
|---|---|---|---|---|---|---|---|---|---|
| 1.16 V | 1.95 V | 3300, 3400, 3500 | 0/5 | 5/5 | 5/5 | 5/5 | 5/5 | 5/5 | 8 to 9 |
| | | 3600 | 0/5 | **1/5** | 5/5 | 5/5 | 5/5 | 5/5 | 7 to 8 |
| 1.10 V | 1.95 V | 3300, 3400, 3500 | – | 3/3 | 3/3 | 3/3 | 3/3 | 3/3 | 8 to 9 |
| | | 3600 | – | **1/3** | 3/3 | 3/3 | 3/3 | 3/3 | 7 to 8 |
| 1.05 V | 1.95 V | 3300, 3400, 3500 | – | 3/3 | 3/3 | 3/3 | 3/3 | 3/3 | 8 to 9 |
| | | 3600 | – | 2/3 | 3/3 | 3/3 | 3/3 | 3/3 | 7 to 8 |
| 1.00 V | 1.95 V | 3300, 3400, 3500 | – | 3/3 | 3/3 | 3/3 | 3/3 | 3/3 | 8 to 9 |
| | | 3600 | – | 2/3 | 3/3 | 3/3 | 3/3 | 3/3 | 7 to 8 |
| 0.95 V | 1.95 V | 3300, 3400, 3500 | – | 3/3 | 3/3 | 3/3 | 3/3 | 3/3 | 8 to 9 |
| | | 3600 | – | **hang** | **hang** | **hang** | **hang** | **hang** | – |
| **1.05 V** | **1.80 V** | 3300, 3400, 3500 | – | 3/3 | 3/3 | 3/3 | 3/3 | 3/3 | **6 to 7** |
| | | 3600 | – | **1/3** | 3/3 | 3/3 | 3/3 | 3/3 | **6 to 7** |

- **CL26 to CL40 pass every try up to 3600** with a core from 1.00 to 1.16 V, also with VDD1 at its normal 1.80 V.
- **CL22 ends at 3600:** 7 of 17 tries over the five voltages without hangs. Most failures are wrong bits in the memory check. At 3500 it passes every try.
- **CL10 and CL16 fail at every rate**, with no window in the independent eye.
- **The core voltage does not change the window from 1.16 down to 0.95 V.** The limit is abrupt: at 0.95 V, 3500 passes 15 of 15 and 3600 hangs 10 of 10, always at the start of the independent eye.
- **VDD1 changes the window:** 1.80 V costs 1 to 2 steps against 1.95 V at the same core voltage. RX Vref step 4 is in the middle of the plateau at both voltages, so the fixed step is not the reason.

Highest latency of the pointer chase in the SPL over the passes, in ns, core 1.05 V and VDD1 1.95 V. It cannot be compared with the Linux figures:

| Rate | CL22 | CL26 | CL32 | CL36 | CL40 |
|---|---|---|---|---|---|
| 3300 | 266 | 269 | 273 | 273 | 279 |
| 3400 | 260 | 266 | 269 | 273 | 273 |
| 3500 | 263 | 266 | 269 | 268 | 273 |
| 3600 | 260 | 266 | 269 | 273 | 269 |

The differences between neighbouring columns are of the size of the scatter.

## Conclusion

The hypothesis is **confirmed for CL26 to CL40**; CL22 is reliable only up to 3500. Compared with log 063, which hung at 3300 with normal voltages, a core of 0.95 V is enough up to 3500 and 1.00 V up to 3600.

**This does not make these rates usable.** At 0.90 V and 3200 the training passes and the board then hangs (log 069), and 3600 gives many errors in Linux (log 064). The Linux runs of 3300 to 3600 are in log 071: only 3300 and 3400 have pairs of voltages without errors. Also not covered: fp3, VDD1 1.80 V at other core voltages, rates between 3500 and 3600 at 0.95 V, the training without DMI centring for comparison, and the 16 GiB board.

## Files

- `ddrsh-scan-cl-a-MV-VDD1.json` — the result of every try
- `terminal.log.gz` — commands and result lines of the serial log

## Documentation updated

- `docs/firmware/notes.rst` — rates above 3200
