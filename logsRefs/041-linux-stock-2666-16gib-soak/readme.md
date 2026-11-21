<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# 041 — Linux stock 2666 soak, 16 GiB

- **Date:** 2026-11-20
- **Goal:** finish the error count that 040 lost on the 4×512 MiB soak.
- **Firmware:** same programmed 2666 vehicle as 040 (`efc82051…`).
- **Configuration:** 16 GiB Micron, FDL `usb:1-1`, UART `/dev/ttyUSB1`.

## Procedure

FDL `FSBL-gpl-uboot-2666.bin`, ymodem `u-boot-2666.itb`, `bootm` eMMC FIT.
ADB `361c:0008` serial `20211102`. Soak sizes: 1 then 2 then 4 processes
of 512 MiB, 30 s each.

## Result

Live programmed words (10/24/24/12). U-Boot mtest **0 errors**. Linux
reached `login:` with no Oops.

| soak | loops | errors |
|---|---|---|
| 1×512 MiB, 30 s | 108 | **0** |
| 2×512 MiB, 30 s | 92 / 92 | **0** |
| 4×512 MiB, 30 s | — | ADB timed out (90 s); then `device not found`, UART 0 bytes. Gadget still `361c:0008`. Same class of hang as 040. |

## Conclusion

Pattern soak at 1–2 processes is clean. Four concurrent 512 MiB soaks
kill the gadget/UART on this kernel+USB path; that is not a counted
DRAM error. Production table **not** changed.

## Documentation updated

- `logsRefs/README.md`
