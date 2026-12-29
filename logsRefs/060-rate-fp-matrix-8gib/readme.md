<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 060 — Every rate from 716 to 2666 MT/s at every frequency point, 8 GiB board

- **Date:** 2026-12-27
- **Goal:** find out which rates train, and at which frequency points, using the PLL formula of log 059.
- **Hypothesis / claim tested:** the specification only knows 1066, 1200, 1333, 2133, 2400 and 2666 MT/s, each at one frequency point.
- **Firmware:** the training code ran inside the **mainline U-Boot SPL driver** (U-Boot 2027.01-rc5) with test-only changes. No rate was added to this firmware or to the driver. Hashes in `sha256.txt`.
- **Configuration:** Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank (`MR8=0x52`). The timing banks, IO settings and voltages are the ones the driver always uses. Everything ran from RAM over FDL; nothing was written to storage.

## Background

| Point | Clock | Bank latency (x8) |
|---|---|---|
| fp0 | PLL1 / 2 | CL16 WL8 |
| fp1 | PLL2 / 2 | CL16 WL8 |
| fp2 | PLL1 | CL26 WL12 |
| fp3 | PLL2 | CL26 WL12 |

CL16 is specified up to 1600 MT/s and CL26 up to 2666 (limits quoted from memory, not checked against the JEDEC text), so fp0 and fp1 were tried up to 1600 and fp2 and fp3 up to 2666.

For a PLL output below 2000 the tests used `CTL2[23:16] = 0xcd` and a VCO at twice the rate, as the U-Boot clock table does for 1600 and 1800.

## Procedure

Each point runs a complete training, the independent eye at the final frequency point, a write and check of 1 MiB of address-dependent data in each rank, and a memory latency measurement (32 dependent loads per 64 bytes of code, 2^17 loads). A failed point is repeated after a boot at 2400.

1. **Sweep** (`sweep-1066-2666.log`): 1066 at fp1, 1100 to 1600 at fp0, 1366 to 2666 at fp2, 2133 also at fp3. PLL1 has the final rate from the start, so fp0 trains at half of it.
2. **Late PLL change** (`late-pll-1366-1433.log`): the rates that failed in step 1. fp0 trains with PLL1 at 2400, the DRAM moves to fp1 (PLL2), PLL1 is rewritten and locked again, and the DRAM moves to fp2.
3. **Matrix** (`matrix-716-2666.log`, `matrix-716-2666.txt`): the same method for all four points, changing the PLL that is not in use. Every point starts from fp0 at 1200. 60 rates, 176 points, one boot.

## Result

### Step 1: two failures

56 of 58 points passed. **fp2 at 1366 and 1400 failed** twice each, at `dram-init` (`rc -110`) before any training: fp0 was then at 683 and 700 MT/s. With fp0 at 716 (fp2 at 1433) it worked.

### Step 2: both fixed

fp2 at 1366, 1400 and 1433 passed 4 of 4 each, three times with the divided PLL and once with the direct one. So the failure of step 1 was fp0, not fp2. Whether fp0 trains at 700 or below after an init at a higher rate was not tried.

### Step 3: the matrix

**176 of 176 points passed at the first attempt.** Each cell is the smallest Rx / Tx window after the independent eye, and the latency in ns. A dash is a point that was not run.

| Rate | fp0 | fp1 | fp2 | fp3 |
|---|---|---|---|---|
| 716 | 32 / 36, 500 | 32 / 36, 500 | 32 / 38, 598 | 32 / 38, 570 |
| 733 | 32 / 36, 500 | 32 / 35, 500 | 32 / 38, 585 | 32 / 37, 570 |
| 766 | 32 / 34, 499 | 32 / 34, 498 | 32 / 36, 570 | 32 / 36, 570 |
| 800 | 32 / 33, 482 | 32 / 33, 485 | 32 / 35, 570 | 32 / 35, 528 |
| 833 | 31 / 32, 470 | 31 / 32, 477 | 31 / 33, 559 | 31 / 33, 500 |
| 866 | 30 / 31, 461 | 30 / 31, 465 | 30 / 32, 517 | 30 / 33, 500 |
| 900 | 29 / 29, 445 | 29 / 29, 445 | 29 / 31, 507 | 30 / 31, 492 |
| 933 | 29 / 29, 440 | 29 / 29, 445 | 29 / 30, 492 | 28 / 30, 488 |
| 966 | 29 / 27, 430 | 28 / 27, 430 | 28 / 30, 486 | 28 / 30, 483 |
| 1000 | 27 / 27, 418 | 27 / 27, 423 | 27 / 28, 477 | 27 / 29, 466 |
| 1033 | 27 / 26, 414 | 27 / 26, 414 | 27 / 28, 477 | 27 / 28, 457 |
| 1066 | 26 / 25, 405 | 26 / 25, 406 | 26 / 27, 460 | 26 / 27, 445 |
| 1100 | 26 / 24, 394 | 26 / 24, 398 | 26 / 27, 445 | 26 / 27, 445 |
| 1133 | 25 / 23, 383 | 25 / 23, 391 | 25 / 26, 445 | 26 / 26, 432 |
| 1166 | 25 / 23, 383 | 25 / 23, 383 | 25 / 26, 437 | 24 / 26, 430 |
| 1200 | 24 / 22, 373 | 24 / 22, 373 | 24 / 24, 433 | 24 / 25, 414 |
| 1233 | 24 / 21, 368 | 24 / 21, 370 | 24 / 24, 430 | 24 / 24, 414 |
| 1266 | 23 / 21, 364 | 22 / 20, 363 | 23 / 23, 414 | 23 / 23, 400 |
| 1300 | 22 / 20, 358 | 22 / 20, 356 | 22 / 22, 414 | 22 / 23, 396 |
| 1333 | 22 / 19, 352 | 22 / 19, 352 | 22 / 22, 403 | 22 / 22, 390 |
| 1366 | 21 / 19, 352 | 21 / 19, 352 | 21 / 22, 398 | 21 / 22, 383 |
| 1400 | 20 / 18, 342 | 21 / 18, 341 | 21 / 21, 383 | 21 / 21, 373 |
| 1433 | 20 / 18, 336 | 20 / 18, 341 | 20 / 20, 383 | 20 / 20, 372 |
| 1466 | 19 / 18, 336 | 19 / 18, 339 | 19 / 20, 383 | 20 / 20, 369 |
| 1500 | 19 / 16, 333 | 19 / 16, 336 | 19 / 19, 376 | 19 / 19, 365 |
| 1533 | 18 / 16, 328 | 18 / 16, 331 | 18 / 19, 373 | 18 / 19, 352 |
| 1566 | 18 / 16, 325 | 18 / 16, 325 | 18 / 19, 367 | 18 / 19, 352 |
| 1600 | 18 / 16, 320 | 18 / 16, 320 | 18 / 18, 352 | 18 / 18, 352 |
| 1633 | — | — | 17 / 18, 352 | 17 / 18, 342 |
| 1666 | — | — | 16 / 17, 352 | 17 / 17, 341 |
| 1700 | — | — | 17 / 17, 344 | 16 / 17, 341 |
| 1733 | — | — | 16 / 16, 341 | 15 / 17, 336 |
| 1766 | — | — | 16 / 16, 341 | 16 / 16, 336 |
| 1800 | — | — | 15 / 16, 337 | 16 / 16, 331 |
| 1833 | — | — | 15 / 16, 336 | 15 / 16, 320 |
| 1866 | — | — | 15 / 15, 336 | 14 / 15, 321 |
| 1900 | — | — | 14 / 15, 326 | 14 / 15, 320 |
| 1933 | — | — | 14 / 14, 320 | 14 / 14, 320 |
| 1966 | — | — | 14 / 14, 320 | 13 / 14, 312 |
| 2000 | — | — | 14 / 14, 320 | 13 / 14, 310 |
| 2033 | — | — | 13 / 14, 320 | 13 / 14, 310 |
| 2066 | — | — | 13 / 14, 320 | 13 / 13, 310 |
| 2100 | — | — | 13 / 13, 311 | 12 / 13, 305 |
| 2133 | — | — | 12 / 13, 310 | 12 / 13, 302 |
| 2166 | — | — | 12 / 13, 314 | 12 / 13, 301 |
| 2200 | — | — | 12 / 13, 310 | 12 / 12, 302 |
| 2233 | — | — | 12 / 12, 310 | 11 / 12, 302 |
| 2266 | — | — | 11 / 12, 302 | 11 / 12, 293 |
| 2300 | — | — | 11 / 11, 301 | 11 / 11, 289 |
| 2333 | — | — | 11 / 11, 300 | 11 / 11, 289 |
| 2366 | — | — | 11 / 11, 296 | 11 / 11, 289 |
| 2400 | — | — | 10 / 11, 293 | 10 / 11, 289 |
| 2433 | — | — | 10 / 11, 289 | 10 / 11, 287 |
| 2466 | — | — | 10 / 11, 294 | 10 / 11, 289 |
| 2500 | — | — | 10 / 11, 293 | 10 / 11, 289 |
| 2533 | — | — | 10 / 10, 289 | 10 / 10, 279 |
| 2566 | — | — | 9 / 10, 289 | 10 / 10, 279 |
| 2600 | — | — | 10 / 10, 289 | 9 / 10, 278 |
| 2633 | — | — | 9 / 10, 289 | 9 / 10, 279 |
| 2666 | — | — | 9 / 10, 280 | 9 / 10, 273 |

`matrix-716-2666.txt` also has the PLL words and the windows before the eye.

- **The formula holds for PLL2**, which had not been changed before.
- **The window depends on the rate, not on the point.** At the same rate the four points are within a few steps of each other.
- **fp3 is faster than fp2** at 56 of 60 rates, 11 ns on average, and never slower. Its bank has shorter timings.
- **fp0 and fp1 are equal** in window, and in latency within 8 ns.
- Latency moves in steps, so it confirms the trend and not the exact rate of each point.

### fp0 at 1633: trained, then returned wrong data

After the matrix the image tried fp0 above 1600. At 1633 the training and the eye passed (windows 17 / 15), and then the latency test read a wrong pointer and the SPL stopped with a load access fault. The result of the 1 MiB check was not printed. fp1 above 1600 did not run. The cause was not isolated here. Log 061 found it: the tRFC of the fp0 bank.

**A rate that trains is not proven to work.**

## tRFC of each bank

`ddr+0x394[15:0]` is inferred to be tRFC. In every bank it gives about 280 ns at one rate, which suggests the rate the bank was made for:

| Point | Value | 280 ns at | At the highest rate tried |
|---|---|---|---|
| fp0 | 168 | 1200 | 210 ns at 1600 |
| fp1 | 224 | 1600 | 280 ns at 1600 |
| fp3 | 299 | 2133 | 224 ns at 2666 |
| fp2 | 337 | 2400 | 253 ns at 2666 |

fp2 at 2666 is in use today and passes the Linux soaks.

## Conclusion

On this board every rate from 716 to 2666 MT/s, in steps of about 33, can be trained. By bank timings and latency, the best candidates are fp1 up to 1600, fp3 from 1633 to 2133 and fp2 above that.

Not covered:

- **Linux at any of the new rates.** This is training and a short check only, one run per point;
- the 16 GiB board, and the standalone firmware;
- values between the steps, and rates below 716;
- fp0 and fp1 above 1600, except the failure above (done in log 061);
- refresh below 1066: the interval registers (`+0x380` to `+0x388`) are the same for every rate and their unit is unknown. If they count DRAM clocks, the interval gets too long at low rates, and these tests would not show it.

## Documentation updated

- `docs/hardware/clocks-and-pmu.rst` — PLL2, the divided mode, changing the idle PLL
- `docs/firmware/notes.rst` — rates outside the table
- `README.md`

`docsClean` was not changed.
