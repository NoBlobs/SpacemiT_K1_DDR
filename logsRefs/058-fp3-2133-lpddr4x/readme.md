<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 058 — 2133 MT/s (fp3) on LPDDR4X, and the new fallback ladder

- **Date:** 2026-12-27
- **Goal:** find out whether fp3 (2133 MT/s) can run on LPDDR4X, and use it as a fallback step between 2400 and 1333.
- **Hypothesis / claim tested:** the specification treats 2133 on LPDDR4X as 1200 ("LPDDR4X has no fp3").
- **Firmware:** the training code ran inside the **mainline U-Boot SPL driver** (U-Boot 2027.01-rc5), which shares its tables and algorithm with this firmware. The standalone firmware with the same change was built and passed the host tests, but **did not run on a board**. Hashes in `sha256.txt`.
- **Configuration:** Banana Pi BPI-F3, LPDDR4X x8 dual rank: 16 GiB Micron (`MR8=0x58`) and 8 GiB Samsung (`MR8=0x52`). Independent eye on. Everything was loaded into RAM over FDL and ymodem; the kernel (`7.4.0-rc4-preempt`) was read from the eMMC and nothing was written to storage.

## Procedure

1. **16 GiB, specification word.** Allow fp3 on LPDDR4X, change nothing else, ask for 2133 (`spec-word-16gib-spl.log`).
2. **16 GiB, both words in one boot.** Attempt 0 with the x8 word of the specification at `ddr+0x13e4` (fp3 `0x19000a02`), attempt 1 with the fp2 word (`0x15000802`). Then 16 regions from U-Boot and four Linux soaks (`both-words-16gib-*`).
3. **New ladder, both boards.** Final code, asked for 2666, with one test-only change: the pass at fp2 always returns an error, so 2666 and 2400 fail and 2133 has to come up by itself (`ladder-16gib-*`, `ladder-8gib-*`).

## Result

### The x8 word of fp3 (16 GiB, same boot)

| fp3 `+0x13e4` | Result | PHY status | Rx min window | Tx Vref (MR14) |
|---|---|---|---|---|
| `0x19000a02` (specification) | failed at the read gate, every gate code `0x10000` | `0xc` | 0 | not trained |
| `0x15000802` (the fp2 word) | passed | `0x0` | 12 | 32 |

In the log, the number after `tx mr14 … min` is not a window: the test code printed the index of the best step there. The Tx window width was not recorded.

`ddr+0x300` reads `0x00000c18` in both the fp2 and the fp3 bank, so the latencies are the same. The other x8 word, `+0x3b4 = 0x08001400`, was not changed.

Step 1 gave the same failure on its own and the ladder of that build went down to 1200 MT/s.

### 2133 running

`CTL_FREQ 0xf0800400`, `clksel 0x3b00` (PLL2 / 1), timings read back as `CL26 WL12 tRCD20 tRP20 tRAS45 tRC68`.

| Check | 16 GiB, asked 2133 | 16 GiB, ladder | 8 GiB, ladder |
|---|---|---|---|
| Regions | 16 distinct | 16 distinct | 8 distinct |
| `-j 8 -m 128` | 0 errors | 0 errors | 0 errors |
| `-j 2 -m 1024` | 0 errors | 0 errors | 0 errors |
| `-j 4 -m 1536` (6 GiB) | 0 errors | 0 errors | 0 errors |
| `-j 8 -m 768` (6 GiB) | 0 errors | 0 errors | 0 errors |

### The ladder (both boards)

```
k1-ddr: training at 2666 MT/s (fp2) failed! Retrying at 2400 MT/s (fp2)
k1-ddr: training at 2400 MT/s (fp2) failed! Retrying at 2133 MT/s (fp3)
k1-ddr: training successful! running at 2133 MT/s (fp3)
```

(Messages of the U-Boot driver. This firmware prints `fallback A -> B MT/s`.)

## Conclusion

**The claim is refuted for these two boards.** fp3 runs on LPDDR4X; what stopped it on the 16 GiB x8 part was the `+0x13e4` word of the x8 overlay.

Changes in the code:

- fp3 `+0x13e4` of the x8 overlay is `0x15000802`;
- 2133 ends on fp3 for both memory types;
- each attempt trains fp0, fp0, fp1 and then only its own final point. Before, fp2 was always trained, so a bad fp2 also failed every slower rate;
- the ladder is 2666 → 2400 → 2133 → 1333 → 1200 → 1066.

Not covered:

- the standalone firmware with these changes, on a board;
- the specification word on the 8 GiB board;
- the steps 1333, 1200 and 1066 of the new ladder;
- the soaks are a few minutes long;
- x16 parts, whose fp3 word (`0x13000802`) is unchanged, and LPDDR4 (non-X).

## Documentation updated

- `docs/firmware/boot-sequence.rst` — rate handling, pass plan, rate fallback
- `docs/firmware/notes.rst`, `docs/firmware/tables.rst`, `docs/firmware/testing.rst`, `docs/index.rst`
- `docs/hardware/architecture.rst`, `docs/uboot-spl/boot-interface.rst`, `README.md`

`docsClean` still says that LPDDR4X has no fp3. It is the read-only specification and was not changed.
