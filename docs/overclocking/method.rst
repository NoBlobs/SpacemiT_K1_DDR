.. SPDX-License-Identifier: GPL-2.0-or-later

=====================
How to test a setting
=====================

A setting is only as good as its test. Many settings here looked right in one test and failed in the
next one:

.. list-table::
   :header-rows: 1

   * - Passed
     - and then
     - Log
   * - training, with good windows
     - wrong data in the first check (tRFC)
     - 061, 062
   * - training and a 4 MiB check at 3600, every time
     - corrupts data in Linux
     - 063, 064
   * - training at 3200 and 0.90 V
     - hangs while loading U-Boot
     - 069
   * - one boot at 3000 with 1 wrong word
     - 845 in the next, same settings
     - 068
   * - one clean boot at 3500
     - a wrong word in the second
     - 071
   * - training at 3966, 3 of 3, on the 16 GiB board
     - hangs before the U-Boot prompt
     - 087
   * - two clean boots at 3300 with 1.16 + 1.80 V
     - 4 wrong words in the third
     - 071, 086

The order that worked
=====================

#. **Start at the highest voltage and go down**, one supply at a time. A failure at the top then speaks
   against the rate and not against the voltage.
#. **Train several times.** The result changes from one training to the next.
#. **Test in Linux with all cores**, at the voltage that will be used, over most of the memory, and read
   wrong words again to tell read errors from write errors. A pair counted as clean after two boots of
   40 s. That is a filter, not a proof.
#. **Repeat with a real load:** builds whose files are compared with those of 2666 (logs 072, 073), and the
   CPU and the GPU together (logs 081, 082).
#. **Measure the same rate twice** before believing a small gain. Two boots at 3200 gave 2.51 and 2.62 GB/s
   of GPU writes with the same settings.

Start every test from a boot path that a hang cannot break: the tests ran from RAM, with the watchdog of
the SoC on, and returned to normal voltages at the end (:ref:`oc-recovery`).

Not covered
===========

* The 16 GiB board above 2666 MT/s for longer than 40 s, or with the GPU. It also
  needs MR21 as the last mode register access at any rate
  (``logsRefs/057-mr21-last-ca-cmd-16gib/readme.md``).
* Hours of load at any rate above 2666; the longest run at 3200 is 27 minutes.
* The temperature: this Linux has no driver for the sensor. Whether a heatsink on
  the DRAM helps is open: most tests of the 16 GiB board had one, but no failing point was compared
  without it (log 086).
* Other boards and chips. The voltages here may not fit another K1.
* 3200 and 3400 with the GPU free to go idle: the tests kept it powered on (:ref:`oc-cci-linux`).
* The standalone firmware above 2666: all of this ran with the U-Boot driver.
