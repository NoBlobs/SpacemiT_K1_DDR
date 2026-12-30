# on the board: gpuload.sh HZ: the free GPU firmware and the driver, with the GPU clock at HZ (gpuclk.ko, method of E091).
# The CCI at 819.2 MHz takes pll1_d3 without Linux knowing it. A GPU at 819.2 MHz has the same source, and Linux closes its gate
# when the GPU goes idle: then the CCI stops, and all of the SoC. So the CCI leaves it during the change, and the GPU stays on.
P=/home/user; F=$P/rgx-clean/fw/v9; K=$P/rgx-clean/gpuclk.ko; C=/sys/kernel/debug/clk; D="/sys/devices/platform/soc/soc:multimedia-bus/cac00000.gpu/power/control"
sha256sum $F/powervr/rogue_36.29.52.182_v1.fw | cut -c1-16; echo -n $F > /sys/module/firmware_class/parameters/path
/tmp/cci 0; modprobe spacemit-pm-domains; sleep 1; echo auto > $D
[ -e /tmp/once ] || { modprobe powervr exp_hw_support=1; sleep 1; touch /tmp/once; }     # first at the 307.2 MHz of the reset
modprobe -r powervr; sleep 1; rmmod gpuclk 2>/dev/null; echo "enabled $(cat $C/gpu_clk/clk_enable_count) $(grep -E '^gpu ' /sys/kernel/debug/pm_genpd/pm_genpd_summary | cut -c1-40)"
insmod $K rate=$1; echo "INSMOD $?"; dmesg | grep gpuclk: | tail -1; [ $(cat $C/gpu_clk/clk_rate) = $1 ] || { echo "CLOCK NOT SET"; exit 1; }
[ -n "$PLL2" ] && { /tmp/ocl pll2 $PLL2 || exit 1; }
echo on > $D; modprobe powervr exp_hw_support=1; sleep 1; dmesg | grep -iE "FW version" | tail -1; ls /dev/dri
echo "pll1_d3 users $(cat $C/pll1_d3_819p2/clk_enable_count), GPU enabled $(cat $C/gpu_clk/clk_enable_count) $(cat $D)"; [ -x /tmp/ocl ] && /tmp/ocl d3on; /tmp/cci 2
echo "gpu_clk $(cat $C/gpu_clk/clk_rate) $(cat $C/gpu_clk/clk_parent)"
