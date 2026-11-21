<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# 028 — Rate-fallback blob, happy path on 16 GiB Micron

- **Date:** 2026-11-20
- **Goal:** first FDL of `k1_ddr_boot_fallback()` (abort-on-eye-fail + rate
  ladder). Confirm a passing train at EEPROM 2400 does **not** step down, and
  that independent verify still succeeds.
- **Firmware:** working tree after the fallback change, `FSBL-gpl-full.bin`.
  Hashes in `ddr_fw.sha256` / `fsbl.sha256`.
- **Configuration:** FDL `usb:1-1`, UART `/dev/ttyUSB1`, no `RATE=`/`CS=`.
  Product-name map failed (`Fail to detect board:-2`); DDR TLV still supplied
  `cs_num 2` and 2400 MT/s.

## Procedure

```
unset CS RATE
MODE=full tools/vehicle/build-vehicle.sh
ANDROID_SERIAL=usb:1-1 python3 tools/vehicle/fdl_run.py \
  build/vehicle/FSBL-gpl-full.bin --tty /dev/ttyUSB1 --reset h \
  --done K1DDRT-DONE --log logsRefs/028-fallback-blob-16gib/serial.log
```

## Result

`cs_num 2`, 16384 MB, `MR8 0x58`. PLL1 **`0x2a203b00` / `0x50dd6432`**, final
**fp2**. Independent verify **OK** both ranks at fp0/fp1/fp2 (CS1 at
`0x288000000`). `k1-ddr: rc 0` in **3.28 s**. No `fallback` / `running at`
lines. DRAM 0 errors after boot and PI retrain.

## Conclusion

- **Confirmed — the fallback wrapper is a no-op when training passes.**
  EEPROM 2400 on this Micron 16 GiB still trains in one attempt.
- The retry ladder (2666→2400→1066) was not exercised on silicon; that needs
  an injected eye fail or a rate that actually fails.
