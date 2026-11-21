<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# 039 — Linux with 038 combo at 2666, 16 GiB

- **Date:** 2026-11-20
- **Goal:** boot Bianbu with live fp2 **16/3/4/16** and measure user-space
  latency, bandwidth, and errors (same class of probe as
  docsClean Linux throughput).
- **Hypothesis:** the SPL combo that cut chase to 262 ns is safe under
  Linux.
- **Firmware:** experiment blob `K1_EXP_FP2_COMBO038` (fp2 table words
  only; production `k1_mc_timing` unchanged). Vehicle
  `MODE=uboot RATE=2666 RESET=`. Hashes in `ddr_fw.sha256` /
  `fsbl.sha256`.
- **Configuration:** 16 GiB Micron, FDL `usb:1-1`, UART `/dev/ttyUSB1`.
  Kernel `vmlinuz-6.6.36` + `k1-x_deb1.dtb` + initrd from eMMC bootfs.

## Procedure

FDL `FSBL-gpl-uboot-exp-fp2-combo038-2666.bin`, ymodem
`u-boot-exp-fp2-combo038-2666.itb`. U-Boot `md.l` of the four knobs,
`mtest 0x10000000 0x12000000 1 1`, then `bootm` of eMMC FIT +
`k1-x_deb1.dtb`. `+0x3fc` was still `0x000c005e` from the table path;
forced `mw.l 0xc00003fc 0x0004005e` before `bootm`.

## Result

Live words before boot: `+0x3a0=0x0714030a`, `+0x3ac=0x36541038`,
`+0x3b0=0x1c180a10`, `+0x3fc=0x0004005e`. U-Boot mtest **0 errors**.

Linux 6.6.36 started (16 GiB, Bianbu 2.0.2). At ~12.8 s:
`sdhci` swiotlb warning, then **Oops #1** (`paging request` in
`folio_lruvec_lock_irqsave` / `release_pages`), **Oops #2**
(`rmqueue_bulk`). UART and USB gadget died. No login, no ADB.
`membench` never ran.

## Conclusion

- **Refuted for Linux.** The 262 ns SPL combo is not a bootable
  production point on this SKU: kernel paging faults under systemd.
  SPL 64 KiB pattern + U-Boot 32 MiB mtest were not enough.
- User-space latency/bandwidth **not measured**. Production table
  **not** changed.

## Documentation updated

- `logsRefs/README.md`
- `docs/firmware/timing-sweep.rst`
