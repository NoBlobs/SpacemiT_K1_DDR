<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 062 — fp2 and fp3 from 2666 to 3200 MT/s, 8 GiB board

- **Date:** 2026-12-27
- **Goal:** find how far fp2 and fp3 go above 2666 MT/s, and which timings stop them.
- **Hypothesis / claim tested:** as in log 061, tRFC (`+0x394`) is the first limit, and the rate can rise when it is kept constant in ns.
- **Firmware:** the training code ran inside the **mainline U-Boot SPL driver** (U-Boot 2027.01-rc5) with test-only changes. No rate and no timing was changed in this firmware or in the driver. Hash in `sha256.txt`.
- **Configuration:** Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank (`MR8=0x52`). CL26 WL12 and the voltages are the ones of 2666 at every rate. Everything ran from RAM over FDL; nothing was written to storage.

## Timing sets

| Set | Number in the log | Words of the bank under test |
|---|---|---|
| own | 0 | unchanged |
| own + tRFC | 5 | own, with `+0x394` at 253 ns: 337 clocks at 2666, 405 at 3200. `[23:16]` is half of it, as in every bank |
| fp2 words | 3 | the fp2 bank in fp3 (fp3 only) |
| all scaled | 6 | the fp2 bank with the fields below multiplied by rate / 2666, rounded up |

Fields scaled in the last set: `+0x38c[23:16]`; `+0x390[31:16]` and `[7:0]`; `+0x394`; both halves of `+0x398`; `+0x39c` bytes 0 to 2; `+0x3a8[7:0]`; and every byte of `+0x3a0`, `+0x3ac` and `+0x3b0`. That these fields are plain times is an inference from the four banks. The words were read back after each point.

| Rate | `+0x38c` | `+0x390` | `+0x394` | `+0x398` | `+0x39c` | `+0x3a0` | `+0x3a8` | `+0x3ac` | `+0x3b0` |
|---|---|---|---|---|---|---|---|---|---|
| 2666 | `0x00430000` | `0x05350028` | `0x80a90151` | `0x017f017f` | `0x00141414` | `0x07140a0a` | `0x00000213` | `0x36541838` | `0x1c180a18` |
| 3200 | `0x00510000` | `0x06400030` | `0x80cb0195` | `0x01cc01cc` | `0x00181818` | `0x09180c0c` | `0x00000217` | `0x41651d44` | `0x221d0c1d` |

## Procedure

The method and the trap guard are those of log 061. Each point runs a complete training, the independent eye, a write and check of 1 MiB per rank, and a pointer chase in each rank, which is skipped when the data check finds errors. A failed point is repeated once, after a boot at 2400. A set is dropped after two rates in a row without a pass.

## Result

107 runs in one boot, 12 control boots with no failure. Smallest Rx / Tx window after the independent eye, and the latency in ns. "—" was not run, "*" passed at the second attempt only.

| Rate | fp2 own | fp2 own + tRFC | fp2 all scaled | fp3 own | fp3 own + tRFC | fp3 with fp2 words | fp3 all scaled |
|---|---|---|---|---|---|---|---|
| 2666 | 9 / 10, 289 | 9 / 10, 282 | 9 / 10, 281 | 9 / 10, 279 | 9 / 10, 278 | 9 / 10, 281 | 8 / 10, 289 |
| 2700 | 9 / 10, 279 | 9 / 10, 279 | 9 / 10, 285 | 9 / 10, 273 | 9 / 10, 273 | 9 / 10, 285 | 9 / 10, 289 |
| 2733 | 9 / 10, 279 | 9 / 10, 279 | 9 / 9, 283 | 9 / 9, 273 | 9 / 10, 273 | 9 / 9, 279 | 9 / 10, 289 |
| 2766 | 9 / 9, 281 | 9 / 9, 279 | 9 / 9, 279 | **fail** | 9 / 9, 270 | 9 / 9, 281 | 9 / 9, 279 |
| 2800 | 9 / 9, 278 | 9 / 9, 278 | 9 / 9, 279 | **fail** | 9 / 9, 269 | 9 / 9, 278 | 9 / 9, 279 |
| 2833 | 8 / 9, 274 | 9 / 9, 274 | 8 / 9, 279 | — | 9 / 9, 268 | 8 / 9, 273 | 9 / 9, 279 * |
| 2866 | 8 / 9, 273 | 9 / 9, 273 | 8 / 9, 279 | — | 9 / 9, 268 | 8 / 9, 273 | 9 / 9, 279 |
| 2900 | 9 / 9, 273 | 8 / 9, 273 | 8 / 9, 279 | — | 9 / 9, 266 | 8 / 9, 273 | 8 / 9, 279 |
| 2933 | 8 / 9, 270 | 8 / 9, 270 | 8 / 9, 279 | — | 8 / 9, 264 | 8 / 9, 270 | 8 / 9, 279 |
| 2966 | 8 / 9, 268 | 8 / 9, 268 | 8 / 9, 273 | — | **fail** | 8 / 9, 268 | 8 / 9, 273 |
| 3000 | 8 / 9, 268 | 8 / 8, 268 | 8 / 9, 273 | — | **fail** | 8 / 8, 268 | 8 / 8, 273 |
| 3033 | 8 / 8, 266 | 7 / 8, 266 | 7 / 8, 273 | — | — | 8 / 8, 266 | 7 / 8, 273 |
| 3066 | 7 / 8, 265 | 7 / 8, 266 | 8 / 8, 273 | — | — | 7 / 8, 265 | 8 / 8, 273 |
| 3100 | **fail** | 7 / 8, 263 | 7 / 8, 269 | — | — | **fail** | 7 / 8, 269 |
| 3133 | **fail** | 6 / 8, 263 * | 7 / 8, 273 | — | — | **fail** | 7 / 8, 273 |
| 3166 | — | 7 / 8, 263 | 7 / 8, 272 | — | — | — | 7 / 8, 273 |
| 3200 | — | 7 / 8, 262 | 7 / 8, 269 | — | — | — | 7 / 7, 269 |

- **Both points reach 3200 MT/s**, the highest rate tried, with the timings scaled.
- **fp2 with all timings scaled passes all 17 rates at the first attempt.** fp3 with the same set needed one second attempt, at 2833.
- **tRFC is the first limit.** fp3 fails at 2766 and fp2 at 3100, with good windows and wrong data, and changing `+0x394` alone removes both failures.
- **fp3 has another limit at 2966.** With its tRFC corrected it fails there and at 3000, and the fp2 words pass. The timing behind it was not isolated.
- fp2 with only the tRFC corrected reaches 3200, but failed write training once at 3133.
- The latency at fp2 falls from 281–289 ns at 2666 to 262–269 ns at 3200.

### The tRFC limit

| Point | Clocks | Highest pass | First failure |
|---|---|---|---|
| fp1 (log 061) | 224 | 220.4 ns at 2033 | 216.8 ns at 2066 |
| fp3 | 299 | 218.8 ns at 2733 | 216.2 ns at 2766 |
| fp2 | 337 | 219.8 ns at 3066 | 217.4 ns at 3100 |
| fp0 (log 061) | 168 | 210.0 ns at 1600 | 205.8 ns at 1633 |

Three points stop at the same time, near 218 ns. So the failure of fp1 at 2066 in log 061, first attributed to another timing, is most likely tRFC too. **fp0 is an exception that is not explained**: it passes at 210 ns.

## Conclusion

On this board the fp2 bank, with its timings kept in ns, trains up to 3200 MT/s at the voltages of 2666. **This does not show that 3200 is stable.**

Not covered:

- Linux and long memory tests at any rate above 2800 (log 059 ran 2800 with the unchanged fp2 bank);
- the 16 GiB board, and the standalone firmware;
- repetition: one boot, one passing run per point, one temperature;
- CL26 WL12 is specified up to 2666 MT/s (limit quoted from memory). The latency set for 3200 was not tried;
- rates above 3200.

## Documentation updated

- `docs/firmware/notes.rst` — rates outside the table, limits of a bank
- `README.md`
- log 061 — the second limit and the estimate above 2666

`docsClean` was not changed.
