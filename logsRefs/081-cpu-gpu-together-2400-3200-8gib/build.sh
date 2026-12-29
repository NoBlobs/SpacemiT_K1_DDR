#!/bin/bash
# build.sh DIR [CC VULKAN_CFLAGS VULKAN_LIBS MARCH]: a copy of testGpuFwVulkan with bench-shared in DIR, and cpuload
set -e; H="$(cd "$(dirname "$0")" && pwd)"; G="$H/../../../testGpuFwVulkan"; D=$1; CC=${2:-gcc}; mkdir -p "$D"; cp -r "$G/src" "$G/shaders" "$G/Makefile" "$D/"; cp "$H"/t_shared.c "$H"/cpuload.h "$D/src/"
sed -i 's|^\t{ "bench-memlat"|\t{ "bench-shared", nullptr, "bench", test_bench_shared, false, "the CPU and the GPU on the memory together" },\n&|; 0,/^#include "testGpuFwVulkan.h"/s||&\nenum result test_bench_shared(struct vk *v, const struct opts *o, struct report *r);|' "$D/src/testGpuFwVulkan.c"
CFLAGS="-O2 $5" make -C "$D" -j6 CC="$CC" ${3:+VK_CFLAGS="$3"} ${4:+VK_LIBS="$4"} > "$D/make.log" 2>&1 || grep -E "error:|\*\*\*" "$D/make.log" | head -12
$CC -O3 $5 -Wall -o "$D/cpuload" "$H/cpuload.c" -lpthread; ls -la "$D/build/testGpuFwVulkan" "$D/cpuload"
