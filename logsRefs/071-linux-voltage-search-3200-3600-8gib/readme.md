<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 071 — lowest voltages for 3200 to 3600 MT/s in Linux, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** for each rate from 3200 to 3600 MT/s, the lowest pair of core voltage and VDD1 at which the Linux memory test gives no error.
- **Hypothesis / claim tested:** the rates that train in the SPL (log 070) also run in Linux once the DMI delays are centred.
- **Firmware:** the test-only training terminal of log 068. No change in this firmware or in the driver.
- **Configuration:** Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank. fp2, CL32, all timings scaled, `rxodt=5 rxdrv=5 socodt=6`, DMI centred, RX Vref step 4, VDD2 1.10 V. Linux 7.4.0, CCI-550 at 819.2 MHz. CPU at 1.6 GHz, or 1.23 GHz at a core of 1.00 V and below.

> Core voltages of 1.10 and 1.16 V are above the maximum of the K1 datasheet. They were set for these tests only.

## Procedure

`minv.py`: for each rate, one boot per core voltage from 1.16 V down, with VDD1 at 1.95 V. A failure is repeated once, and two failures in a row end the descent. At the lowest core voltage that passed, VDD1 is then tried from 1.80 V up. The pairs between were added by hand. Each boot has its own training, and runs `bw.c` and `mt.c` of log 064: 40 s, 23 to 27 passes over 6800 MiB with 8 threads.

**A pair counts as clean with two boots without a wrong word.** That is 80 s of test, not a proof of stability.

## Result

Wrong 64-bit words, one number per boot. **Bold**: clean in at least two boots.

| Rate | Core | VDD1 1.95 V | 1.90 V | 1.85 V | 1.80 V |
|---|---|---|---|---|---|
| 3200 | 1.16 V | 0 | – | – | **0, 0** |
| 3200 | 1.10 V | 0 | – | **0, 0** | 9 |
| 3200 | 1.05 V | **0, 0** | **0, 0** | 4 | 10 |
| 3200 | 1.00 V | **0, 0, 0** | 1 | 4 | 518 |
| 3200 | 0.95 V | stopped, not run | – | – | – |
| 3300 | 1.16 V | 0 | – | – | **0, 0** |
| 3300 | 1.10 V | 0 | – | **0, 0** | 0, 4 |
| 3300 | 1.05 V | 229, 251 | – | – | – |
| 3400 | 1.16 V | 0 | – | – | 0, 4 |
| 3400 | 1.10 V | 0 | 1 | 11 | 15 |
| 3400 | 1.05 V | **0, 0, 0** | 1 | 25 | 53 |
| 3400 | 1.00 V | 2, 0 | – | – | – |
| 3400 | 0.95 V | hang, hang | – | – | – |
| 3500 | 1.16 V | 0, 1 | 2 | 15 | 130 |
| 3500 | 1.10 V | 72, 60 | – | – | – |
| 3600 | 1.16 V | 191, 105 | – | – | – |

| Rate | Clean pairs, core + VDD1 | Read, write (GB/s) | Latency, 1 GiB |
|---|---|---|---|
| 3200 | 1.00 + 1.95, 1.05 + 1.90, 1.10 + 1.85, 1.16 + 1.80 V | 10.5 to 10.7, 9.9 to 10.0 | 372 to 379 ns |
| 3300 | 1.10 + 1.85, 1.16 + 1.80 V | 10.8 to 10.9, 10.2 | 367 to 375 ns |
| 3400 | 1.05 + 1.95 V | 10.9 to 11.1, 10.5 | 367 to 368 ns |
| 3500 | none | 11.0 to 11.4, 10.8 to 11.0 | 358 to 365 ns |
| 3600 | none | 11.2, 11.1 | 356 to 358 ns |

Speeds are of the clean pairs with the CPU at 1.6 GHz; for 3500 and 3600, of the boots with errors.

- **The two voltages trade against each other.** At 3200 each 0.05 V less of core asks for 0.05 V more of VDD1. Along VDD1 the errors fall at every step, for example 53, 25, 1, 0 at 3400 and 1.05 V.
- **3400 is the highest rate with a clean pair**, and it needs no core above 1.05 V. 3500 had one clean boot and one with a single wrong word at the highest voltages.
- **The training does not see this.** All of these points train, and VDD1 at 1.80 V only showed a smaller window (log 070).
- **3300 is worse than 3400 at 1.05 V and 1.95 V:** 229 and 251 wrong words against 0, 0, 0. Its errors are in byte 0, those of 3200, 3400 and 3600 nearly all in byte 4. 3500 has both. The cause is not known.
- All 1718 classified errors are read errors.
- 1.00 V at 3200 is at the edge: clean here in three boots, but log 069 had one wrong bit in 46 passes.

### 0.95 V is too low for the SoC itself

At 3400, 0.95 V hung twice before U-Boot. At 3200 one boot stopped answering during the memory test. In the other the test did not run, because the command arrived damaged.

In all four boots at 0.95 V that reached Linux (two of them in log 069) the kernel printed `Disabling IRQ #15`, and in three of them also `#17`. IRQ 15 is the serial port. None of the 62 boots at 1.00 V and above in the same serial log printed it. This explains the characters lost on the serial line. All four ran at 3200, so it is not known whether the voltage alone causes it.

### Runs not counted

- One boot at 3200, 1.10 V and 1.95 V restarted in U-Boot while it loaded the kernel, at the moment the board was being handled. The cause is not known. The repeat passed.
- A first attempt stopped on an error of the test script, before any test.

## Conclusion

The hypothesis is **confirmed up to 3400 and refuted for 3500 and 3600**. 3400 MT/s at 1.05 V and VDD1 1.95 V is the best clean pair: about 17 % more read bandwidth than 2666 with the same CCI clock (log 065). VDD1 at its normal 1.80 V is clean only with the core at 1.16 V.

This does not make these rates supported: every clean pair has at least one supply above its normal value. Not covered: runs longer than 40 s, other temperatures, CL other than 32, fp3, other RX Vref steps, rates between these, and the 16 GiB board.

## Files

- `runs.json` — every boot: training, regulators, speeds and test result
- `terminal.log.gz` — commands and result lines of the serial log
- `minv.py` — the search

## Documentation updated

- `docs/firmware/notes.rst` — rates above 3200
- `docs/hardware/clocks-and-pmu.rst` — supplies
