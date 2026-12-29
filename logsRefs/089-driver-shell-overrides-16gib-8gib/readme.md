<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 089 — Shell and overrides as options of the U-Boot driver, 16 and 8 GiB boards

- **Date:** 2026-12-28 and 2026-12-29
- **Goal:** check patches 4 and 5 of the U-Boot series, `CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE_*` and `CONFIG_SPL_SPACEMIT_K1_DDR_SHELL`, on both boards.
- **Hypothesis / claim tested:** they train like the earlier `testing_driver` (logs 066 to 088), and with the defaults they change nothing.
- **Configuration:** two Banana Pi BPI-F3, 8 GiB Samsung and 16 GiB Micron, LPDDR4X x8 dual rank. U-Boot v2027.01-rc5, (a) to (d) loaded into RAM: SPL over USB, `u-boot.itb` over the UART; (e) from the eMMC. **Linux ran only at 2666 MT/s, in (e).**

## Procedure

`shtest.py`, the same on both boards: (a) commands, limits, `quit`; (b) watchdog, 2800 to 3400 MT/s, `continue 200`; (c) an SPL with overrides for 3200 MT/s, core 1.10 V, VDD1 1.90 V; (d) an SPL with overrides that cannot work (3200 MT/s with CL10). `results-*.txt` has the three runs in order.

## Result

- **With the defaults the SPL is identical, byte by byte**, to the one without the two patches (140362 bytes), with patch 4 alone and with both. With the shell it has 150162 bytes.
- (a) passed on both: refused values, `native` 2400, 2133 and 1200, `train` at 1066 fp0, 2000 fp1, 2666 fp2 and fp3, timing words equal to those of `testing_driver`, `quit` to the U-Boot prompt.
- (b) **stopped in the first run, by a defect of the shell and not of the memory:** `mem=16` takes about 25 s and the test had set `wdt 20`. The check now tells the watchdog at each MiB. In the second run all passed: 2800, 3000, 3200, 3300 and 3400 MT/s with 0 wrong words, `continue 200` at 3200 MT/s to the U-Boot prompt, restart after 200 s.
- (c) passed twice on both: 3200 MT/s, CL32, to the U-Boot prompt.
- (d) passed three times on both: the failure is seen, the voltages go back to normal, and the board runs at 2666 MT/s.

After the second run the loop of the memory check was rewritten, because the correction had made it slower, and two messages of (d) were corrected. Of this last version, (d) ran from RAM and the shell from the eMMC, in (e).

(e) On the word of the owner, the last version (`SHELL=3`, `SHELL_LIMIT_MAX_VDD=1160`, SHA-256 of the signed SPL `9f4dc046570a1dbe4d7b37e573c3b0962678793ffa1b0c65f2fba0c33d59a187`) was written to the SPL slot of eMMC boot0 of both boards, from their Linux, and read back. `v6check.py` restarted them. On both: 2666 and 3200 MT/s with 0 wrong words; **20 MiB in each rank with `wdt 20` took 32 s and was not cut**; `quit` went back to normal voltages and 2666 MT/s, and Linux started. The 8 GiB board also started once without a key.

## Conclusion

Confirmed. Linux with a training of the new shell was not run.

## Documentation updated

- `docs/uboot-driver/` — shell, overrides, limits, messages
