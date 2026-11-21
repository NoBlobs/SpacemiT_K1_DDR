<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 033 — fp2 16 GiB optima on 8 GiB Samsung (crash)

- **Date:** 2026-11-20
- **Goal:** see whether the 031/032 isolated optima are accepted on the 8 GiB
  Samsung SKU (same programmed `k1_mc_timing`).
- **Hypothesis:** live `+0x3ac[15:8]=16` (then the other three knobs, then
  all four) still pass pattern + chase, as on 16 GiB.
- **Firmware:** production independent-eye blob, 22840 bytes `.data/.bss` 0.
  SHA-256 in `ddr_fw.sha256`. Vehicle `TIMING=1 LAT=1 MODE=full` (isolated
  knobs then combo). `fsbl.sha256`.
- **Configuration:** 8 GiB Samsung BPI-F3, FDL `usb:1-1` (`361c:1001` DFU),
  UART `/dev/ttyUSB0`, no `RATE=`/`CS=`. `MR8 0x52`, 8192 MB, 2400 MT/s fp2.

## Procedure

```
unset CS RATE EXP
TIMING=1 LAT=1 MODE=full tools/vehicle/build-vehicle.sh
ANDROID_SERIAL=usb:1-1 python3 tools/vehicle/fdl_run.py \
  build/vehicle/FSBL-gpl-full-lat-timing.bin \
  --tty /dev/ttyUSB0 --reset h --done K1DDRT-DONE --timeout 180 \
  --log logsRefs/033-fp2-timing-combo-8gib/serial.log
```

## Result

`ddr_init rc 0` in 3.41 s, independent verify OK, DRAM probes 0 errors,
8192 MiB. Live words same as 16 GiB: `+0x3ac 0x36541838` (byte 1 = 24),
`+0x3b0 0x1c180a18`, `+0x3a0 0x07140a0a`, `+0x3fc 0x000c005e`. Baseline
**290.89 ns**, 0 pattern errors.

First trial: `+0x3ac[15:8]` 0x18→0x10 (`0x36541038`). UART then:

```
Unhandled exception: Load access fault
EPC: 00000000c0802328 RA: 00000000c08023de TVAL: 000000ffffffffff
```

No `timing OK` / `FAIL` / `K1DDRT-DONE`. Other knobs and `all4` not
reached. Board dropped to BootROM USB download after the crash dump.

On 16 GiB the same RMW is pattern-safe and −7.62 ns (`logsRefs/031`).

## Conclusion

- **Refuted.** The 16 GiB latency optimum on `+0x3ac[15:8]` (24→16) **crashes
  the 8 GiB Samsung**. Production `k1_mc_timing` must keep the programmed
  24; 032’s combined table is SKU-specific and cannot ship as the one
  shared bank.
- 8 GiB isolated floors for the other knobs were not measured (first write
  hung the CPU).

## Documentation updated

- `docs/firmware/timing-sweep.rst` — 8 GiB crash
- `docs/firmware/notes.rst`
- `logsRefs/README.md` — 033 done
