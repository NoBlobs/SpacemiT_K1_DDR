<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 032 — fp2 isolated-optima combined (16 GiB Micron)

- **Date:** 2026-11-20
- **Goal:** apply the four 031 latency optima **together** on live fp2 and
  measure pattern + chase. Isolated drops are not a shippable table until
  the combination holds.
- **Hypothesis:** `+0x3ac[15:8]=16`, `+0x3b0[7:0]=16`, `+0x3a0[15:8]=3`,
  `+0x3fc[23:16]=4` together still pass the 64 KiB pattern and beat 291 ns.
- **Firmware:** production independent-eye blob, 22840 bytes `.data/.bss` 0.
  SHA-256 in `ddr_fw.sha256`. Vehicle `TIMING=1 LAT=1 MODE=full` (combo
  trial, `FSBL-gpl-full-lat-timing.bin`, `fsbl.sha256`).
- **Configuration:** 16 GiB Micron BPI-F3, FDL `usb:1-1` (`361c:1001` DFU),
  UART `/dev/ttyUSB1`, no `RATE=`/`CS=`. `MR8 0x58`, 16384 MB, 2400 MT/s fp2.

## Procedure

```
unset CS RATE EXP
TIMING=1 LAT=1 MODE=full tools/vehicle/build-vehicle.sh
ANDROID_SERIAL=usb:1-1 python3 tools/vehicle/fdl_run.py \
  build/vehicle/FSBL-gpl-full-lat-timing.bin \
  --tty /dev/ttyUSB1 --reset h --done K1DDRT-DONE --timeout 180 \
  --log logsRefs/032-fp2-timing-combo-16gib/serial.log
```

Live words before RMW: `+0x3ac 0x36541838`, `+0x3b0 0x1c180a18`,
`+0x3a0 0x07140a0a`, `+0x3fc 0x000c005e`. Writes printed before MMIO.
Restore after the trial. Leave-one-out only if `all4` fails.

## Result

`ddr_init rc 0` in 3.27 s, DRAM probes 0 errors. Baseline **291.10 ns**.

`all4` mask `0xf`: **0 pattern errors**, chase **275.67 ns** (delta −1543
hundredths = **−15.43 ns**). Isolated sum from 031 was −18.6 ns; the four
together are not fully additive.

`timing restored errors 0 lat 291.29 ns`. `K1DDRT-DONE`.

## Conclusion

- **Confirmed on this SKU.** Combined isolated optima are pattern-safe and
  cut this cache-off chase by 15.4 ns (291 → 276). Production `k1_mc_timing`
  **not** changed: 8 GiB and a boot-table write (not live RMW) are untested.

## Documentation updated

- `docs/firmware/timing-sweep.rst` — combined result
- `docs/firmware/notes.rst`
- `logsRefs/README.md` — 032 done
