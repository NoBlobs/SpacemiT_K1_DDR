<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 061 — fp0 and fp1 above 1600 MT/s with other timings, 8 GiB board

- **Date:** 2026-12-27
- **Goal:** find what stopped fp0 at 1633 in log 060, and how far fp0 and fp1 go with other bank words. The aim is to know which timings to change for rates above 2666.
- **Hypothesis / claim tested:** the limit of fp0 and fp1 is in their timing banks, not in the PLL, the divider or the PHY.
- **Firmware:** the training code ran inside the **mainline U-Boot SPL driver** (U-Boot 2027.01-rc5) with test-only changes. No rate and no timing was changed in this firmware or in the driver. Hashes in `sha256.txt`.
- **Configuration:** Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank (`MR8=0x52`), voltages unchanged. Everything ran from RAM over FDL; nothing was written to storage.

## Timing sets

Each set replaces words in the bank of the point under test only.

| Set | Latency | Words |
|---|---|---|
| own | CL16 WL8 | the bank of the point, unchanged |
| own + tRFC | CL16 WL8 | fp0 bank with `+0x394` of fp1 (`0x805400a8` → `0x807000e0`) |
| CL16 + fp3 | CL16 WL8 | own bank with eight words of fp3: `+0x38c`, `0x390`, `0x394`, `0x398`, `0x39c`, `0x3a0`, `0x3ac`, `0x3b0` |
| fp3 | CL26 WL12 | the fp3 bank, with its x8 words |
| fp2 | CL26 WL12 | the fp2 bank, with its x8 words |

The IO words, `+0x3fc` and `+0x13ec` were left alone in every set. The live values of `+0x300`, `+0x394` and `+0x3ac` were printed after each point.

## Procedure

- The method is step 3 of log 060: the DRAM runs from one PLL while the other is rewritten, so each point has its own rate. Rates rise in steps of about 33 MT/s.
- Each point runs a complete training, the independent eye, a write and check of 1 MiB per rank, and a pointer chase in each rank. The chase now has a temporary trap vector, so a wrong pointer counts as a failure and does not stop the SPL. The guard is tried on purpose at every start.
- A failed point is repeated once, after a boot at 2400. A set is dropped after two rates in a row without a pass.

| Run | Points | Log |
|---|---|---|
| 1 | fp0 and fp1, 1600 to 2133 | `run1-fp0-fp1-1600-2133.log` |
| 2 | fp0 again, 1600 to 2133; fp1, 2166 to 2666 | `run2-fp0-2133-fp1-2666.log` |
| 3 | fp0 from 2133; hung | `run3-fp0-2133-hang.log` |
| 4 | fp0, 2133 to 2666, three sets | `run4-fp0-2133-2666.log` |

**Run 1 did not apply the sets to fp0.** Its bank is live when the test writes it, and the words were lost; the printed values show the own bank every time. Those points count as "own" here, whatever set number the log prints. Run 2 repeats them correctly.

## Result

Smallest Rx / Tx window after the independent eye. "—" was not run, "*" passed at the second attempt only.

| Rate | fp0 own | fp0 own + tRFC | fp0 CL16 + fp3 | fp0 fp3 | fp0 fp2 | fp1 own | fp1 CL16 + fp3 | fp1 fp3 | fp1 fp2 |
|---|---|---|---|---|---|---|---|---|---|
| 1600 | 17 / 16 | 17 / 16 | 18 / 16 | 17 / 18 | 18 / 18 | 18 / 16 | 18 / 16 | 18 / 18 | 18 / 18 |
| 1633 | **fail** | 17 / 15 | 17 / 15 | 17 / 18 | 17 / 18 | 17 / 15 | 17 / 16 | 17 / 18 | 17 / 18 |
| 1666 | **fail** | 16 / 15 | 17 / 14 | 16 / 17 | 16 / 17 | 17 / 14 | 17 / 15 | 17 / 17 | 17 / 17 |
| 1700 | — | 16 / 14 | 16 / 14 | 17 / 17 | 16 / 17 | 17 / 14 | 17 / 14 | 16 / 17 | 17 / 17 |
| 1733 | — | 16 / 14 | 16 / 14 | 16 / 17 | 16 / 17 | 16 / 14 | 16 / 14 | 16 / 16 | 15 / 16 |
| 1766 | — | 16 / 14 | 16 / 14 | 16 / 16 | 16 / 16 | 16 / 14 | 16 / 14 | 16 / 16 | 16 / 16 |
| 1800 | — | 16 / 13 | 15 / 13 | 15 / 16 | 15 / 16 | 15 / 13 | 15 / 13 | 15 / 16 | 15 / 16 |
| 1833 | — | 15 / 13 | 15 / 13 | 15 / 16 | 15 / 15 | 15 / 13 | 15 / 13 | 15 / 16 | 15 / 16 |
| 1866 | — | 15 / 13 | 15 / 13 | 15 / 15 | 15 / 15 | 15 / 13 | 15 / 12 | 15 / 15 | 15 / 15 |
| 1900 | — | 14 / 12 | 14 / 12 | 14 / 15 | 14 / 15 | 14 / 12 | 14 / 12 | 14 / 15 | 14 / 15 |
| 1933 | — | 14 / 12 | 14 / 12 | 14 / 14 | 14 / 14 | 14 / 12 | 14 / 12 | 14 / 14 | 14 / 14 |
| 1966 | — | 14 / 12 | 14 / 11 | 14 / 14 | 14 / 14 | 14 / 12 | 13 / 12 | 13 / 14 | 13 / 14 |
| 2000 | — | 13 / 11 | 13 / 11 | 13 / 14 | 13 / 14 | 14 / 11 | 14 / 11 | 14 / 14 | 13 / 14 |
| 2033 | — | 13 / 11 | 13 / 11 | 13 / 14 | 13 / 14 | 13 / 11 | 13 / 11 | 13 / 14 | 13 / 14 |
| 2066 | — | **fail** | 13 / 11 | 12 / 14 | 13 / 13 | **fail** | 13 / 10 | 13 / 14 | 13 / 14 |
| 2100 | — | **fail** | 13 / 10 | 13 / 13 | 13 / 13 | **fail** | 13 / 10 | 13 / 13 | 13 / 13 |
| 2133 | **fail** | **hang** | 12 / 10 | 12 / 13 | 12 / 13 | — | 12 / 10 | 13 / 13 | 13 / 13 |
| 2166 | — | — | 12 / 10 | 12 / 13 | 12 / 13 | **fail** | 12 / 10 | 12 / 13 | 12 / 13 |
| 2200 | — | — | 12 / 10 | 12 / 12 | 12 / 12 | **fail** | 12 / 10 | 11 / 12 | 12 / 12 |
| 2233 | — | — | 12 / 9 | 12 / 12 | 11 / 12 | — | 12 / 9 | 11 / 12 | 12 / 12 |
| 2266 | — | — | 11 / 9 | 11 / 12 | 11 / 12 | — | 11 / 9 | 11 / 12 | 11 / 12 |
| 2300 | — | — | 11 / 9 | 11 / 12 | 11 / 12 | — | 11 / 9 | 11 / 12 | 11 / 11 |
| 2333 | — | — | 11 / 9 | 11 / 12 | 11 / 11 | — | 11 / 9 | 11 / 11 | 11 / 11 |
| 2366 | — | — | 11 / 8 | 11 / 11 | 11 / 11 | — | 11 / 8 | 10 / 11 | 11 / 11 |
| 2400 | — | — | 11 / 8 | 11 / 11 | 11 / 11 | — | 11 / 8 | 10 / 11 | 11 / 11 |
| 2433 | — | — | 10 / 8 | 10 / 11 | 10 / 11 | — | 10 / 8 | 10 / 11 | 10 / 11 |
| 2466 | — | — | 10 / 8 | 10 / 11 | 10 / 11 | — | 10 / 8 | 10 / 11 | 10 / 11 |
| 2500 | — | — | 10 / 8 * | 10 / 11 | 10 / 10 | — | 10 / 8 * | 10 / 11 | 10 / 10 |
| 2533 | — | — | 10 / 8 * | 10 / 10 | 10 / 10 | — | 10 / 8 | 10 / 10 | 10 / 10 |
| 2566 | — | — | 10 / 8 | 10 / 10 | 10 / 10 | — | 10 / 8 * | 9 / 10 | 9 / 10 |
| 2600 | — | — | **fail** | 10 / 10 | 10 / 10 | — | **fail** | 9 / 10 | 9 / 10 |
| 2633 | — | — | **fail** | 9 / 10 | 9 / 10 | — | **fail** | 9 / 10 | 9 / 10 |
| 2666 | — | — | — | 8 / 10 | 9 / 10 | — | — | 9 / 10 | 8 / 10 |

- **fp0 and fp1 both reach 2666 MT/s** with the bank of fp2 or fp3, so both PLLs lock with an output of 5333.
- **With the same words, fp0 and fp1 behave the same.** They pass and fail at the same rates, and at 96 common points the windows differ by 1 step at most.

### The limits, in the order they appear

1. **tRFC** (`+0x394`). With its own bank fp0 passes 5 of 5 at 1600 and fails 10 of 10 at 1633 and 10 of 10 at 1666, with good windows and wrong data. The `+0x394` word of fp1 alone takes it to 2033. In time, 168 clocks are 210 ns at 1600 and 206 ns at 1633.
2. **Most likely tRFC again.** fp1 with its own bank, and fp0 with the tRFC of fp1, both pass at 2033 and fail at 2066, again with good windows and wrong data. The eight words of fp3, tRFC among them, remove this limit. The word was not isolated here, but fp2 and fp3 stop at the same time (217 ns) and changing tRFC alone fixes them (log 062). fp0 passing at 210 ns is not explained.
3. **CL16 WL8.** With the timings of fp3 both points pass up to 2566 and fail at 2600 during write training (stage 8, `phy 0x8`). From 2500 up some points needed the second attempt.
4. **CL26 WL12** reached the highest rate tried with no failure.

**The windows do not show limits 1 and 2.** Only the data check does.

### The hang of run 3

fp0 at 2133 with own + tRFC stopped the board after the eye, before the result line. That set had already failed at 2066 and 2100. A wrong pointer that led the chase to an address that never answers would explain it, but this was not proven. Since run 4 the chase is skipped when the data check finds errors.

## What this suggests above 2666

Measured in log 062: with their own banks fp3 fails at 2766 and fp2 at 3100, both because of tRFC. The PLLs have room, since 3200 at fp2 or fp3 needs an output of 3200.

## Conclusion

The limit of fp0 and fp1 is in their timing banks. A frequency point is a PLL, a divider and a bank, and with the right bank all four points train up to 2666 on this board.

Not covered:

- the 16 GiB board, Linux at any of these rates, and the standalone firmware;
- repetition: most points ran once or twice, at one temperature;
- a test of the second limit with only the tRFC changed;
- any rate above 2666 (log 062).

## Documentation updated

- `docs/firmware/notes.rst` — rates outside the table, order of the limits
- `docs/hardware/clocks-and-pmu.rst` — highest PLL output seen
- `README.md`
- log 060 — cause of the fp0 failure at 1633

`docsClean` was not changed.
