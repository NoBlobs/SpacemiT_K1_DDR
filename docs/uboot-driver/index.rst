.. SPDX-License-Identifier: GPL-2.0-or-later

=============
U-Boot Driver
=============

The DDR init of this project also exists as a **native driver of the U-Boot SPL**. It is compiled
into the SPL, so the image needs no ``ddr_fw.bin`` at all, neither the proprietary one nor the free one of
:doc:`../firmware/index`.

The driver is a patch series for mainline U-Boot, kept in https://github.com/NoBlobs/u-boot. It was sent to
the U-Boot list as an RFC and is **not in mainline**.

Driver or firmware
==================

Both do the same bring-up from the same source files, in two forms:

.. list-table::
   :header-rows: 1
   :widths: 26 37 37

   * -
     - Standalone firmware
     - U-Boot driver
   * - Form
     - ``free_spacemit_k1_ddr_fw.bin``, called at ``0xc082d000``
     - part of ``u-boot-spl.bin``
   * - Source
     - ``src/`` of this repository
     - ``drivers/ram/spacemit/`` in U-Boot
   * - Change in U-Boot
     - none, only ``DDR_FW_FILE`` (:doc:`../uboot-spl/integration`)
     - the patch series
   * - Memory type
     - fixed when the image is built
     - from the board EEPROM: LPDDR4X or LPDDR4
   * - When all rates fail
     - the SPL does not look at the return value
     - the SPL prints the step that failed and stops
   * - Messages
     - silent, unless the SPL passes ``puts``
     - three lines at each boot (:doc:`operation`)
   * - Options
     - build flags (:doc:`../firmware/build-and-image`)
     - Kconfig (:doc:`configuration`)

Use the firmware with an unchanged U-Boot. Use the driver when U-Boot is built anyway.

What is the same
================

The training passes, the tables, the software eye, the order of the rates and the last MR21 access on 16 GiB
are the same code, adapted to the types and the style of U-Boot. The pages of :doc:`../firmware/index` and
:doc:`../hardware/index` therefore describe both. A correction must be made in both trees: for example, the
two defects of the independent eye were corrected in both on the same day
(``logsRefs/085-eye-corrections-16gib-8gib/readme.md``).

Files in ``drivers/ram/spacemit/``:

.. list-table::
   :header-rows: 1

   * - File
     - Content
     - In ``src/lib/``
   * - ``k1_ddr_spl.c``
     - entry point, choice of the rate, messages
     - only in the driver
   * - ``k1_ddr_boot.c``
     - boot sequence and fallback
     - same name
   * - ``k1_ddr_init.c``
     - PLL, controller, address map, DFC
     - same name
   * - ``k1_ddrt.c``
     - training by the hardware engine
     - same name
   * - ``k1_ddr_eye.c``
     - centring by memory patterns
     - same name
   * - ``k1_ddr_tables.c``
     - timings and drive settings
     - same name
   * - ``k1_ddr_tune.c``
     - training with other rates, timings and voltages; compiled only for the shell or the overrides
     - only in the driver
   * - ``k1_ddr_shell.c``
     - the :ref:`shell <driver-shell>`; compiled only with it
     - only in the driver

.. _driver-shell:

Driver shell
============

The driver has an optional **command line in the SPL**. It trains the DRAM as often as wanted, with other rates,
timings and voltages, without a new build or a new image. A good training can go on to U-Boot and Linux.

It is patch 5 of the series and is off by default. ``CONFIG_SPL_SPACEMIT_K1_DDR_SHELL`` is the time in seconds that the
SPL waits for a key; **0 means no shell**. With 0 the SPL is identical, byte by byte, to one without the patch. With the
shell it is about 10 KiB larger. The values that work can be made permanent with the
:ref:`overrides <driver-overrides>`.

.. warning::

   For experiments only. A voltage above the datasheet can damage the board, and a training that passes can still
   corrupt data. The core stops at 1050 mV unless ``..._SHELL_LIMIT_MAX_VDD`` is raised (:ref:`driver-limits`).

Start
-----

.. code-block:: text

   k1-ddr: vdd 900 mV, vdd2 1100 mV, vdd1 1800 mV
   k1-ddr: press a key for the DDR shell (3 s)
   DDR> train rate=2666
   k1-ddr: vdd 900 mV, vdd2 1100 mV, vdd1 1800 mV
   training at 2666 MT/s (fp2)
   k1-ddr: memory: 1 MiB in each rank, 0 wrong words
   narrowest window: read 9 of 32, write 10 of 48
   PASS: 8192 MB at 2666 MT/s (fp2)
   DDR> continue

* At each start it sets the three supplies back to normal, because the PMIC keeps them over a restart
  (:ref:`oc-recovery`).
* **Without a key the boot is the usual one.** So the shell can stay on the eMMC of a test board.
* A hang during a command ends by the watchdog, if ``wdt`` was set, and the board starts again.

Commands
--------

.. list-table::
   :header-rows: 1
   :widths: 34 66

   * - Command
     - Effect
   * - ``train rate=MT/s [NAME=VALUE ...]``
     - One complete training with the settings given. Nothing is kept from the last one, except the voltages
   * - ``volt [vdd=] [vdd2=] [vdd1=]``
     - Sets the supplies, in mV, and reads them back. Without a value it only shows them
   * - ``native RATE``
     - Trains with the table of the driver, 1066 to 2666
   * - ``continue [SECONDS]``
     - Goes on to U-Boot with the last training, if it passed. With a time, up to 255, the watchdog restarts the board
       after it
   * - ``quit``
     - Normal voltages, then the usual boot
   * - ``read OFFSET``
     - Reads a word of the DDR controller (hexadecimal offset), after a first training
   * - ``wdt SECONDS``
     - Watchdog during each command, up to 255 s; 0 turns it off
   * - ``help``
     - The commands, and every setting with the limits of this build

Settings of ``train``
---------------------

.. list-table::
   :header-rows: 1
   :widths: 34 66

   * - Setting
     - Meaning
   * - ``rate=`` 700 to 4300
     - Data rate. Required
   * - ``fp=`` 0 to 3
     - Frequency point; 2 without it. fp0 and fp1 run at half of the PLL
   * - ``cl=`` 10, 16, 22, 26, 32, 36, 40
     - Latency at x8; 26 without it. WL and the read gate follow, or are given with ``wl=`` and ``gate=``
   * - ``trcd= trp= tras= trc= trfc=``
     - In clocks, or in time after ``rate=``: ``trcd=18ns``. Without them, the times of 2666 (:ref:`oc-timings`)
   * - ``3ac[15:8]=40``, ``3a0=09180c0c``
     - Any other field or word of the timing bank, by address. The limits do not apply here
   * - ``rxodt= rxdrv= socodt=`` ...
     - Terminations, drives and starting Vref, as register codes. Also ``txodt txpdrv txndrv cavref txvref rxvref rxpucal``
   * - ``rxfix=`` 0 to 15, ``txfix=`` 21 to 36
     - Fixed RX Vref step, fixed MR14, in place of the ones found
   * - ``dm=`` 0 or 1
     - DMI line left as it is, or centred (1, the default, :ref:`oc-dmi`)
   * - ``mem=`` 1 to 512
     - MiB to write and check in each rank; 1 without it
   * - ``vdd=`` 900 to 1050 (1160)
     - Core, in mV. 1050 is the default limit and 1160 the highest one that can be configured
   * - ``vdd2=`` 1060 to 1170, ``vdd1=`` 1700 to 1950
     - DRAM supplies, in mV

``train`` works only with x8 DRAM parts. Voltages stay until they are changed, or until ``quit`` or a restart.

Example: 3200 MT/s for Linux
----------------------------

The settings of the best pair for 3200 (:ref:`oc-settings`):

.. code-block:: text

   DDR> train rate=3200 fp=2 cl=32 rxodt=5 rxdrv=5 socodt=6 rxfix=4 mem=4 vdd=1050 vdd1=1900
   DDR> continue

``narrowest window`` tells the margin, in delay steps: the narrowest line at the Vref in use. A higher number is
better. **PASS says only that the DRAM can be used now.** The test that counts runs in Linux, with a device tree that
keeps the core voltage (:ref:`oc-linux-voltage`, :doc:`../overclocking/method`).

How to load it
--------------

* **From RAM**, over the USB download mode (FDL): nothing is written, and a restart brings back the normal SPL.
* **From the eMMC**, in the SPL slot of ``boot0``: a hang then needs no button. Keep a copy of the normal SPL.

The version in the logs
-----------------------

The logs up to 088 used an earlier version, called ``testing_driver``. It is not in the series. The training and its
words are the same, but the lines differ:

* its result is a ``SWEEP`` line, with ``bad`` for the wrong words and ``lat`` for the latency of each rank in ps, and a
  ``WIN`` line for the narrowest window;
* ``continue`` was ``boot``, ``dm=1`` was ``dm=2``, and a core above 1100 mV needed ``keep=1`` to stay on;
* ``stress``, ``lock``, ``hang``, ``set=``, ``force=``, ``pird=``, ``piwr=``, ``cfg4=`` and the latency measurement were
  left out of the driver.

State
=====

* ``[measured]`` BPI-F3 with 8 GiB (Samsung) and with 16 GiB (Micron), both LPDDR4X, 2 ranks, x8: training at
  2666 MT/s, U-Boot and Linux, with memory tests without errors (log 085).
* ``[measured]`` The fallback 2666 → 2400 → 2133 on both boards, with fp2 forced to fail
  (``logsRefs/058-fp3-2133-lpddr4x/readme.md``). The steps below 2133 were not run.
* ``[open]`` LPDDR4 (non-X), 1 rank and x16: in the code, not tested on a board.

.. toctree::
   :maxdepth: 1

   configuration
   operation
