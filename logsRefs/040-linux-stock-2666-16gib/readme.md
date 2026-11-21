<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 040 — Linux stock 2666, 16 GiB (programmed fp2)

- **Date:** 2026-11-20
- **Goal:** user-space latency, bandwidth, and errors on Bianbu with
  **programmed** fp2 at 2666 (combo 16/3/4/16 Oopsed in 039).
- **Firmware:** production blob `efc82051…`. Vehicle `MODE=uboot RATE=2666
  RESET=`. Hashes in `ddr_fw.sha256` / `fsbl.sha256`.
- **Configuration:** 16 GiB Micron, FDL `usb:1-1`, UART `/dev/ttyUSB1`.
  Kernel `vmlinuz-6.6.36` + `k1-x_deb1.dtb` + initrd from eMMC bootfs.

## Procedure

FDL `FSBL-gpl-uboot-2666.bin`, ymodem `u-boot-2666.itb`. U-Boot `md.l` of
the four knobs, `mtest 0x10000000 0x12000000 1 1`, then `bootm` of eMMC
FIT + `k1-x_deb1.dtb`. ADB `361c:0008` serial `20211102` (not FDL).
`membench` static RISC-V from `tools/vehicle/membench.c`.

## Result

Live words: `+0x3a0=0x07140a0a`, `+0x3ac=0x36541838`, `+0x3b0=0x1c180a18`,
`+0x3fc=0x000c005e` (programmed 10/24/24/12). U-Boot mtest **0 errors**.
SPL DRAM pattern **0 errors**. Linux 6.6.36 reached `login:` (16 GiB,
Bianbu 2.0.2). No Oops before the probe.

| probe | write | read | copy | chase |
|---|---|---|---|---|
| 1 proc 256 MiB | **6.342 GB/s** | 1.612 GB/s | 3.268 GB/s | **200.23 ns** |
| 4 proc 128 MiB each | 2.11–2.61 GB/s | 1.35–1.51 GB/s | 0.84–1.22 GB/s | 202–231 ns |

Soak `membench -j 4 -s 60` (4×512 MiB) never printed a loop count. ADB
went `offline` / empty; UART 0 bytes; gadget still `361c:0008`. Host
`adb` then `device not found`. Error count **unknown**.

## Conclusion

- Programmed 2666 **boots Linux** and yields ~**200 ns** cache-on chase
  (SPL cache-off stock was 277 ns). Combo 038 is still not Linux-safe.
- Production table **not** changed.

## Documentation updated

- `logsRefs/README.md`
- `docs/firmware/timing-sweep.rst`
- `docs/firmware/notes.rst`
