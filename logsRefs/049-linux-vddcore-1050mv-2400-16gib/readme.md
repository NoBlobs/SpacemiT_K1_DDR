<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 049 — Linux 6.6.63 stock 2400 MT/s SSH soak with SPL `vdd_core = 1.05 V`, 16 GiB

- **Date:** 2026-11-21
- **Goal:** test whether programming `vdd_core` (`buck1` / `DCDC_REG1` on
  SPM8821) to **1,050,000 uV (1.05 V)** in mainline U-Boot SPL before DDR
  training changes the `4×512 MiB` soak behavior at **2400 MT/s** on the
  **16 GiB Micron** board.
- **Firmware:** production `k1_ddr_fw.bin` (`22872 bytes`, `.data/.bss` 0) in
  `FSBL-gpl-uboot-2400.bin` + `u-boot-2400.itb` (`MODE=uboot RATE=2400`), with
  `regulator_set_value(dev, 1050000)` added to `set_vdd_core()` in
  `board/spacemit/k1/spl.c`. Hashes in `ddr_fw.sha256`, `fsbl.sha256`,
  `uboot.rev`.
- **Configuration:** 16 GiB Micron (`MR5 0xff MR8 0x58`, 16384 MB), FDL
  `usb:1-1`, UART `/dev/ttyUSB1`, Ethernet `192.168.0.116`.
  Kernel `vmlinuz-6.6.63` + `spacemit/6.6.63/k1-x_MUSE-Pi-Pro.dtb` +
  `initrd.img-6.6.63` from `mmc 0:8`.

## Result

1. **SPL bring-up (`serial.log`):**
   - `vdd_core, value:1050000` (1.05 V, vs 0.90 V in `047`/`048`).
   - Independent eye training at 1.05 V shifted delay centers by ~1 tap
     (`fp2 cs0 wl 21 23 20 23`, `rx centre 17`, `tx centre 36/38/35/37`, min
     windows `10..11`, `0 errors`).
   - U-Boot `mtest 0x10000000 0x12000000 1 1`: `0 errors`.
   - Note: `fdt set /cpus svt-dro <0x0000007f>` without prior `fdt resize`
     returned `FDT_ERR_NOSPACE`, isolating the SPL `vdd_core = 1.05 V` change.

2. **Linux 6.6.63 regulators (`sysinfo.txt`):**
   - `dcdc1: 1050000 uV enabled` (`clst-supply` for CPU clusters at
     `1600000 kHz` in `k1-x_MUSE-Pi-Pro.dtb`), `dcdc2: 900000 uV enabled`,
     `dcdc3: 1800000 uV enabled`, `dcdc4: 3300000 uV enabled`,
     `dcdc5: 2100000 uV enabled`, `dcdc6: 1100000 uV enabled`.

| probe | write | read | copy | chase |
|---|---|---|---|---|
| 1 proc 256 MiB (`membench-1.txt`) | **6.382 GB/s** | 1.616 GB/s | 2.926 GB/s | **213.49 ns** |
| 4 proc 64 MiB each (`membench-j4.txt`) | 1.840–1.935 GB/s | 1.316–1.359 GB/s | 0.843–0.867 GB/s | 212.48–219.66 ns |

| soak | loops | errors |
|---|---|---|
| 1×512 MiB, 30 s (`membench-soak-j1.txt`) | 107 | **0** |
| 2×512 MiB, 30 s (`membench-soak-j2.txt`) | 85 / 85 | **0** |
| 4×512 MiB, 30 s (`membench-soak-j4-30s.txt`) | — | Froze after ~23 s (`No route to host`). |

## Conclusion

- Programming `vdd_core` (`dcdc1`) to 1.05 V before DDR training shifts the
  trained PHY delay centers slightly as expected, and `1×512 MiB` / `2×512 MiB`
  remain at **0 errors**, while `4×512 MiB` still freezes after ~23 s.
- Next: [050](../050-linux-soak-isolation-2400-16gib/readme.md) separates
  working-set size (`1×2048 MiB`, `2×1024 MiB`) from 4-core concurrency
  (`4×128 MiB`) and applies `fdt resize` + `svt-dro` + CIU QoS registers.

