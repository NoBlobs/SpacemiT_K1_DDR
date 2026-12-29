<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 095 — `OVERRIDE` switch, fp0 override and `SHELL_LIMIT_MIN_CCI` of the U-Boot driver, 16 and 8 GiB boards

- **Date:** 2026-12-29
- **Goal:** test the options added to the U-Boot driver after log 094, with one build of the final code.
- **Hypothesis / claim tested:** values of `OVERRIDE_*` are used only with `CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE=y`; 0 in `OVERRIDE_FP` is fp0; the CCI has a lowest limit too.
- **Configuration:** two Banana Pi BPI-F3, 16 GiB Micron and 8 GiB Samsung, LPDDR4X x8, 2 ranks. SPL from the eMMC, `SHELL=3`, `SHELL_LIMIT_MAX_VDD=1160`. One start for each build on each board.

## Builds (on the PC)

| Options | SPL |
|---|---|
| defaults | 141042 bytes, `1aa2291cd0ac9fb2`, the same as before the change |
| 3200 MT/s values written, `OVERRIDE` off | **the same file as the defaults** |
| the same values, `OVERRIDE=y` | 145946 bytes, `7044184021880e04`, the same as when the values alone turned it on |

With `OVERRIDE=y`, a 0 written by hand in `OVERRIDE_RATE` becomes 2666: Kconfig puts the default back, with no message. This was checked with Kconfig only.

## Result (both boards the same)

| Build | Test | Result |
|---|---|---|
| `x6`: 3200 MT/s CL32, 1.05 + 1.90 V, `SHELL_LIMIT_MIN_CCI=614` | `cci 491` / `cci 614` | refused, `cci is limited to 614..819` / works |
| | training after `quit` | 3200 (fp2), CL32, 0 wrong words |
| | Linux | 8 cores, 16 of 16 copies of 300 MiB equal |
| `x7`: 1333 MT/s, `FP=0` | training after `quit` | 1333 (fp0), CL26, 0 wrong words |
| | Linux | 8 cores, 16 of 16 equal |
| `v28`: no override | `cci 1000` | refused, `cci is limited to 491..819` |
| | `train rate=1200 fp=0`, `native 2666` | PASS |
| | `stress 20 core=8` at 2666, CPU 1600, CCI 819 | 0 wrong words, 9.0 GB/s |
| | Linux at 2666 | 8 cores, 16 of 16 equal |

`v28` stays on both boards.

## Limits of this test

- One start for each case, and about a minute of load: it shows that the options work, not that a rate is stable. For limits, see log 094.
- The first memory check at 3200 counted messages of the shell too ("23 of 16"). Its result is not used; it was repeated with `memt.py`.

## Files

`results.txt`: output of the boards. `ov.py`, `memt.py`: the test scripts.
