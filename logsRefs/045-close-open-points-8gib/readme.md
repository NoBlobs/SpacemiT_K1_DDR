<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 045 — Close open points on 8 GiB Samsung at 2666 MT/s

- **Date:** 2026-11-21
- **Goal:** Verify on silicon in a single FDL run on the **8 GiB Samsung**
  reference board at **2666 MT/s**:
  - Probe A: `K1_EXP_PLL_NO_LOCK` timeout (`1 ms` wait with PLL1/PLL2 disabled);
  - Probe B: `K1_EXP_GATE_TIMEOUT` timeout (`1 s` wait on `PI_STATUS` without
    issuing `RGATE`, clean SR exit + MC reset);
  - Probe C: software write to DQS read-gate register (`byte+0x70`);
  - Probe D: `k1_ddr_dfc()` refusal while ranks are in self-refresh;
  - Probe E: single-rank (`cs_num = 1`) full bring-up + DFC table `MISC`
    (`ddr+0x28`) entries with `0x13` vs `0x11`;
  - Probe F: `K1_EXP_DFC_TIMEOUT` with a zeroed DFC table after `mc_reset`.
- **Firmware:** temporary `K1_EXP_CLOSE_OPEN` build (25040 bytes, `.data/.bss` 0;
  reverted after capture). SHA-256 in `ddr_fw.sha256`.
- **FSBL:** mainline U-Boot `934995f642a`
  (`FSBL-gpl-full-exp-close-open-2666.bin`), SHA-256 in `fsbl.sha256`,
  `uboot.rev`.
- **Configuration:** 8 GiB Samsung BPI-F3 (`MR5 0x01 MR8 0x52`, x8),
  FDL `usb:1-1`, UART `/dev/ttyUSB0`, `RATE=2666`.

## Procedure

```sh
UBOOT=/home/thalles/0-git/NoBlobs/u-boot \
VENDOR_UBOOT=/home/thalles/0-git/NoBlobs/u-boot_SpacemiT_K1 \
WORK=/home/thalles/k1-eye-build \
EXP=K1_EXP_CLOSE_OPEN RATE=2666 MODE=full RESET= tools/vehicle/build-vehicle.sh

ANDROID_SERIAL=usb:1-1 python3 tools/vehicle/fdl_run.py \
  build/vehicle/FSBL-gpl-full-exp-close-open-2666.bin \
  --tty /dev/ttyUSB0 --reset h --done K1DDRT-DONE --timeout 90 \
  --log logsRefs/045-close-open-points-8gib/serial.log
```

## Result

1. **Probe A (PLL no-lock timeout):**
   ```text
   k1-exp: A pll-no-lock rc -110 clksel 0x00003040
   ```
   Timed out cleanly (`-ETIMEDOUT`) in 1 ms with `CLKSEL` lock bits clear, then
   normal `k1_ddr_pll_init()` locked and brought up `fp0`.

2. **Probe B (Read-gate timeout):**
   ```text
   k1-exp: B gate-timeout rc -110 stage read-gate cs 1 pi_status 0x80008001
   ```
   `PI_STATUS` remained `0x80008001` (bit 1 = 0) for 1 s and timed out cleanly;
   SR exit and `k1_ddr_mc_reset()` restored clean state for the full 2-rank boot.

3. **Probe C (Software write to DQS read-gate `byte+0x70` at fp2):**
   ```text
   k1-exp: C gate-sw orig 0x00012524 wrote 0x00012626 rb 0x00012526 err 0 rest 0x00012524 err 0
   ```
   Writing `0x00012626` updated only the low byte `[7:0]` (`0x24 -> 0x26`); the
   trained high byte `[15:8]` (`0x25`) remained unchanged (`0x00012526`),
   confirming that the hardware read-gate high byte is read-only / ignored on
   software writes.

4. **Probe D (`k1_ddr_dfc()` refusal in self-refresh):**
   ```text
   k1-ddr: DFC to fp1 refused: status 0x77, ranks in self-refresh
   k1-exp: D dfc-in-sr rc -5 status 0x77
   ```

5. **Probe E (Single-rank `cs_num = 1` bring-up + `MISC` `0x13` vs `0x11`):**
   ```text
   k1-exp: E1 cs1-boot rc 0 mb 4096 err_lo 0 err_hi 0
   k1-ddr: DFC fp1 in 25 us: ctl_freq 0x50800400 pi_cfg 0x4 status 0x33 clksel 0x00033b04
   k1-ddr: DFC fp2 in 25 us: ctl_freq 0xa0800400 pi_cfg 0x8 status 0x33 clksel 0x00033b40
   k1-exp: E2 misc-0x11 dfc1 0 dfc2 0 mr14_rc 0 err_lo 0 err_hi 0
   ```
   Single-rank (`cs_num = 1`, 4096 MB) full bring-up at 2666 MT/s passed
   independent eye training, all DFCs (`fp1`, `fp2`, `fp2` in 26–27 µs),
   `MR14 check rc 0`, and 64 KiB CS0 DRAM pattern checks at `0x00100000` and
   `0x7fff0000` with `MISC` entries keeping `0x13`. Rewriting the three `MISC`
   (`ddr+0x28`) table entries to `0x11` also succeeded across `fp2 -> fp1 -> fp2`
   (25 µs each, `mr14_rc 0`, 0 DRAM errors).

6. **Probe F (`K1_EXP_DFC_TIMEOUT` after `mc_reset` without `pll_init`):**
   After `k1_ddr_mc_reset()` (with PMU still at `fp2` and DFC table zeroed),
   `k1_ddr_device_init()` completed at `fp0` (`status 0x33`), and the subsequent
   `k1_ddr_dfc(&hw, 1)` hung without printing the 10 ms timeout message.

## Conclusion

- **Confirmed on 8 GiB Samsung at 2666 MT/s:**
  - `PLL_NO_LOCK` and `GATE_TIMEOUT` error detection and recovery paths work on
    silicon.
  - `byte+0x70` high byte (`[15:8]`) ignores software writes (`0x00012524` ->
    wrote `0x00012626` -> read back `0x00012526`).
  - `k1_ddr_dfc()` refuses to kick while ranks are in self-refresh (`STATUS 0x77`,
    `rc -5`).
  - Single-rank (`cs_num = 1`, 4096 MB) full bring-up at 2666 MT/s succeeds on
    the 8 GiB package, and both `0x13` and `0x11` in the DFC table `MISC`
    (`0x28`) entries work across DFCs.
  - Probe F hung when kicking DFC with a zeroed table and mismatched PMU state.

