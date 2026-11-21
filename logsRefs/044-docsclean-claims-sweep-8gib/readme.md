<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# 044 — Hardware claims verification sweep at 2666 MT/s (8 GiB Samsung)

- **Date:** 2026-11-21
- **Goal:** repeat the single-pass hardware claims sweep of
  [043](../043-docsclean-claims-sweep/readme.md) on the **8 GiB Samsung**
  reference board at **2666 MT/s**, and add per-ODT **PI training passes**
  (`k1_ddrt_train_pass`) for DRAM DQ ODT codes `1..6` (`MR11` 240..40 Ω) to
  check whether 48 Ω or 40 Ω fails at 2666 MT/s.
- **Hypothesis / claim tested:**
  - `docs/hardware/mode-registers.rst`, `docs/firmware/boot-sequence.rst`:
    `MR13` reads `0x00`; first `MRR` after HW-DFC to fp2 returns `0x00`.
  - `docs/firmware/notes.rst`: same-fp final DFC (`fp2 -> fp2`) preserves
    trained `CTL_TXVREF` / `PI_RD_CFG`.
  - `docs/hardware/self-refresh.rst`, `docs/hardware/addressing.rst`:
    SR `STATUS` `0x33 -> 0x77 -> 0x33`; 8 GiB CS1 starts at `0x180000000`
    (6 GiB) with 0 aliasing errors.
  - `docs/hardware/test-platform.rst`: test DRAM DQ ODT codes `1..6` (240..40 Ω)
    at 2666 MT/s with both pattern/TX-window checks and full PI passes.
- **Firmware:** temporary `K1_EXP_VERIFY_CLAIMS` build (24960 bytes, `.data/.bss` 0;
  reverted after capture). SHA-256 in `ddr_fw.sha256`.
- **FSBL:** mainline U-Boot `934995f642a` (`FSBL-gpl-full-exp-verify-claims-2666.bin`,
  `RATE=2666 MODE=full RESET=`), SHA-256 in `fsbl.sha256`, `uboot.rev`.
- **Configuration:** 8 GiB Samsung BPI-F3 (`MR5 0x01 MR8 0x52`, x8, 8192 MB),
  FDL `usb:1-1` (`361c:1001`), UART `/dev/ttyUSB0`, `cs_num 2`, `RATE=2666`.

## Procedure

```sh
UBOOT=/home/thalles/0-git/NoBlobs/u-boot \
VENDOR_UBOOT=/home/thalles/0-git/NoBlobs/u-boot_SpacemiT_K1 \
WORK=/home/thalles/k1-eye-build \
EXP=K1_EXP_VERIFY_CLAIMS RATE=2666 MODE=full RESET= tools/vehicle/build-vehicle.sh

ANDROID_SERIAL=usb:1-1 python3 tools/vehicle/fdl_run.py \
  build/vehicle/FSBL-gpl-full-exp-verify-claims-2666.bin \
  --tty /dev/ttyUSB0 --reset h --done K1DDRT-DONE --timeout 90 \
  --log logsRefs/044-docsclean-claims-sweep-8gib/serial.log
```

## Result

`k1-ddr: rc 0` in **3.38 s**, independent verify OK on all fps, all 6 DRAM probes
`kept-errors 0 fresh-errors 0` (`K1DDRT-DONE`).

1. **DFC `MR14` first-read & banked registers:**
   ```text
   k1-ddr: claim dfc fp1: txvref 0x9d1b4314->0x9d194314 pi_rd_cfg 0x00005070->0x00005070 mr14_1st 0:0x19 mr14_2nd 0:0x19
   k1-ddr: claim dfc fp2: txvref 0x9d1e4314->0x9d194314 pi_rd_cfg 0x00005070->0x00005070 mr14_1st 0:0x00 mr14_2nd 0:0x19
   k1-ddr: claim dfc fp2: txvref 0x9d174314->0x9d174314 pi_rd_cfg 0x00005070->0x00005070 mr14_1st 0:0x17 mr14_2nd 0:0x17
   ```
   - Matches [043](../043-docsclean-claims-sweep/readme.md): first `MRR` after
     DFC to `fp2` returns `0x00`, second returns `0x19`; final `fp2 -> fp2` DFC
     preserves trained `CTL_TXVREF` (`0x9d174314`) and `PI_RD_CFG` (`0x00005070`).

2. **`MR13` read:**
   ```text
   k1-ddr: claim mr13: cs0 0:0x00 cs1 0:0x00
   ```

3. **Self-refresh `STATUS`:**
   ```text
   k1-ddr: claim sr: before 0x33 enter 0:0x77 exit 0:0x33 after 0x33
   ```

4. **Address-map non-aliasing (`0x10000`, `0x7fff0000`, `0x100000000`, `0x17fff0000`, `0x180000000`):**
   ```text
   k1-ddr: claim map: cs1_start 0x180000000 alias_errors 0
   ```

5. **DRAM DQ ODT sweep at 2666 MT/s (`ddr+0x310/0x314[22:20]` + `MR11` write):**
   With independent-eye taps held fixed (64 KiB pattern + byte-0 TX DQ0 width):
   ```text
   k1-ddr: claim odt code 1: ds0 0x00140000 mr11 0x01 errors 0 tx_dq0_w 12
   k1-ddr: claim odt code 2: ds0 0x00240000 mr11 0x02 errors 0 tx_dq0_w 12
   k1-ddr: claim odt code 3: ds0 0x00340000 mr11 0x03 errors 0 tx_dq0_w 10
   k1-ddr: claim odt code 4: ds0 0x00440000 mr11 0x04 errors 0 tx_dq0_w 9
   k1-ddr: claim odt code 5: ds0 0x00540000 mr11 0x05 errors 0 tx_dq0_w 8
   k1-ddr: claim odt code 6: ds0 0x00640000 mr11 0x06 errors 46 tx_dq0_w 7
   ```
   Followed by a PI training pass (`k1_ddrt_train_pass`) at each code:
   ```text
   k1-ddr: claim odt pi code 1: rc 0 stage none phy_status 0x0 rx_idx 6 (min 9) tx_mr14 35 (min 7) pat_err 0
   k1-ddr: claim odt pi code 2: rc 0 stage none phy_status 0x0 rx_idx 5 (min 8) tx_mr14 31 (min 8) pat_err 0
   k1-ddr: claim odt pi code 3: rc 0 stage none phy_status 0x0 rx_idx 7 (min 9) tx_mr14 25 (min 8) pat_err 0
   k1-ddr: claim odt pi code 4: rc 0 stage none phy_status 0x0 rx_idx 4 (min 8) tx_mr14 21 (min 8) pat_err 0
   k1-ddr: claim odt pi code 5: rc 0 stage none phy_status 0x0 rx_idx 7 (min 9) tx_mr14 21 (min 8) pat_err 0
   k1-ddr: claim odt pi code 6: rc -5 stage phy-status phy_status 0x8 rx_idx 7 (min 9) tx_mr14 21 (min 8) pat_err 0
   ```
   Restored to code 3 (80 Ω): independent-eye passed (`verify OK (0 rank-fails)`,
   `claim odt restored: mr11 0x03 errors 0`). Note that `PHY_STATUS` bit 3 (`0x8`)
   latched during the code-6 (40 Ω) failure is not cleared by `k1_ddrt_train_pass()`,
   so the later diagnostic PI passes (before restore and in `retrain round 0`)
   still observed `phy_status 0x8` while DRAM patterns stayed 0 errors.

## Conclusion

- **Confirmed on 8 GiB Samsung at 2666 MT/s:**
  - Post-DFC `fp2` first `MRR` returns `0x00`, second returns `0x19`; same-fp
    final DFC preserves trained `CTL_TXVREF` and `PI_RD_CFG`.
  - `MR13` reads `0x00` on both ranks; SR transitions `0x33 -> 0x77 -> 0x33`.
  - CS1 starts at `0x180000000` (6 GiB) with 0 aliasing errors.
  - **40 Ω (code 6)** fails both the 64 KiB pattern (`46 errors`, TX DQ0 width 7)
    and PI write training (`rc -5`, `phy_status 0x8`, bit 3).
  - **48–240 Ω (codes 1..5)** all pass both the 64 KiB pattern and PI training
    (`rc 0`, `phy_status 0x0`) on this 8 GiB board at 2666 MT/s, with byte-0
    TX DQ0 window narrowing from 12 (240/120 Ω) to 8 (48 Ω).

## Documentation updated

- `logsRefs/README.md` — 044 done
- `docs/hardware/test-platform.rst`, `docs/hardware/mode-registers.rst`,
  `docs/hardware/addressing.rst`, `docs/hardware/dfc-engine.rst`,
  `docs/firmware/boot-sequence.rst`, `docs/firmware/notes.rst`

