<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# 031 — fp2 timing-byte sweep resume (16 GiB Micron)

- **Date:** 2026-11-20
- **Goal:** finish the live fp2 byte walk that hung in
  [`030`](../030-fp2-timing-sweep-16gib/readme.md): skip the hang floor on
  `+0x3b4[31:24]`, then reach `+0x300` (RL/WL) and restore the table.
- **Hypothesis:** RL (`+0x300[15:8]`) is already at the pattern floor; WL
  (`+0x300[7:0]`) and the DFI words do not move this cache-off chase; the
  three knobs from 030 still dominate.
- **Firmware:** production independent-eye blob, 22840 bytes `.data/.bss` 0.
  SHA-256 in `ddr_fw.sha256` (same as 030). Vehicle `TIMING=1 LAT=1 MODE=full`
  with hang-skip (`FSBL-gpl-full-lat-timing.bin`, `fsbl.sha256`; image differs
  from 030).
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
  --log logsRefs/031-fp2-timing-sweep-resume-16gib/serial.log
```

The vehicle skips further decrements of `+0x3b4` byte 3 once the live byte
would drop below 5 (030 hung at 8→4).

## Result

`ddr_init rc 0` in 3.30 s, independent verify OK, DRAM probes 0 errors.
Baseline **290.99 ns**, 0 pattern errors. Full offset list walked.
`timing restored errors 0 lat 290.93 ns`. `K1DDRT-DONE`.

| off | orig (live) | What moved |
|---|---|---|
| `+0x38c` … `+0x3b0`, `+0x34c`, `+0x3a4` | same as 030 | 030 knobs reproduced: `+0x3ac` b1 −8 → **283.37 ns**; `+0x3b0` b0 −8 → **286.65 ns**; `+0x3a0` b1 −7 → **287.65 ns**, **−8 → 4 errors** |
| `+0x3b4` | `0x08001000` | byte 3 −1/−2/−3 OK (~291 ns); skip prevented −4 hang |
| `+0x3b8` | `0x00000e00` | no ns drop |
| `+0x3bc` | `0x02020404` | no ns drop |
| `+0x3c0` | `0x10000004` | no ns drop |
| `+0x3c4` | `0x00000004` | no ns drop |
| `+0x3fc` | `0x000c005e` | **byte 0** (`0x5e`) **−1 → 45 errors**; **byte 2** (`0x0c`) −8 → **287.69 ns** (−3.3 ns) |
| `+0x13e4` | `0x15000802` | **−1** on bytes 0 and 1 → **16384 errors**; byte 3 −1 → 58 errors |
| `+0x13ec` | `0x00005070` | −8 on populated bytes: still ~291 ns |
| `+0x300` | `0x00000c18` | **WL** byte 0 (`0x18`) −8 OK, **no** ns change; **RL** byte 1 (`0x0c`) **−1 → 3 errors** (`0x00000b18`) |

Deltas on UART are `delta %d` (hundredths of a ns; −762 = −7.62 ns).

## Conclusion

- **Complete on this SKU.** Ranges and isolated optima:
  `docs/firmware/timing-sweep.rst`. RL accepted **only 12**; WL 16..24
  does not move the miss-dominated chase.
- **Isolated latency optima (not shipped):** `+0x3ac[15:8]` 24→**16**
  (283.37 ns), `+0x3b0[7:0]` 24→**16**, `+0x3a0[15:8]` 10→**3**,
  `+0x3fc[23:16]` 12→**4**. Combined tightening not tried. Production
  `k1_mc_timing` still the programmed boot table.
- **Hard fails (pattern):** `+0x3a0[15:8]` −8; `+0x3fc[7:0]` −1; `+0x13e4`
  several bytes −1; `+0x300[15:8]` (RL) −1. **Hang floor:** `+0x3b4[31:24]`
  must stay ≥5 on this live x8 overlay.

## Documentation updated

- `docs/firmware/timing-sweep.rst` — 031 full walk
- `docs/firmware/notes.rst`, `docs/firmware/tables.rst`, `docs/hardware/device-init.rst`
- `logsRefs/README.md` — 031 done
