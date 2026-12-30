# on the board: bwcores.sh ROUNDS: bandwidth of the GPU and of the loaded cores together, GPU at 819.2 MHz and 1 GHz, CPU at 1600 and 1800 MHz
. /tmp/vkenv.sh; cd /tmp; (./ocl mon 3600 > mon 2>&1 &)
f() { for p in /sys/devices/system/cpu/cpufreq/policy*; do for i in 1 2; do echo $1 > $p/scaling_max_freq; echo $1 > $p/scaling_min_freq; done; done 2>/dev/null; }
f 1600000; ./ocl save || exit 1
for round in $(seq $1); do for g in 819 1000; do
 [ $g = 819 ] && hz=819200000 || hz=1000000000; bash gpuload.sh $hz > gl 2>&1; grep "CLOCK NOT" gl; echo "#### ROUND $round $(grep ^gpu_clk gl)"
 for m in 1600 1800; do
  if [ $m = 1800 ]; then f 1228800; ./ocl clk 1800 | tail -1; fi; ./ocl run 1 8 ref | grep loop | head -1; ./cci | tee cs; grep -q "MHz 819.20" cs || { echo "CCI NOT 819"; exit 1; }
  ./tgv -v -f 1 bench-shared 2>&1 | grep -aE "^SHARED|^FAIL|^PASS" | sed "s/^SHARED/BWC $round $g $m/; s/  */ /g"
  ./cci; tail -1 mon; if [ $m = 1800 ]; then ./ocl clk 1228 | tail -1; ./ocl restore || exit 1; f 1600000; fi; done; done; done
for r in /sys/class/regulator/regulator.*; do [ $(cat $r/name) = buck1 ] && echo buck1 $(cat $r/microvolts); done; dmesg | grep -iE "powervr.*(reset|lost|timeout|fault)" | tail -2; echo FINISHED
