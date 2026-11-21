<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 047 — Linux 6.6.63 stock 2666 MT/s SSH soak, 16 GiB (`k1-x_MUSE-Pi-Pro.dtb`)

- **Date:** 2026-11-21
- **Goal:** test `membench` bandwidth, pointer-chase latency, and `1×`, `2×`,
  `4×512 MiB` soaks over **Ethernet SSH (`192.168.0.116`)** (instead of USB ADB
  as in [040](../040-linux-stock-2666-16gib/readme.md) and
  [041](../041-linux-stock-2666-16gib-soak/readme.md)) on the **16 GiB Micron**
  board running **Bianbu 2.3.5 (`vmlinuz-6.6.63`)** at **2666 MT/s** with stock
  programmed `fp2` timings (`10/24/24/12`).
- **Firmware:** production `k1_ddr_fw.bin` (`22872 bytes`, `.data/.bss` 0) in
  `FSBL-gpl-uboot-2666.bin` + `u-boot-2666.itb` (`MODE=uboot RATE=2666`).
  Hashes in `ddr_fw.sha256`, `fsbl.sha256`, `uboot.rev`.
- **Configuration:** 16 GiB Micron (`MR5 0xff MR8 0x58`, 16384 MB), FDL
  `usb:1-1`, UART `/dev/ttyUSB1`, Ethernet `192.168.0.116`.
  Kernel `vmlinuz-6.6.63` + `spacemit/6.6.63/k1-x_MUSE-Pi-Pro.dtb` +
  `initrd.img-6.6.63` from `mmc 0:8` (`root=UUID=c66668f9-02ec-42e2-9d18-da0d977d3f62`).
  (Note: [042](../042-linux-combo038-2666-16gib/readme.md) had loaded
  `k1-x_deb1.dtb`, which lacks the MUSE-Pi-Pro DT configuration used by this
  eMMC's `grub.cfg`.)

## Procedure

1. Load `FSBL-gpl-uboot-2666.bin` via FDL and `u-boot-2666.itb` via YMODEM;
   confirm live programmed words (`+0x3a0=0x07140a0a`, `+0x3ac=0x36541838`,
   `+0x3b0=0x1c180a18`, `+0x3fc=0x000c005e`) and `mtest 0x10000000 0x12000000 1 1`
   (`0 errors`).
2. Boot `vmlinuz-6.6.63` with `spacemit/6.6.63/k1-x_MUSE-Pi-Pro.dtb` and
   `initrd.img-6.6.63` via `booti`.
3. Over Ethernet SSH (`thalles@192.168.0.116`), run `membench`:
   - `membench -j 1 -m 256`
   - `membench -j 4 -m 128`
   - `membench -j 1 -m 512 -s 30`
   - `membench -j 2 -m 512 -s 30`
   - `membench -j 4 -m 512 -s 30`

## Result

Linux 6.6.63 booted cleanly to `k1 login:` with all 16 GiB mapped
(`[mem 0x0000000000000000-0x000000047fffffff]`, `free -m`: `15900 MiB` total)
and Ethernet SSH + USB ADB up.

| probe | write | read | copy | chase |
|---|---|---|---|---|
| 1 proc 256 MiB | **6.379 GB/s** | 1.631 GB/s | 3.320 GB/s | **198.95 ns** |
| 4 proc 64 MiB each | 1.818–3.919 GB/s | 0.894–1.312 GB/s | 0.861–1.161 GB/s | 206.20–271.69 ns |

| soak | loops | errors |
|---|---|---|
| 1×512 MiB, 30 s | 108 | **0** |
| 2×512 MiB, 30 s | 91 / 93 | **0** |
| 4×512 MiB, 30 s | — | SSH timed out (`Timeout, server 192.168.0.116 not responding`); UART `/dev/ttyUSB1` silent (0 bytes, no kernel Oops/panic printed). |

## Conclusion

- Booting Bianbu 2.3.5 (`vmlinuz-6.6.63`) from mainline U-Boot works with all
  16 GiB and Ethernet when `spacemit/6.6.63/k1-x_MUSE-Pi-Pro.dtb` (the DTB in
  `grub.cfg`) is used instead of `k1-x_deb1.dtb`.
- Stock 2666 MT/s achieves **198.95 ns** pointer-chase latency and **6.38 GB/s**
  write bandwidth, and passes 30 s `1×512 MiB` (`108 loops, 0 errors`) and
  `2×512 MiB` (`91/93 loops, 0 errors`) soaks over Ethernet SSH.
- The `4×512 MiB` 30 s soak freezes the board over **Ethernet SSH** as well as
  UART (reproducing [040](../040-linux-stock-2666-16gib/readme.md) and
  [041](../041-linux-stock-2666-16gib-soak/readme.md)), confirming that the
  4-process 512 MiB hang at 2666 MT/s is a whole-system / memory-bus hang under
  sustained 4-core streaming rather than a USB ADB gadget artifact.

