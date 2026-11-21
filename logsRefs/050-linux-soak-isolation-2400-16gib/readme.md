# 050 — 16 GiB Micron Linux 6.6.63 @ 2400 MT/s: 4-Core Concurrency vs >1 GiB Allocation Isolation

## Setup
- **Board:** Muse Pi Pro 16 GiB (Micron `MT53E2G32D4DE-046` x8 dual-rank, `MR5=0xff MR8=0x1b`)
- **Firmware:** GPL `ddr_init` at stock **2400 MT/s** (`RATE=2400 UBOOT=1`, `build/vehicle/FSBL-gpl-uboot-2400.bin`)
- **Kernel & DTB:** Bianbu 2.3.5 Linux `6.6.63` (`/boot/vmlinuz-6.6.63`, `/boot/initrd.img-6.6.63`, `/boot/spacemit/6.6.63/k1-x_MUSE-Pi-Pro.dtb`) with `fdt resize 8192; fdt set /cpus svt-dro <0x0000007f>`
- **Transport:** Ethernet SSH (`192.168.0.116`) + `/dev/ttyUSB0` UART console

## Results

1. **U-Boot Pre-Boot High-DRAM Probe (`serial.log`):**
   - Wrote unique 64-bit tags across all 28 high-DRAM 512 MiB boundaries (`0x1_0000_0000`, `0x1_2000_0000`, ..., `0x4_6000_0000`, `0x4_7fff_0000`) with `mw.q` and read all 28 back with `md.q` after the full sweep: **0 errors, no aliasing**.

2. **4-Process Multi-Core Concurrency Soaks (`membench-soak-j4-128m.txt`, `membench-soak-j4-256m.txt`):**
   - **`4 × 128 MiB` (`512 MiB` total across 4 CPU cores, 30 s):**
     ```
     soak pid 2033 loops 174 errors 0
     soak pid 2031 loops 173 errors 0
     soak pid 2032 loops 174 errors 0
     soak pid 2030 loops 242 errors 0
     soak 4x128 MiB 30 s: FAIL 0
     ```
   - **`4 × 256 MiB` (`1024 MiB = 1 GiB` total across 4 CPU cores, 30 s):**
     ```
     soak pid 2039 loops 98 errors 0
     soak pid 2040 loops 98 errors 0
     soak pid 2041 loops 98 errors 0
     soak pid 2038 loops 98 errors 0
     soak 4x256 MiB 30 s: FAIL 0
     ```
   -Combined with `logsRefs/048` (`1 × 512 MiB`: 108 loops, 0 errors; `2 × 512 MiB`: 85/85 loops, 0 errors), **all 1-, 2-, and 4-process multi-core soaks up to 1 GiB total working set pass with 0 errors**.

3. **1-Process Single-Core 2 GiB Allocation Test (`membench-soak-j1-2048m.txt`):**
   - Running a **single process on 1 CPU core** with a 2048 MiB buffer (`membench -j 1 -m 2048 -s 10`) prints 64 MiB allocation chunks from `64/2048 MiB` up to `1344/2048 MiB` (`map pid 2046 1344/2048 MiB`) and freezes inside the `1280..1344 MiB` initial `memset()` before loop 1 begins.
   - From `zoneinfo.txt`, `Zone Normal` (`0x1_0000_0000..0x4_7fff_ffff`) has `~720 MiB` occupied at the top by kernel `vmemmap`/boot allocations (`~0x4_5300_0000..0x4_7fff_ffff`); allocating `1280..1344 MiB` downward from `~0x4_5300_0000` crosses the `0x4_0000_0000` (16 GiB physical address / `PA[34]`) boundary.

