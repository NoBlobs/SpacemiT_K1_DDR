.. SPDX-License-Identifier: GPL-2.0-or-later

=======================
Build and configuration
=======================

Build
=====

``apply.sh`` of https://github.com/NoBlobs/u-boot applies the patches to the pinned U-Boot, in ``build/u-boot``.
There:

.. code-block:: sh

   export CROSS_COMPILE=riscv64-linux-gnu- ARCH=riscv
   export OPENSBI=/path/to/fw_dynamic.bin
   make spacemit_k1_defconfig
   make                                   # -> u-boot-spl-ddr.bin

``DDR_FW_FILE`` is not needed. The image must be signed for the BootROM like any other first stage
(:doc:`../uboot-spl/integration`).

Options
=======

.. list-table::
   :header-rows: 1
   :widths: 44 12 44

   * - Option
     - Default
     - Effect
   * - ``CONFIG_SPL_SPACEMIT_K1_DDR``
     - y for the K1
     - The driver itself. With ``n`` the SPL loads ``ddr_fw.bin`` as before, and ``DDR_FW_FILE`` is needed
       again
   * - ``CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE``
     - n
     - Uses the values of the ``OVERRIDE_*`` options below. With ``n`` they are ignored
   * - ``CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE_RATE``
     - 2666
     - Rate in MT/s to use instead of the one in the EEPROM: 2666, 2400, 2133, 1333, 1200 or 1066, which have a table
       in the driver, or any other from 700 to 4300. It does not accept 0 (:ref:`driver-overrides`)
   * - ``CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE_FP``
     - 2
     - Frequency point of the final rate, 0 to 3. Here 0 is fp0 (:ref:`driver-overrides`)
   * - ``CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE_*``
     - 0
     - Other values fixed at build time (:ref:`driver-overrides`)
   * - ``CONFIG_SPL_SPACEMIT_K1_DDR_CENTERING_EYE``
     - y
     - Centres Vref and the delay of every data line with memory patterns after the hardware training. It takes
       most of the time: about 3 s, and less than 1 s without it
   * - ``CONFIG_SPL_SPACEMIT_K1_DDR_CENTERING_DMI``
     - y
     - Also centres the delays of the DMI line of each byte (:ref:`oc-dmi`). It needs ``CENTERING_EYE``. It
       takes 0.41 s
   * - ``CONFIG_SPL_SPACEMIT_K1_DDR_CENTERING_RXVREF``
     - y
     - Uses the mean of the read Vref steps with the widest window, not the first one. It needs ``CENTERING_EYE``
   * - ``CONFIG_SPL_SPACEMIT_K1_DDR_CENTERING_TXVREF``
     - y
     - The same for the write Vref, MR14. It also searches above 36, up to 50, because the widest windows often do not
       end there. It needs ``CENTERING_EYE``
   * - ``CONFIG_SPL_SPACEMIT_K1_DDR_SHOW_TIMINGS``
     - n
     - One more line at boot with CL, WL, tRCD, tRP, tRAS and tRC, read back from the controller
   * - ``CONFIG_SPL_SPACEMIT_K1_DDR_SHELL``
     - 0
     - Seconds to wait for a key to open the :ref:`shell <driver-shell>`, up to 60. 0: no shell
   * - ``CONFIG_SPL_SPACEMIT_K1_DDR_SHELL_LIMIT_MIN_*``, ``..._LIMIT_MAX_*``
     - full range, core 1050 mV, ``cci`` 819 MHz
     - What the shell accepts for each setting (:ref:`driver-limits`)

With the defaults, the shell and the overrides are not in the SPL at all: ``u-boot-spl.bin`` is identical, byte by byte,
to the one without these two patches.

.. _driver-overrides:

Overrides
=========

``CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE_<NAME>`` replaces a value of the driver at every boot.
**All of them are ignored without** ``CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE=y``. With it, ``RATE`` and ``FP``
always apply: ``RATE`` does not accept 0, and 0 in ``FP`` is fp0. For the other values, 0 leaves the choice to the driver.

The names are those of the settings of the :ref:`shell <driver-shell>`:

.. list-table::
   :header-rows: 1
   :widths: 56 44

   * - ``<NAME>``
     - Value
   * - ``RATE``
     - MT/s
   * - ``FP``
     - frequency point: 0, 1, 2 (default) or 3
   * - ``CL``, ``WL``, ``GATE``, ``TRCD``, ``TRP``, ``TRAS``, ``TRC``, ``TRFC``
     - clocks
   * - ``SOCODT``, ``TXODT``, ``RXODT``, ``RXDRV``, ``TXPDRV``, ``TXNDRV``, ``CAVREF``, ``TXVREF``, ``RXVREF``
     - register code
   * - ``RXFIX``, ``TXFIX``
     - final RX Vref step, final MR14
   * - ``VDD``, ``VDD2``, ``VDD1``
     - mV

If ``FP`` is not 2, another value is not 0, or the rate has no table, the SPL first trains with these values and
checks 1 MiB of each rank. The timings that are not given keep the times of 2666. **If this fails, it goes back to the
normal voltages and to the tables of the driver**, with the rates below. This works only with x8 parts, and the code 0
(off) cannot be chosen.

For example, the settings of 3200 MT/s from :ref:`oc-settings`:

.. code-block:: text

   CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE=y
   CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE_RATE=3200
   CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE_CL=32
   CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE_RXODT=5
   CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE_RXDRV=5
   CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE_SOCODT=6
   CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE_RXFIX=4
   CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE_VDD=1050
   CONFIG_SPL_SPACEMIT_K1_DDR_OVERRIDE_VDD1=1900

.. warning::

   A value that trains but is not stable is used again at every boot, and the fallback does not see it. Try it in the
   shell and in Linux first. Linux may also lower the core voltage (:ref:`oc-linux-voltage`).

.. _driver-limits:

Limits of the shell
===================

``CONFIG_SPL_SPACEMIT_K1_DDR_SHELL_LIMIT_MIN_<NAME>`` and ``CONFIG_SPL_SPACEMIT_K1_DDR_SHELL_LIMIT_MAX_<NAME>`` exist for
every name of the table above except ``FP``. The shell refuses what is outside, and ``help`` shows the limits:

.. code-block:: text

   DDR> train rate=3700
   rate is limited to 700..3600
   rate: not accepted

By default they are as wide as the hardware fields, except for the core: ``LIMIT_MAX_VDD`` is 1050 mV and can be raised
to 1160. They do not apply to fields given by address, nor to the overrides.

The clocks of the shell have limits too, in MHz:

* ``LIMIT_MIN_CPU`` and ``LIMIT_MAX_CPU``, 614 and 1600, for ``cpu``. ``continue`` and ``quit`` go to 614 in any case.
* ``LIMIT_MIN_CCI`` and ``LIMIT_MAX_CCI``, 491 and 819, for ``cci``. The boot goes on at 491. 1000 also needs ``LIMIT_MAX_VDD`` at 1130 or more, and hung in every ``stress``
  with 8 cores.

Which rate is used
==================

#. ``OVERRIDE_RATE``, if ``OVERRIDE`` is on;
#. otherwise the rate in the board EEPROM;
#. otherwise 2666 MT/s.

A rate that is not in the list is lowered to the next one that is, with a warning. If the training fails, the
driver tries the next lower rate:

.. code-block:: text

   2666 (fp2) -> 2400 (fp2) -> 2133 (fp3) -> 1333 (fp0) -> 1200 (fp0) -> 1066 (fp1)

A PLL that does not lock, or a wrong argument, ends the search at once: a lower rate would not help. An attempt does
not train a point that is faster than its own rate. The number of ranks and the memory type come
from the EEPROM too, or are 2 ranks and LPDDR4X without one. The density and the width (x8 or x16) are read from
the DRAM.

**The driver never picks a rate above 2666 by itself.** It takes ``OVERRIDE_RATE`` or the shell, and what such a rate
needs is in :doc:`../overclocking/index`.
