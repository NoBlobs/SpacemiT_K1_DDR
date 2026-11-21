<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 036 — fp2 timing knobs at 2666, 8 GiB Samsung (resume)

- **Date:** 2026-11-20
- **Goal:** finish the 2666 step-down after
  [`035`](../035-fp2-timing-optima-2666-8gib/readme.md) hung on
  `+0x3b0[7:0]` 24→16. Cap that byte at −7 (keep ≥17).
- **Hypothesis:** remaining knobs still move the 2666 chase; combo of
  isolated bests stays pattern-safe.
- **Firmware:** same production blob. Vehicle `RATE=2666 TIMING=1 LAT=1`
  with `+0x3b0` max-drop 7. `fsbl.sha256`.
- **Configuration:** 8 GiB Samsung, FDL `usb:1-1`, UART `/dev/ttyUSB0`.
  `MR8 0x52`, PLL1 `0x203c5555`, 8192 MB, fp2.

## Procedure

Same as 035 after rebuilding with `+0x3b0` max-drop 7.

## Result

`ddr_init rc 0`, DRAM 0 errors. Baseline **276.64 ns**.

| byte | live | accepted at 2666 | isolated “best” | ns |
|---|---|---|---|---|
| `+0x3b0[7:0]` | 24 | **17..24** (16 faulted in 035) | 18 (17 was 273.74) | 273.73 |
| `+0x3a0[15:8]` | 10 | **3..10** (2 → 8186 errors) | 4 (3 also 273.10) | 273.10 |
| `+0x3fc[23:16]` | 12 | 4..12 | **4** | 272.71 |
| `+0x3ac[15:8]` | 24 | **17..24** (16 → 4762 errors in 037) | 18 (17 was 271.69) | 271.67 |

The “best” picker takes the lowest ns (jitter can pick 18 over 17).

Combo **18 / 4 / 4 / 18**: pattern **0 errors**, **264.63 ns** (−12.01 ns).
Restored 276.68 ns. `K1DDRT-DONE`.

Stock 2666 (276 ns) was already the old 2400 combo (278 ns). Tightening at
2666 reaches **265 ns** on this SKU.

## Conclusion

- **Confirmed on 8 GiB at 2666.** Floors are tighter than 2400 on
  `+0x3b0` (16 faults). Combo ~265 ns. Production table **not** changed.
  16 GiB at 2666 not swept.

## Documentation updated

- `docs/firmware/timing-sweep.rst`
- `logsRefs/README.md` — 035 hang, 036 done
