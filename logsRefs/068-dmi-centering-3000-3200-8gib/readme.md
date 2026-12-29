<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 068 — centring the DMI line at 3000 and 3200 MT/s, 8 GiB board

- **Date:** 2026-12-28
- **Goal:** remove the read errors seen in Linux at 3000 and 3200 MT/s (logs 064 and 065).
- **Hypothesis / claim tested:** the errors come from the DMI line of byte 0, because each one inverts a whole byte while the read DBI is on; centring its delays removes them.
- **Firmware:** the test-only training terminal of log 063, loaded into RAM over FDL. `dm=2` adds one step after the independent eye: it sweeps the DMI delays (RX `byte+0x50`, TX `byte+0x20`) of every byte and rank and writes the middle of the window. No change in this firmware or in the driver.
- **Configuration:** Banana Pi BPI-F3, 8 GiB Samsung LPDDR4X x8 dual rank. fp2, all timings scaled, `rxodt=5 rxdrv=5 socodt=6`, RX Vref step 4. Core 1.10 V, VDD2 1.10 V, VDD1 1.95 V. Linux 7.4.0, CPU at 1.6 GHz, CCI-550 at 819.2 MHz.

> A core voltage of 1.10 V is above the maximum of the K1 datasheet. It was set for these tests only.

## Procedure

One boot per line, each with its own training. The boots with CL40 alternate between with and without the centring. In Linux `bw.c` and then `mt.c` of log 064 run: 25 passes over 6800 MiB with 8 threads, in about 40 s.

## Result

Wrong 64-bit words in 25 passes:

| Rate, CL | DMI centred | Not centred |
|---|---|---|
| 3200, CL40 | 0, 0 | 0, 6 |
| 3000, CL40 | 0, 0 | 1, **845** |
| 3200, CL32 | 0, 0 | not run here; 18 in 45 passes in log 064 |
| 3000, CL32 | 0, 0 | not run here; 12 in 39 passes in log 064 |

- **With the centring: 0 errors in 200 passes, over 8 boots.** Without it: 852 in 100 passes, over 4 boots.
- All errors are read errors that invert byte 4 of the 64-bit word, as in log 064.
- **The errors depend on the training.** The same settings gave 1 and 845 at 3000. This is why 1.10 V looked worse than 1.05 V in log 064.
- The hardware training leaves the RX DMI delay at 16 to 18, in windows that begin at 13 to 15 and are 6 to 10 steps wide. The centring moves it by 0 to 2 steps, nearly always up. Byte 0 has the narrowest window (6 to 8).
- CL40 is not needed: CL32 gives the same with the centring.

### Speed

8 threads, GB/s; latency over 1 GiB. Two boots each, DMI centred:

| Rate, CL | Read | Write | Copy | Latency |
|---|---|---|---|---|
| 3000, CL40 | 10.03, 10.08 | 9.28, 9.30 | 3.84, 3.92 | 393, 399 ns |
| 3000, CL32 | 10.17, 10.31 | 9.42, 9.38 | 4.02, 3.97 | 391, 382 ns |
| 3200, CL40 | 10.65, 10.66 | 9.86, 9.78 | 4.02, 4.09 | 381, 381 ns |
| 3200, CL32 | 10.44, 10.65 | 9.93, 9.92 | 4.21, 4.09 | 379, 372 ns |

## Conclusion

The hypothesis is **confirmed** at these rates: the DMI delay left by the hardware training is the main cause of the read errors. The independent eye of this firmware does not move the DMI delays either. At 2666 this causes no known error, but the margin of that line is not checked.

This does not make 3200 a supported rate. Not covered: runs longer than 40 s, normal voltages and drive codes, other temperatures, the 16 GiB board, and which of the two delays (RX or TX) matters. At 3600 the centring did not help (log 064); the errors there are single bits.

## Files

- `linux-runs.log` — the output of every boot
- `training.log` — result lines and DMI windows of every training

## Documentation updated

- `docs/hardware/phy.rst` — DMI line
- `docs/firmware/notes.rst` — DMI delays, rates above 3200
