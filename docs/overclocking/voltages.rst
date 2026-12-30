.. SPDX-License-Identifier: GPL-2.0-or-later

========
Voltages
========

Which supply is which is in :ref:`supplies`. Two of them move the limit of the DDR:

* ``vdd_core`` (BUCK1): 0.90 V in the SPL, 0.95 to 1.05 V in Linux.
* VDD1 and the analog part of the PHY (DLDO4): 1.80 V.

VDD2 (BUCK6, 1.10 V) from 1.08 to 1.12 V made no difference
(``logsRefs/063-voltage-read-side-4266-8gib/readme.md``). VDDQ comes from a separate regulator
set by resistors on the Milk-V Jupiter, so software cannot change it there; the BPI-F3 was not
checked.

.. _oc-voltage-pairs:

Core and VDD1 trade against each other
======================================

On the 8 GiB board. Wrong 64-bit words in Linux, one number per boot of 40 s, CL32, DMI centred
(``logsRefs/071-linux-voltage-search-3200-3600-8gib/readme.md``). **Bold**: clean in two boots or
more.

.. list-table::
   :header-rows: 1

   * - Rate
     - Core
     - VDD1 1.95 V
     - 1.90 V
     - 1.85 V
     - 1.80 V
   * - 3200
     - 1.16 V
     - 0
     - –
     - –
     - **0, 0**
   * -
     - 1.10 V
     - 0
     - –
     - **0, 0**
     - 9
   * -
     - 1.05 V
     - **0, 0**
     - **0, 0**
     - 4
     - 10
   * -
     - 1.00 V
     - **0, 0, 0**
     - 1
     - 4
     - 518
   * - 3300
     - 1.16 V
     - 0
     - –
     - –
     - **0, 0**
   * -
     - 1.10 V
     - 0
     - –
     - **0, 0**
     - 0, 4
   * -
     - 1.05 V
     - 229, 251
     - –
     - –
     - –
   * - 3400
     - 1.16 V
     - 0
     - –
     - –
     - 0, 4
   * -
     - 1.10 V
     - 0
     - 1
     - 11
     - 15
   * -
     - 1.05 V
     - **0, 0, 0**
     - 1
     - 25
     - 53
   * -
     - 1.00 V
     - 2, 0
     - –
     - –
     - –

Later logs add clean boots at 3200 with 1.10 + 1.90 V (072, 074 to 082) and 1.05 + 1.90 V (073),
and two at 3400 with 1.10 + 1.95 V (082). Log 086 repeated five of these pairs twice. Four stayed clean:
3200 with 1.05 + 1.90 and 1.16 + 1.80 V, 3300 with 1.10 + 1.85 V, 3400 with 1.05 + 1.95 V.
**3300 with 1.16 + 1.80 V did not:** 4 wrong words in one of the two boots.

* **At 3200, each 0.05 V less of core asks for about 0.05 V more of VDD1.** So a core inside the design
  guide (1.05 V) is possible at 3200 and 3400, at the cost of a VDD1 above normal.
* 1.00 V at 3200 is at the edge: log 069 had one wrong bit there in 46 passes.
* All of these pairs train in the SPL. **The training does not show that a voltage is too low.**

.. _oc-two-boards:

The 16 GiB board needs less
===========================

The same test on the BPI-F3 with 16 GiB (Micron), CL32, DMI centred
(``logsRefs/086-linux-3200-3600-16gib-8gib/readme.md``,
``logsRefs/087-linux-above-3600-16gib/readme.md`` for 3633). Lowest voltages with two clean boots of 40 s:

.. list-table::
   :header-rows: 1

   * - Rate
     - 16 GiB, core + VDD1
     - One step of core lower, VDD1 1.95 V
     - 8 GiB, at the same core
   * - 3200
     - 1.00 + 1.80 V
     - not run
     - needs VDD1 1.95 V
   * - 3300
     - 1.00 + 1.80 V
     - not run
     - not run; 1.05 V fails even with 1.95 V
   * - 3400
     - 1.05 + 1.80 V
     - wrong words, then hang, 2 of 2
     - needs VDD1 1.95 V
   * - 3500
     - 1.10 + 1.80 V
     - 2 wrong words, 0
     - fails with 1.95 V
   * - 3600
     - 1.16 + 1.80 V
     - wrong words, then hang, 2 of 2
     - fails with 1.95 V
   * - 3633
     - 1.16 + 1.80 V
     - wrong words, then hang, 2 of 2
     - not run

* **On this board the core alone sets the limit.** VDD1 stays at its normal 1.80 V.
* Up to 3400 the core stays within the 1.05 V that Linux uses. 3500 and more are above it.
* **Its errors are blocks of 16 bytes in the wrong place**, not wrong bits as in byte 4 of the 8 GiB board. They come
  from the K1 and not from a data line, and nearly all are read errors.
* **It has no fan, and the 8 GiB board has one** for the K1 and the DRAM, so the limits are not from the same temperature.
* **Its limit depends on the temperature of the K1.** 3650 and 3666 are clean below about 70 C and fail above, 3633 was
  clean up to 76 C (``logsRefs/094-stress-linux-limits-k1-temperature-16gib-8gib/readme.md``).
* **A hang can be a read error.** In every boot that hung during the memory test, 8 in the two logs, wrong words
  came first.
* Only one board of each size was tested. The difference may come from the DRAM, the SoC or the board, so
  **find the voltages of each board by test** (:doc:`method`).

.. _oc-linux-voltage:

Linux and U-Boot must not lower the core
========================================

``vdd_core`` feeds the CPU and the PHY of the DDR. Linux changes it with the clock of the CPU, and
knows nothing of the DDR. The mainline device tree has:

.. list-table::
   :header-rows: 1

   * - CPU clock
     - ``vdd_core``
     - At 3200 MT/s, 8 GiB
     - At 3400 MT/s, 8 GiB
   * - 1.6 GHz
     - 1.05 V
     - clean with VDD1 at 1.90 V
     - clean with VDD1 at 1.95 V
   * - 1.2288 GHz and below
     - **0.95 V**
     - unreliable: a boot stopped, interrupts of the serial port turned off
     - hangs before U-Boot, 2 of 2

So an overclocked memory can be right while the CPU is busy and fail when it goes idle.
The rate of the DDR does not follow the CPU: it stays where the SPL left it. (That the failure
appears at the moment Linux lowers the voltage is ``[inferred]``: the tests held each voltage for
a whole boot.)

**What to change in the device tree**, as in the tests, here for 1.05 V:

.. code-block:: dts

   /* every operating point of both CPU clusters: the clock may fall, the voltage may not */
   opp-614400000 {
           opp-hz = /bits/ 64 <614400000>;
           opp-microvolt = <1050000>;
   };
   /* ... the same value in all the others ... */

   buck1 {
           regulator-min-microvolt = <1050000>;
           regulator-max-microvolt = <1050000>;
           regulator-ramp-delay = <5000>;
           regulator-always-on;
   };

For 1.10 V both limits and all operating points become ``1100000``; the mainline maximum of
``buck1`` is 1.05 V, so Linux would otherwise bring it back down.

* **The clock of the CPU can still change.** What is lost is the saving from the lower voltage.
* **The same holds for the boot loaders.** The SPL must raise the supplies *before* the training,
  and nothing between it and Linux may lower them. Raising the core from 0.90 to 1.05 V moves the
  centres of the PHY delays by about one step
  (``logsRefs/049-linux-vddcore-1050mv-2400-16gib/readme.md``).
* **VDD1 needs no such change:** in the mainline device tree of the BPI-F3, ``dldo4`` is always on
  and has no user that sets a voltage, and it kept the value of the SPL in every test.
* A change of the device tree raises the voltage for everything on ``vdd_core``, which on the
  Jupiter schematic includes the 0.9 V pins of the PLLs, USB, PCIe, HDMI and eMMC.

Lowest core voltages
====================

* **1.00 V:** limit for Linux. The CPU needs 1.05 V for 1.6 GHz.
* **0.95 V:** Linux printed ``Disabling IRQ #15`` (the serial port) in 4 of 4 boots at 3200, and in
  none of 62 at 1.00 V and above (log 071).
* **0.90 V**, the normal voltage of the SPL: at 3200 the training passes, then the board hangs while
  it loads U-Boot, 2 of 2 (``logsRefs/069-3200-core-voltage-8gib/readme.md``).

.. _oc-recovery:

After a hang
============

**The PMIC keeps its voltages over a watchdog restart.** An SPL that raises a supply must set all of
them at every start, also those it does not use, and must be able to lower a value out of range.
Three times a PMIC output had changed on its own during these tests, once to 3.05 V for DLDO4. The
cause is not proven (:ref:`supplies`). Read the PMIC back after a hang.
