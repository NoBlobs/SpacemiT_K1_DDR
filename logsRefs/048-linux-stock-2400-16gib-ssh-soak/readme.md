<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# 048 — Linux 6.6.63 stock 2400 MT/s SSH soak, 16 GiB (`k1-x_MUSE-Pi-Pro.dtb`)

- **Date:** 2026-11-21
- **Goal:** test whether the `4×512 MiB` soak freeze seen at **2666 MT/s** in
  [040](../040-linux-stock-2666-16gib/readme.md),
  [041](../041-linux-stock-2666-16gib-soak/readme.md), and
  [047](../047-linux-stock-2666-16gib-ssh-soak/readme.md) also occurs at
  **2400 MT/s** on the **16 GiB Micron** board running **Bianbu 2.3.5
  (`vmlinuz-6.6.63`)** over **Ethernet SSH (`192.168.0.116`)**.
- **Firmware:** production `k1_ddr_fw.bin` (`22872 bytes`, `.data/.bss` 0) in
  `FSBL-gpl-uboot-2400.bin` + `u-boot-2400.itb` (`MODE=uboot RATE=2400`).
  Hashes in `ddr_fw.sha256`, `fsbl.sha256`, `uboot.rev`.
- **Configuration:** 16 GiB Micron (`MR5 0xff MR8 0x58`, 16384 MB), FDL
  `usb:1-1`, UART `/dev/ttyUSB1`, Ethernet `192.168.0.116`.
  Kernel `vmlinuz-6.6.63` + `spacemit/6.6.63/k1-x_MUSE-Pi-Pro.dtb` +
  `initrd.img-6.6.63` from `mmc 0:8`.

## Procedure

1. Load `FSBL-gpl-uboot-2400.bin` via FDL (`pll1 0x2a203b00 0x50dd6432`,
   2400 MT/s) and `u-boot-2400.itb` via YMODEM; confirm live programmed words
   (`+0x3a0=0x07140a0a`, `+0x3ac=0x36541838`, `+0x3b0=0x1c180a18`,
   `+0x3fc=0x000c005e`) and `mtest 0x10000000 0x12000000 1 1` (`0 errors`).
2. Boot `vmlinuz-6.6.63` with `spacemit/6.6.63/k1-x_MUSE-Pi-Pro.dtb` and
   `initrd.img-6.6.63` via `booti`.
3. Over Ethernet SSH (`thalles@192.168.0.116`), run `membench`:
   - `membench -j 1 -m 256`
   - `membench -j 4 -m 128`
   - `membench -j 1 -m 512 -s 30`
   - `membench -j 2 -m 512 -s 30`
   - `membench -j 4 -m 512 -s 30`

## Result

Linux 6.6.63 booted cleanly to `k1 login:` with all 16 GiB mapped (`free -m`:
`15900 MiB` total).

| probe | write | read | copy | chase |
|---|---|---|---|---|
| 1 proc 256 MiB (`membench-1.txt`) | **6.374 GB/s** | 1.629 GB/s | 3.040 GB/s | **212.96 ns** |
| 4 proc 64 MiB each (`membench-j4.txt`) | 1.845–1.971 GB/s | 1.354–1.376 GB/s | 0.847–0.870 GB/s | 215.48–221.62 ns |

| soak | loops | errors |
|---|---|---|
| 1×512 MiB, 30 s (`membench-soak-j1.txt`) | 108 | **0** |
| 2×512 MiB, 30 s (`membench-soak-j2.txt`) | 85 / 85 | **0** |
| 4×512 MiB, 30 s (`membench-soak-j4-30s.txt`) | — | SSH timed out (`No route to host`); UART 0 bytes. |

## Root-Cause Inspection (Mainline SPL vs Vendor SPL)

Inspecting `serial.log` and `linux-boot.log` against vendor U-Boot
(`u-boot_SpacemiT_K1`) revealed why `4×512 MiB` freezes at **both** 2400 MT/s
and 2666 MT/s when booted via mainline U-Boot SPL:

1. **`vdd_core` (`DCDC_REG1` / `buck1` on SPM8821) left at 0.90 V instead of
   1.05 V:** Mainline U-Boot's `set_vdd_core()` (`board/spacemit/k1/spl.c`)
   only calls `regulator_set_enable(dev, true)` without calling
   `regulator_set_value(dev, 1050000)`, leaving `vdd_core` at the PMIC reset
   default of **900,000 uV (0.90 V)** (`vdd_core, value:900000`). Vendor
   U-Boot SPL (`k1-x_spm8821.dtsi` + `power_spm8xx.c`) programs `DCDC_REG1` to
   **1,050,000 uV (1.05 V)** (`regulator-init-microvolt = <1050000>`, a custom
   property ignored by the Linux kernel).
2. **Missing `/cpus/svt-dro` FDT fixup:** Vendor U-Boot's
   `ft_board_cpu_fixup()` injects `svt-dro = <127>` (from eFuse bank 7) into
   `/cpus`; without it, Linux logs
   `Spacemit Platform with no 'svt-dro' in DTS, using defualt frequency Table0`.

## Conclusion

- At **2400 MT/s**, `1×512 MiB` (`108 loops`) and `2×512 MiB` (`85/85 loops`)
  pass with **0 errors** (`212.96 ns` chase, vs `198.95 ns` at 2666 MT/s), and
  `4×512 MiB` freezes in the exact same way as at 2666 MT/s because the board
  is running with `vdd_core = 0.90 V` (instead of 1.05 V) under mainline SPL.

