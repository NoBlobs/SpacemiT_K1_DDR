<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# 035 — fp2 timing knobs at 2666, 8 GiB Samsung (hang)

- **Date:** 2026-11-20
- **Goal:** step-down the four 2400 latency knobs at **2666 MT/s** on 8 GiB.
- **Hypothesis:** stock 2666 chase is already ~277 ns; tightening the same
  bytes still moves ns until a tighter floor than 2400.
- **Firmware:** production blob, 22840 bytes. Vehicle `RATE=2666 TIMING=1
  LAT=1 MODE=full`. Hashes in `ddr_fw.sha256` / `fsbl.sha256`.
- **Configuration:** 8 GiB Samsung, FDL `usb:1-1`, UART `/dev/ttyUSB0`.
  `MR8 0x52`, PLL1 `0x203c5555` / `0x50dd6538`, 8192 MB, fp2.

## Procedure

```
RATE=2666 TIMING=1 LAT=1 MODE=full tools/vehicle/build-vehicle.sh
ANDROID_SERIAL=usb:1-1 python3 tools/vehicle/fdl_run.py \
  build/vehicle/FSBL-gpl-full-2666-lat-timing.bin \
  --tty /dev/ttyUSB0 --reset h --done K1DDRT-DONE --timeout 180 \
  --log logsRefs/035-fp2-timing-optima-2666-8gib/serial.log
```

## Result

`ddr_init rc 0` in 3.36 s, independent fp2 min window **9**, DRAM 0 errors.
Baseline **276.73 ns** (stock timings at 2666). Live `+0x3b0` still
`0x1c180a18` (byte 0 = 24).

`+0x3b0[7:0]` −1..−7 OK; best **17 → 273.82 ns** (−2.91 ns). Try −8
(`0x10` / 16): **Load access fault**. Other knobs not reached. No
`K1DDRT-DONE`. Board returned to BootROM.

On 2400 the same byte went to 16 (034). At 2666 the floor is **17**.

## Conclusion

- **Partial.** 2666 stock chase ≈277 ns. `+0x3b0=16` is unsafe on this SKU
  at 2666. Resume with max-drop 7 on that byte (`logsRefs/036`).
