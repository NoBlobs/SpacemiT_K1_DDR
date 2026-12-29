.. SPDX-License-Identifier: GPL-2.0-or-later

====================
DDR rates above 2666
====================

The steps from 2666 to a higher rate, in the order they are needed. Each one was found
because the rate failed without it. The voltages are in :doc:`voltages`.

PLL words
=========

fp2 runs from PLL1 and fp3 from PLL2, both by the formula in :ref:`pll-formula`. Words that
locked and trained (``CTL1`` / ``CTL2``):

.. list-table::
   :header-rows: 1

   * - Rate
     - ``CTL1``
     - ``CTL2``
     - Log
   * - 2666
     - ``0x203c5555``
     - ``0x50dd6538``
     - 014, 022
   * - 3200
     - ``0x203d5555``
     - ``0x50dd6743``
     - 082
   * - 3400
     - ``0x203eaaab``
     - ``0x50dd6747``
     - 082

fp0 and fp1 run at half of these outputs (:ref:`rates-outside-table`).

.. _oc-timings:

Timings scaled to the rate
==========================

The bank words count clocks, so their time shrinks as the rate rises. tRFC
(``ddr+0x394``, name inferred) fails first, near 218 ns (:ref:`bank-limits`). The tests take
the fp2 bank of 2666 and multiply these fields by rate / 2666, rounded up:

.. list-table::
   :header-rows: 1

   * - Word
     - Fields scaled
     - 2666
     - 3200
   * - ``+0x38c``
     - ``[23:16]``
     - ``0x00430000``
     - ``0x00510000``
   * - ``+0x390``
     - ``[31:16]``, ``[7:0]``
     - ``0x05350028``
     - ``0x06400030``
   * - ``+0x394``
     - tRFC; ``[23:16]`` is half of it
     - ``0x80a90151``
     - ``0x80cb0195``
   * - ``+0x398``
     - both halves
     - ``0x017f017f``
     - ``0x01cc01cc``
   * - ``+0x39c``
     - bytes 0 to 2
     - ``0x00141414``
     - ``0x00181818``
   * - ``+0x3a0``
     - every byte
     - ``0x07140a0a``
     - ``0x09180c0c``
   * - ``+0x3a8``
     - ``[7:0]``
     - ``0x00000213``
     - ``0x00000217``
   * - ``+0x3ac``
     - every byte
     - ``0x36541838``
     - ``0x41651d44``
   * - ``+0x3b0``
     - every byte
     - ``0x1c180a18``
     - ``0x221d0c1d``

(``logsRefs/062-fp2-fp3-3200-8gib/readme.md``.) At 3400, ``+0x394`` is ``0x80d701ae`` and
``+0x3ac`` is ``0x456c1f48`` (``logsRefs/082-cpu-gpu-together-3400-8gib/readme.md``).

Latency (CL)
============

The CL is a choice of its own; it does not follow from the rate. Trainings that passed at
fp2, in the SPL:

.. list-table::
   :header-rows: 1

   * - Rate
     - Pass
     - Fail
     - Log
   * - 2666
     - CL16 (smaller window), 22, 26, 32, 36, 40
     - CL10
     - 066
   * - 2700
     - CL16, 22 to 40
     - CL10
     - 067
   * - 2800 to 3200
     - CL22 to 40
     - CL10, 16
     - 067
   * - 3300 to 3500
     - CL22 to 40
     - CL10, 16
     - 070
   * - 3600
     - CL26 to 40; CL22 in 7 of 17 tries
     - CL10, 16
     - 070

* The window depends on the rate and not on the CL. From CL22 to CL40 the latency at one
  rate changes by a few ns.
* **Linux ran above 2666 with CL32 and CL40 only.** Both were clean at 3200 once the DMI
  delays were centred (``logsRefs/068-dmi-centering-3000-3200-8gib/readme.md``).
* CL32 WL14 at x8 is ``+0x300 = 0x00000e1c`` and ``+0x13e4 = 0x1b000a02``. The tests also
  set ``+0x3b4 = 0x08001300`` and ``+0x3b8 = 0x00001100`` at 3200.

Termination and drive
=====================

Above 2666 the tests use a stronger read side. Codes of ``k1_io_lpddr4x``
(``src/lib/k1_ddr_tables.c``):

.. list-table::
   :header-rows: 1

   * - Field
     - Normal
     - Overclock
     - Name in the logs
   * - Rx ODT of the PHY
     - 4
     - 5
     - ``rxodt``
   * - Read drive of the DRAM
     - 4
     - 5
     - ``rxdrv``
   * - SoC ODT
     - 4
     - 6
     - ``socodt``

At 3800 and a core of 1.10 V, only a changed read termination or drive passed both tries.
Write drive, write termination, CA Vref and VDD2 did not help
(``logsRefs/063-voltage-read-side-4266-8gib/readme.md``). It was not tested whether 3200 needs
these codes in Linux.

.. _oc-dmi:

DMI delays and RX Vref
======================

**The DMI delays must be centred.** The hardware training leaves them near an edge and the
independent eye did not move them. The read DBI is on, so one wrong DMI bit inverts a byte.
At 3000 and 3200 this gave 852 wrong words in 100 passes; with the delays centred, none in 200
(``logsRefs/068-dmi-centering-3000-3200-8gib/readme.md``).

**RX Vref should be in the middle of its plateau.** The training keeps the first step of the
widest windows. At 3200 that was step 3 of 3 to 5; the tests fix step 4, with far fewer errors
(``logsRefs/064-linux-3000-3600-8gib/readme.md``). A fixed step is right for one board only; step 4 was
also within one step of the middle on the 16 GiB one, from 3200 to 3600 (log 086).

The U-Boot driver now does both, and the middle of MR14 too, by default. In its shell ``cendmi=``, ``cenrxv=``
and ``centxv=`` turn each one off to compare (:ref:`driver-shell`,
``logsRefs/090-dmi-vref-centering-16gib-8gib/readme.md``). They are still open points of the free firmware
(:doc:`../firmware/notes`).

.. _oc-limits:

How far the rate goes
=====================

The 8 GiB board:

.. list-table::
   :header-rows: 1

   * - Rate
     - What was seen
     - Log
   * - 3000
     - clean at 1.10 + 1.95 V with the DMI delays centred; lower voltages were not searched
     - 068
   * - 3400
     - highest rate with a clean pair of voltages in Linux
     - 071, 082, 086
   * - 3300
     - worse than 3400 at 1.05 + 1.95 V (229 and 251 wrong words, in byte 0). Not explained
     - 071
   * - 3500
     - trains; wrong words in Linux at every voltage, 3 of 5 boots at the highest
     - 071, 086
   * - 3600
     - trains every time; corrupts data in Linux
     - 064, 071, 086
   * - 3933
     - highest rate that trains every time, at 1.16 + 1.95 V. SPL only
     - 063
   * - 4000 to 4266
     - never trained
     - 063

**In Linux the 16 GiB board goes further, up to 3633.** At a core of 1.16 V
(``logsRefs/086-linux-3200-3600-16gib-8gib/readme.md``, ``logsRefs/087-linux-above-3600-16gib/readme.md``,
:ref:`oc-two-boards`):

.. list-table::
   :header-rows: 1

   * - Rate
     - 16 GiB board in Linux
   * - 3600
     - clean, 7 of 7 boots
   * - 3633
     - clean, 4 of 4
   * - 3666
     - clean in 1 of 3
   * - 3700
     - wrong words in 4 of 4, also with the write Vref fixed; one boot had write errors, in byte 6
   * - 3800
     - hangs while the kernel starts
   * - 3866 to 3966
     - hangs before the U-Boot prompt, 4 of 4

The 16 GiB board has about the same limits in training: it passes 3966 in 3 of 3 tries and 4000 in
2 of 3, at 1.16 + 1.95 V. At normal voltages 63 of 72 trainings from
2700 to 3200 passed, against 120 of 120 on the 8 GiB board
(``logsRefs/083-training-series-16gib/readme.md``). Most of these failures came from the software,
which could choose a false RX Vref step (:ref:`rx-vref-false`). With that corrected, 40 of 40
trainings passed at 2800, the rate with the most failures
(``logsRefs/085-eye-corrections-16gib-8gib/readme.md``). The other rates were not repeated.

**A training that passes does not prove a rate**, and neither does a short check in the SPL.
How to prove one is in :doc:`method`.
