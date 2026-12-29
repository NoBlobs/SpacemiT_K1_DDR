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
shell it is about 18 KiB larger. The values that work can be made permanent with the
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
   * - ``native RATE [cen...=0 or 1]``
     - Trains with the table of the driver, 1066 to 2666. Of the settings below it takes only the centring ones
   * - ``continue [SECONDS]``
     - Goes on to U-Boot with the last training, if it passed. With a time, up to 255, the watchdog restarts the board
       after it
   * - ``quit``
     - Normal voltages, then the usual boot
   * - ``info``
     - Supplies, temperatures, Vref, read gate and the window of each data line, for the last training
   * - ``stress [SECONDS] [core=N]``
     - Writes and checks 16 MiB of each rank through the caches, 10 s without a time. With ``core=N`` N cores (up to 8)
       do it at the same time, each one in its own region. A key stops it. After an error ``continue`` asks
       before it boots
   * - ``cpu [MHz]``
     - CPU clock: 614, 819, 1000, 1228 (``vdd`` of 950 mV) or 1600 (1050 mV). Without a value, measures it: SPL runs
       at 307 MHz
   * - ``cci [MHz]``
     - Clock of the CCI-550, between the CPU and the DRAM: 491 (normal), 614 (950 mV), 819 (1050 mV) or 1000
       (1130 mV, and it still hangs with ``core=8``). Stops at 819 by default (:ref:`driver-limits`)
   * - ``read OFFSET``
     - Reads a word of the DDR controller (hexadecimal offset), after a first training
   * - ``wdt SECONDS``
     - Watchdog: the board restarts if a command hangs for this time, up to 255 s; 0 turns it off. The memory check
       tells the watchdog at each MiB, so a long one is not cut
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
   * - ``ceneye=`` 0 or 1
     - Centres the eye with memory patterns. 0 leaves everything as the hardware training found it: the three settings
       below, ``rxfix=`` and ``txfix=`` then have no use, and there is no ``narrowest window``
   * - ``cendmi=`` 0 or 1
     - Centres the DMI line of each byte (:ref:`oc-dmi`)
   * - ``cenrxv=``, ``centxv=`` 0 or 1
     - Read Vref and write Vref (MR14) in the middle of the best steps; 0 takes the first of them
   * - ``mem=`` 1 to 512
     - MiB to write and check in each rank; 1 without it. About 1.5 s for each MiB with 2 ranks, because the caches are
       off
   * - ``vdd=`` 900 to 1050 (1160)
     - Core, in mV. 1050 is the default limit and 1160 the highest one that can be configured
   * - ``vdd2=`` 1060 to 1170, ``vdd1=`` 1700 to 1950
     - DRAM supplies, in mV

Without them, the four ``cen`` settings are the ``CENTERING_*`` options of the build
(:doc:`configuration`).

``train`` works only with x8 DRAM parts. Voltages stay until they are changed, or until ``quit`` or a restart.

How to read ``info``
--------------------

* **Window of each line:** the narrowest one limits the rate. If all the read ones are narrow, try ``rxodt``, ``rxdrv``
  and ``socodt``; for the write ones ``txodt``, ``txpdrv`` and ``txndrv``. They are measured by the eye centring, so with
  ``ceneye=0`` there is only ``-``.
* **Refresh code (MR4):** temperature range of the DRAM, 3 at 85 °C and less when cooler.
* **DQS oscillator:** grows with ``vdd2``. Compare it only with other counts of the same board and rate.
* **SoC temperature:** of the K1 only. The DRAM can be much cooler or hotter.

``stress`` finds errors that the check of ``train`` misses, but not in a few seconds: **the K1 must be hot**. After an
error it tells how many words had the data of 16 bytes before or after. These come from the K1, not from a data line.

For the highest load::

   volt vdd=1050
   cpu 1600
   cci 819
   stress 180 core=8

``continue`` and ``quit`` go back to 614 MHz (CPU) and 491 MHz (CCI). Done like this, ``stress`` finds
the limit of Linux on the 16 GiB board: 3633 MT/s is clean and 3650 fails. With the K1 below about 70 C even 3666 was
clean. The 8 GiB board fails from 3500 on in both (``logsRefs/094-stress-linux-limits-k1-temperature-16gib-8gib/readme.md``).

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
* ``continue`` was ``boot``, ``cendmi=1`` was ``dm=2``, and a core above 1100 mV needed ``keep=1`` to stay on;
* ``lock``, ``hang``, ``set=``, ``force=``, ``pird=``, ``piwr=``, ``cfg4=`` and the latency measurement were
  left out of the driver.

State
=====

* ``[measured]`` BPI-F3 with 8 GiB (Samsung) and with 16 GiB (Micron), both LPDDR4X, 2 ranks, x8: training at
  2666 MT/s, U-Boot and Linux, with memory tests without errors (log 085).
* ``[measured]`` The fallback 2666 → 2400 → 2133 on both boards, with fp2 forced to fail
  (``logsRefs/058-fp3-2133-lpddr4x/readme.md``). The steps below 2133 were not run.
* ``[measured]`` The shell and the overrides on both boards, up to 3400 MT/s, to the U-Boot prompt
  (``logsRefs/089-driver-shell-overrides-16gib-8gib/readme.md``). Linux with a training of the shell at 2666
  (``logsRefs/092-shell-info-stress-16gib-8gib/readme.md``); not yet above it.
* ``[measured]`` The centring of the DMI lines and of both Vref, and their switches in the shell, on both boards at 2666
  and 3200 MT/s (``logsRefs/090-dmi-vref-centering-16gib-8gib/readme.md``).
* ``[open]`` LPDDR4 (non-X), 1 rank and x16: in the code, not tested on a board.

.. toctree::
   :maxdepth: 1

   configuration
   operation
