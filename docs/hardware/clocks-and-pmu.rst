.. SPDX-License-Identifier: CC-BY-SA-4.0

===============
Clocks and PMU
===============

The DDR clocks come from two PLLs (PLL1, PLL2) in the APMU at ``pmu =
0xd4282800``. The firmware programs them, waits for lock, moves to frequency
point 0 by a software frequency change (SW-FC) and enables the MC clock. The
register offsets and PLL words are defined in ``src/lib/k1_ddrt_regs.h`` and
programmed in ``k1_ddr_pll_init()`` in ``src/lib/k1_ddr_init.c``
(:doc:`../firmware/controller-init`).

PLLs and the data rate
======================

PLL1 carries the data-rate-dependent VCO. The two settings the firmware uses are
2400 and 2666 MT/s. ``data_rate`` 2666 and 1333 take the 2666 pair
(``0x203c5555`` / ``0x50dd6538``, ``[measured]`` in
``logsRefs/014-indep-2666-16gib/readme.md``, ``logsRefs/022-indep-2666-8gib/readme.md``,
``logsRefs/026-indep-1333-vco-8gib/readme.md`` and
``logsRefs/027-indep-1333-vco-16gib/readme.md``); every other requested rate is
served by the 2400 setting (``0x2a203b00`` / ``0x50dd6432``, ``[measured]`` in
``logsRefs/016``, ``017``, ``020``, ``021``, ``024``, ``025``) driving the
right frequency point. When falling back from 2666 to 2400, restoring the
BootROM analog word ``0x50dd6432`` before the ``0x3b`` RMW is ``[measured]``
and ``[required]`` in ``logsRefs/029-fallback-2666-to-2400-16gib/readme.md``.
2666 is the highest rate in the specification and trains with smaller margins
(shorter unit interval, ``[measured]`` in ``logsRefs/014`` and ``022``). A ≈1333 MT/s operating point
is PLL1 at the 2666 VCO, ending at fp0 (:doc:`../uboot-spl/boot-interface`).

.. _pll-formula:

PLL word formula
----------------

Both DDR PLLs follow::

   rate (MT/s) = 48 * (N + F / 2^19)
   N = CTL2[7:0]
   F = CTL1[20:0], signed

It gives exactly 2133 for the PLL2 words and 2666 for the 2666 pair of PLL1,
and 2401.4 for the 2400 setting. ``CTL2[15:8]`` also changes with the rate
(``0x63`` at 2133, ``0x64`` at 2400, ``0x65`` at 2666) and is not explained by
the formula.

Words derived from it for 2600, 2700, 2733 and 2800 MT/s locked and trained on
the 8 GiB board, and the memory latency at fp0 and fp2 fell with the rate while
fp1 (PLL2) did not change (``[measured]`` in
``logsRefs/059-pll1-formula-2800-8gib/readme.md``). The specification says that
no other setting exists. The firmware uses none of these rates
(:ref:`rates-outside-table`).

The formula also holds for PLL2, and for both PLLs down to an output of 716
(``[measured]`` on the 8 GiB board in
``logsRefs/060-rate-fp-matrix-8gib/readme.md``). With ``CTL2[23:16] = 0xcd``
instead of ``0xdd`` the output is half of the VCO. The tests used this mode for
outputs below 2000, with the formula giving twice the output.

Both PLLs also locked with an output of 5333, which gives 2666 MT/s at fp0 and
fp1 (``[measured]`` on the 8 GiB board in
``logsRefs/061-fp0-fp1-above-1600-8gib/readme.md``; :ref:`bank-limits`).

A PLL can be rewritten while the DRAM runs from the other one: clear its enable
bit in ``CLKSEL``, write both words, set the bit again and wait for the lock.
The next DFC to a point of that PLL uses the new rate (``[measured]``, same
log). This gives each frequency point its own rate. Without it, fp0 follows fp2
at half the rate, and the DRAM init at fp0 failed at 683 and 700 MT/s.

.. _cci-clock:

Interconnect clock (CCI-550)
============================

The CPU clusters reach the DDR controller through the CCI-550. Its clock, and
not the DDR rate, limits the bandwidth the CPU sees. Neither the firmware nor the
mainline SPL sets it. ``APMU + 0x300`` (``0xd4282b00``) holds the source in bits
1:0; writing bit 12 applies the change, and the bit clears itself:

.. list-table::
   :header-rows: 1

   * - Source
     - Clock
     - Note
   * - 0
     - 491.52 MHz
     - state after boot
   * - 1
     - 614.4 MHz
     - gated off after boot (``MPMU ACGR`` bit 15), not tried
   * - 2
     - 819.2 MHz
     - ``pll1_d3``, shared with the GPU at 819.2 MHz: Linux must know of it, see below
   * - 3
     - 1000 MHz
     - SoC PLL2 / 3; that PLL is off after boot. **Do not use**, see below

The frequencies are the ones of the clock tree in the Linux driver, not
measured. The divider field, bits 10:8, had no effect on the bandwidth. With
source 2 the 8-thread read bandwidth at 2666 MT/s rises from 7.6 to 9.3 GB/s and
the latency falls by about 7 %; source 3 lowers the latency a little more and
adds little bandwidth (``[measured]`` on the 8 GiB board in
``logsRefs/065-cci-clock-1ghz-8gib/readme.md``). The lowest core voltage each
source needs is open: they were used at 1.05 V and above only.

**Source 2 can hang Linux.** The GPU at 819.2 MHz has the same source, ``pll1_d3``
(gate: ``MPMU ACGR``, ``0xd4051024``, bit 14). When the GPU goes idle, Linux closes the
gate, because it does not know that the CCI needs it, and the board hangs at once
(``[measured]``, ``logsRefs/074-gpu-bandwidth-2400-3200-8gib/readme.md``). So the SPL
must not select source 2 until the Linux clock driver has the CCI as a user of that
clock, or never closes it.

Which clock to choose, and what it gives, is in :doc:`../overclocking/cci`. What a faster memory gives the CPU
and the GPU is in :doc:`../overclocking/results`.

**The CCI clock does not limit the GPU.** At 3200 MT/s the GPU has the same latency, and
with the shader of log 074 (4.9 GB/s) the same bandwidth, with the CCI at 491.52 and at
819.2 MHz, while the CPU's reads go from 7.6 to 10.7 GB/s (``[measured]``,
``logsRefs/075-gpu-cci-clock-3200-8gib/readme.md``).

The bus clock ``pmua_aclk`` (``0xd4282b88`` bit 0: 245.76 or 307.2 MHz) made no
difference to the CPU bandwidth or to eMMC reads
(``logsRefs/065-cci-clock-1ghz-8gib/readme.md``). It makes none to
the GPU's memory bandwidth or latency either. It is the clock of register accesses: a CPU
read of an APMU register takes 89.5 ns at 245.76 MHz and 78.3 ns at 307.2 MHz
(``[measured]``, ``logsRefs/076-gpu-bus-clock-3200-8gib/readme.md``).

.. _supplies:

Supplies
========

From the schematic of the Milk-V Jupiter, another K1 board; the BPI-F3 was not
checked. On the BPI-F3 the tests confirm only that the regulators named here
move the training results.

* ``vdd_core`` (BUCK1): CPU, GPU, PLLs and the digital part of the DDR PHY. The
  SPL trains at 0.90 V.
* VDD2 (BUCK6): 1.10 V.
* VDD1 and the PHY analog supply (DLDO4): 1.80 V. The input of this regulator is
  BUCK5, at 2.10 V.

Linux lowers ``vdd_core`` together with the clock of the CPU. A DDR rate that needs a higher
core voltage therefore needs a change in the device tree (:ref:`oc-linux-voltage`).

With ``vdd_core`` at 0.95 V and the DDR at 3200 MT/s, Linux printed
``Disabling IRQ #15`` (the serial port) in 4 of 4 boots, and in none of 62 boots at
1.00 V and above (``logsRefs/071-linux-voltage-search-3200-3600-8gib/readme.md``).

The PMIC keeps its voltages over a watchdog restart, so an image that changes
them must set them back at the next start. With the CCI at 1 GHz, Linux hung in 2 of 7
boots and a PMIC output had changed on its own: DLDO4 read 3.05 V once and BUCK6
0.935 V the other time. Later ALDO2 changed with the CCI at 819.2 MHz, so this is not
specific to 1 GHz. The first two wrong values, ``0x71`` and ``0x57``, are the addresses
of the registers that hold them, which points to an I2C read that the PMIC took as a
write. This is not proven
(``logsRefs/065-cci-clock-1ghz-8gib/readme.md``,
``logsRefs/069-3200-core-voltage-8gib/readme.md``).

Clock-select, lock and SW-FC
============================

``CLKSEL`` (``pmu+0x3b4``) enables PLL1/PLL2 and reports their lock bits.
Bring-up order in ``k1_ddr_pll_init()`` (``src/lib/k1_ddr_init.c``,
``[measured]`` in ``logsRefs/020-eeprom-cs-num-16gib/readme.md`` and
``logsRefs/021-eeprom-cs-num-8gib/readme.md``):

#. write the PLL1/PLL2 VCO and analog words;
#. enable both PLLs in ``CLKSEL`` and wait for both lock bits;
#. select the fp0 clock word (``0x3b50``), set ``HW_SLP`` for a SW-FC, kick
   ``CC_AP`` bit 26 and wait for it to clear;
#. enable the MC clock (``MCK_CTRL``).

No MC register may be read or written before the MC clock is on (enforced by
``tools/test/model.c``; ``[required]``). The per-fp clock words are
``k1_clksel[]`` in ``src/lib/k1_ddr_tables.c`` (:doc:`../firmware/tables`).

MC reset
========

Pulsing ``HW_SLP`` bit 21 low then high (≥100 µs each half) resets the MC and
PHY while keeping the PLL configuration (``k1_ddr_mc_reset()`` in
``src/lib/k1_ddr_init.c``). The firmware uses it before the x8
re-initialization (:doc:`../firmware/controller-init`, ``[measured]`` in
``logsRefs/020`` and ``021``) and between rate-fallback attempts
(``[measured]`` in ``logsRefs/029-fallback-2666-to-2400-16gib/readme.md``);
it must be followed by a full Device_Init.

Frequency-change kicks
======================

Two kicks share the PMU: the SW-FC kick (``CC_AP`` bit 26, a read-modify-write,
used once to reach fp0) and the hardware DFC kick (``CC_AP`` bit 22, a
whole-word write, used for every run-time frequency change). The DFC side is in
:doc:`dfc-engine` and :doc:`../firmware/dfc`.
