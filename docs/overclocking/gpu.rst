.. SPDX-License-Identifier: GPL-2.0-or-later

=========
GPU clock
=========

.. _oc-gpu-clock:

GPU at 1 GHz
============

The BXE-2-32 normally runs at up to 819.2 MHz. At 1 GHz:

* **It needs 1.10 V of core.** With 1.05 V, single bits come out wrong (92 and 97 of 100 runs of two
  tests passed); with 1.10 V, all of them passed. Voltages between the two were not tried. This is from
  the GPU project of the same author (``Imagination_Rogue``, logs E091 and E094).
* **CPU and GPU share** ``vdd_core``. The minimum in Linux must then be 1.10 V at every clock of the
  CPU (:ref:`oc-linux-voltage`), or an idle CPU lowers the voltage of a busy GPU.
* 1.10 V is above the 1.05 V that Linux uses, so **the GPU at 1 GHz costs more margin than the DDR at 3200**,
  which is clean at 1.05 V.
* **At 819.2 MHz 1.05 V is enough,** also with the DDR at 3200 and 3400: no error in two boots at each rate
  (``logsRefs/088-gpu-819-1000-3200-3400-8gib/readme.md``). With 1.10 V and 1 GHz there was none either.
* **It helps the DDR a little:** with the core at 1.10 V, 3200 was also clean with VDD1 at 1.85 V.
* 1 GHz comes from ``pll2_d3`` of the SoC, so the trap of ``pll1_d3`` (:ref:`oc-cci-linux`) does not apply to it while the
  CCI is at 819.2 MHz.

.. _oc-gpu-together:

Together with the DDR and CPU clocks
====================================

Mean gain of five vkmark scenes in 1920×1080, against GPU 819.2 MHz, CPU 1600 MHz and DDR 2666, with the core at 1.10 V
(``logsRefs/099-vkmark-gpu-cpu-ddr-clocks-8gib/readme.md``):

.. list-table::
   :header-rows: 1

   * -
     - CPU otherwise idle
     - Six cores reading memory
   * - GPU 1 GHz
     - **+18 %**
     - +10 %
   * - DDR 3200
     - +1 %
     - +6 %
   * - CPU 1800 MHz
     - +0.3 %
     - −1 %
   * - All three
     - **+20 %**
     - **+18 %**

* **The gain of the GPU clock hardly depends on the other two:** 17.9 % at 2666 and 18.3 % at 3200, the same at both CPU clocks.
* With a busy memory the faster DDR counts for graphics too.
* vkmark does little work on the CPU. A program that the CPU limits was not measured.

**Going from 819.2 MHz to 1 GHz while running slows the CCI down** if it uses ``pll1_d3`` as well: Linux closes that clock.
Both of its gates, in the PLL and in the MPMU, must be open again before the CCI returns to 819.2 MHz, or the SoC stops.

.. _oc-gpu-above:

Above 1 GHz
===========

**Possible, but only by 5 to 7.5 %, and at a high price in voltage**
(``logsRefs/098-gpu-above-1ghz-8gib/readme.md``, 8 GiB board):

.. list-table::
   :header-rows: 1

   * - Core
     - Highest clean clock
     - First that failed
   * - 1.10 V
     - 1000 MHz
     - 1025 MHz
   * - 1.16 V
     - **1050 MHz**
     - 1065 MHz
   * - 1.20 V
     - 1075 MHz
     - 1090 MHz

* **All of these are above the absolute maximum of the core supply, 1.035 V** (:ref:`oc-cpu`). CPU and GPU share it.
* 1050 MHz gives 3 to 5 % more FPS in vkmark and 0.5 to 3 % more bandwidth; 1075 MHz gives 4 to 7 % more FPS. All against
  1 GHz, with the DDR at 3200.
* Close to the limit nearly all tests pass. The first error is one wrong bit in a long read by the GPU, so a program that
  seems to run well proves little.
* Heat is not the limit: the GPU stayed below 42 °C.

The clock is PLL2 / 3. PLL2 was raised from 3000 MHz while the GPU was off. This works only while nothing else uses PLL2,
and Linux keeps showing 1 GHz. It is test code, not a setting of the driver or of Linux.

What each clock gives
=====================

2666 MT/s with its normal settings is the reference. CCI at 819.2 MHz, latency in 64 MiB, one to three boots for each
value (``logsRefs/088-gpu-819-1000-3200-3400-8gib/readme.md``).

The GPU alone
-------------

.. list-table::
   :header-rows: 1
   :widths: 13 23 13 13 13 12 13

   * - GPU clock
     -
     - 2666
     - 3200
     - 3400
     - 2666 → 3200
     - 2666 → 3400
   * - 819.2 MHz
     - GPU reads, GB/s
     - 6.03
     - 6.05
     - 6.08 to 6.10
     - 0 %
     - +1 %
   * - 819.2 MHz
     - GPU writes, GB/s
     - 2.23 to 2.31
     - 2.27 to 2.43
     - 2.27 to 2.35
     - scatter
     - scatter
   * - 819.2 MHz
     - GPU latency, ns
     - 765 to 769
     - 750 to 755
     - 744 to 745
     - −2 %
     - −3 %
   * - 1 GHz
     - GPU reads, GB/s
     - 7.00
     - 7.22
     - 7.32
     - +3 %
     - +5 %
   * - 1 GHz
     - GPU writes, GB/s
     - 2.52
     - 2.65
     - 2.72
     - +5 %
     - +8 %
   * - 1 GHz
     - GPU latency, ns
     - 671
     - 664
     - 650
     - −1 %
     - −3 %

* **A faster DDR gives the GPU almost nothing at 819.2 MHz**, and 3 to 5 % more reads at 1 GHz. Its own clock is the limit.
* **1 GHz instead of 819.2 MHz gives it 16 % more reads at 2666, 19 % at 3200 and 20 % at 3400.**
* Two boots with equal settings differ by up to 7 % in the writes, so the small differences there show nothing.

The GPU while the CPU reads
---------------------------

Seven threads of the CPU read at the same time:

.. list-table::
   :header-rows: 1
   :widths: 13 23 13 13 13 12 13

   * - GPU clock
     -
     - 2666
     - 3200
     - 3400
     - 2666 → 3200
     - 2666 → 3400
   * - 819.2 MHz
     - GPU reads, GB/s
     - 2.45 to 2.63
     - 2.96 to 3.17
     - 3.07 to 3.32
     - **+21 %**
     - **+26 %**
   * - 819.2 MHz
     - CPU reads meanwhile, GB/s
     - 7.09 to 7.14
     - 8.30 to 8.39
     - 8.66 to 8.84
     - +16 to 18 %
     - +21 to 25 %
   * - 819.2 MHz
     - GPU latency, ns
     - 1160 to 1174
     - 1012 to 1021
     - 964 to 997
     - −12 to −14 %
     - −14 to −18 %
   * - 1 GHz
     - GPU reads, GB/s
     - 2.69
     - 3.25
     - 3.40
     - **+21 %**
     - **+26 %**
   * - 1 GHz
     - CPU reads meanwhile, GB/s
     - 7.11
     - 8.25
     - 8.61
     - +16 %
     - +21 %
   * - 1 GHz
     - GPU latency, ns
     - 1085
     - 909
     - 863
     - −16 %
     - −20 %

* **Here the faster DDR counts: 21 to 26 % more reads for the GPU**, at either clock, and 16 to 25 % more for the CPU.
* The GPU clock counts less: 1 GHz gives between 2 and 11 % more reads, depending on the boots compared.

The gains compare boots with the same core voltage. For graphics see :doc:`results`.
