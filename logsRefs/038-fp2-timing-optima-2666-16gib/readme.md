<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 038 — fp2 timing knobs at 2666, 16 GiB Micron

- **Date:** 2026-11-20
- **Goal:** same four-knob step-down as 036, at **2666 MT/s** on 16 GiB,
  including 16 (`max_drop` 8). 8 GiB faulted both 16s (035/037).
- **Hypothesis:** 16 GiB still accepts `+0x3ac=16` and `+0x3b0=16` at
  2666 (as at 2400 in 032); combo of isolated bests stays pattern-safe.
- **Firmware:** production blob `efc82051…`. Vehicle `RATE=2666 TIMING=1
  LAT=1 MODE=full`. `fsbl.sha256`.
- **Configuration:** 16 GiB Micron, FDL `usb:1-1`, UART `/dev/ttyUSB1`.
  `MR8 0x58`, 16384 MB, fp2.

## Procedure

```
RATE=2666 TIMING=1 LAT=1 MODE=full tools/vehicle/build-vehicle.sh
ANDROID_SERIAL=usb:1-1 python3 tools/vehicle/fdl_run.py \
  build/vehicle/FSBL-gpl-full-2666-lat-timing.bin \
  --tty /dev/ttyUSB1 --reset h --done K1DDRT-DONE --timeout 600 \
  --log logsRefs/038-fp2-timing-optima-2666-16gib/serial.log
```

## Result

`ddr_init rc 0` in 3.29 s, independent fp2 min window **10**, DRAM 0
errors. Baseline **276.73 ns**.

| byte | live | accepted at 2666 | isolated “best” | ns |
|---|---|---|---|---|
| `+0x3b0[7:0]` | 24 | **16..24** (16 OK here; 8 GiB fault) | **16** | 272.52 |
| `+0x3a0[15:8]` | 10 | **3..10** (2 → 7190 errors) | **3** | 273.19 |
| `+0x3fc[23:16]` | 12 | 4..12 | **4** | 272.63 |
| `+0x3ac[15:8]` | 24 | **16..24** (16 OK here; 8 GiB 4762 errors) | **16** | 269.89 |

Combo **16 / 3 / 4 / 16**: pattern **0 errors**, **262.43 ns** (−14.30 ns).
Restored 276.70 ns. `K1DDRT-DONE`.

Same four values as the 2400 16 GiB combo (032: 16/16/3/4 on
`3ac/3b0/3a0/3fc`). At 2666 that combo is **262 ns** vs 276 stock.

## Conclusion

- **Confirmed on 16 GiB at 2666.** 16 on `+0x3b0` and `+0x3ac` is SKU-
  specific: safe here, unsafe on 8 GiB. Shared floor if both SKUs matter
  is still **≥17** on those two. Production table **not** changed.

## Documentation updated

- `docs/firmware/timing-sweep.rst`
- `logsRefs/README.md`
