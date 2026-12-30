.. SPDX-License-Identifier: GPL-2.0-or-later

.. _oc-cpu:

===
CPU
===

The CPU of the K1 runs at up to 1.6 GHz, with a core of 1.05 V. **2 GHz was not reached, even at 1.20 V.** All
results are from one 8 GiB board with a large heatsink and a fan, CCI at 819.2 MHz, and DDR at 2666 MT/s where nothing
else is said
(``logsRefs/096-cpu-overclock-voltage-heat-8gib/readme.md``).

.. warning::

   Every voltage here is above the **absolute maximum of the core supply, 1.035 V** (``VCC_M1``, K1 datasheet V7.1,
   section 5.2). It can damage the chip, also when it stays cool. The same supply feeds the GPU and part of the
   DDR PHY.

Clock and voltage
=================

.. list-table::
   :header-rows: 1

   * - Core
     - Highest clean clock, 2 × 40 s
     - First clock that failed
   * - 1.05 V
     - 1600 MHz (12 s only)
     - 1632 MHz, hang
   * - 1.10 V
     - **1800 MHz**
     - 1848 MHz
   * - 1.16 V
     - 1896 MHz
     - 1920 MHz
   * - 1.18 V
     - 1944 MHz
     - 1968 MHz
   * - 1.20 V
     - 1944 MHz
     - 1968 MHz

These are short runs of ``stress`` in the :ref:`driver shell <driver-shell>`, and **they are not a stable limit**. In
Linux, with integer, floating point and vector work for 5 minutes:

* **1800 MHz at 1.10 V: no error**, 52 °C at most;
* **1896 MHz at 1.16 V: hang** after about 4 minutes, at about 55 °C.

Both had an air conditioner blowing on the board.

Gain
====

From 1600 to 1896 MHz (+18.5 %) memory copies gain 3.5 % and the latency falls by about 5 %. Work that waits for the
memory gains little: see :doc:`memory` and :doc:`cci`.

.. _oc-cpu-ddr:

Together with the DDR at 3200
=============================

**1800 MHz and 3200 MT/s work together** with a core of 1.10 V and VDD1 at 1.90 V: no error in 3 × 40 s of ``stress``,
140 s of memory test and 5 minutes of CPU load in Linux. Without the air conditioner, with only the heatsink and the
fan of the board:

* **9 of 9 builds of U-Boot** (33 minutes) gave the same 821 files as the builds at 1600 MHz, in 5.4 % less time. The
  CPU reached 50 °C;
* CPU and memory load together for 2 minutes: no error, **61 °C**, the highest temperature measured.

Runs of hours were not made. Core at 1.10 V in every column:

.. list-table::
   :header-rows: 1

   * -
     - 2666, 1600 MHz
     - 2666, 1800 MHz
     - 3200, 1600 MHz
     - 3200, 1800 MHz
   * - Memory copy, GB/s
     - 7.94
     - 8.11 (+2 %)
     - 9.00 (+13 %)
     - **9.29 to 9.38 (+17 to 18 %)**
   * - Latency in 256 MiB, ns
     - 284
     - 275 (−3 %)
     - 271 (−5 %)
     - **259 to 267 (−6 to −9 %)**

Most of the gain in memory comes from the DDR.

.. _oc-cpu-gpu:

Together with the GPU at 1 GHz
==============================

CPU and GPU on the memory at the same time, core at 1.10 V (``logsRefs/097-cpu-1800-gpu-1000-shared-8gib/readme.md``).
**1800 MHz gives the CPU no more bandwidth**, alone or against the GPU; the DDR does. No error, and all tests of the GPU
passed.

.. list-table::
   :header-rows: 1

   * -
     - 2666, 1600 MHz
     - 3200, 1600 MHz
     - 3200, 1800 MHz
   * - CPU reads alone, GB/s
     - 9.34
     - 10.67
     - 10.72 (+15 %)
   * - GPU reads alone, GB/s
     - 7.02
     - 7.21
     - 7.22 (+3 %)
   * - Both read: CPU, GB/s
     - 7.09
     - 8.26
     - **8.29 (+17 %)**
   * - Both read: GPU, GB/s
     - 2.71
     - 3.24
     - **3.21 (+19 %)**
   * - CPU latency while the GPU reads, ns
     - 271
     - 259
     - 254 (−6 %)
   * - GPU latency while the CPU reads, ns
     - 1049
     - 943
     - 952 (−9 %)

The percentages are against 2666 with the CPU at 1600 MHz.

How the clock is made
=====================

Above 1600 MHz both clusters take PLL3 undivided. The PLL is changed while the CPU runs at 1228 MHz from another
source. This is test code only: neither the driver nor mainline Linux sets these clocks.
