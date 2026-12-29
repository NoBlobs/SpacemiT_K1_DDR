<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 085 — The two corrections of the independent eye, on both boards

- **Date:** 2026-12-28
- **Goal:** correct the two defects of log 084 in the firmware and in the U-Boot driver, and test them on the boards.
- **Hypothesis / claim tested:** the false window of the RX Vref search is one burst of old data that comes back at every delay. Then a search over two bursts with different data cannot be deceived by it.
- **Configuration:** two Banana Pi BPI-F3, 16 GiB (MR8 0x58) and 8 GiB (MR8 0x52), LPDDR4X x8 dual rank. Normal voltages (core 0.90 V, VDD2 1.10 V, VDD1 1.80 V). Everything loaded over FDL and run from RAM.

## Corrections

Both in `src/lib/k1_ddr_eye.c`, and the same in the U-Boot driver:

1. `k1_eye_train_byte()` writes all the 1024 words that the edge check reads, not only the first 64.
2. The RX Vref search measures the window with 32 words (128 bytes, two bursts with different data) instead of 16 (one burst).

This replaces the proposal of log 084 to refuse a step where every delay passes: at 733 MT/s a real window can be that wide.

## Procedure

1. On the PC: a model of each defect and a test for each. The old code fails both tests, the new one passes.
2. Test terminal v5: the corrected search, which also measures every step with one burst, as before, and prints when that is more than 3 delays wider. 20 trainings per point where the false window was seen, 3 at other rates.
3. The U-Boot driver with the corrections (v2027.01-rc5, 2666 asked, debug lines on), two starts per board. The firmware with the corrections as `ddr_fw.bin`, one start per board.
4. After each of those starts, one value written and read back in 16 regions (16 GiB) or 8 regions (8 GiB).
5. After the second start of the driver, Linux from RAM with the memory test (2, 4 and 8 processes).

## Result

### Terminal: every training passes

| Board | Rate | Trainings passed | With a false window of 32 | Old search would have taken it |
|---|---|---|---|---|
| 16 GiB | 2800 fp2, CL22 and CL32 | **40 of 40** | 6 | 6 |
| 16 GiB | 733, 2400, 2666, 3000 | 14 of 14 | 0 | 0 |
| 8 GiB | 2833 fp3 CL22, 2800 fp2 CL32 | **40 of 40** | 0 | 0 |
| 8 GiB | 733, 2400, 2666, 3000 | 14 of 14 | 0 | 0 |

- In the 6 trainings the one-burst search saw 32 at steps 13, 14 and 15, and **the two-burst search saw 0 at the same steps**. In log 084 every training that took such a step failed.
- 6 of 40 is the rate of failures to expect without the correction at 2800. All 40 passed.
- Smaller false windows, 4 to 8 with one burst and 0 to 4 with two, are common at the ends of the Vref range (step 0, 11 and 12), on both boards and also at 2400 and 2666. They were never the widest, so they did no harm.
- On the 16 GiB board 960 of 960 words were wrong before the fill, as in log 084. On the 8 GiB board none was, so defect 1 did not affect it.

### Driver and firmware at 2666

| | 16 GiB | 8 GiB |
|---|---|---|
| Driver, trained at the first rate | 2 of 2 | 2 of 2 |
| RX DQ windows at 2666 | 8 to 10, every line | 6 to 9, every line |
| Firmware, up to the U-Boot prompt | 1 of 1 | 1 of 1 |
| Regions read back | 16 of 16, three starts | 8 of 8, three starts |
| Linux memory test, driver | 0 errors | 0 errors |

## Conclusion

**Confirmed.** Two bursts remove the false window, and the RX DQ delays of the 16 GiB board are now centred by the production driver. That old data comes back when there is no read strobe fits everything seen, but the path it takes stays `[inferred]`.

Not covered:

- The false window of 32 did not appear on the 8 GiB board in these 40 trainings, so there the second correction was only shown to do no harm.
- The firmware prints nothing in the normal build: its windows were not seen, only that it starts and that the memory reads back. It was not run with Linux.
- The host tests ran natively. The RISC-V build of the tests compiles, but `qemu-riscv64` was not on the PC, so it did not run.
- The driver of the `next` series was only compiled.
- No long run in Linux, and none above 2666 on the 16 GiB board.

## Files

- `results.txt` — result of every training, false windows and regions read back
- `terminal-*.log.gz`, `driver-*.log.gz`, `firmware-*.log.gz`, `linux-*.log.gz` — serial logs. In those of the 16 GiB board the USB serial adapter repeats lines
- `fdl16.sh`, `fdl8.sh`, `edit_vref2.py`, `vref2_count.py` — scripts and the change of the terminal

## Documentation updated

- `docs/firmware/notes.rst` — both defects, now corrected
- `docs/firmware/training-pass.rst` — what the searches write and read
- `docs/firmware/testing.rst` — the new knobs of the model and the number of mutants
- `docs/overclocking/memory.rst` — the 16 GiB board
- `logsRefs/084-eye-defects-16gib/readme.md` — pointer to this log
