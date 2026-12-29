<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 091 — MR4 and the DQS oscillator (MR18/MR19) read through the K1 controller, 16 and 8 GiB boards

- **Date:** 2026-12-29
- **Goal:** know if the K1 can read what the DRAM tells about its temperature (MR4) and its delay drift (DQS oscillator).
- **Hypothesis / claim tested:** a mode register read works for MR4; a command port of the controller can start the oscillator.
- **Configuration:** two Banana Pi BPI-F3, 8 GiB Samsung and 16 GiB Micron, LPDDR4X x8, 2 ranks, trained at 2666 unless said. U-Boot driver shell with two test commands (`test-spl.diff`, not in the patch series), started from the eMMC. Nothing used the DRAM during the reads.

## Procedure

`mr4.py` reads the mode registers and tries the unknown bits of `USER_0` (`ddr+0x20`), alone and in pairs. `osc2.py` tries the ports `0x20`, `0x24` and `0x28` with the MPC codes 0x4b and 0x4d, then pairs of bits of `MISC` (`ddr+0x28`), then reads MR4 after 240 s of memory load in Linux. `osc3.py` repeats the oscillator 40 times for each supply voltage and rate. `osc4.py` follows it for 5 minutes after 150 s of load.

## Result

**MR4** reads 1 on the 8 GiB board and 2 on the 16 GiB one, the same in every rank and channel; `MR_DATA` has the value of the second die of the channel in bits 15:8. It did not change after the load, but the first read was 98 to 107 s later, because of the restart. So it is not shown that it follows the temperature.

**The oscillator starts with bit 21 of `MISC`:** `ddr+0x28 = 0x13200000`, `0x11200000` for rank 0. MR18 (low byte) and MR19 (high byte), 0 before, then have the count. No bit of `USER_0` does it. The apparent hits on port `0x20` in `osc2-*.txt` are false: the low bits of 0x4b and 0x4d are the DRAM init and self-refresh commands, and the reads fail after them.

Count of die 0 at 2666, 40 readings for each point. The median is used on the 8 GiB board and the highest value on the 16 GiB one, for the reason below:

| VDD2 | 1060 mV | 1100 mV | 1170 mV |
|---|---|---|---|
| 8 GiB, median | 773 | 799 to 801 | 848 |
| 16 GiB, highest | 1042 | 1075 to 1078 | 1125 |

- VDD1 from 1700 to 1950 mV and the core at 900 or 1050 mV change nothing visible.
- **The time that the count runs is not constant.** On the 8 GiB board most counts are near 800 and some near 1300. On the 16 GiB board they go from 14 to 1078. All the dies change together: the ratio of two dies stays within 0.06 %. The cause is `[open]`.
- The ratio of the two dies of a channel changes with VDD2 too: 0.9865, 0.989, 0.9932 on the 16 GiB board.
- **No change with the temperature was seen:** the median of the 8 GiB board is 799 before the load and 800 to 802 from 98 to 308 s after it. The DRAM had cooled for at least 98 s, and its temperature was not measured.

The boards then got the SPL of log 090 again, with 0 wrong words in 61 s of memory test in Linux.

## Conclusion

Confirmed: both can be read. The oscillator follows VDD2 at about 0.09 % for each mV on the 8 GiB board. Its use to follow the drift needs a count over a known time. Not tried: reading with Linux running, where a 16 GiB part needs MR21 again after each read (log 057), and a reading while the DRAM is hot.

## Documentation updated

- `docs/hardware/mode-registers.rst` — MR4 and the oscillator
