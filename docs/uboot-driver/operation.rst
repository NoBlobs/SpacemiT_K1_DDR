.. SPDX-License-Identifier: GPL-2.0-or-later

======================
Operation and messages
======================

Where it runs
=============

``ddr_early_init()`` in ``board/spacemit/k1/spl.c`` reads the EEPROM and calls

.. code-block:: c

   int spacemit_k1_ddr_init(u32 cs_num, u32 data_rate, bool is_lpddr4);

The sequence is that of :doc:`../firmware/boot-sequence`: a first pass at fp0 to read the size and the width of the
DRAM, the training of each frequency point, the change to the final rate, and the centring of the data eye there.
After it the SPL makes its own check, a word at address 0, and prints ``DDR is ready``.

The driver runs before the SPL clears ``.bss``, so it has no static variables that need to start at zero.
It uses the supplies as the SPL set them, with the core at 0.90 V, and changes no voltage, unless an :ref:`override <driver-overrides>` or
the :ref:`shell <driver-shell>` does.

A normal boot
=============

.. code-block:: text

   k1-ddr: training requested at 2666 MT/s (fp2), eye centering enabled
   k1-ddr: detected LPDDR4X 8192 MB (2 CS, x8)
   k1-ddr: training successful! running at 2666 MT/s (fp2)
   DDR is ready

With ``SHOW_TIMINGS`` one more line follows, here at 2133 MT/s (log 058):

.. code-block:: text

   k1-ddr: timings: CL26 WL12 tRCD20 tRP20 tRAS45 tRC68 (clocks at 1066 MHz)

Other messages
==============

.. list-table::
   :header-rows: 1
   :widths: 58 42

   * - Message
     - Meaning
   * - ``training at 2666 MT/s (fp2) failed! Retrying at 2400 MT/s (fp2)``
     - The board goes on with a lower rate. Seen at every boot, it points to a weak board or a wrong setting
   * - ``3200 MT/s is not supported, using 2666 MT/s``
     - The EEPROM asks for a rate that the driver does not have
   * - ``training requested at 3200 MT/s (fp2), with values of the configuration``
     - An :ref:`override <driver-overrides>` is in use
   * - ``training at 3200 MT/s (fp2) failed! (...) Retrying with the values of the driver``
     - The overrides did not work, and the tables are used instead
   * - ``training at 1066 MT/s (fp1) failed! (<step>, rc=<code>)``
     - No rate works, or a PLL does not lock. ``DDR init failed`` follows, and the SPL stops

``training successful!`` says that the training and its short checks passed. **It does not prove that the memory is
free of errors**; that takes a memory test in Linux (:doc:`../overclocking/method`).

More output
===========

``#define DEBUG`` at the top of ``drivers/ram/spacemit/k1_ddr_spl.c`` prints every step: PLL words, each training
pass, and the width and the centre of the window of every line.
