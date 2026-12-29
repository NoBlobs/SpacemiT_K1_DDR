<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 065 — interconnect clock up to 1 GHz, 8 GiB board

- **Date:** 2026-12-27
- **Goal:** find out why the bandwidth seen by the CPU does not follow the DDR rate (log 064), and try the faster clocks of the CCI-550 and of the bus.
- **Hypothesis / claim tested:** the clock of the CCI-550, the coherent interconnect between the CPU clusters and the DDR path, limits the bandwidth.
- **Firmware:** the test-only training terminal of log 063, loaded into RAM over FDL. This firmware and the driver do not set these clocks and were not changed.
- **Configuration:** Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank. Linux 7.4.0, root read-only, CPU at 1.6 GHz, device tree with a fixed core voltage. DDR settings of log 064: VDD1 1.80 V at 2666, 1.95 V at 3000 and 3200.

> The core voltages of 1.10 V and 1.16 V are above the maximum of the K1 datasheet. They were set for these tests only.

## Procedure

`cci.c` changes the clock from Linux through `/dev/mem`: source in `0xd4282b00` bits 1:0, then bit 12 to apply it. For 1 GHz it first turns on the SoC PLL2, which is off after boot, and waits for its lock. After each change `bw.c` and `mt.c` of log 064 run. The frequencies are the ones of the clock tree in the Linux driver, not measured.

## Result

### CCI clock

8 threads, GB/s; latency over 1 GiB; wrong words / passes of 6.8 GB. One line is one step of a boot.

| DDR | Core | CCI | Read | Write | Copy | Latency | Errors |
|---|---|---|---|---|---|---|---|
| 2666 | 1.05 V | 491.52 | 7.57 | 7.81 | 3.75 | 416 ns | 0 / 3 |
| 2666 | 1.05 V | 819.2 | 9.36 | 8.40 | 3.84 | 389 ns | 0 / 23 |
| 2666 | 1.16 V | 819.2 | 9.32 | 8.41 | 3.83 | 388 ns | 0 / 12 |
| 2666 | 1.16 V | 1000 | 9.27, 9.20 | 8.46, 8.46 | 3.76, 3.73 | 373, 380 ns | 0 / 24 |
| 2666 | 1.10 V | 819.2 | 9.25 | 8.58 | 3.71 | 388 ns | 0 / 12 |
| 2666 | 1.10 V | 1000 | 9.28, 9.13 | 8.46, 8.47 | 3.70, 3.73 | 373, 378 ns | 0 / 24 |
| 3000 | 1.05 V | 491.52 | 7.55 | 7.82 | 3.90 | 410 ns | 0 / 21 |
| 3000 | 1.05 V | 819.2 | 10.10 | 9.41 | 3.94 | 376 ns | 0 / 25 |
| 3000 | 1.16 V | 491.52 | 7.54 | 7.82 | 3.90 | 417 ns | 1 / 21 |
| 3000 | 1.16 V | 819.2 | 9.95 | 9.41 | 3.91 | 382 ns | 0 / 25 |
| 3000 | 1.16 V | 819.2 | 10.17 | 9.37 | 3.95 | 382 ns | 0 / 13 |
| 3000 | 1.16 V | 1000 | 10.23, 10.21 | 9.46, 9.49 | 4.03, 4.06 | 367, 372 ns | 0 / 26 |
| 3000 | 1.10 V | 819.2 | 10.20 | 9.37 | 4.06 | 384 ns | 4 / 13 |
| 3000 | 1.10 V | 1000 | 10.29, 10.17 | 9.48, 9.49 | 3.96, 3.98 | 365, 372 ns | 8 / 26 |
| 3200 | 1.10 V | 491.52 | 7.57 | 7.82 | 4.14 | 399 ns | 8 / 11 |
| 3200 | 1.10 V | 819.2 | 10.69 | 10.01 | 4.05 | 364 ns | 9 / 13 |
| 3200, DMI centred | 1.16 V | 819.2 | 10.60 | 9.96 | 4.22 | 372 ns | 0 / 13 |
| 3200, DMI centred | 1.16 V | 1000 | 10.85, 10.88 | 10.01, 10.08 | 4.11, 4.12 | 356, 364 ns | 0 / 26 |
| 3200, DMI centred | 1.10 V | 819.2 | 10.58 | 9.87 | 4.25 | 372 ns | 0 / 13 |
| 3200, DMI centred | 1.10 V | 1000 | 10.74, 11.13 | 9.99, 10.08 | 4.08, 4.16 | 355, 364 ns | 0 / 26 |

The last four lines (2026-12-28) use CL32 and the centring of the DMI delays of log 068.

An earlier boot at 2666 and 1.10 V gave the same figures at 1 GHz (0 / 12) and then hung, see below.

- **The CCI clock was the limit.** At 819 MHz the read bandwidth rises by 23 % at 2666 and 34 % at 3000, and from there it follows the DDR rate.
- **1 GHz adds about 1 % of write bandwidth and nothing to reads** at 2666 and at 3000. At 3200 reads gain 2 to 5 %, writes 1 to 2 %, and the copy loses 2 to 4 %. It takes about 10 to 15 ns off the latency.
- The copy bandwidth does not depend on this clock.
- The divider field, bits 10:8, had no effect. The Linux driver reports half of the source, 245.76 MHz, after boot; that number is not confirmed.
- The errors at 3200 and at 3000 (1.10 V) come at the same rate with every clock, so they do not come from the CCI. They are the read errors of byte 4 described in log 064.

### Bus clock

`pmua_aclk` (`0xd4282b88` bit 0) at 245.76 and 307.2 MHz, 2666 MT/s, core 1.05 V: no difference beyond the scatter, with the CCI at 491.52 or 819.2 MHz. eMMC reads stay at 140 to 143 MB/s. 0 errors in 4 to 5 passes per step. USB, PCIe and the GPU were not measured. That this clock feeds the main fabric is an inference.

### Two hangs at 1 GHz, each with a wrong supply voltage

**1 GHz hung Linux in 2 of 7 boots, both at a core of 1.10 V (2 of 4 boots; 0 of 3 at 1.16 V), and each time one output of the PMIC had changed on its own.** No boot of this record that stayed at 491.52 or 819.2 MHz did this. **Correction from log 069:** later a third PMIC output, ALDO2, changed in a series that never went above 819.2 MHz. So the changes are not specific to 1 GHz, and it is not shown that 1 GHz causes them. Log 069 also shows that both wrong values below equal the address of their own register, which points to a faulty I2C access.

**First hang, 2666 MT/s.** In the first boot with the CCI at 1 GHz (core 1.10 V) the bandwidth and memory tests ended without errors, and Linux stopped at the next command, which reads the regulators. After the watchdog restart **the DLDO4 register (VDD1, normally 1.80 V) read 3.05 V**. The terminal refused to lower a supply that was out of range, so the state lasted until a corrected image was loaded: about one minute after the restart, and at most about three minutes in all. The 7 runs queued after it did not train and are not results.

- The input of DLDO4 is BUCK5, 2.10 V, so the output can hardly have been above that. It was not measured.
- The memory showed no damage: 381 passes of the cached SPL test and all later Linux runs at 2666 without errors.

**Second hang, 3000 MT/s.** After two steps of 1 GHz and the idle time, Linux stopped at the command that sets the clock back to 819 MHz. After the restart **BUCK6 (VDD2, normally 1.10 V) read 0.935 V**; VDD1 was right. The run at 1.05 V queued after it did not train and is not a result.

- Five other boots with 1 GHz ended well: 2666 and 3200 at 1.16 and 1.10 V, 3000 at 1.16 V. In the two at 3200 all 17 PMIC outputs read the same before and after.
- The counts are too small to say that 1.16 V avoids the hang: if the voltage did not matter, both hangs would fall in the four 1.10 V boots in 6 of 21 cases.
- Linux was not reading the regulators in the second hang, so that access is not a necessary condition.
- Not known: what writes the PMIC, and whether the wrong voltage causes the hang or follows it. VDD2 at 0.935 V would be enough to stop the DRAM.
- After it, with the voltages set back, the cached SPL test gave 0 errors in 229 passes at 2666 MT/s, and the other PMIC outputs read from Linux showed no other value known to be wrong.

## Conclusion

The hypothesis is **confirmed**. Source 2 (819.2 MHz) gives most of the gain and ran without a hang in every boot, at 1.05 V and above. **1 GHz is not worth using on this board**: it gains little, and in 2 of 7 boots Linux hung with a supply of the DRAM at a wrong voltage. Whether the clock causes that is open (log 069).

Core voltages below 1.05 V with 819.2 MHz are in log 069. Not covered: 1 GHz at 1.05 V; source 1 (614.4 MHz, gated off); the 16 GiB board; runs of more than a minute per step.

## Files

- `linux-cci-runs.json`, `linux-cci-runs.log` — every step. The end state of `aclk-2666` is a false alarm of the test script: all its steps have 0 errors and Linux answered to the end. The `g…` runs and `h3000-1050` without a training do not count.
- `vdd1-3050mv-excerpt.log`, `vdd2-935mv-excerpt.log` — serial log around the two hangs
- `cci.c` — the program that changes the clocks

## Documentation updated

- `docs/hardware/clocks-and-pmu.rst` — interconnect clock, supplies
