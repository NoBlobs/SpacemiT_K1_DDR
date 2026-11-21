<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# 043 — Hardware claims verification sweep at 2666 MT/s (16 GiB Micron)

- **Date:** 2026-11-21
- **Goal:** in one FDL pass, verify hardware claims previously only documented
  via `docsClean` and answer the open question on DFC banked-register replay:
  1. First `MRR` after HW-DFC to fp2 returning `0x00` vs subsequent `MRR`, plus
     `CTL_TXVREF` / `PI_RD_CFG` behaviour across DFC;
  2. `MR13` read returning `0x00` on both ranks;
  3. Self-refresh enter/exit `MC STATUS` transitions (`0x33 -> 0x77 -> 0x33`);
  4. Address-map non-aliasing across the 2–4 GiB hole and CS0/CS1 boundary
     (`0x280000000`);
  5. DRAM DQ ODT codes `1..6` (`MR11` 240..40 Ω) 64 KiB pattern verify and
     byte-0 TX DQ0 window width at live 2666 MT/s.
- **Hypothesis / claim tested:**
  - `docs/hardware/mode-registers.rst`, `docs/firmware/boot-sequence.rst`:
    `MR13` reads `0x00`; first `MRR` after HW-DFC to fp2 returns `0x00`.
  - `docs/firmware/notes.rst` ("Does the DFC engine replay the snapshot's banked values?"):
    test whether DFC overwrites live `CTL_TXVREF` / `PI_RD_CFG` on fp2.
  - `docs/hardware/self-refresh.rst`, `docs/hardware/addressing.rst`,
    `docs/hardware/test-platform.rst`.
- **Firmware:** temporary `K1_EXP_VERIFY_CLAIMS` build (24488 bytes, `.data/.bss` 0;
  reverted after capture). SHA-256 in `ddr_fw.sha256`.
- **FSBL:** mainline U-Boot `934995f642a` (`FSBL-gpl-full-exp-verify-claims-2666.bin`,
  `RATE=2666 MODE=full RESET=`), SHA-256 in `fsbl.sha256`, `uboot.rev`.
- **Configuration:** 16 GiB Micron BPI-F3 (`MR8 0x58`, x8, 16384 MB), FDL
  `usb:1-1` (`361c:1001`), UART `/dev/ttyUSB1`, `cs_num 2`, `RATE=2666`.

## Procedure

```sh
UBOOT=/home/thalles/0-git/NoBlobs/u-boot \
VENDOR_UBOOT=/home/thalles/0-git/NoBlobs/u-boot_SpacemiT_K1 \
WORK=/home/thalles/k1-eye-build \
EXP=K1_EXP_VERIFY_CLAIMS RATE=2666 MODE=full RESET= tools/vehicle/build-vehicle.sh

ANDROID_SERIAL=usb:1-1 python3 tools/vehicle/fdl_run.py \
  build/vehicle/FSBL-gpl-full-exp-verify-claims-2666.bin \
  --tty /dev/ttyUSB1 --reset h --done K1DDRT-DONE --timeout 60 \
  --log logsRefs/043-docsclean-claims-sweep/serial.log
```

## Result

`k1-ddr: rc 0` in **3.34 s**, independent verify OK on all fps, DRAM probes
0 errors before and after PI retrain (`K1DDRT-DONE`).

1. **DFC `MR14` first-read & banked registers:**
   ```text
   k1-ddr: claim dfc fp1: txvref 0x9d174314->0x9d194314 pi_rd_cfg 0x00005070->0x00005070 mr14_1st 0:0x19 mr14_2nd 0:0x19
   k1-ddr: claim dfc fp2: txvref 0x9d154314->0x9d194314 pi_rd_cfg 0x00005070->0x00005070 mr14_1st 0:0x00 mr14_2nd 0:0x19
   k1-ddr: claim dfc fp2: txvref 0x9d174314->0x9d174314 pi_rd_cfg 0x00005070->0x00005070 mr14_1st 0:0x17 mr14_2nd 0:0x17
   ```
   - After DFC to **fp2** (from fp1), the **first** `MRR` returned `0x00`, and
     the second `MRR` returned `0x19`.
   - On the final DFC (`fp2` -> `fp2`), `CTL_TXVREF` remained `0x9d174314`
     (trained value, not the `0x9d194314` snapshot value) and `PI_RD_CFG`
     remained `0x00005070` (not `0x00000450`), with `MR14` reading `0x17`.

2. **`MR13` read:**
   ```text
   k1-ddr: claim mr13: cs0 0:0x00 cs1 0:0x00
   ```

3. **Self-refresh `STATUS`:**
   ```text
   k1-ddr: claim sr: before 0x33 enter 0:0x77 exit 0:0x33 after 0x33
   ```

4. **Address-map non-aliasing (`0x10000`, `0x7fff0000`, `0x100000000`, `0x27fff0000`, `0x280000000`):**
   ```text
   k1-ddr: claim map: cs1_start 0x280000000 alias_errors 0
   ```

5. **DRAM DQ ODT sweep at 2666 MT/s (`ddr+0x310/0x314[22:20]` + `MR11` write):**
   ```text
   k1-ddr: claim odt code 1: ds0 0x00140000 mr11 0x01 errors 0 tx_dq0_w 13
   k1-ddr: claim odt code 2: ds0 0x00240000 mr11 0x02 errors 0 tx_dq0_w 12
   k1-ddr: claim odt code 3: ds0 0x00340000 mr11 0x03 errors 0 tx_dq0_w 11
   k1-ddr: claim odt code 4: ds0 0x00440000 mr11 0x04 errors 0 tx_dq0_w 10
   k1-ddr: claim odt code 5: ds0 0x00540000 mr11 0x05 errors 0 tx_dq0_w 10
   k1-ddr: claim odt code 6: ds0 0x00640000 mr11 0x06 errors 0 tx_dq0_w 8
   k1-ddr: claim odt restored: mr11 0x03 errors 0
   ```

## Conclusion

- **Confirmed:**
  - First `MRR` after the HW-DFC to fp2 returns `0x00`; the second returns the
    actual register value (`0x19`).
  - Final same-fp DFC (`fp2` -> `fp2`) preserves trained `CTL_TXVREF`
    (`0x9d174314`) and `PI_RD_CFG` (`0x00005070`) rather than overwriting them
    with the pre-training snapshot values (`0x9d194314` / `0x00000450`).
  - `MR13` reads back `0x00` on both CS0 and CS1.
  - Self-refresh enter/exit transitions `STATUS` `0x33 -> 0x77 -> 0x33`.
  - CPU address map across the 2–4 GiB hole and CS0/CS1 boundary (`0x280000000`)
    has 0 aliasing errors.
  - Changing `ddr+0x310/0x314[22:20]` + `MR11` write updates die `MR11` (`0x01`–`0x06`);
    on 16 GiB Micron at 2666 MT/s, 64 KiB pattern passes across codes `1..6` while
    byte-0 TX DQ0 window narrows monotonically from 13 (code 1 / 240 Ω) to 8 (code 6 / 40 Ω).
    (PI write-training failure at 40 Ω and 8 GiB Samsung 48 Ω behaviour remain
    to be logged separately on 8 GiB / PI path.)

## Documentation updated

- `logsRefs/README.md` — 043 done
- `docs/hardware/*.rst`, `docs/firmware/*.rst`, `docs/uboot-spl/*.rst` — migrated
  from `docsClean` citations to `logsRefs/` and `src/`

