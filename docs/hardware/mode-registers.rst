.. SPDX-License-Identifier: CC-BY-SA-4.0

==============
Mode registers
==============

DRAM mode registers are read and written through the MC ``CA_CMD`` port
(``ddr+0x24``), with the result of a read appearing in ``MR_DATA``
(``ddr+0x370``). The protocol and encodings live in ``src/lib/k1_ddr_init.c``,
``src/lib/k1_ddrt.c`` and ``src/lib/k1_ddrt_regs.h``.

Read and write
==============

* **Write (MRW):** ``CA_CMD = 0x10020000 | cs_sel << 24 | (mr & 0xff)``; there is
  no completion bit, so a fixed delay (``tMRW``, 1 µs) separates writes. The
  written value comes from the active timing bank (confirmed on silicon for
  ``MR14`` via ``ddr+0x30c`` and ``MR11`` via ``ddr+0x310/0x314`` in
  ``logsRefs/002-indep-vref-edge-16gib/readme.md`` and
  ``logsRefs/043-docsclean-claims-sweep/readme.md``).
* **Read (MRR):** ``CA_CMD = 0x10010000 | (cs+1) << 24 | ch << 18 | mr``, then
  wait for ``MR_DATA`` bit 31 and take the low byte. MRRs must not be issued in
  self-refresh (``[required]``, enforced by ``tools/test/model.c``).

The firmware wrappers are ``k1_ddr_mr_write()`` and ``k1_ddrt_mr_read()``
(:doc:`../firmware/controller-init`, :doc:`../firmware/training-pass`).

Registers the boot uses
=======================

* MR5 (manufacturer), MR6, MR8 (density and width — drives the address map,
  :doc:`addressing`), MR12, MR11, MR13, MR21, MR22, MR23 are written during
  Device_Init in two batches around ZQ calibration (``k1_mr_init1[]`` and
  ``k1_mr_init2[]`` in ``src/lib/k1_ddr_tables.c``).
* **MR14** is the write-Vref register centred by write training; the firmware
  sweeps it (21..36 on LPDDR4X) and leaves the winner. The MC also keeps an MR14
  field in ``CTL_TXVREF[21:16]`` (``ddr+0x30c``) that must match what the dies
  hold; the MR14 check compares them (``[measured]`` across all 4 ``(cs, ch)``
  pairs in ``logsRefs/002``, ``019``, ``020``, ``021``,
  :doc:`../firmware/training-pass`).
* MR21 (``0x95``) is written on 16 GiB parts (``logsRefs/020-eeprom-cs-num-16gib/readme.md``)
  and must be the last mode register access of the boot (:ref:`mr21-last`).

.. _mr21-last:

16 GiB: MR21 must be the last ``CA_CMD`` write
==============================================

On the 16 GiB Micron board (``MR8 0x58``, ROW_18) ``CA_CMD = 0x13020095`` has to
be the last write to ``ddr+0x24``. Without it, addresses 4 GiB apart inside a
rank reach the same DRAM cell, although the address map and geometry words are
correct. ``[measured]`` in one boot, by writing tags 4 GiB apart in each rank and
reading them back after a 4 MiB cache eviction
(``logsRefs/057-mr21-last-ca-cmd-16gib/readme.md``):

.. list-table::
   :header-rows: 1
   :widths: 65 35

   * - last ``CA_CMD`` write
     - tags
   * - ``ddr_init`` of firmware 1.0 (ends with MR reads and MR14 writes)
     - aliased
   * - ``0x13020095``
     - distinct
   * - ``0x11010005`` (a single MRR of MR5)
     - aliased
   * - ``0x13020095`` again
     - distinct

Consequences:

* Linux hangs once it uses both addresses of such a pair, and so does U-Boot
  when ``mtest`` reaches the alias of its own code. Small tests pass because they
  never touch both.
* A hardware DFC also restores the mapping (``logsRefs/057``): both command
  flows of the 16 GiB table send ``0x13020095`` last (:doc:`dfc-engine`). The
  vendor SPL ends with a frequency change, which explains why the freeze never
  showed with it (``logsRefs/055``).
* Code that accesses a mode register later, on a running 16 GiB system, must
  write ``0x13020095`` again. Memory is aliased in between, so nothing may use
  DRAM, including cache write-backs.

The firmware writes it again after the last mode register access in
``k1_ddr_boot()``, after the ``after()`` callback in ``k1_ddr_boot_fallback()``
and at the end of ``k1_blob_retrain()``.

``[open]``: the row bit involved (R17, deduced from the 4 GiB distance), the
meaning of bit 7, and whether the state is held by the dies or by the MC. An
MR14 write alone was not isolated; it is assumed to behave like the MRR.

Temperature and drift: MR4, MR18, MR19
======================================

No training uses these; ``info`` of the U-Boot driver shell shows them. ``[measured]`` on both boards
(``logsRefs/091-mr4-dqs-oscillator-16gib-8gib/readme.md``):

* **MR4** (refresh rate that the die asks for, by its temperature) reads 1 on the 8 GiB
  Samsung board and 2 on the 16 GiB Micron one. A change with the temperature was not seen
  yet; the DRAM had cooled for 98 s or more before the read.
* In byte mode, ``MR_DATA`` has the value of the second die of the channel in bits 15:8.
* **DQS oscillator:** ``MISC = 0x10200000 | cs_sel << 24`` (``ddr+0x28``, bit 21) starts it.
  The count is then in MR18 (low byte) and MR19 (high byte). It grows with VDD2, by about
  0.09 % for each mV, and not with VDD1 or the core voltage.

``[open]``: the time that the oscillator runs is not constant, so one count alone says
little; the ratio between dies is stable, and the highest of 256 counts repeats within 1 to 3
(``logsRefs/092-shell-info-stress-16gib-8gib/readme.md``). Reads with Linux running were not tried, and on
16 GiB parts each one needs MR21 again (:ref:`mr21-last`).

Read quirks
===========

Two ``[measured]`` quirks matter to the boot
(``logsRefs/043-docsclean-claims-sweep/readme.md``,
``logsRefs/044-docsclean-claims-sweep-8gib/readme.md``):

* ``MR13`` reads ``0x00`` on both ranks (CS0 and CS1);
* the **first** MRR after a hardware frequency change to fp2 reads ``0x00``
  (followed immediately by the real value ``0x19`` on the second MRR). The
  firmware absorbs this with a discarded read after every DFC in
  ``k1_boot_dfc()`` (:doc:`../firmware/boot-sequence`).
