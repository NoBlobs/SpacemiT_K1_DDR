<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# 030 — fp2 timing-byte sweep (16 GiB Micron)

- **Date:** 2026-11-20
- **Goal:** isolate which bytes of the live fp2 MC timing words move
  load-to-use latency or fail a DRAM pattern, instead of trusting inferred
  JEDEC names.
- **Hypothesis:** decrementing cycle-count bytes in `+0x38c` / `+0x390` /
  `+0x3ac` can cut the random miss without pattern errors; `+0x300` (RL/WL)
  hangs or errors first.
- **Firmware:** production independent-eye blob, 22840 bytes `.data/.bss` 0.
  SHA-256 in `ddr_fw.sha256`. Vehicle `TIMING=1 LAT=1 MODE=full`
  (`FSBL-gpl-full-lat-timing.bin`, `fsbl.sha256`).
- **Configuration:** 16 GiB Micron BPI-F3, FDL `usb:1-1` (`361c:1001` DFU),
  UART `/dev/ttyUSB1`, no `RATE=`/`CS=`. `cs_num 2`, `MR8 0x58`, 16384 MB,
  2400 MT/s fp2.

## Procedure

```
unset CS RATE EXP
TIMING=1 LAT=1 MODE=full tools/vehicle/build-vehicle.sh
ANDROID_SERIAL=usb:1-1 python3 tools/vehicle/fdl_run.py \
  build/vehicle/FSBL-gpl-full-lat-timing.bin \
  --tty /dev/ttyUSB1 --reset h --done K1DDRT-DONE --timeout 600 \
  --log logsRefs/030-fp2-timing-sweep-16gib/serial.log
```

## Result

`ddr_init rc 0` in 3.28 s, independent verify OK, DRAM probes 0 errors.
Then the live fp2 sweep (`CTL_FREQ` already the 2400 bank). Meter: 2¹⁷
dependent loads, ~1 MiB random (cache off in this SPL). Baseline
**291.16 ns**, 0 pattern errors.

Walked until hang (not the full offset list):

| off | orig (live) | What moved |
|---|---|---|
| `+0x38c` | `0x00430000` | −8 on the non-zero byte: still ~291 ns, 0 errors |
| `+0x390` | `0x05350028` | same: no latency drop, 0 errors through −8 |
| `+0x398` | `0x017f017f` | same |
| `+0x39c` | `0x00141414` | same |
| `+0x3a0` | `0x07140a0a` | **byte 1** (`0x0a`): −7 → **287.74 ns** (−3.4 ns), **−8 → 6 pattern errors** |
| `+0x3a8` | `0x00000213` | no drop |
| `+0x3ac` | `0x36541838` | **byte 1** (`0x18`): −8 → **283.48 ns** (−7.7 ns), still 0 errors (floor not hit) |
| `+0x3b0` | `0x1c180a18` | **byte 0** (`0x18`): −8 → **286.65 ns** (−4.5 ns), 0 errors |
| `+0x34c` | `0x0007204a` | no drop |
| `+0x3a4` | `0x00000003` | down to 0: still ~291 ns |
| `+0x3b4` | `0x08001000` (x8 overlay, not the `0x08000e00` pre-overlay word) | byte 1 −8 OK; **byte 3 −3 OK (`0x05…`); write `0x04001000` hung** |

Last UART line is `timing try off=0x3b4 byte=3 -4 0x04001000` (printed
*before* the MMIO). No `K1DDRT-DONE`. `fdl_run` timed out at 600 s.
Not reached: `+0x3b8`, `+0x3bc`, `+0x3c0`, `+0x3c4`, `+0x3fc`, `+0x13e4`,
`+0x13ec`, `+0x300` (RL/WL).

U-Boot `printf` does not implement `%+d`; deltas in the UART are `(?d)`.
ns above are from the `lat A.BB` field vs 291.16.

## Conclusion

- **Partial — three bytes actually change this chase; the spec names on
  `+0x38c`/`+0x390` did not.** Tightening those two (called tRAS/tRP/tRCD
  in the clean-room table) did nothing to ns/load and did not fail the
  pattern in −8.
- **Measured latency knobs (this meter, this SKU):** `+0x3ac[15:8]`,
  `+0x3b0[7:0]`, `+0x3a0[15:8]`. Best single-byte point in this run:
  `+0x3ac` byte 1 −8 → 283.48 ns (~2.6 % vs 291). Combined tightening
  was not tried. Production table **not** changed.
- **Hard fail:** `+0x3a0` byte 1 −8 corrupts DRAM (6 errors). **Hang:**
  `+0x3b4[31:24]` 8→4 locks the SoC.
- Resume needs a skip-list so `+0x3b4` byte 3 stops at −3, then the
  remaining offsets including `+0x300`.

## Documentation updated

- `docs/firmware/timing-sweep.rst` — results from this log
- `logsRefs/README.md` — 030 done
