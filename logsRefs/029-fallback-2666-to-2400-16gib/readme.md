<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 029 — Rate fallback 2666→2400 on 16 GiB Micron

- **Date:** 2026-11-20
- **Goal:** exercise `k1_ddr_boot_fallback()` on silicon: inject a final-eye
  `EIO` on the first attempt at 2666 and confirm the retry at 2400 restores
  the BootROM PLL1 analog and still boots.
- **Firmware:** `FSBL-gpl-full-exp-force-eye-fail-2666.bin`
  (`K1_EXP_FORCE_EYE_FAIL` + `RATE=2666`). Hashes in `ddr_fw.sha256` /
  `fsbl.sha256`. Production image does not include this flag.
- **Configuration:** FDL `usb:1-1`, UART `/dev/ttyUSB1`, `cs_num 2` from
  EEPROM, `MR8 0x58`.

## Procedure

```
EXP=K1_EXP_FORCE_EYE_FAIL RATE=2666 MODE=full tools/vehicle/build-vehicle.sh
ANDROID_SERIAL=usb:1-1 python3 tools/vehicle/fdl_run.py \
  build/vehicle/FSBL-gpl-full-exp-force-eye-fail-2666.bin \
  --tty /dev/ttyUSB1 --reset h --done K1DDRT-DONE \
  --log logsRefs/029-fallback-2666-to-2400-16gib/serial.log
```

## Result

1. First attempt: `2666 MT/s`, PLL1 **`0x203c5555` / `0x50dd6538`**, independent
   verify OK at fp0/fp1. Then `EXP FORCE_EYE_FAIL at 2666 MT/s fp2`.
2. `fallback 2666 -> 2400 MT/s (training rc -5)`. MC reset. Second `pmu before`
   still held the 2666 pair (`0x203c5555` / `0x50dd6538`).
3. Second attempt: PLL1 **`0x2a203b00` / `0x50dd6432`**, 2400, verify OK both
   ranks. `running at 2400 MT/s (asked 2666)`. `k1-ddr: rc 0` in **3.26 s**
   (the successful attempt). DRAM 0 errors after boot and PI retrain.

## Conclusion

- **Confirmed — 2666→2400 fallback works on this Micron 16 GiB**, including
  restoring the BootROM PLL1 analog instead of RMW-ing the 2666 leftover.
- `ddr_init` still returns 0 after the retry. The injected fail is
  experiment-only; a real eye FAIL at 2666 would take the same path.
