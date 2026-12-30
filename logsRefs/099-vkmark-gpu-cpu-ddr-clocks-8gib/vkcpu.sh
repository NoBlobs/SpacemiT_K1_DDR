# on the board: vkcpu.sh ROUNDS: five scenes of vkmark with the GPU at 819.2 MHz and 1 GHz and the CPU at 1600 and 1800 MHz, alone and while the cores 2 to 7 read
. /tmp/vkenv.sh; cd /tmp; [ -x vkm/vkmark ] || { echo "NO VKMARK"; exit 1; }; gcc -O3 -march=rv64gcv -w -o cpuload cpuload.c -lpthread || exit 1; (./ocl mon 3000 > mon 2>&1 &)
f() { for p in /sys/devices/system/cpu/cpufreq/policy*; do for i in 1 2; do echo $1 > $p/scaling_max_freq; echo $1 > $p/scaling_min_freq; done; done 2>/dev/null; }
scenes() { for b in clear cube vertex desktop effect2d:kernel=blur; do a=$(cd vkm; timeout 25 taskset -c 0,1 env LD_PRELOAD=/tmp/vkm/grabvk.so GRAB=0 SKIP=10 ./vkmark --winsys headless --winsys-dir . --data-dir data -s 1920x1080 -b $b:duration=2 2>&1); r=$?; echo "VKL $g $m $1 $b $(grep -oE '[0-9]+ frames, [0-9.]+ FPS' <<< "$a") RC $r"; done; }
f 1600000; ./ocl save || exit 1
for round in $(seq $1); do for g in 819 1000; do
 [ $g = 819 ] && hz=819200000 || hz=1000000000; bash gpuload.sh $hz > gl 2>&1; grep "CLOCK NOT" gl; echo "#### ROUND $round $(grep ^gpu_clk gl)"
 grep acgr gl; ./cci | tee cs; grep -q "MHz 819.20" cs || { echo "CCI NOT 819"; exit 1; }
 for m in 1600 1800; do
  if [ $m = 1800 ]; then f 1228800; ./ocl clk 1800 | tail -1; fi; ./ocl run 1 8 ref | grep loop
  scenes idle; (sleep 3; touch stop1) & ./cpuload read 2 6 /tmp/stop1 | tail -1 | sed "s/^/ALONE $g $m /"; rm -f stop1; rm -f stop; ./cpuload read 2 6 /tmp/stop > load.txt & for i in $(seq 100); do grep -q LOADED load.txt && break; sleep 0.2; done; scenes read; touch stop; wait %% 2>/dev/null; sleep 1; echo "WITH $g $m $(tail -1 load.txt)"; tail -1 mon
  if [ $m = 1800 ]; then ./ocl clk 1228 | tail -1; ./ocl restore || exit 1; f 1600000; fi; done; ./cci; done; done
for r in /sys/class/regulator/regulator.*; do [ $(cat $r/name) = buck1 ] && echo buck1 $(cat $r/microvolts); done; dmesg | grep -iE "powervr.*(reset|lost|timeout|fault)" | tail -2; echo FINISHED
