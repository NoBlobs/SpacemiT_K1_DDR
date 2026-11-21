.. SPDX-License-Identifier: GPL-2.0-or-later

========
Firmware
========

Implementation of the free DDR init firmware (``src/``). It is GNU11 C (``-std=gnu11``), freestanding,
built into a position-dependent raw image that the SPL copies to SRAM and calls.
These pages are written from the source. A hardware fact is cited from
``logsRefs/`` (this project's FDL runs). The read-only clean-room submodule is
not the evidence for a claim until that run exists.

.. toctree::
   :maxdepth: 1

   architecture
   build-and-image
   entry-points
   boot-sequence
   controller-init
   dfc
   training-pass
   tables
   timing-sweep
   acceptance-and-logging
   testing
   notes
