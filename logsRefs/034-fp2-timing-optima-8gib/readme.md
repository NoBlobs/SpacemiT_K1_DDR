<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# 034 — fp2 8 GiB Samsung latency optima (step-down)

- **Date:** 2026-11-20
- **Goal:** find this SKU’s isolated optima for the four 16 GiB knobs,
  without jumping `+0x3ac[15:8]` to 16 (033 load-faulted).
- **Hypothesis:** 8 GiB accepts 16 GiB steps except `+0x3ac` 24→16; a
  milder `+0x3ac` plus the other three still cuts the chase.
- **Firmware:** production independent-eye blob, 22840 bytes `.data/.bss` 0.
  SHA-256 in `ddr_fw.sha256`. Vehicle `TIMING=1 LAT=1 MODE=full` (per-cycle
  drop, `+0x3ac` last, max −7). `fsbl.sha256`.
- **Configuration:** 8 GiB Samsung BPI-F3, FDL `usb:1-1` (`361c:1001` DFU),
  UART `/dev/ttyUSB0`, no `RATE=`/`CS=`. `MR8 0x52`, 8192 MB, 2400 MT/s fp2.

## Procedure

```
unset CS RATE EXP
TIMING=1 LAT=1 MODE=full tools/vehicle/build-vehicle.sh
ANDROID_SERIAL=usb:1-1 python3 tools/vehicle/fdl_run.py \
  build/vehicle/FSBL-gpl-full-lat-timing.bin \
  --tty /dev/ttyUSB0 --reset h --done K1DDRT-DONE --timeout 180 \
  --log logsRefs/034-fp2-timing-optima-8gib/serial.log
```

Walk −1..−8 (or −7 on `+0x3ac`), restore after each trial, then apply the
four best values together.

## Result

`ddr_init rc 0` in 3.37 s, DRAM 0 errors. Baseline **291.10 ns**.

| byte | live | accepted | isolated optimum | ns | Δ |
|---|---|---|---|---|---|
| `+0x3b0[7:0]` | 24 | 16..24 (open below) | **16** | 286.70 | −4.40 |
| `+0x3a0[15:8]` | 10 | **3..10** (2 → 1514 errors) | **3** | 287.79 | −3.31 |
| `+0x3fc[23:16]` | 12 | 4..12 (open below) | **4** | 287.78 | −3.32 |
| `+0x3ac[15:8]` | 24 | **17..24** (16 not tried; 033 fault) | **17** | 285.94 | −5.16 |

Combo `0x3b0=16, 0x3a0=3, 0x3fc=4, 0x3ac=17`: pattern **0 errors**,
**278.06 ns** (−13.04 ns). Restored 291.10 ns, `K1DDRT-DONE`.

## Conclusion

- **8 GiB isolated optima:** 16 / 3 / 4 / **17**. Not the 16 GiB set
  (that used `+0x3ac=16`). Combined on this SKU is 291→278 ns.
- Shared `k1_mc_timing` still programmed (24/10/12/24 on those bytes).
  Intersection with 16 GiB would cap `+0x3ac` at **17**; that combo was
  not re-run on 16 GiB.

## Documentation updated

- `docs/firmware/timing-sweep.rst`
- `docs/firmware/notes.rst`
- `logsRefs/README.md` — 034 done
