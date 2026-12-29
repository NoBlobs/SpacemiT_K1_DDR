.. SPDX-License-Identifier: GPL-2.0-or-later

=============
Boot sequence
=============

``k1_ddr_boot()`` (``lib/k1_ddr_boot.c``) decides **what** happens and **in
which order**. It owns no register knowledge beyond reading a few status words
for the report: every hardware action is a call into ``k1_ddr_init.c`` or
``k1_ddrt.c``. The sequence is ``[measured]`` end-to-end on both reference
boards (``logsRefs/020-eeprom-cs-num-16gib/readme.md``,
``logsRefs/021-eeprom-cs-num-8gib/readme.md``). The image wraps it in
``k1_ddr_boot_fallback()`` so a training (or independent-eye) failure retries at
a safer rate (``logsRefs/029-fallback-2666-to-2400-16gib/readme.md``).

.. code-block:: c

   int k1_ddr_boot(const struct k1_ddr_boot_cfg *cfg,
                   const struct k1_ddrt_env *env,
                   struct k1_ddr_boot_report *rep);

   int k1_ddr_boot_fallback(struct k1_ddr_boot_cfg *cfg, ...);

Steps
=====

.. list-table::
   :header-rows: 1
   :widths: 6 40 34 20

   * - #
     - Action
     - Call
     - Failure step
   * - 0
     - validate arguments
     - —
     - ``args`` (−EINVAL)
   * - 1
     - build the hardware context, compute the final fp
     - ``k1_ddr_hw_init``, ``k1_ddr_final_fp``
     - —
   * - 2
     - PLL1/PLL2, lock, SW-FC to fp0, MC clock
     - ``k1_ddr_pll_init``
     - ``pll-lock`` / ``sw-fc``
   * - 3
     - Device_Init with x16 timings
     - ``k1_ddr_device_init(x8=false)``
     - ``mc-program`` / ``dfi-init`` / ``dram-init``
   * - 4
     - first training pass at fp0
     - ``k1_boot_pass(0)``
     - ``training``
   * - 5
     - read MR5 and MR8 (rank 0, channel 0)
     - ``k1_ddrt_mr_read`` ×2
     - ``mr-read``
   * - 6
     - derive size and geometry from MR8
     - ``k1_ddr_geometry``
     - ``address-map`` (−EINVAL)
   * - 7
     - if x8: MC reset, Device_Init again with x8 overlays
     - ``k1_ddr_mc_reset``, ``k1_ddr_device_init(x8=true)``
     - ``mc-program`` / ``dfi-init`` / ``dram-init``
   * - 8
     - program the address map
     - ``k1_ddr_map_apply``
     - —
   * - 9
     - load the DFC table (MR21 variant when the size is 16 GiB)
     - ``k1_ddr_dfc_table_load``
     - —
   * - 10
     - second training pass at fp0
     - ``k1_boot_pass(0)``
     - ``training``
   * - 11
     - for each fp of the plan: DFC, then a pass
     - ``k1_boot_dfc(fp)``, ``k1_boot_pass(fp)``
     - ``dfc`` / ``training``
   * - 12
     - 16 GiB only: MR21 write
     - ``k1_ddr_mr21_16g()``
     - —
   * - 13
     - final DFC to the final fp
     - ``k1_boot_dfc(final)``
     - ``dfc``
   * - 14
     - 16 GiB only: MR21 write again, because the MR14 check of step 13 undoes
       it (:ref:`mr21-last`)
     - ``k1_ddr_mr21_16g()``
     - —

Each failure returns at once through ``k1_boot_end()``, which fills the report
and logs ``k1-ddr: <step> failed, rc <rc>``.

Argument validation
-------------------

Refused with ``-EINVAL`` (step ``args``) when: ``rep`` is ``NULL`` (nothing is
written), ``cfg`` is ``NULL``, ``ddr``, ``pmu`` or ``dfc_win`` is 0, ``cs_num``
is not 1 or 2, ``env`` is ``NULL``, or ``env->now_us`` is ``NULL``. No register
is touched in any of these cases (a test checks that the model saw zero MMIO
writes).

``type == K1_DDR_LPDDR4`` is enabled in ``k1_ddr_boot()`` (using the LPDDR4 IO
table, WDQS words and PHY LDO setting), but remains untested
on silicon (:doc:`notes`).

Rate handling — ``k1_ddr_final_fp()``
-------------------------------------

.. list-table::
   :header-rows: 1
   :widths: 60 40

   * - ``data_rate``
     - final fp
   * - 2400, 2666
     - 2
   * - 1066
     - 1
   * - 2133
     - 3 (PLL2; both memory types, ``logsRefs/058``)
   * - 1333
     - 0 (PLL1 at the 2666 VCO; fp0 ≈1333 MT/s)
   * - anything else (1200, 1600, 0, 2667, 2700, 3200, 4266 …)
     - 0 (PLL1 at the 2400 VCO)

The PLL1 programming uses the 2666 pair when ``data_rate`` is 2666 or 1333
(:doc:`controller-init`); every other value uses the 2400 setting.

Pass plan — ``k1_ddr_dfc_plan()``
---------------------------------

The frequency points trained after the second fp0 pass, in order:

.. list-table::
   :header-rows: 1
   :widths: 40 60

   * - final fp
     - plan
   * - 0 or 1
     - 1
   * - 2
     - 1, 2
   * - 3
     - 1, 3

Each attempt trains only the points its own rate needs. A 2666, 2400 or 2133
request runs **four** passes (fp0, fp0, fp1, final) and **three** DFCs (fp1,
final, final again: the last one is always issued, and is idempotent). A
1333, 1200 or 1066 request runs three passes and two DFCs. fp2 used to be
trained for every rate, so a part that could not train it failed at the slower
rates too. The report keeps up to four pass summaries.

x8 handling
-----------

``k1_ddr_geometry()`` sets ``x8`` when ``MR8[7:6] == 1``. In that case the boot
sets ``rep->byte_mode``, pulses the MC reset and re-runs the whole Device_Init
with the x8 overlays. The PLLs are not touched again. The first pass ran with
x16 timings on purpose: it only has to make MR8 readable.

``k1_boot_pass()``
------------------

Runs ``k1_ddrt_train_pass()`` with ``{ ddr, cs_num, boot_pp = pp }``, appends a
``k1_ddr_pass_summary`` to the report, calls ``cfg->on_pass(pass_ctx, &res, pp)``
when set, and returns the pass result. ``on_pass`` returns ``int``: if the PI
pass succeeded, a non-zero observer code becomes the pass result (so the first
independent-eye FAIL stops the remaining frequency points). The full
``struct k1_ddrt_result`` lives in this function's frame and is discarded after
the observer returns.

Rate fallback
-------------

``k1_ddr_boot()`` is one attempt at ``cfg->data_rate``.
``k1_ddr_boot_fallback()`` repeats it down a ladder when the failure is
retryable:

2666 → 2400 → 2133 → 1333 → 1200 → 1066

A request starts at its own rate; 1066 has no next one. The PLLs give nothing
between 2133 and 1333. The ladder was checked on both boards down to 2133
(``[measured]`` in ``logsRefs/058-fp3-2133-lpddr4x/readme.md``, with the U-Boot
driver and fp2 forced to fail); the steps below it are ``[open]`` on silicon.

``EINVAL`` / ``ENOSYS`` (bad arguments, unsupported MR8) and
``ETIMEDOUT`` at PLL lock or SW-FC are not retried. Training ``EIO``, a
DFC timeout, and a non-zero ``after()`` (the final independent eye) are.
An MC reset sits between attempts so the next ``k1_ddr_pll_init()`` starts
from a cold controller; falling to a 2400 VCO also restores the BootROM
PLL1 analog word (:doc:`controller-init`). ``cfg->data_rate`` is left at
the rate of the last attempt. Success after a retry still returns 0.

When ``after()`` succeeds on a 16 GiB part, ``k1_ddr_mr21_16g()`` runs once
more: the callback may access mode registers (the blob prints them and centres
MR14), and MR21 has to be the last access (:ref:`mr21-last`).

``k1_boot_dfc()``
-----------------

#. ``k1_ddr_dfc(hw, fp)``; on failure returns its code.
#. one **discarded** MR14 read on rank 0 / channel 0. After a hardware
   frequency change to fp2 the first mode-register read returns ``0x00`` while
   the second returns the actual value; this read absorbs it (``[measured]``
   ``mr14_1st 0:0x00 mr14_2nd 0:0x19`` on both boards in
   ``logsRefs/043-docsclean-claims-sweep/readme.md`` and
   ``logsRefs/044-docsclean-claims-sweep-8gib/readme.md``).
#. ``k1_ddrt_check_mr14()`` on every (rank, channel). A mismatch is only a
   warning (``k1-ddr: warning: MR14 differs from the fp<N> bank``): the DFC
   engine re-sends MR14 from the new bank, so this is a cheap check that the
   engine ran its flow, not a failure condition.

The report
==========

``struct k1_ddr_boot_report`` is zeroed at entry and filled as the boot goes:

.. list-table::
   :header-rows: 1
   :widths: 28 72

   * - field
     - filled
   * - ``final_pp``
     - after argument checks
   * - ``mr5``, ``mr8``
     - after step 5
   * - ``byte_mode``
     - step 7
   * - ``size_mb``
     - step 8 (``area_mb × cs_num``)
   * - ``n_pass``, ``pass[]``
     - after every pass
   * - ``rc``, ``fail_step``
     - on return
   * - ``clksel``
     - on return, whenever the PMU base is known
   * - ``status``, ``ctl_freq``
     - on return, only after the MC clock is on (reading the MC before the SW-FC
       and MC clock enable is not safe, so a PLL failure leaves them 0)
   * - ``total_us``
     - on return

Logging
=======

Besides the per-pass observer, the boot logs:

* ``k1-ddr: LPDDR4X, cs_num N, R MT/s, final fpF``
* ``k1-ddr: MR5 0x.. MR8 0x..``
* ``k1-ddr: <MB> MB (x8|x16, ROW_n), cs0 0x.. cs1 0x.. 0x.. geom 0x..``
* ``k1-ddr: fallback A -> B MT/s (step rc N)`` before a retry
* ``k1-ddr: running at B MT/s (asked A)`` when the successful rate is not
  the one the SPL requested
* every line of the lower layers (PLL, Device_Init, DFC; see
  :doc:`acceptance-and-logging`).

Error-injection hooks
=====================

Built only with explicit flags (never in the production image):

.. list-table::
   :header-rows: 1
   :widths: 34 66

   * - flag
     - effect in this file
   * - ``K1_EXP_DFC_TIMEOUT``
     - skips ``k1_ddr_dfc_table_load()``; the first DFC then hangs and times out

The other two flags live in ``k1_ddr_init.c`` and ``k1_ddrt.c`` (:doc:`testing`).
