<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 069 — 3200 MT/s from 1.05 V down to 0.90 V of core, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** the lowest core voltage at which Linux runs with the DDR at 3200 MT/s.
- **Hypothesis / claim tested:** with the DMI delays centred (log 068), 3200 MT/s does not need a core above the K1 maximum of 1.05 V.
- **Firmware:** the test-only training terminal of log 068, loaded into RAM over FDL. No change in this firmware or in the driver.
- **Configuration:** Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank. fp2, CL32, all timings scaled, `rxodt=5 rxdrv=5 socodt=6`, DMI centred, RX Vref step 4. VDD2 1.10 V, **VDD1 1.95 V**. Linux 7.4.0, CCI-550 at 819.2 MHz.

## Procedure

One boot per line, each with its own training at the core voltage shown. The voltage stays the same in U-Boot and in Linux: every CPU operating point of the device tree has it. Operating points that need more are removed, so the CPU clock differs. In Linux `bw.c` and then `mt.c` of log 064 run, 40 s with 8 threads over 6800 MiB.

## Result

8 threads, GB/s; latency over 1 GiB; passes with errors are counted in wrong 64-bit words.

| Core | CPU | CCI | Read | Write | Copy | Latency | Wrong words / passes |
|---|---|---|---|---|---|---|---|
| 1.05 V | 1.6 GHz | 819 | 10.70 | 9.93 | 4.09 | 372 ns | 0 / 25 |
| 1.00 V | 1.23 GHz | 819 | 10.09 | 9.87 | 4.16 | 402 ns | **1** / 23 |
| 1.00 V | 1.23 GHz | 819 | 10.26 | 9.85 | 4.07 | 405 ns | 0 / 23 |
| 0.95 V | 1.23 GHz | 819 | 10.27 | 10.33 | 4.20 | 398 ns | 0 / 23 |
| 0.95 V | 1.23 GHz | 819 | 10.17 | 9.92 | 4.04 | 397 ns | 0 / 23 |
| 0.925 V | 614 MHz | 491 | 3.26 | 4.72 | 3.04 | 773 ns | 0 / 7 |
| 0.90 V | – | – | – | – | – | – | hung before U-Boot |
| 0.90 V | – | – | – | – | – | – | hung before U-Boot |

- **0.90 V trains and then hangs, 2 of 2 boots at the same point:** the SPL prints `Trying to boot from MMC1` and nothing after it. The CCI is still at 491.52 MHz there, its state after boot, so a faster CCI is not the cause. The training itself passed, with the same windows (7 and 7 steps) as at the other voltages, and so did the 4 MiB test in the SPL: **neither shows that a voltage is enough.**
- **The one error at 1.00 V** is a read error of a single bit, bit 35, in byte 4. The errors of log 068 inverted the whole byte. 0.95 V had none in 46 passes, so it does not mark a limit.
- **0.925 V is only partly tested.** The regulator driver of Linux failed (next section), so there was no CPU frequency control, the CPU stayed at 614.4 MHz, and only 7 passes fitted in the time. The step with the CCI at 819 MHz did not run.
- The lower speed at 1.00 and 0.95 V comes with a slower CPU, so it does not show an effect of the voltage.

### A PMIC register changed again, now without the CCI at 1 GHz

In the boot at 0.925 V the regulator driver stopped with `aldo2: failed to get the current voltage: -EINVAL`. In the boot before it (0.95 V, CCI at 491 and 819 MHz only) ALDO2 still read its normal 0.5 V. The value stayed through every later restart. Read over I2C (`pmicrd.py`), the voltage register of ALDO2, `0x5f`, holds `0x03` instead of `0x0b`: one bit differs, and the value is below the range of the driver. The output is off (`0x5e` = 0) and the device tree gives it no user. All other outputs were normal.

This allows a new look at the two events of log 065. The value found in each case is **the address of the register itself**:

| Event | Voltage register | Normal | Found | Voltage |
|---|---|---|---|---|
| DLDO4, log 065 | `0x71` | `0x3f` | **`0x71`** | 3.05 V |
| BUCK6, log 065 | `0x57` | `0x78` | **`0x57`** | 0.935 V |
| ALDO2, this log | `0x5f` | `0x0b` | `0x03` | off |

- An I2C read first sends the register address. If the PMIC takes that byte as data, the register ends up with its own address. **So the likely cause of the first two is a voltage read that the PMIC took as a write**, not a drift of the supply. This is an inference from two values; no transfer was recorded.
- ALDO2 does not follow this pattern, so its cause is open.
- Not known: which program made the bad access. The SPL terminal, U-Boot and Linux all read these registers, and the SPL reads DLDO4 and BUCK6 after every restart. So the wrong values may have been written after the hangs of log 065, and need not be their cause.

### False alarms in `linux-runs.log`

`silence: hang` at 0.95 V is not a hang: the command that reads the regulators arrived damaged on the serial line, and the shell went on answering (`syntax error near unexpected token`). At 0.925 V the script gave up on a slow step. The first boot at 0.95 V stayed at the same unfinished prompt. Log 071 found the reason: at 0.95 V Linux turned the interrupt of the serial port off (`Disabling IRQ #15`) in both boots.

## Conclusion

The hypothesis is **confirmed for short runs**: 3200 MT/s with CL32 ran in Linux at 1.05 V and down to 0.95 V, the lowest voltage of the Linux device tree. **Correction from log 071:** 0.95 V is not reliable; a later boot stopped answering during the memory test, and the SoC itself misbehaves there. 0.90 V, the voltage of the SPL, is not enough to load U-Boot at this rate.

Not covered: VDD1 at its normal 1.80 V, runs longer than 40 s, 0.925 V with a working CPU clock, the CCI at 819 MHz below 0.95 V, other temperatures, and the 16 GiB board.

## Files

- `linux-runs.log` — the output of every boot
- `runs-excerpt.log` — result lines of the serial log
- `pmic-registers.log`, `pmicrd.py` — the PMIC registers and the program that reads them

## Documentation updated

- `docs/firmware/notes.rst` — core voltage at 3200
- `docs/hardware/clocks-and-pmu.rst` — supplies, PMIC registers
- `logsRefs/065-cci-clock-1ghz-8gib/readme.md` — correction
