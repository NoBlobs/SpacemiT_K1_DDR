.. SPDX-License-Identifier: GPL-2.0-or-later

.. _oc-cci:

===
CCI
===

The CCI-550 is the interconnect between the CPU clusters and the DDR controller. All memory traffic of the CPU
passes through it, so its clock is a limit of its own. **A faster DDR gives the CPU nothing while the CCI stays at
491.52 MHz**, its clock after boot.

What it is worth
================

8 threads, GB/s, latency over 1 GiB (``logsRefs/065-cci-clock-1ghz-8gib/readme.md``):

.. list-table::
   :header-rows: 1

   * - DDR
     - CCI
     - Read
     - Write
     - Latency
   * - 2666
     - 491.52 MHz
     - 7.57
     - 7.81
     - 416 ns
   * - 2666
     - 819.2 MHz
     - 9.36
     - 8.40
     - 389 ns
   * - 3200
     - 491.52 MHz
     - 7.57
     - 7.82
     - 399 ns
   * - 3200
     - 819.2 MHz
     - 10.58
     - 9.87
     - 372 ns
   * - 3200
     - 1000 MHz
     - 10.74, 11.13
     - 9.99, 10.08
     - 355, 364 ns

The first two lines are the cheapest gain of this section: the CCI alone gives the CPU 23 % more reads at 2666,
with no change of the DDR and no higher voltage.

The CCI clock does not change the error rate of the DDR (log 065), and it does not limit the GPU
(``logsRefs/075-gpu-cci-clock-3200-8gib/readme.md``).

Which clock to use
==================

.. list-table::
   :header-rows: 1
   :widths: 14 16 30 40

   * - Source
     - Clock
     - Core voltage used
     - Result
   * - 0
     - 491.52 MHz
     - 0.95 V and above
     - the state after boot; holds the CPU at 7.6 GB/s
   * - 1
     - 614.4 MHz
     - 0.95 V
     - clean in SPL, 8 cores
   * - **2**
     - **819.2 MHz**
     - 0.95 to 1.16 V
     - **the one to use**; needs a change in Linux, see below. **in SPL it hangs at 0.95 V** and works
       at 1.05 V, on both boards; Linux ran at 0.95 V in two boots
   * - 3
     - 1000 MHz
     - 1.10 and 1.16 V
     - **not worth it**: 2 to 5 % more reads at 3200 and 10 to 15 ns less latency, but 2 of 7 boots hung, both at 1.10 V.
       Whether the clock is the cause is open. In SPL on the 8 GiB board it hangs with 8 cores even at 1.16 V

There is no step between 819.2 MHz and 1 GHz, and the divider field had no effect. The SPL results are in
``logsRefs/093-shell-clocks-multicore-stress-16gib-8gib/readme.md``. **Use 1.05 V for 819.2 MHz.**

How to set it
=============

The source is in bits 1:0 of ``0xd4282b00`` (``APMU + 0x300``). Bit 12 applies the change and clears itself
(:ref:`cci-clock`):

.. code-block:: c

   u32 v = (readl(0xd4282b00) & ~0x1703) | 2;	/* source 2, divider 0 */

   writel(v, 0xd4282b00);
   writel(v | BIT(12), 0xd4282b00);
   while (readl(0xd4282b00) & BIT(12))
           ;

The tests did this from Linux, after boot, with ``cci.c`` of log 065. Neither the firmware nor the U-Boot driver sets
the CCI. Source 3 also needs PLL2 of the SoC started first; ``cci.c`` does that.

.. _oc-cci-linux:

819.2 MHz needs a change in Linux
=================================

Source 2 is ``pll1_d3``, the same clock as that of the GPU at 819.2 MHz. When the GPU goes idle, Linux sees no user
left, closes the gate, and **the board hangs at once** (``logsRefs/074-gpu-bandwidth-2400-3200-8gib/readme.md``). One of
these is needed:

* the CCI as a user of ``pll1_d3`` in the clock driver of Linux;
* ``pll1_d3`` marked as critical, so that Linux never closes it.

The tests avoided the hang by keeping the GPU powered on. Until Linux has the change, the SPL must not select source 2.

Bus clock (pmua_aclk)
=====================

``pmua_aclk`` at 307.2 instead of 245.76 MHz changes neither the bandwidth of the CPU nor that of the
GPU. It only makes register accesses faster (``logsRefs/076-gpu-bus-clock-3200-8gib/readme.md``).
