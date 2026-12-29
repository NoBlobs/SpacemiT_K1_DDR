<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 059 — PLL word formula, and 2600 to 2800 MT/s on the 8 GiB board

- **Date:** 2026-12-27
- **Goal:** find out whether the DDR PLL can be set to rates other than the two PLL1 settings in the specification, and whether the 8 GiB board trains above 2666 MT/s.
- **Hypothesis / claim tested:** the specification says that PLL1 has "exactly two usable VCO settings", that there is "no general encoding", and that nothing exists above 2666 MT/s.
- **Firmware:** the training code ran inside the **mainline U-Boot SPL driver** (U-Boot 2027.01-rc5) with test-only changes. No rate was added to this firmware or to the driver. Hashes in `sha256.txt`.
- **Configuration:** Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank (`MR8=0x52`). Independent eye on. The fp2 bank, latencies, ODT, drive strength and voltages are the ones of 2666. Everything was loaded into RAM over FDL and ymodem; the kernel (`7.4.0-rc4-preempt`) was read from the eMMC and nothing was written to storage.

## The formula

```
rate (MT/s) = 48 * (N + F / 2^19)
N = CTL2[7:0]
F = CTL1[20:0], signed
```

It was found by comparing the DDR words with the K1 PLL table of the U-Boot clock driver (`drivers/clk/spacemit/clk-k1.c`), which has the same structure. PLL1 is `pmu+0x39c` / `+0x3a0`, PLL2 is `pmu+0x3a8` / `+0x3ac`.

Words that were already known:

| Words (CTL1 / CTL2) | Known as | Formula |
|---|---|---|
| `0x20238000` / `0x50dd632c` | PLL2, 2133 | 2133.0 |
| `0x203c5555` / `0x50dd6538` | PLL1, 2666 | 2666.0 |
| `0x2a200000` / `0x50dd6432` | PLL1, left by the BootROM | 2400.0 |
| `0x2a203b00` / `0x50dd6432` | PLL1, 2400 recipe | 2401.4 |
| `0x203b5555` / `0x50dd6538` | "locks the same clock" as 2666 (specification, measured) | 2660.0 |

By the formula, the `0x3b` byte of the 2400 recipe only adds 1.4 MT/s to what the BootROM left. This was not tested.

Words derived for this test:

| Rate | CTL1 | CTL2 |
|---|---|---|
| 2600 | `0x20215555` | `0x50dd6536` |
| 2700 | `0x20220000` | `0x50dd6538` |
| 2733 | `0x203f8000` | `0x50dd6539` |
| 2800 | `0x2022aaab` | `0x50dd663a` |

`CTL2[15:8]` is not explained by the formula. It grows with the rate in the known words (`0x63` at 2133, `0x64` at 2400, `0x65` at 2666); the value for each new rate is a guess from its neighbours.

## Procedure

1. **2600** (`rate-2600-8gib-*`): train 2400, 2666 and 2600 in one boot, then 8 regions from U-Boot and four Linux soaks at 2600.
2. **Ladder to 2800** (`ladder-2800-8gib-*`): train 2400, 2666, 2700, 2733 and 2800 in one boot, stopping at the first rate that falls back. Regions and soaks at 2800.

The PLL block has no frequency counter, so the clock was checked by memory latency: a pointer chase of 2^17 loads over 65 MiB, run by the SPL after each training pass. fp1 comes from PLL2, which was not changed, and serves as the control.

The probe of step 1 is invalid: it reads about 1226 ns at every frequency point. Its loop was 11 instructions long and appears to have measured instruction fetch. Step 2 uses 32 dependent loads in 64 bytes of code.

## Result

Every rate locked and trained at the first attempt, with 0 bad patterns.

### Latency and margins (step 2, one boot)

Windows are the PI minimum at fp2 before the independent eye.

| Rate | fp2 (PLL1) | fp0 (PLL1 / 2) | fp1 (PLL2 / 2, control) | Rx min | Tx min |
|---|---|---|---|---|---|
| 2400 | 292.9 ns | 374.3 ns | 407.8 ns | 10 | 10 |
| 2666 | 280.8 ns | 351.6 ns | 408.0 ns | 8 | 8 |
| 2700 | 278.7 ns | 351.6 ns | 407.7 ns | 9 | 8 |
| 2733 | 278.7 ns | 347.7 ns | 408.1 ns | 8 | 8 |
| 2800 | 273.7 ns | 341.2 ns | 407.5 ns | 8 | 8 |

A straight line in `1 / rate` fits fp2 within 1.2 ns and fp0 within 1.9 ns. The latency seems to move in steps: 2700 and 2733 are equal at fp2, 2666 and 2700 at fp0.

At 2666 the latency after the independent eye was 289.1 ns, 8 ns more than before it. The other rates did not change. The cause is unknown.

In step 1 the fp2 minimums were 10 / 10 at 2400, 9 / 9 at 2600 and 8 / 8 at 2666.

### Linux soaks

| Check | 2600 | 2800 |
|---|---|---|
| Regions | 8 distinct | 8 distinct |
| `-j 8 -m 128` | 0 errors | 0 errors |
| `-j 2 -m 1024` | 0 errors | 0 errors |
| `-j 4 -m 1536` (6 GiB) | 0 errors | 0 errors |
| `-j 8 -m 768` (6 GiB) | 0 errors | 0 errors |

Loops completed in the same time, against other boots of the same board on the same day:

| Rate | `-j 4 -m 1536` | `-j 8 -m 768` |
|---|---|---|
| 2133 (log 058) | 82 | 244 |
| 2600 | 94 | 281 |
| 2666 (two boots, logs not kept here) | 94, 94 | 287, 290 |
| 2800 | 98 | 298 |

## Conclusion

**The claim is refuted for this board.** PLL1 locks at rates outside the two settings of the specification, the clock follows the formula as far as latency can show, and the 8 GiB board trained and ran Linux at 2800 MT/s.

The latency confirms that the clock went up. It does not prove the exact value of each step.

**2800 is not a supported rate and the default stays 2666:**

- one boot, one board, soaks of a few minutes, no temperature test;
- the DRAM timings are the ones of 2666. At 2800 the 24 clocks of tRCD last 17.1 ns, below the 18 ns that LPDDR4X asks for, and CL26 is past the clock limit of its step (limits quoted from memory, not checked against the JEDEC text);
- the gain over 2666 was 3 to 4 % in loops.

Not covered:

- the 16 GiB board, and the standalone firmware;
- 2700 and 2733 in Linux;
- other rates below 2666 (for example 1600, 1866, 2200, 2300 or 2500), which the formula allows. How low the PLL still locks is unknown. For 1600 and 1800 the U-Boot clock table runs its PLL at twice the rate with `CTL2[23:16] = 0xcd` instead of `0xdd`, which looks like a divider by 2 (done later in log 060, training only);
- 2933 and 3200, which need other latencies and a new timing bank.

## Documentation updated

- `docs/hardware/clocks-and-pmu.rst` — the formula
- `docs/firmware/notes.rst` — rates outside the table
- `docs/uboot-spl/boot-interface.rst`, `README.md`

`docsClean` still says that no other PLL setting exists. It is the read-only specification and was not changed.
