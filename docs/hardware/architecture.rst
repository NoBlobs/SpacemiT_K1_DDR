.. SPDX-License-Identifier: CC-BY-SA-4.0

============
Architecture
============

The K1 DDR subsystem is one 32-bit LPDDR4/4X channel built from two 16-bit JEDEC
channels, driven by a memory controller (MC) with a PHY and a PI training engine,
clocked by two DDR PLLs in the APMU. Register offsets and constants are defined
in ``src/lib/k1_ddrt_regs.h``; this page maps the blocks the firmware touches
and the hardware evidence in ``logsRefs/``.

Blocks and bases
================

.. list-table::
   :header-rows: 1
   :widths: 20 24 56

   * - block
     - base
     - role
   * - MC
     - ``ddr`` = ``0xc0000000``
     - memory controller: command ports, STATUS, four per-frequency timing banks,
       address map (:doc:`memory-controller`, ``src/lib/k1_ddrt_regs.h``)
   * - PHY
     - ``phy`` = ``ddr + 0x40000``
     - four 16 KiB register slices (one per frequency point), per-byte taps, gate
       codes, analog COMMON blocks, training status and harvest (:doc:`phy`)
   * - PI engine
     - inside the MC
     - the training sequencer: commands, done bits, ``PI_STATUS`` semantics
       (:doc:`training-engine`)
   * - APMU (DDR part)
     - ``pmu`` = ``0xd4282800``
     - DDR PLL1/PLL2, clock mux, lock bits, SW-FC and HW-DFC kicks, MC reset
       (:doc:`clocks-and-pmu`)
   * - DFC window
     - ``0xf0000000``
     - the window the hardware frequency-change table is written through
       (:doc:`dfc-engine`, aliases MC in ``logsRefs/020``, ``021``)

Frequency points
================

The MC holds four timing banks and the PHY four register slices, indexed by the
*frequency point* ``fp`` (0..3; also ``pp`` or ``boot_pp`` in a training
context). ``slice(fp) = phy + (fp << 14)``. The banks are selected on the live
MC by ``CTL_FREQ[31:28]`` and switched at run time by the hardware DFC engine
(``[measured]`` across fp0, fp1 and fp2 in ``logsRefs/020-eeprom-cs-num-16gib/readme.md``
and ``logsRefs/021-eeprom-cs-num-8gib/readme.md``).
A boot trains fp0 and fp1, and then fp2 (2666 and 2400 MT/s) or fp3 (2133 MT/s)
when the requested rate runs there (:doc:`../uboot-spl/boot-interface`). fp3 on
LPDDR4X is ``[measured]`` in ``logsRefs/058-fp3-2133-lpddr4x/readme.md``.

Reference hardware
==================

All ``[measured]`` facts come from two Banana Pi BPI-F3 boards: an 8 GiB Samsung
``K4UCE3Q4AA-MGCL`` (2 ranks, x8 dies, 8 Gb/die; ``MR5 0x01 MR8 0x52``,
``logsRefs/021-eeprom-cs-num-8gib/readme.md``) and a 16 GiB Micron
``MT53E4G32D8`` (2 ranks, x8 dies, 16 Gb/die; ``MR5 0xff MR8 0x58``,
``logsRefs/020-eeprom-cs-num-16gib/readme.md``), both LPDDR4X
(:doc:`test-platform`). Confidence labels used throughout the documentation —
``[measured]``, ``[required]``, ``[inferred]``, ``[design]``, ``[open]`` — are
defined in :doc:`../index`.

Conventions
===========

* all registers are 32-bit, little-endian, aligned words;
* addresses are always ``base + offset``; ``ddr+0x3b4`` and ``pmu+0x3b4`` are
  different registers;
* rank-selecting command fields use a CS mask (bit 0 = CS0, bit 1 = CS1);
* data rates are in MT/s (the data rate, not the clock frequency).
