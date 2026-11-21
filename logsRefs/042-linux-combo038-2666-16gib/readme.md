<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 042 — Linux 6.6.63 with 038 combo at 2666, 16 GiB

- **Date:** 2026-11-21
- **Goal:** boot Bianbu 2.3.5 (`vmlinuz-6.6.63`) with live fp2 **16/3/4/16**
  through GPL U-Boot (not vendor EFI).
- **Firmware:** `K1_EXP_FP2_COMBO038`, `MODE=uboot RATE=2666`. `+0x3fc`
  forced `0x0004005e` (table path still left `0x000c005e`).

## Result

`ddr_init rc 0`, 2666, 16 GiB, DRAM pattern **0 errors**. Live
`3a0=03 3ac=10 3b0=10 3fc=04`. U-Boot `mtest` **0 errors**.

`booti` of eMMC p8 Image + initrd + `k1-x_deb1.dtb`. Kernel started
(`efi: UEFI not found`). `k1x_emac` probe −517. Console stopped after
initrd `Loading, please wait...` (~40 s, `ldo5: disabling`). No
`login:`, no Oops in the captured log, UART then silent, no ADB.

## Conclusion

SPL/U-Boot combo still pattern-clean. Linux with this combo still does
not reach a usable shell (same class of failure as 039, different
kernel). Production table **not** changed.
