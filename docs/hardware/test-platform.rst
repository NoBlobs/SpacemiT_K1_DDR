.. SPDX-License-Identifier: CC-BY-SA-4.0

=============
Test platform
=============

Every ``[measured]`` fact in the documentation was established on real hardware
through the BootROM's USB firmware-download mode (FDL) and recorded in
``logsRefs/``. The setup, software resets and USB gadget IDs are documented in
:doc:`../uboot-spl/validation` and ``logsRefs/README.md``.

FDL loop
========

The BootROM accepts a first-stage image over USB (``fastboot stage`` /
``fastboot continue``) and runs it from SRAM. Each hypothesis about a register,
encoding, wait condition or ordering rule was turned into an experiment image,
loaded through FDL, and checked against UART output, register dumps and DRAM
integrity tests (``logsRefs/000``–``044``). A software reset (SoC watchdog or
PMIC) returns the board to FDL when no bootable medium intercepts it, so runs
chain automatically (:doc:`../uboot-spl/validation`).

Reference boards
================

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - board
     - part
   * - BPI-F3 8 GiB
     - Samsung ``K4UCE3Q4AA-MGCL`` LPDDR4X, 2 ranks, x8 dies, 8 Gb/die
       (``MR5 0x01 MR8 0x52``, ``logsRefs/021-eeprom-cs-num-8gib/readme.md``)
   * - BPI-F3 16 GiB
     - Micron ``MT53E4G32D8`` LPDDR4X, 2 ranks, x8 dies, 16 Gb/die
       (``MR5 0xff MR8 0x58``, ``logsRefs/020-eeprom-cs-num-16gib/readme.md``)

Both were characterized from a cold controller to a fully mapped DRAM at 1066,
1200, ≈1333, 2400 and 2666 MT/s, with per-rank and per-lane independent eye
windows (``logsRefs/014``–``027``), live fp2 MC timing sweeps
(``logsRefs/030``–``038``) and Linux boots/soaks (``logsRefs/039``–``042``).

Reference measurements
======================

* **Training windows and taps:** per-rank, per-byte WL, gate, RX/TX Vref and
  per-lane DQ windows are recorded across all active frequency points in
  ``logsRefs/000``–``027``; the informational 8 GiB Samsung PI bounds live in
  ``src/lib/k1_ddr_accept.c`` (:doc:`../firmware/acceptance-and-logging`).
* **DRAM DQ ODT sweep at 2666 MT/s:** switching ``ddr+0x310/0x314[22:20]`` +
  ``MR11`` across codes 1..6 (240..40 Ω):

  * on 16 GiB Micron (``logsRefs/043-docsclean-claims-sweep/readme.md``,
    ``logsRefs/046-odt-pi-sweep-16gib/readme.md``), 64 KiB pattern checks
    pass across all six codes while byte-0 TX DQ0 passing width narrows
    monotonically from 13 codes (240 Ω) to 8 codes (40 Ω); PI passes succeed
    for codes 1..5 (240..48 Ω, ``rc 0``, ``phy_status 0x0``) and **code 6
    (40 Ω)** fails PI write training (``rc -5``, ``phy_status 0x8``, bit 3);
  * on 8 GiB Samsung (``logsRefs/044-docsclean-claims-sweep-8gib/readme.md``),
    codes 1..5 (240..48 Ω) pass both 64 KiB pattern checks (TX DQ0 width
    narrowing from 12 at 240/120 Ω to 8 at 48 Ω) and PI training passes
    (``rc 0``, ``phy_status 0x0``), whereas **code 6 (40 Ω)** fails the 64 KiB
    pattern (46 errors, TX DQ0 width 7) and fails PI write training
    (``rc -5``, ``phy_status 0x8``, bit 3).
* **Address-map boundaries:** ``0x10000``, ``0x7fff0000``, ``0x100000000``,
  and the CS0-end / CS1-start boundary hold distinct tags with 0 aliasing errors
  on both 16 GiB (``0x27fff0000`` / ``0x280000000``,
  ``logsRefs/043-docsclean-claims-sweep/readme.md``) and 8 GiB (``0x17fff0000``
  / ``0x180000000``, ``logsRefs/044-docsclean-claims-sweep-8gib/readme.md``).
