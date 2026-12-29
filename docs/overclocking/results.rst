.. SPDX-License-Identifier: GPL-2.0-or-later

==================
What it is worth
==================

One table for all rates, measured by the same programs with the core at 1.10 V, CPU at 1.6 GHz, CCI at
819.2 MHz and GPU at 1 GHz (``logsRefs/081-cpu-gpu-together-2400-3200-8gib/readme.md``,
``logsRefs/082-cpu-gpu-together-3400-8gib/readme.md``). One boot at 2400 and 2666, two at 3200 and 3400.

.. list-table::
   :header-rows: 1
   :widths: 34 11 11 11 11 11 11

   * -
     - 2400
     - 2666
     - 3200
     - 3400
     - 2666 → 3200
     - 3200 → 3400
   * - CPU reads, GB/s
     - 8.51
     - 9.34
     - 10.68
     - 11.00
     - +14 %
     - +3 %
   * - CPU writes, GB/s
     - 7.52
     - 8.31
     - 9.79
     - 10.36
     - +18 %
     - +6 %
   * - CPU latency in 64 MiB, ns
     - 259
     - 247
     - 239
     - 234
     - −3 %
     - −2 %
   * - GPU reads, GB/s
     - 6.78
     - 7.00
     - 7.24
     - 7.31
     - +3 %
     - +1 %
   * - GPU reads **while the CPU reads**, GB/s
     - 2.44
     - 2.71
     - 3.25
     - 3.42
     - +20 %
     - +5 %
   * - CPU reads **while the GPU reads**, GB/s
     - 6.45
     - 7.09
     - 8.25
     - 8.58
     - +16 %
     - +4 %
   * - vkmark ``clear``, FPS
     - 629
     - 657
     - 676
     - 681
     - +3 %
     - +1 %
   * - vkmark ``clear`` **while the CPU reads**
     - 244
     - 272
     - 303
     - 313
     - +11 %
     - +3 %
   * - vkmark ``desktop``, FPS
     - 51.0
     - 51.2
     - 51.5
     - 51.5
     - +0.5 %
     - none
   * - vkmark ``desktop`` **while the CPU reads**
     - 41.8
     - 43.2
     - 44.8
     - 45.4
     - +4 %
     - +1 %

* **The CPU gains from the DDR rate,** if the CCI is at 819.2 MHz (:ref:`oc-cci`).
* **The GPU alone gains little.** Its own clock limits it: from 819.2 MHz to 1 GHz vkmark makes 16 to
  21 % more frames (``logsRefs/080-vkmark-2400-3200-8gib/readme.md``).
* **With both on the memory, graphics gains several times as much**, but a faster DDR does not make up
  for the loss: ``clear`` at 3400 with a busy CPU has less than half of its frames at 2400 without it.
* **3400 adds a quarter to a half of what 3200 did**, with less margin.
* **Ordinary programs gain far less than the bandwidth.** A GCC build of U-Boot takes 202 s at 3200
  and 205 s at 2666 (``logsRefs/072-gcc-builds-3200-8gib/readme.md``).

The 16 GiB board up to 3600
===========================

CPU only, core at 1.16 V, CPU at 1.6 GHz, CCI at 819.2 MHz
(``logsRefs/086-linux-3200-3600-16gib-8gib/readme.md``):

.. list-table::
   :header-rows: 1

   * -
     - 3200
     - 3400
     - 3600
     - 3200 → 3600
   * - CPU writes, GB/s
     - 9.9 to 10.0
     - 10.6
     - 11.1 to 11.4
     - +11 to 14 %
   * - CPU latency in 1 GiB, ns
     - 372 to 374
     - 364 to 366
     - 356 to 360
     - about −4 %

3633 measures the same as 3600 (``logsRefs/087-linux-above-3600-16gib/readme.md``).

The read bandwidth of this board varies from 7.9 to 10.7 GB/s from boot to boot and does not follow the
rate, so a gain cannot be given. The cause was not examined.

What each side loses when both use the memory
=============================================

When both read, the GPU keeps 36 to 45 % of its bandwidth and the CPU 76 to 77 % (2400 to 3200).
Against a CPU that writes, the GPU's reads fall to 18 to 20 %. A GPU that writes raises the latency of
the CPU from 236 to 382 ns at 3200. The same cores computing without memory change nothing. Why the CPU
gets more was not examined.

What the GPU gains alone depends on the program
===============================================

The fastest of 20 read shaders gains 6 % from 2400 to 3200, others up to 26 %
(``logsRefs/077-gpu-read-shapes-2400-3200-8gib/readme.md``). From 2666 to 3200 the GPU writes 7 % faster
(``logsRefs/079-gpu-bandwidth-new-read-8gib/readme.md``), ``vkcube`` makes at most 3 % more frames
(``logsRefs/078-vkcube-2400-3200-8gib/readme.md``) and ``vkmark`` 2.7 % (log 080).
