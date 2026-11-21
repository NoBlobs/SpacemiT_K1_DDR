<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 037 — isolated 16 at 2666, 8 GiB Samsung

- **Date:** 2026-11-20
- **Goal:** write **16** into the two bytes that 036 capped at 17, without
  the rest of the walk.
- **Hypothesis:** 17 was only `max_drop`; 16 might still be pattern-safe
  at 2666 (033 faulted `+0x3ac=16` at 2400; 035 faulted `+0x3b0=16` at
  2666).
- **Firmware:** production blob `efc82051…`. Vehicle `RATE=2666 TIMING=1
  LAT=1 MODE=full` with a one-shot try16 before the usual sweep.
  `fsbl.sha256`.
- **Configuration:** 8 GiB Samsung, FDL `usb:1-1`, UART `/dev/ttyUSB0`.
  `MR8 0x52`, 8192 MB, fp2.

## Procedure

```
RATE=2666 TIMING=1 LAT=1 MODE=full tools/vehicle/build-vehicle.sh
ANDROID_SERIAL=usb:1-1 python3 tools/vehicle/fdl_run.py \
  build/vehicle/FSBL-gpl-full-2666-lat-timing.bin \
  --tty /dev/ttyUSB0 --reset h --done K1DDRT-DONE --timeout 180 \
  --log logsRefs/037-fp2-timing-16-probe-2666-8gib/serial.log
```

`+0x3ac[15:8]` first (never tried at 2666), then `+0x3b0[7:0]`. Restore
after each write if the pattern check returns.

## Result

Baseline **276.70 ns**, 0 errors.

`+0x3ac[15:8]` 24→16 (`0x36541838` → `0x36541038`): pattern **4762
errors** (no exception). Restored.

`+0x3b0[7:0]` 24→16 (`0x1c180a18` → `0x1c180a10`): **Load access
fault**, EPC `c080230c`, TVAL `0xfff…` (same as 035). No `K1DDRT-DONE`.
BootROM came back (`usb download handler`).

## Conclusion

- **Refuted that 16 is usable at 2666 on this SKU.** `+0x3ac=16` dies on
  the pattern (4762 errors), not a hang. `+0x3b0=16` still kills the
  load. Floor **≥17** on both. Production table **not** changed.

## Documentation updated

- `docs/firmware/timing-sweep.rst`
- `logsRefs/README.md`
