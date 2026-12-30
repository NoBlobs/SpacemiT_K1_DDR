# on the board: vkcores.sh MODES...: one round for each argument (as read,write): vkmark on the cores 0 and 1 while the listed cores load the memory
. /tmp/vkenv.sh; cd /tmp; [ -x vkm/vkmark ] || { echo "NO VKMARK"; exit 1; }; gcc -O3 -march=rv64gcv -w -o cpuset cpuset.c -lpthread || exit 1; (./ocl mon 3600 > mon 2>&1 &)
f() { for p in /sys/devices/system/cpu/cpufreq/policy*; do for i in 1 2; do echo $1 > $p/scaling_max_freq; echo $1 > $p/scaling_min_freq; done; done 2>/dev/null; }
scenes() { o="VKC $round $g $m $1 $2"; for b in clear cube vertex desktop effect2d:kernel=blur; do a=$(cd vkm; timeout 25 taskset -c 0,1 env LD_PRELOAD=/tmp/vkm/grabvk.so GRAB=0 SKIP=10 ./vkmark --winsys headless --winsys-dir . --data-dir data -s 1920x1080 -b $b:duration=2 2>&1) || o="$o BAD"; o="$o $(grep -oE '[0-9.]+ FPS' <<< "$a" | tail -1 | cut -d' ' -f1)"; done; }
load() { rm -f stop load.txt; touch load.txt; ./cpuset $1 $2 /tmp/stop > load.txt & w=$!; for i in $(seq 200); do grep -q LOADED load.txt && break; sleep 0.1; done; }
end() { touch stop; wait $w; r=$(tail -1 load.txt); }
f 1600000; ./ocl save || exit 1; round=0
for modes in "$@"; do round=$((round+1)); for g in 819 1000; do
 [ $g = 819 ] && hz=819200000 || hz=1000000000; bash gpuload.sh $hz > gl 2>&1; grep "CLOCK NOT" gl; echo "#### ROUND $round $(grep ^gpu_clk gl)"
 for m in 1600 1800; do
  if [ $m = 1800 ]; then f 1228800; ./ocl clk 1800 | tail -1; fi; ./ocl run 1 8 ref | grep loop | head -1
  scenes idle none; echo "$o"
  for mode in ${modes/,/ }; do for s in 3 7 6,7 3,7 5,6,7 2,3,7 4,5,6,7 2,3,6,7 0,1,2,3,4,5,6,7; do
   al=; [ $round = 1 ] && { load $mode $s; sleep 1; end; al="alone $r"; }
   load $mode $s; scenes $mode $s; end; echo "$o | $r | $al"
   ./cci > cs; grep -q "MHz 819.20" cs || { cat cs; echo "CCI NOT 819"; exit 1; }; done; done; cat cs; tail -1 mon
  if [ $m = 1800 ]; then ./ocl clk 1228 | tail -1; ./ocl restore || exit 1; f 1600000; fi; done; done; done
for r in /sys/class/regulator/regulator.*; do [ $(cat $r/name) = buck1 ] && echo buck1 $(cat $r/microvolts); done; dmesg | grep -iE "powervr.*(reset|lost|timeout|fault)" | tail -2; echo FINISHED
