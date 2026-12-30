.. SPDX-License-Identifier: GPL-2.0-or-later

============
Overclocking
============

What the K1 does above its normal settings: DDR rates above 2666 MT/s, higher supplies,
a faster interconnect and the GPU at 1 GHz. Everything here is ``[measured]`` on **one**
board, the BPI-F3 with 8 GiB (Samsung LPDDR4X, 2 ranks, x8), with a test-only U-Boot
driver (:ref:`driver-shell`), unless a line says otherwise. One BPI-F3 with 16 GiB (Micron) was clean in Linux up to
3633 MT/s, and **its limits are different** (:ref:`oc-two-boards`).

.. warning::

   **None of this is supported.** The firmware trains at most 2666 MT/s and changes no
   voltage. The K1 datasheet (V7.1, section 5.2) gives 1.035 V as the **absolute maximum** of the core
   supply, and mainline Linux uses 1.05 V at 1.6 GHz; 1.10 V and more are above both. The effect on the life of
   the chip and the temperature were not measured.

There are five things to change, each with its own page:

* the **DDR rate and its timings**: :doc:`memory`;
* the **supplies**: :doc:`voltages`;
* the **CCI**, the interconnect between the CPU and the DDR: :doc:`cci`. Without it the CPU gains nothing from a
  faster DDR;
* the **GPU clock**: :doc:`gpu`;
* the **CPU clock**: :doc:`cpu`. It gains little in memory work.

.. _oc-dependencies:

What each change requires elsewhere
===================================

No setting stands alone. Read this table before changing one of them.

.. list-table::
   :header-rows: 1
   :widths: 24 38 38

   * - If you change
     - you also need
     - because
   * - **DDR rate** above 2666
     - the timings of the bank scaled to the rate, first of all tRFC
       (:ref:`oc-timings`)
     - with the 2666 words, fp3 returns wrong data from 2766 and fp2 from 3100, with good
       training windows
   * - **DDR rate** of 3000 or more
     - the DMI delays centred (:ref:`oc-dmi`)
     - the training leaves them near an edge, and whole bytes are read inverted
   * - **DDR rate** of 3200 or more
     - a higher core voltage, a higher VDD1, or both (:ref:`oc-voltage-pairs`)
     - on the 8 GiB board 3200 has no clean pair with VDD1 at 1.80 V below a core of 1.16 V. The
       16 GiB board needs only the core: 1.00 V at 3200, 1.16 V at 3600 and 3633
   * - **Core voltage** (``vdd_core``) for the DDR
     - **Linux must not lower it**: fix the minimum in the device tree
       (:ref:`oc-linux-voltage`)
     - Linux lowers ``vdd_core`` together with the CPU clock, down to 0.95 V. The DDR rate
       stays the same, and at 0.95 V 3200 is unreliable and 3400 hangs
   * - **Core voltage** for the DDR
     - the same voltage in the SPL, in U-Boot and in Linux
     - the training is done at the voltage of the SPL, and the PHY delays move with it
   * - **Core voltage** up or down
     - VDD1 the other way
     - they trade: each 0.05 V less of core asks for about 0.05 V more of VDD1 (8 GiB board; on
       the 16 GiB one VDD1 at 1.80 V was enough at every rate)
   * - **Core voltage** down to 1.00 V or less
     - the CPU at 1.23 GHz or less
     - the CPU needs 1.05 V at 1.6 GHz
   * - **CPU clock** above 1.6 GHz
     - a core of 1.10 V for 1800 MHz (:ref:`oc-cpu`)
     - at 1.05 V the CPU hangs from 1632 MHz
   * - **GPU clock** of 1 GHz
     - a core of 1.10 V, also as the minimum of the CPU
       (:ref:`oc-gpu-clock`)
     - CPU and GPU share ``vdd_core``. With 1.05 V the GPU gets bits wrong, and an idle CPU
       would lower the voltage under a busy GPU
   * - **CCI clock** of 819.2 MHz
     - a Linux that keeps ``pll1_d3`` running (:ref:`oc-cci-linux`)
     - the GPU at 819.2 MHz uses the same clock. Linux closes its gate when the GPU goes
       idle, and the board hangs
   * - **DDR rate**, for more CPU bandwidth
     - the **CCI** at 819.2 MHz (:doc:`cci`)
     - at 491.52 MHz the CPU reads 7.6 GB/s at any rate from 2666 to 3600
   * - **Any supply**
     - the SPL sets it back to normal at each start
     - the PMIC keeps its voltages over a watchdog restart (:ref:`oc-recovery`)

**One example, from the rate to Linux.** 3400 MT/s needs 1.05 V of core and 1.95 V of VDD1.
The CPU at 1.2 GHz needs only 0.95 V, and the normal device tree of Linux then sets 0.95 V.
The memory still runs at 3400 and loses the voltage it was trained for. So the overclock of
the memory takes away the power saving of the CPU's lower voltages: the clock of the CPU may
still fall, the voltage may not. With the GPU at 1 GHz the same minimum rises to 1.10 V.

.. _oc-settings:

Settings that ran without errors
================================

8 GiB board, fp2, CL32 above 2666, timings scaled, DMI centred, VDD2 1.10 V. The CCI starts at
491.52 MHz and must be raised by hand (:doc:`cci`).

.. list-table::
   :header-rows: 1
   :widths: 10 10 10 14 16 40

   * - Rate
     - Core
     - VDD1
     - CCI
     - GPU
     - Longest evidence
   * - 2666
     - 1.05 V
     - 1.80 V
     - 819.2 MHz
     - up to 819.2 MHz
     - the highest supported rate; the reference for all comparisons
   * - 2666
     - 1.10 V
     - 1.80 V
     - 819.2 MHz
     - 1 GHz
     - CPU and GPU together (logs 081, 088)
   * - **3200**
     - 1.05 V
     - 1.90 V
     - 819.2 MHz
     - up to 819.2 MHz
     - 7 of 7 boots clean, 6 GCC builds of U-Boot (logs 071, 073, 086), 2 of 2 boots with
       the GPU (log 088). **The best pair for 3200**: the core stays at the 1.05 V that Linux uses
   * - 3200
     - 1.10 V
     - 1.90 V
     - 819.2 MHz
     - 1 GHz
     - 27 minutes of GCC builds (log 072); CPU and GPU together (logs 081, 082, 088)
   * - 3400
     - 1.05 V
     - 1.95 V
     - 819.2 MHz
     - up to 819.2 MHz
     - 5 of 5 boots of 40 s clean (logs 071, 086), 2 of 2 boots with the GPU (log 088)
   * - 3400
     - 1.10 V
     - 1.95 V
     - 819.2 MHz
     - 1 GHz
     - 4 of 4 boots clean, three of them with CPU and GPU together (logs 071, 082, 088)

**The core at 1.05 V is enough for the GPU at 819.2 MHz, and 1.10 V is needed only for 1 GHz**
(``logsRefs/088-gpu-819-1000-3200-3400-8gib/readme.md``). At 1.10 V the GPU also ran at 819.2 MHz without
errors, at both rates.

The GPU and the CCI at 819.2 MHz share a clock, and the tests kept the GPU powered on because of it. An unchanged
Linux hangs when the GPU goes idle (:ref:`oc-cci-linux`).

3400 is the highest rate with a clean pair on this board. 3500 and 3600 train and then give errors in
Linux at every voltage tried. **3200 is the reasonable limit:** it has the longer runs and
more margin, and 3400 adds little (:doc:`results`).

The 16 GiB board was clean up to 3633 with VDD1 at 1.80 V, but only in boots of 40 s, without the GPU
and without builds (:ref:`oc-two-boards`).

.. toctree::
   :maxdepth: 1

   memory
   voltages
   cci
   gpu
   cpu
   results
   method
