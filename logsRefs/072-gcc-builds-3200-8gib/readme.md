<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 072 — GCC builds at 3200 MT/s, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** a real load, longer than the 40 s memory test, at 3200 MT/s with a core of 1.10 V and VDD1 at 1.90 V.
- **Hypothesis / claim tested:** this pair, not run before but above a clean one in log 071 (1.10 + 1.85 V), compiles without errors.
- **Firmware:** the test-only training terminal of log 068. No change in this firmware or in the driver.
- **Configuration:** Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank. 3200: fp2, CL32, all timings scaled, `rxodt=5 rxdrv=5 socodt=6`, DMI centred, RX Vref step 4. Reference: 2666, fp2, CL26, DMI centred, VDD1 1.80 V. Both: core 1.10 V, VDD2 1.10 V, CPU 1.6 GHz, CCI-550 at 819.2 MHz, Linux 7.4.0, root on the eMMC mounted read-only.

> A core voltage of 1.10 V is above the maximum of the K1 datasheet, and VDD1 at 1.90 V is above its normal 1.80 V. They were set for these tests only.

## Procedure

`gccloop.sh`: the whole U-Boot (`spacemit_k1_defconfig`: host tools, `u-boot` and `spl/u-boot-spl.bin`) is built with the native GCC 16.2.1 and `make -j8`. Sources and output are in RAM (tmpfs). The output folder is deleted before each build.

With a fixed `SOURCE_DATE_EPOCH` and the same folders, the output has to be the same every time. The SHA-256 of all 821 objects, archives and images is compared with the first build. A wrong bit can therefore show as a failed build, a compiler crash or a different file. The 2666 builds tell whether the first build itself was right.

Each rate ran in one boot, with one training. After the last 3200 build, `mt.c` of log 064 ran for 25 s over 6000 MiB in the same boot.

## Result

| Rate | Core + VDD1 | Builds | Failed | Files that differ | Compiler or kernel faults | Time per build |
|---|---|---|---|---|---|---|
| 3200 | 1.10 + 1.90 V | 8 | 0 | 0 of 821 | 0 | 201.2 to 202.4 s |
| 2666 | 1.10 + 1.80 V | 2 | 0 | 0 of 821 | 0 | 205.0 to 205.3 s |

- The files are the same at both rates (hash of the list `89ba4d274e04170c`).
- The eight builds are 27 minutes of load.
- Memory test after them: 19 passes, 0 wrong words.
- The regulators read 1.10 V and 1.90 V before and after.

3200 shortens this build by about 1.6 %. Much of a compiler's work stays in the caches, so this build gains far less than the read bandwidth does.

## Conclusion

The hypothesis is **confirmed for one training**: 8 of 8 builds without an error. This makes 3200 at 1.10 + 1.90 V the pair with the longest clean run so far, not a proven stable one.

Not covered: other trainings (logs 068 and 071 show that results can change from boot to boot), hours of load, the temperature (Linux has no sensor driver for it here), the GPU, and the 16 GiB board.

## Files

- `runs.log` — trainings, regulators and one line per build
- `terminal.log.gz` — serial log of both boots, without the source files sent as base64
- `gccloop.sh` — the build loop

## Documentation updated

- `docs/firmware/notes.rst` — lowest voltages in Linux
