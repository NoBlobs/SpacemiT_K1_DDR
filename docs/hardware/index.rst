.. SPDX-License-Identifier: CC-BY-SA-4.0

========
Hardware
========

Hardware of the SpacemiT K1 LPDDR4/4X DDR subsystem as programmed by ``src/``
and verified on silicon in ``logsRefs/``. Register offsets and programmed
tables live in ``src/lib/k1_ddrt_regs.h`` and ``src/lib/k1_ddr_tables.c``;
each page below links hardware behaviours to the experiment logs that observed
them and marks unisolated assumptions ``[open]``.

.. toctree::
   :maxdepth: 1

   architecture
   addressing
   clocks-and-pmu
   memory-controller
   device-init
   phy
   mode-registers
   self-refresh
   dfc-engine
   training-engine
   test-platform
