<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 057 — 16 GiB freeze: MR21 must be the last mode register access

- **Date:** 2026-12-27
- **Goal:** find why Linux freezes on the 16 GiB board when the mainline SPL runs our DDR code (040–054), and check the fix.
- **Hypothesis / claim tested:** the freeze is memory aliasing left behind by our firmware, not the mainline boot environment as 055 concluded.
- **Firmware:** before the fix, commit `d896b08` (firmware 1.0). After it, working tree on top of the same commit. Hashes in `sha256.txt`.
- **Configuration:** Banana Pi BPI-F3, 16 GiB Micron LPDDR4X x8 dual rank (`MR5=0xff MR8=0x58`), 2400 MT/s. Mainline SPL, OpenSBI and U-Boot loaded over FDL and ymodem, kernel `7.4.0-rc4-preempt` read from the eMMC, `k1-bananapi-f3` devicetree, test initramfs in RAM. Nothing was written to storage, except in "Booting from eMMC" below.

## Procedure

1. **Before the fix, U-Boot.** Write a different tag to addresses 4 GiB apart in each rank, evict the caches with a 32 MiB `mtest`, read back (`before-aliasing-uboot.txt`).
2. **Before the fix, Linux** with the upper 4 GiB of each rank reserved in the devicetree (`before-8gib-reserved-soak.txt`).
3. **Bisect in one boot.** Test code in the SPL, right after `ddr_init` returns: write four tags (`0x010000000`, `0x190000000`, `0x290000000`, `0x390000000`: two pairs 4 GiB apart), evict with 4 MiB, read back, and repeat after each `CA_CMD` write (`bisect-spl.log`).
4. In that same boot, 16 regions from the U-Boot prompt and a Linux soak (`bisect-16-regions.txt`, `bisect-soak.txt`).
5. **With the fix in the code**, no test code: the same 16 regions and soak.

## Result

### Before the fix

- All 8 pairs of addresses 4 GiB apart within a rank returned the same data. The address map and geometry words were correct (`0x00110001`, `0x05030832`).
- `mtest` from U-Boot passed up to `0x1f0000000` and hung in `0x1f0000000`–`0x200000000`, the alias of the RAM U-Boot itself runs from.
- Linux, `1×2 GiB`: froze in every run (PI-only and independent eye).
- Linux with the upper half of each rank reserved: 0 errors, no freeze.

### Bisect (one boot)

| Last `CA_CMD` (`ddr+0x24`) write | Tags read back | |
|---|---|---|
| `ddr_init` of firmware 1.0 | `22222222 22222222 44444444 44444444` | aliased |
| `0x13020095` (MR21, bit 7) | `11011111 22322222 33233333 44544444` | distinct |
| `0x11010005` (one MRR of MR5) | `22022222 22022222 44644444 44644444` | aliased |
| `0x13020095` | `11211111 22122222 33033333 44744444` | distinct |

(Each step XORs the tags with a new value, so old data cannot pass for new.)

A frequency change after `ddr_init` also restores the mapping (`bisect-dfc-spl.log`): the DFC table of the 16 GiB part ends with `0x13020095`.

### With the fix

| Check | v2 U-Boot driver (`fix-v2-driver-*`) | Standalone firmware (`fix-firmware-*`) |
|---|---|---|
| 16 regions | all distinct | all distinct |
| `-j 8 -m 128` | 0 errors (48–49 loops) | 0 errors (47–49 loops) |
| `-j 2 -m 1024` | 0 errors (31 loops) | 0 errors (31 loops) |
| `-j 4 -m 1536` (6 GiB) | 0 errors (22 loops) | 0 errors (22–23 loops) |
| `-j 8 -m 768` (6 GiB) | 0 errors (32–33 loops) | 0 errors (32–33 loops) |

`-j N -m M` is N processes with M MiB each. The kernel sees all 16 GiB (`MemTotal: 16295084 kB`), with nothing reserved.

### Booting from eMMC

The FSBL slot of eMMC `boot0` (0x200, 0x36000 bytes) was replaced from a RAM-only Linux by an SPL built from the full U-Boot patch set with the fix; the `u-boot.itb` of 2026-12-02 stayed (`emmc-flash.txt`: slot read back equal, the rest of `boot0` unchanged). The board then rebooted by itself from eMMC (`emmc-spl.log`, "Trying to boot from MMC1"):

- 16 regions all distinct (`emmc-16-regions.txt`);
- the same four soaks, 0 errors: 47–49, 31, 22–23 and 31–33 loops (`emmc-soak.txt`).

That U-Boot has no `mtest` command, so nothing evicted the caches between writing and reading the 16 tags: that check alone does not rule out aliasing here. The soaks do, since before the fix Linux froze with 2 GiB.

### 8 GiB board

Banana Pi BPI-F3, 8 GiB, 2400 MT/s, same kernel, all from RAM. With the corrected standalone firmware (`fix-firmware-8gib-*`) and with the corrected v2 driver (`fix-v2-driver-8gib-*`), U-Boot sees 8 GiB, 8 regions all distinct, three `mtest` ranges with 0 errors, and the same four soaks with 0 errors (47–49, 31, 22–23 and 31–35 loops; `MemTotal: 8049876 kB`).

## Conclusion

**Confirmed.** On this part `CA_CMD = 0x13020095` has to be the last mode register access. Firmware 1.0 sent it before the final DFC and then read MR14 (`k1_boot_dfc()`), printed the mode registers and re-centred MR14 (`boot_after()`), which undid it. Each rank then repeated every 4 GiB and Linux corrupted itself.

This corrects the conclusion of 055: the freeze was in our firmware. The vendor SPL calls `ddr_freq_change()` after `ddr_init`, and that frequency change sent MR21 again.

The fix sends MR21 again after the last access (`k1_ddr_mr21_16g()`); other sizes are not affected.

Not covered:
- the 16 GiB Milk-V Jupiter, which showed the same kind of freeze;
- rates other than 2400 MT/s with the fix;
- soaks longer than a few minutes;
- an MR14 write alone, and the reason why a mode register access undoes MR21.

## Documentation updated

- `docs/hardware/mode-registers.rst` — "16 GiB: MR21 must be the last `CA_CMD` write"
- `docs/hardware/dfc-engine.rst`, `docs/firmware/boot-sequence.rst`, `docs/firmware/entry-points.rst`
- `docs/firmware/notes.rst`, `docs/firmware/timing-sweep.rst` — cause of the freeze corrected
