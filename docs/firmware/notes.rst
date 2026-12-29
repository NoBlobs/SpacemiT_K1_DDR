.. SPDX-License-Identifier: GPL-2.0-or-later

====================================
Notes, limitations and open points
====================================

Findings that come from reading, building and testing the code. Each item says
where it lives and what would close it.

Behaviour worth knowing
=======================

Only the points the requested rate needs are trained
----------------------------------------------------

``k1_ddr_dfc_plan()`` trains fp0, fp0, fp1 and then the final fp when it is 2 or
3 (:doc:`boot-sequence`). The other banks keep their Device_Init values, so
software must not switch the controller to an fp that this boot did not train:
after a 2133 boot fp2 is untrained, after a 2666 or 2400 boot fp3 is, and after
1333, 1200 or 1066 both are. The final DFC is issued even when the final fp is
the one just trained.

PLL1 is programmed for 2400 unless 2666 or 1333 is requested
-------------------------------------------------------------

``k1_ddr_pll_init()`` writes the 2666 pair when ``data_rate`` is 2666 or 1333.
Every other value, including 1066, 1200 and 2133, gets the 2400 setting, which
then drives fp0 (PLL1/2) and fp2 (PLL1/1). With the 2666 VCO, fp0 is ≈1333 MT/s
and fp2 is 2666 MT/s. Programming 2400 after a 2666 attempt drops the PLL enable bits, restores
both BootROM PLL1 words (``CTL1 = 0x2a200000``, analog ``0x50dd6432``), then
does the usual ``[15:8]=0x3B`` RMW. RMW of the 2666 leftover would leave
``CTL1 = 0x203c3b55`` and analog ``0x50dd6538``.

.. _rates-outside-table:

Rates outside the table train, but are not supported
----------------------------------------------------

The PLL can be set to other rates (:ref:`pll-formula`). With the 2666 bank and
unchanged voltages, the 8 GiB board trained at 2600, 2700, 2733 and 2800 MT/s,
and ran Linux soaks at 2600 and 2800 with 0 errors
(``logsRefs/059-pll1-formula-2800-8gib/readme.md``, U-Boot driver with test-only
changes). The firmware still treats these requests as 1200: above 2666 the DRAM
timings of the bank are out of specification, and there is one boot on one
board.

With the timings adjusted to the rate, the same board trained up to 3200 MT/s
(:ref:`bank-limits`), with short memory checks only, and further with higher
voltages (:ref:`rates-above-3200`).

Below 2666, the same board trained at every rate from 716 to 2666 MT/s in steps
of about 33: fp0 and fp1 up to 1600, fp2 and fp3 at all of them, 176 of 176
points (``logsRefs/060-rate-fp-matrix-8gib/readme.md``). Of the rates that are
not in the table, only 2600 has run Linux in this range. Training is not enough to accept a
rate: fp0 at 1633 trained with good windows and then returned wrong data, and
3600 passes the SPL checks and corrupts data in Linux on the 8 GiB board. A new
rate needs its PLL words, a bank with timings for that clock, and soaks on both
boards.

.. _bank-limits:

What limits a bank as the rate rises
------------------------------------

``[measured]`` on the 8 GiB board, short memory checks only
(``logsRefs/061-fp0-fp1-above-1600-8gib/readme.md`` and
``logsRefs/062-fp2-fp3-3200-8gib/readme.md``, U-Boot driver with test-only
changes).

**tRFC**, ``ddr+0x394`` (name inferred), is the first limit. It counts clocks,
so its time shrinks as the rate rises:

.. list-table::
   :header-rows: 1

   * - Point
     - Clocks
     - Highest pass
     - First failure
   * - fp0
     - 168
     - 1600 (210 ns)
     - 1633 (206 ns)
   * - fp1
     - 224
     - 2033 (220 ns)
     - 2066 (217 ns)
   * - fp3
     - 299
     - 2733 (219 ns)
     - 2766 (216 ns)
   * - fp2
     - 337
     - 3066 (220 ns)
     - 3100 (217 ns)

Changing this word alone fixes the failures of fp0, fp2 and fp3. It was not
tried alone for fp1. That fp0 passes at 210 ns is not explained.

The next limits are CL16 WL8, which fails write training at 2600 at fp0 and fp1,
and a timing of the fp3 bank at 2966 that was not isolated. At fp2 and fp3 with
the fp2 bank, CL16 does train at 2666, with a window of 7 instead of 10. CL22 to
CL40 train with the same window as CL26, and CL10 fails
(``logsRefs/066-cl-sweep-2666-8gib/readme.md``). Up to 3200 this holds at fp2 for
CL22 to CL40, while CL16 fails from 2800
(``logsRefs/067-cl-sweep-2700-3200-8gib/readme.md``). Linux has run only with CL26
at 2666, and above it with CL32 and CL40 (:ref:`oc-timings`).

With the fp2 bank and all its timings kept in ns, fp2 and fp3 pass up to 3200,
the highest rate tried in those logs, at CL26 WL12 and unchanged voltages. Higher
rates are in :ref:`rates-above-3200`.

The tRFC limit leaves good windows and returns wrong data, so only a data check
finds it.

.. _rates-above-3200:

Rates above 2666 in Linux
-------------------------

Passing in the SPL does not make a rate usable: on the 8 GiB board 3600 trains every time and
corrupts data in Linux. With the timings scaled, the DMI delays centred and higher voltages, 3200 and 3400 ran
in Linux without errors on the 8 GiB board, and up to 3633 on the 16 GiB one. The firmware supports none of these rates. The
settings, the voltages and what they require of Linux are in :doc:`../overclocking/index`.

.. _rx-dq-fill:

Corrected: the RX DQ search checked words it did not write
----------------------------------------------------------

Up to 1.0.1 ``k1_eye_train_byte()`` wrote 64 words and confirmed the edges of the window with
``K1_EYE_FINE_W`` (1024). The other 960 were there only if the write-leveling step had left
them. On the 16 GiB board all 960 were wrong, so the search found no window for any line and
kept the delays of the hardware training, without a message
(``logsRefs/084-eye-defects-16gib/readme.md``). The likely reason is that the MR14 writes of the
Vref search undo MR21 and change the addressing (``[inferred]``). The function now writes every
word that is checked, and every line of that board gets a window, 8 to 10 delays at 2666
(``logsRefs/085-eye-corrections-16gib-8gib/readme.md``, ``[measured]``).

**Rule:** after a MR14 write, do not count on data written before it.

.. _rx-vref-false:

Corrected: the RX Vref search accepted a false window
-----------------------------------------------------

Some trainings show a width of 32, every delay, at the Vref steps 13 to 15, where the width is
normally 0. Up to 1.0.1 the search measured with one burst (64 bytes) and could take such a
step. The training then went on where nothing can be read, and the check at the end failed. This
was behind 13 of 15 failures of the 16 GiB board from 2700 to 3200 at normal voltages, and one
on the 8 GiB board at 2833 (``logsRefs/062-fp2-fp3-3200-8gib``).

The search now measures with two bursts that hold different data (``K1_EYE_RXV_W``). In 6 of 40
trainings at 2800 one burst still showed 32 where two bursts showed 0, and all 40 passed
(``logsRefs/085-eye-corrections-16gib-8gib/readme.md``, ``[measured]``). So the false window is
most likely the last good burst coming back when there is no read strobe (``[inferred]``).

**Rule:** a step cannot be refused only because every delay passes: at 733 MT/s that can be real.
Never measure a read window with a single burst.

The independent eye does not centre the DMI delays
--------------------------------------------------

``lib/k1_ddr_eye.c`` centres the DQ lanes and leaves the DMI delays (RX
``byte+0x50``, TX ``byte+0x20``) where the PI training put them. The read DBI is on,
so a DMI bit read wrong inverts a whole byte. No error is known at the supported
rates; above them it was the main cause of errors in Linux
(``logsRefs/068-dmi-centering-3000-3200-8gib/readme.md``). At 2666 the hardware leaves
the RX delay 2 to 4 steps from the edge on both boards, in windows of 7 to 11
(``logsRefs/090-dmi-vref-centering-16gib-8gib/readme.md``, ``[measured]``). The U-Boot
driver centres it (``CENTERING_DMI``, 0.41 s more). Open: do the same here.

RX Vref keeps the first step of a plateau
-----------------------------------------

``k1_eye_train_rx_vref()`` takes the first step with the widest window. When
several steps are equally wide this is the edge of the plateau, not its middle.
At 3200 the training chose step 3 of 3 to 5, and step 4 gave far fewer read
errors in Linux (1 and 8 wrong words against 67,
``logsRefs/064-linux-3000-3600-8gib/readme.md``). At the supported rates it
causes no known error. The TX search does the same with MR14, and ends at 36, while
the plateau of the 16 GiB board goes to 39: it takes 28 to 30 where the middle is
32 to 34 (``logsRefs/090-dmi-vref-centering-16gib-8gib/readme.md``, ``[measured]``). The
U-Boot driver uses the mean of the widest steps (``CENTERING_RXVREF``,
``CENTERING_TXVREF``). Open: do the same here.

Rate fallback on training failure
---------------------------------

``k1_blob_ddr_init()`` calls ``k1_ddr_boot_fallback()``, not ``k1_ddr_boot()``
directly. A retryable failure (PI or independent-eye ``EIO``, DFC timeout)
stops the remaining frequency points of that attempt and retries at a
safer rate: 2666→2400→2133→1333→1200→1066 (``logsRefs/058``). 1066 has no
next rate. ``EINVAL`` / ``ENOSYS`` and PLL or SW-FC timeouts are not
retried; there is no fallback to one rank, LPDDR4, or a different ODT.
Success after a retry returns 0 and logs ``fallback A -> B`` plus
``running at B MT/s (asked A)``. The SPL still chose the first rate
(EEPROM TLV 0x43 or ``DDR_DEFAULT_DATA_RATE`` 2400); the firmware only
steps down when that request cannot train. ``K1_EXP_FORCE_EYE_FAIL``
injects that failure on the first attempt (``after``, stack counter).
Confirmed on the 16 GiB Micron (`logsRefs/029-fallback-2666-to-2400-16gib`):
asked 2666, injected ``-EIO`` at fp2, ``fallback 2666 -> 2400``, PLL1 restored
from ``0x203c5555`` / ``0x50dd6538`` to ``0x2a203b00`` / ``0x50dd6432``,
``ddr_init rc 0``, DRAM 0 errors.

Range checks never fail the boot (PI harvest path)
--------------------------------------------------

``k1_ddr_accept_*`` only print and count. A pass whose results fall outside the
reference ranges still returns 0 if the hardware reported no error. The count
appears as ``N item(s) out of range`` in the final line. With ``K1_INDEP_EYE``
those harvest checks are skipped on cold boot and on the re-train entry; the
boot fails only when the independent memory-pattern verify (or MR14) fails
(:doc:`acceptance-and-logging`).

``data_rate`` 1333 is the 2666 VCO at fp0
-----------------------------------------

``k1_ddr_final_fp()`` parks 1333 at fp0 (the same MC bank and DFC entry as
1200). ``k1_ddr_pll_init()`` programmes the **2666** PLL1 pair, so fp0 runs at
≈1333 MT/s. Confirmed on the 8 GiB
Samsung (`logsRefs/026-indep-1333-vco-8gib`) and 16 GiB Micron
(`logsRefs/027-indep-1333-vco-16gib`) boards: PLL1 ``0x203c5555``, PI fp2
mins 9/8, independent verify OK. Logs 015 and 023 measured the previous
mapping (2400 VCO, 1200 MT/s at that request).

Mainline cannot see a failure
-----------------------------

The mainline SPL ignores the return value and, unless built with ``DEBUG``,
passes ``puts = NULL``, so a failing ``ddr_init`` is silent; the SPL's
magic-word test at address 0 is the only signal. The validation patch shows the
minimal change needed in ``spl.c`` to honour the return value
(:doc:`../uboot-spl/validation`).

The HW-DFC kick is a whole-word write
-------------------------------------

``k1_ddr_dfc()`` writes ``CC_AP = 1 << 22``, clearing every other bit of that
register, while the SW-FC kick in ``k1_ddr_pll_init()`` is a read-modify-write
of bit 26. The test model enforces the exact ``1 << 22`` value. Keep the two
forms as they are unless a measurement says otherwise.

Building the DFC snapshot switches the live bank
------------------------------------------------

``k1_ddr_dfc_table_load()`` reads the banked registers by temporarily rewriting
``CTL_FREQ[31:28]`` on the running MC, then restores it. It runs between passes
with the DRAM idle; it must not run while anything else uses the DRAM.

DFC engine preserves trained banked values across same-fp and downward DFCs
---------------------------------------------------------------------------

``[measured]`` on both 16 GiB Micron
(``logsRefs/043-docsclean-claims-sweep/readme.md``) and 8 GiB Samsung
(``logsRefs/044-docsclean-claims-sweep-8gib/readme.md``) at 2666 MT/s: on the
final DFC (``fp2 -> fp2`` after fp2 training), ``CTL_TXVREF`` remained at the
trained value ``0x9d174314`` (not the pre-training snapshot value
``0x9d194314``), ``PI_RD_CFG`` remained ``0x00005070`` (not ``0x00000450``),
and the dies held ``MR14 = 0x17`` (23). Across the ``fp1 -> fp2`` transition,
``CTL_TXVREF`` switched from fp1's value (``0x9d154314`` on 16 GiB,
``0x9d1e4314`` on 8 GiB) to fp2's ``0x9d194314`` while ``PI_RD_CFG`` stayed
``0x00005070``. On downward DFCs back to lower banks, ``logsRefs/025-indep-1066-8gib/readme.md``
(``fp2 -> fp1``) and ``logsRefs/026-indep-1333-vco-8gib/readme.md``
(``fp2 -> fp0``) also preserved trained ``MR14`` values (``0x21`` and ``0x1d``
respectively, rather than reverting to the pre-training ``0x19`` snapshot) with
no ``MR14 differs`` warning; ``k1_boot_dfc()`` keeps ``k1_ddrt_check_mr14()``
as a runtime guard.

Gate range bounds reflect fp0 vs fp2 trained values
---------------------------------------------------

``k1_ddr_accept_final()`` expects gate bytes of 33..40 at the final fp (at
``fp2``, pass 3 on 8 GiB Samsung trains ``34..39``), whereas
``k1_ddr_accept_pp0b_gate()`` expects 32..40 after the second fp0 pass (at
``pp0`` pass 1 on 8 GiB Samsung, CS0 byte 3 gate trains to ``0x00012021``,
``g = 32`` in ``logsRefs/044-docsclean-claims-sweep-8gib/serial.log``). Both
checks are informational only and are skipped under ``K1_INDEP_EYE``.

The re-train entry discards the first MR read
---------------------------------------------

``k1_blob_retrain()`` issues a discarded ``MR14`` read before printing the
mode registers with ``k1_ddr_print_mrs()``, matching ``k1_boot_dfc()`` so a
call right after a hardware DFC does not print ``0`` on the first read.

Timeouts and stack
------------------

A PI operation that never completes costs up to 1 s before the pass fails (the
engine has no hardware timeout; the budget is generous on purpose). Without a
clock (not the case in the image) the poll cap of 100 000 000 reads bounds every
wait. The worst-case stack use is about 2.1 KiB of the SPL's stack
(:doc:`build-and-image`); ``struct k1_ddrt_result`` (~400 bytes) is the main
contributor and the re-train entry holds two of them.

Limitations
===========

One rank: MISC entries of the DFC table
----------------------------------------

``k1_tbl_data()`` adapts the rank byte only for entries targeting ``USER_0``,
``CA_CMD`` and ``PI_CMD``. The ``MISC`` entries (``0x13010000``, ``0x13008000``,
``0x13020000``) keep ``0x13``. ``[measured]`` on the 8 GiB Samsung board at
2666 MT/s (``logsRefs/045-close-open-points-8gib/readme.md``): single-rank
(``cs_num = 1``, 4096 MB) full bring-up, independent eye training, all three
DFCs and CS0 DRAM probes pass with ``MISC`` keeping ``0x13``, and rewriting the
three ``MISC`` entries to ``0x11`` also passes ``fp2 -> fp1 -> fp2`` DFCs with 0
DRAM errors. True single-rank x16 hardware remains ``[open]``
(:dc:`address-map`, :dc:`configurations`).

MR5 and MR8 come from rank 0, channel 0 only
--------------------------------------------

``k1_ddr_boot()`` reads MR5/MR8 once and applies the resulting geometry to both
ranks. Mixed parts per rank are not supported (the address-map code has one
geometry for both).

Supported MR8 values
--------------------

``k1_ddr_geometry()`` accepts x8 and x16 with density codes 0..6 (2–16 Gb per
channel) whose rank size has a CS-map code. It rejects 1 Gb (code 12), x8 12 Gb
(6144 MB per rank, no size code), larger densities and other widths, and the
boot stops at step ``address-map``.

The rank count is trusted
-------------------------

``cs_num`` comes from the caller (the SPL's EEPROM read, default 2). The firmware
does not probe for a second rank. A wrong ``cs_num`` shows up as a training or
DFC failure, not as a clear message. Observed on the 16 GiB Micron two-rank
package with SPL ``cs_num 1``: independent CS0 verify passed; a following PI
pass did not keep DRAM at ``0x40000000`` and ``0x1c0000000``. Repeating that
run after ``k1_set_mr14()`` followed ``cs_sel`` left those kept-errors
unchanged (`logsRefs/019-mr14-cs-sel-cs1-16gib`).

2133 MT/s (fp3) on LPDDR4X
--------------------------

The specification (:dc:`configurations`) has no fp3 on LPDDR4X and treats 2133
as 1200. On x8 parts its fp3 overlay word, ``ddr+0x13e4 = 0x19000a02``, does
make the read gate fail: PHY status ``0xc`` and every gate code ``0x10000``
(16 GiB, ``[measured]``). fp3 and fp2 have the same latencies
(``ddr+0x300 = 0x00000c18``), and with the fp2 word ``0x15000802`` fp3 trains
and runs on both boards, with Linux soaks of up to 6 GiB and 0 errors
(``logsRefs/058-fp3-2133-lpddr4x/readme.md``). Those runs used the U-Boot
driver; this firmware has the same change but has not run on a board with it.
Open: x16 parts at fp3, whose word is ``0x13000802`` as in fp2.

LPDDR4 (non-X) is enabled but untested on silicon
-------------------------------------------------

The IO table, WDQS words and PHY LDO setting
are enabled in ``k1_ddr_boot()`` and verified against the host mock model. The
drop-in blob defaults to ``K1_DDR_LPDDR4X`` (the mainline ABI carries no memory
type), and can be compiled for LPDDR4 (non-X) by defining
``K1_DDR_TYPE_LPDDR4``. Unverified on hardware: an MR14 sweep range tuned for
LPDDR4 (the code sweeps 21..36) and whether CA training is needed (no CA stage
exists in ``k1_ddrt.c``; ``PI_CA0/1`` are never written, ``[open]``,
:dc:`ca-training`). LPDDR4 (non-X) remains ``[open]`` / untested on silicon
(:dc:`configurations`).

MC timing bytes isolated on 16 GiB fp2
--------------------------------------

``k1_mc_timing`` still ships the **programmed** words. Measured fp2
windows: 16 GiB combo 16/16/3/4 (``logsRefs/032``); 8 GiB combo 16/3/4/17
(``logsRefs/034``); ``+0x3ac=16`` load-faults 8 GiB (033). At **2666** on
8 GiB (``logsRefs/035``–``037``) stock chase is **277 ns**;
``+0x3b0=16`` load-faults; ``+0x3ac=16`` 4762 errors; combo 18/4/4/18 →
**265 ns**. On 16 GiB at 2666 (``logsRefs/038``) 16 is OK on both those
bytes; combo 16/3/4/16 → **262 ns**. That combo **Oopses** Linux
(``logsRefs/039``). Programmed 2666 Linux chase is **199–200 ns** (``logsRefs/040``, ``047``;
**213 ns** at 2400 MT/s in ``logsRefs/048``–``049``, matching vendor ``051``).
The ``1408 MiB`` freeze observed with the mainline SPL (``logsRefs/050``,
``052``–``054``) was a firmware bug: MR21 was not the last mode register access
(:ref:`mr21-last`, ``logsRefs/057``). It did not occur inside the vendor SPL
(``logsRefs/055``), which changes frequency once more afterwards. Candidate intersection is **not**
in the table (:doc:`timing-sweep`).

Open points
===========

The model shares the code's understanding
-----------------------------------------

``model.c`` encodes the same reading of the specification as the code. It
catches ordering, timing and encoding mistakes against that reading, but not a
misunderstanding shared by both. Hardware runs through the vehicle are the check
for that (:doc:`../uboot-spl/validation`).

Source references to the specification
======================================

Comments in ``src/`` cite sections of an older reStructuredText revision of the
clean-room specification as ``doc NN`` and ``P-NN`` amendment numbers. That
numbering does not correspond to the historical Markdown in ``docsClean/``,
whose files are named by topic; the comments are kept as written.
``check_tables.py`` also parses that historical reStructuredText source, not
the Markdown of ``docsClean/``.

On silicon (``logsRefs/045-close-open-points-8gib/readme.md``),
``PLL_NO_LOCK`` (``-110``) and ``GATE_TIMEOUT`` (``-110``) error detection and
recovery paths are ``[measured]``, whereas ``K1_EXP_DFC_TIMEOUT`` remains
``[open]`` on silicon (:dc:`dfc-engine`, verified against the mock model in
``tools/test/test_exp.c``; the zeroed-table DFC probe in ``logsRefs/045`` hung).
