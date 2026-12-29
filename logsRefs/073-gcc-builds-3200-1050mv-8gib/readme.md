<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 073 — GCC builds at 3200 MT/s with a core of 1.05 V, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** the load of log 072 at 3200 MT/s with the core at 1.05 V, the limit of the K1 design guide, and with a new training each time.
- **Hypothesis / claim tested:** 1.05 + 1.90 V, clean in two boots of 40 s in log 071, also compiles without errors after every training.
- **Firmware:** the test-only training terminal of log 068. No change in this firmware or in the driver.
- **Configuration:** as the 3200 runs of log 072, except the core voltage: Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank, fp2, CL32, DMI centred, RX Vref step 4, VDD2 1.10 V, VDD1 1.90 V, CPU 1.6 GHz, CCI-550 at 819.2 MHz, Linux 7.4.0.

> VDD1 at 1.90 V is above its normal 1.80 V, and 1.05 V is above the 0.90 V that the SPL normally uses.

## Procedure

`gccboots.sh`, three times: training, Linux boot, two full U-Boot builds with the native GCC 16.2.1 (`gccloop.sh` of log 072), then `mt.c` of log 064 for 25 s over 6000 MiB. The SHA-256 of all 821 files is compared with the 2666 reference of log 072.

## Result

| Boot | Training window | Builds | Failed | Files that differ from 2666 | Time per build | Memory test |
|---|---|---|---|---|---|---|
| 1 | 9 | 2 | 0 | 0 of 821 | 200.1, 199.7 s | 19 passes, 0 wrong |
| 2 | 9 | 2 | 0 | 0 of 821 | 200.4, 199.4 s | 19 passes, 0 wrong |
| 3 | 9 | 2 | 0 | 0 of 821 | 203.1, 201.7 s | 19 passes, 0 wrong |

- No compiler crash and no kernel fault. The regulators read 1.05 V and 1.90 V after the builds.
- The six builds are 20 minutes of load.
- The build time changes by about 3 s from boot to boot. The 201 to 202 s at 1.10 V (log 072) are inside this range, so the core voltage does not change the speed.

## Conclusion

The hypothesis is **confirmed for three trainings**. With log 071, 1.05 + 1.90 V is clean in five boots out of five. The core stays inside the design guide, so this is the better pair for 3200 than 1.10 + 1.90 V, unless the GPU runs at 1 GHz, which needs 1.10 V.

Not covered: hours of load, the temperature, the GPU, a VDD1 of 1.80 V (it fails at this core voltage, log 071), and the 16 GiB board.

## Files

- `runs.log` — trainings, regulators, builds and memory tests
- `terminal.log.gz` — serial log, without the files sent as base64
- `gccboots.sh` — the three boots

## Documentation updated

- `docs/firmware/notes.rst` — lowest voltages in Linux
