<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# 053 — Linux 6.6.63 with vendor DDR QoS & MPMU ACGR at 2400 MT/s (16 GiB Micron)

## Goal
Test whether the `1408 MiB` freeze in the mainline U-Boot vehicle is caused by missing vendor DDR QoS (`MC_QOS_CTRL1..4` at `0xd4282d18..24`) or MPMU ACGR (`0xd4051024`).

## Setup
- Board: 16 GiB Micron (`Muse Pi Pro`)
- Boot chain: mainline SPL + GPL `k1_ddr_fw.bin` (2400 MT/s) + mainline OpenSBI + mainline U-Boot (`booti`), with vendor `qos_set_default()` values and `0xd4051024 = 0x002dffff` written in U-Boot before `booti`.
- Logs: `serial.log`, `linux-boot.log`, `membench-soak.txt`

## Results
- Confirmed mainline U-Boot leaves `0xd4282d18..24` all `0x0` and `0xd4051024 = 0x0024f1d3`.
- After writing vendor QoS and ACGR values before `booti`, Linux `membench -j 1 -m 2048 -s 10` **still froze at `1408/2048 MiB`**.

## Conclusion
Eliminates DDR QoS and MPMU ACGR as root causes of the freeze.

