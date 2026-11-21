<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 046 — PI training pass ODT sweep at 2666 MT/s (16 GiB Micron)

- **Date:** 2026-11-21
- **Goal:** close the `[open]` item in `docs/hardware/test-platform.rst` by
  running full PI training passes (`k1_ddrt_train_pass`) across DRAM DQ ODT
  codes `1..6` (`MR11` 240..40 Ω) at **2666 MT/s** on the **16 GiB Micron**
  reference board.
- **Firmware:** temporary `K1_EXP_ODT_PI_16G` build (23576 bytes, `.data/.bss` 0;
  reverted after capture). SHA-256 in `ddr_fw.sha256`.
- **FSBL:** mainline U-Boot `934995f642a`
  (`FSBL-gpl-full-exp-odt-pi-16g-2666.bin`), SHA-256 in `fsbl.sha256`,
  `uboot.rev`.
- **Configuration:** 16 GiB Micron BPI-F3 (`MR5 0xff MR8 0x58`, x8, 16384 MB),
  FDL `usb:1-1`, UART `/dev/ttyUSB1`, `cs_num 2`, `RATE=2666`.

## Procedure

```sh
UBOOT=/home/thalles/0-git/NoBlobs/u-boot \
VENDOR_UBOOT=/home/thalles/0-git/NoBlobs/u-boot_SpacemiT_K1 \
WORK=/home/thalles/k1-eye-build \
EXP=K1_EXP_ODT_PI_16G RATE=2666 MODE=full RESET= tools/vehicle/build-vehicle.sh

ANDROID_SERIAL=usb:1-1 python3 tools/vehicle/fdl_run.py \
  build/vehicle/FSBL-gpl-full-exp-odt-pi-16g-2666.bin \
  --tty /dev/ttyUSB1 --reset h --done K1DDRT-DONE --timeout 90 \
  --log logsRefs/046-odt-pi-sweep-16gib/serial.log
```

## Result

`k1-ddr: rc 0` in **3.10 s**, all 6 DRAM probes `kept-errors 0 fresh-errors 0`
before and after `retrain` (`K1DDRT-DONE`).

```text
k1-ddr: claim odt pi code 1: ds0 0x00140000 mr11 0x01 rc 0 stage none phy_status 0x0 rx_idx 4 (min 9) tx_mr14 33 (min 7) pat_err 0
k1-ddr: claim odt pi code 2: ds0 0x00240000 mr11 0x02 rc 0 stage none phy_status 0x0 rx_idx 4 (min 9) tx_mr14 30 (min 8) pat_err 0
k1-ddr: claim odt pi code 3: ds0 0x00340000 mr11 0x03 rc 0 stage none phy_status 0x0 rx_idx 4 (min 9) tx_mr14 23 (min 8) pat_err 0
k1-ddr: claim odt pi code 4: ds0 0x00440000 mr11 0x04 rc 0 stage none phy_status 0x0 rx_idx 4 (min 9) tx_mr14 21 (min 8) pat_err 0
k1-ddr: claim odt pi code 5: ds0 0x00540000 mr11 0x05 rc 0 stage none phy_status 0x0 rx_idx 4 (min 9) tx_mr14 21 (min 8) pat_err 0
k1-ddr: claim odt pi code 6: ds0 0x00640000 mr11 0x06 rc -5 stage phy-status phy_status 0x8 rx_idx 4 (min 9) tx_mr14 21 (min 8) pat_err 0
```

## Conclusion

- **Confirmed on 16 GiB Micron at 2666 MT/s:**
  - **48–240 Ω (codes 1..5)** pass PI training (`rc 0`, `phy_status 0x0`,
    `pat_err 0`).
  - **40 Ω (code 6)** fails PI write training (`rc -5`, `stage phy-status`,
    `phy_status 0x8`, bit 3), matching the 8 GiB Samsung PI failure in
    [044](../044-docsclean-claims-sweep-8gib/readme.md) even though 64 KiB
    pattern checks at fixed independent-eye taps passed on 16 GiB in
    [043](../043-docsclean-claims-sweep/readme.md).

