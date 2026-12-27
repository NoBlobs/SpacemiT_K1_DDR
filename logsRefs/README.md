<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# logsRefs — experiment reference logs

One directory per hardware experiment whose result matters for the
documentation, numbered in order: `000-<name>`, `001-<name>`, …

Each directory contains:

- `readme.md` — filled from [TEMPLATE.md](TEMPLATE.md);
- `serial*.log` — raw UART capture (`/dev/ttyUSB0`, 115200), carriage returns
  stripped;
- `ddr_fw.sha256`, `fsbl.sha256` — hashes of the firmware blob and the signed
  FSBL that were loaded;
- `uboot.rev` — the U-Boot tree, revision and build options used to package and
  sign the image.

Experiments are run on a Banana Pi BPI-F3 over the BootROM's USB download mode
(FDL): `fastboot stage FSBL.bin` / `fastboot continue`, UART captured on the
host. Pages in `docs/` cite these as `logsRefs/NNN-<name>/readme.md`. Negative
results that close a hypothesis are recorded too; runs without a relevant
finding are not versioned.

| # | Experiment | Status | Main finding |
|---|---|---|---|
| 000 | [indep-eye-memory-pattern-sweep](000-indep-eye-memory-pattern-sweep/readme.md) | done | Independent RX/TX eye **training** works on the 8 GiB board: the firmware centres all 32 RX and 32 TX lanes from a memory-pattern sweep alone (no PI harvest), applies the centres and the DRAM verifies with **0 errors** at fp2/2400. Centres match the PI taps (RX 17–19, TX 33–37). Still PI: Vref, write leveling, the DQS gate (which software cannot position); only fp2/CS0 so far. |
| 001 | [indep-eye-16gib-micron-baseline](001-indep-eye-16gib-micron-baseline/readme.md) | done | Same delay-only image on the 16 GiB Micron board: `MR8 0x58`, 16384 MB, fp2/2400, **verify OK (0/3)**. RX centres 17–19 (width 9–11). TX per-lane spread is larger (b1 37–38 vs b2 33–34). ~36 s linear sweep. |
| 002 | [indep-vref-edge-16gib](002-indep-vref-edge-16gib/readme.md) | done | F1+F6.1 on 16 GiB: independent RX Vref A=6/B=4, TX MR14 27, then delay re-centre. **verify OK, MR14 check rc 0, 14.5 s** (vs 36 s linear). |
| 003 | [indep-wl-vref-16gib](003-indep-wl-vref-16gib/readme.md) | done | F2 on 16 GiB: independent WL `20 23 19 22` (widths 10 9 10 10) then Vref+delay. **verify OK, 15.0 s**. PI had CS0 b1 WL 24; independent centred at 23. |
| 004 | [indep-all-fps-16gib](004-indep-all-fps-16gib/readme.md) | done | F4 on 16 GiB CS0: independent WL+Vref+delay at **fp0, fp1 and fp2**, each verify OK. Total 45 s. |
| 005 | [indep-cs1-16gib](005-indep-cs1-16gib/readme.md) | done | F5 on 16 GiB both ranks: CS1 at `0x288000000`, all fps **verify OK**. Total 64 s. |
| 006 | [indep-cs1-16gib-soak](006-indep-cs1-16gib-soak/readme.md) | done | Same FSBL as 005, second FDL: both ranks all fps **verify OK**. Total 63.5 s. |
| 007 | [indep-cs1-16gib-soak3](007-indep-cs1-16gib-soak3/readme.md) | done | Third FDL of 005 FSBL: **verify OK**. Total 63.9 s. |
| 008 | [indep-cs1-16gib-soak4](008-indep-cs1-16gib-soak4/readme.md) | done | Fourth FDL of 005 FSBL: **verify OK**. Total 64.3 s. |
| 009 | [indep-cs1-16gib-soak5](009-indep-cs1-16gib-soak5/readme.md) | done | Fifth FDL of 005 FSBL: **verify OK**. Total 63.2 s. |
| 010 | [indep-cs1-16gib-soak6](010-indep-cs1-16gib-soak6/readme.md) | done | Sixth FDL of 005 FSBL: **verify OK**. Total 65.3 s. |
| 011 | [indep-cs1-16gib-soak7](011-indep-cs1-16gib-soak7/readme.md) | done | Seventh FDL of 005 FSBL: **verify OK**. Total 63.6 s. |
| 012 | [f6-cipa-illegal](012-f6-cipa-illegal/readme.md) | done | F6.2: `dcache.cipa` **illegal instruction** (TVAL `0x02b5000b`) after MHCR.DE. |
| 013 | [indep-f6-two-stage-16gib](013-indep-f6-two-stage-16gib/readme.md) | done | F6.3 two-stage, cache off: both ranks all fps **verify OK** in **3.16 s**. |
| 014 | [indep-2666-16gib](014-indep-2666-16gib/readme.md) | done | Independent eye at **2666 MT/s** (`RATE=2666`, PLL1 `0x203c5555`). **verify OK**, `ddr_init rc 0`, 3.32 s. PI fp2 mins 9/8. |
| 015 | [indep-1333-16gib](015-indep-1333-16gib/readme.md) | done | `RATE=1333` parks at **fp0** with the 2400 PLL (not the 2666 VCO). Independent verify OK, DFC back to fp0, DRAM 0 errors. |
| 016 | [indep-1200-16gib](016-indep-1200-16gib/readme.md) | done | `RATE=1200`, final **fp0**. Independent verify OK, 3.33 s, DRAM 0 errors. |
| 017 | [indep-1066-16gib](017-indep-1066-16gib/readme.md) | done | `RATE=1066`, final **fp1**. Independent verify OK, 3.34 s, DRAM 0 errors. |
| 018 | [indep-cs-num-1-16gib](018-indep-cs-num-1-16gib/readme.md) | done | `CS=1` on the 2-rank 16 GiB package: independent CS0 verify OK, 8192 MB. After a PI retrain, two mid-map probes lose kept content; fresh writes still 0 errors. |
| 019 | [mr14-cs-sel-cs1-16gib](019-mr14-cs-sel-cs1-16gib/readme.md) | done | `k1_set_mr14()` with `cs_sel` (`0x1102000e`): PI TX + independent verify **OK**, `ddr_init rc 0`. Retrain kept-errors at the two mid-map probes **unchanged** vs 018. |
| 020 | [eeprom-cs-num-16gib](020-eeprom-cs-num-16gib/readme.md) | done | No `CS=` override: EEPROM `cs_num 2`, 16384 MB, both ranks **verify OK**, DRAM 0 errors after boot and PI retrain. |
| 021 | [eeprom-cs-num-8gib](021-eeprom-cs-num-8gib/readme.md) | done | Same image on the **8 GiB Samsung** (`ttyUSB0`): `cs_num 2`, `MR8 0x52`, 8192 MB, both ranks **verify OK**, DRAM 0 errors after boot and PI retrain. |
| 022 | [indep-2666-8gib](022-indep-2666-8gib/readme.md) | done | Independent eye at **2666 MT/s** on 8 GiB (`RATE=2666`, PLL1 `0x203c5555`). **verify OK**, `ddr_init rc 0`, 3.34 s. PI fp2 mins 9/8. |
| 023 | [indep-1333-8gib](023-indep-1333-8gib/readme.md) | done | `RATE=1333` on 8 GiB parks at **fp0** with the 2400 PLL. Independent verify OK, DFC back to fp0, DRAM 0 errors. |
| 024 | [indep-1200-8gib](024-indep-1200-8gib/readme.md) | done | `RATE=1200` on 8 GiB, final **fp0**. Independent verify OK, 3.36 s, DRAM 0 errors. |
| 025 | [indep-1066-8gib](025-indep-1066-8gib/readme.md) | done | `RATE=1066` on 8 GiB, final **fp1**. Independent verify OK, 3.39 s, DRAM 0 errors. |
| 026 | [indep-1333-vco-8gib](026-indep-1333-vco-8gib/readme.md) | done | `RATE=1333` with the **2666 VCO** at fp0. PLL1 `0x203c5555`, PI fp2 mins 9/8, verify OK, 3.17 s. |
| 027 | [indep-1333-vco-16gib](027-indep-1333-vco-16gib/readme.md) | done | Same 2666 VCO at fp0 on **16 GiB Micron**. PI fp2 mins 9/8, verify OK, 3.13 s. |
| 028 | [fallback-blob-16gib](028-fallback-blob-16gib/readme.md) | done | First FDL of `k1_ddr_boot_fallback()` on **16 GiB** at EEPROM 2400. **rc 0**, 3.28 s, no fallback line, DRAM 0 errors. Ladder not exercised. |
| 029 | [fallback-2666-to-2400-16gib](029-fallback-2666-to-2400-16gib/readme.md) | done | Injected eye `EIO` at 2666 fp2; **fallback 2666→2400**, PLL1 analog restored to `0x50dd6432`, `ddr_init rc 0`, DRAM 0 errors. |
| 030 | [fp2-timing-sweep-16gib](030-fp2-timing-sweep-16gib/readme.md) | done | Live fp2 byte sweep. Baseline **291.16 ns**. Real knobs: `+0x3ac[15:8]` → 283.48 ns; `+0x3a0[15:8]` −8 **errors**. Hang on `+0x3b4[31:24]` 8→4. `+0x38c`/`+0x390` did not move latency. |
| 031 | [fp2-timing-sweep-resume-16gib](031-fp2-timing-sweep-resume-16gib/readme.md) | done | Full walk after hang-skip. Baseline **290.99 ns**. RL `+0x300[15:8]` −1 **errors**; WL −8 no ns. Extra knob `+0x3fc[23:16]` → 287.69 ns. Restored, `K1DDRT-DONE`. |
| 032 | [fp2-timing-combo-16gib](032-fp2-timing-combo-16gib/readme.md) | done | Four 031 optima together on live fp2. Pattern **0 errors**, chase **275.67 ns** (−15.4 ns vs 291). Production table not changed. |
| 033 | [fp2-timing-combo-8gib](033-fp2-timing-combo-8gib/readme.md) | done | 8 GiB Samsung (`MR8 0x52`). Same `+0x3ac[15:8]` 24→16 **load access fault**. 16 GiB combo must not ship. |
| 034 | [fp2-timing-optima-8gib](034-fp2-timing-optima-8gib/readme.md) | done | 8 GiB step-down. Optima **16 / 3 / 4 / 17**. Combo **278.06 ns** (−13 ns). `+0x3a0` −8 errors 1514. |
| 035 | [fp2-timing-optima-2666-8gib](035-fp2-timing-optima-2666-8gib/readme.md) | done | 2666 8 GiB. Stock **276.73 ns**. `+0x3b0[7:0]` 24→16 **load fault** (17 OK, 273.82 ns). |
| 036 | [fp2-timing-optima-2666-resume-8gib](036-fp2-timing-optima-2666-resume-8gib/readme.md) | done | 2666 8 GiB resume. Combo **18/4/4/18 → 264.63 ns**. `+0x3a0` −8 errors 8186. |
| 037 | [fp2-timing-16-probe-2666-8gib](037-fp2-timing-16-probe-2666-8gib/readme.md) | done | Isolated 16 at 2666 8 GiB. `+0x3ac[15:8]=16` **4762 errors**; `+0x3b0[7:0]=16` **load fault** (same as 035). |
| 038 | [fp2-timing-optima-2666-16gib](038-fp2-timing-optima-2666-16gib/readme.md) | done | 2666 16 GiB. Stock **276.73 ns**. 16 OK on `+0x3b0`/`+0x3ac`. Combo **16/3/4/16 → 262.43 ns**. `+0x3a0` −8 errors 7190. |
| 039 | [linux-combo038-2666-16gib](039-linux-combo038-2666-16gib/readme.md) | done | Linux 6.6.36 (Bianbu 2.0.2) with 16/3/4/16. U-Boot mtest **0 errors**. Kernel **Oops** (paging) ~13 s; no ADB, no membench. |
| 040 | [linux-stock-2666-16gib](040-linux-stock-2666-16gib/readme.md) | done | Linux stock 2666. Chase **200.23 ns**, write **6.34 GB/s**. 60 s 4×512 MiB soak: ADB/UART died, error count unknown. |
| 041 | [linux-stock-2666-16gib-soak](041-linux-stock-2666-16gib-soak/readme.md) | done | Soak 1×/2×512 MiB 30 s: **0 errors**. 4×512 MiB again drops ADB/UART. |
| 042 | [linux-combo038-2666-16gib](042-linux-combo038-2666-16gib/readme.md) | done | Linux 6.6.63 (Bianbu 2.3.5 `booti`) with 16/3/4/16. mtest **0**. Kernel starts then hangs in initrd; no login/ADB. |
| 043 | [docsclean-claims-sweep](043-docsclean-claims-sweep/readme.md) | done | Single-pass 2666 16 GiB sweep: post-DFC fp2 first MRR `0x00` then `0x19`; same-fp DFC preserves trained `TXVREF`/`PI_RD_CFG`; `MR13` reads `0x00`; SR `0x33->0x77->0x33`; map 0 alias errors at `0x280000000`; ODT codes `1..6` pattern 0 errors with byte-0 TX DQ0 width narrowing `13->8`. |
| 044 | [docsclean-claims-sweep-8gib](044-docsclean-claims-sweep-8gib/readme.md) | done | Same 2666 sweep on **8 GiB Samsung**: post-DFC fp2 first MRR `0x00`, same-fp DFC preserves trained `TXVREF`/`PI_RD_CFG`, `MR13` `0x00`, SR `0x33->0x77->0x33`, map 0 alias at `0x180000000`; ODT codes `1..5` (240..48 Ω) pass PI+pattern, **code 6 (40 Ω)** fails pattern (46 errors) and PI write training (`phy_status 0x8`). |
| 045 | [close-open-points-8gib](045-close-open-points-8gib/readme.md) | done | 8 GiB at 2666 MT/s: `PLL_NO_LOCK` (`-110`), `GATE_TIMEOUT` (`-110`), DFC refusal in SR (`-5`), `byte+0x70` high byte ignores SW writes (`0x00012524`→wrote `0x00012626`→read `0x00012526`), and `cs_num=1` (4096 MB) full bring-up + `MISC` `0x13`/`0x11` across DFCs all verified; `DFC_TIMEOUT` probe with zeroed table hung. |
| 046 | [odt-pi-sweep-16gib](046-odt-pi-sweep-16gib/readme.md) | done | 16 GiB Micron at 2666 MT/s: PI passes across DRAM DQ ODT codes `1..5` (240..48 Ω) pass (`rc 0`, `phy_status 0x0`), while **code 6 (40 Ω)** fails PI write training (`rc -5`, `phy_status 0x8`). |
| 047 | [linux-stock-2666-16gib-ssh-soak](047-linux-stock-2666-16gib-ssh-soak/readme.md) | done | Linux 6.6.63 (`k1-x_MUSE-Pi-Pro.dtb`, 16 GiB) at stock 2666 over **Ethernet SSH**: chase **198.95 ns**, write **6.38 GB/s**; 30 s soaks at `1×512 MiB` (108 loops) and `2×512 MiB` (91/93 loops) pass with **0 errors**, while `4×512 MiB` freezes SSH and UART. |
| 048 | [linux-stock-2400-16gib-ssh-soak](048-linux-stock-2400-16gib-ssh-soak/readme.md) | done | Linux 6.6.63 (`k1-x_MUSE-Pi-Pro.dtb`, 16 GiB) at stock 2400 over **Ethernet SSH**: chase **212.96 ns**, write **6.37 GB/s**; 30 s soaks at `1×512 MiB` (108 loops) and `2×512 MiB` (85/85 loops) pass with **0 errors**, while `4×512 MiB` also freezes. |
| 049 | [linux-vddcore-1050mv-2400-16gib](049-linux-vddcore-1050mv-2400-16gib/readme.md) | done | Same 2400 MT/s SSH soak with SPL `vdd_core` (`dcdc1`) set to **1.05 V** before DDR training: chase **213.49 ns**, write **6.38 GB/s**; `1×512 MiB` (107 loops) and `2×512 MiB` (85/85 loops) pass with **0 errors**, `4×512 MiB` still freezes at ~23 s. |
| 050 | [linux-soak-isolation-2400-16gib](050-linux-soak-isolation-2400-16gib/readme.md) | done | 2400 MT/s 16 GiB isolation: U-Boot `mw.q`/`md.q` across all 28 high-DRAM 512 MiB boundaries (`0x1_0000_0000..0x4_7fff_0000`) **0 errors**; 4-core Linux soaks `4×128 MiB` (173–242 loops) and `4×256 MiB` (`1 GiB` total, 98×4 loops) pass with **0 errors**; 1-core `1×2048 MiB` freezes during initial `memset()` at `1280..1344 MiB`. |
| 051 | [linux-vendor-2400-16gib](051-linux-vendor-2400-16gib/readme.md) | done | 100% vendor boot stack on 16 GiB at 2400 MT/s (Bianbu 2.3.5 Linux 6.6.63): chase **212.83 ns**, write **6.38 GB/s**; `1×2048 MiB` (9 loops) and `4×512 MiB` 30 s (73/37/38/38 loops) both **PASS with 0 errors**. |
| 052 | [linux-mem12g-2400-16gib](052-linux-mem12g-2400-16gib/readme.md) | done | Mainline U-Boot + GPL DDR @ 2400 MT/s with `mem=12G`: U-Boot `mtest` crossing `0x4_0000_0000` and `0x2_8000_0000` **0 errors**; Linux `1×2048 MiB` still freezes at `1408/2048 MiB` — rules out `PA[34]` and CS0→CS1 boundary. |
| 053 | [linux-qos-apmu-2400-16gib](053-linux-qos-apmu-2400-16gib/readme.md) | done | Mainline U-Boot + GPL DDR @ 2400 MT/s with vendor `qos_set_default()` and MPMU ACGR (`0xd4051024=0x002dffff`): Linux `1×2048 MiB` still freezes at `1408/2048 MiB` — rules out QoS and ACGR. |
| 054 | [linux-gpl-ddr-vendor-sbi-2400-16gib](054-linux-gpl-ddr-vendor-sbi-2400-16gib/readme.md) | done | Mainline U-Boot + GPL DDR @ 2400 MT/s + **vendor OpenSBI**: Linux `1×2048 MiB` still freezes at `1408/2048 MiB` — rules out mainline OpenSBI. |
| 055 | [vendor-spl-gpl-ddr-2400-16gib](055-vendor-spl-gpl-ddr-2400-16gib/readme.md) | done | **Decisive A/B:** vendor SPL calling our **GPL `k1_ddr_fw.bin`** (2400 MT/s, 16 GiB) → eMMC vendor OpenSBI + vendor U-Boot + GRUB + Linux 6.6.63: chase **213.41 ns**, write **6.27 GB/s**; `1×2048 MiB` (9 loops), `4×512 MiB` 30 s (48/56/48/41 loops), and **`4×2048 MiB` (8 GiB total, 30 s, 12/12/14/14 loops = 104 GiB verified)** all **PASS with 0 errors**. Proves the GPL DDR firmware is clean and the `1408 MiB` freeze is strictly in mainline U-Boot proper's `booti` environment. |
| 057 | [mr21-last-ca-cmd-16gib](057-mr21-last-ca-cmd-16gib/readme.md) | done | **Cause of the 16 GiB freeze (040–054):** `CA_CMD = 0x13020095` (MR21) must be the last mode register access. After any later one (shown with a single MRR of MR5) each rank aliases every 4 GiB; writing it again restores the map (A-B-A-B in one boot). Fixed in the firmware and in the U-Boot driver; with the fix, 16 regions are distinct and Linux soaks of up to 6 GiB pass with **0 errors**, also booting from eMMC; the 8 GiB board passes the same soaks with the fixed code. Corrects the conclusion of 055. |
