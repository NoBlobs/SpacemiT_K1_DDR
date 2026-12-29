# on the board: gpurun.sh TEST [options]: in the background, output in /tmp/g-TEST
L=/home/user/rgx-clean/mesa-h2/lib/libvulkan_powervr_mesa.so; echo "{\"file_format_version\":\"1.0.1\",\"ICD\":{\"api_version\":\"1.4.368\",\"library_arch\":\"64\",\"library_path\":\"$L\"}}" > /tmp/icd.json
export PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1 VK_DRIVER_FILES=/tmp/icd.json MESA_SHADER_CACHE_DISABLE=true HOME=/tmp
t=$1; shift; B=/tmp/tgv; [ -x $B ] || B=/tmp/testGpuFwVulkan/build/testGpuFwVulkan
{ $B -v "$@" $t; echo "RC $?"; dmesg | grep -iE "powervr|pvr" | tail -n +5 | grep -viE "loaded firmware|FW version|Initialized|unsupported hardware" | tail -5; } > /tmp/g-$t 2>&1
