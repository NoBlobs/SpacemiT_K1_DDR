# on the board: shr.sh MHZ...: bench-shared (two rounds) at each CPU clock; ALL=1: then the GPU tests at the last clock
. /tmp/vkenv.sh; cd /tmp; (./ocl mon 3000 > mon 2>&1 &)
f() { for p in /sys/devices/system/cpu/cpufreq/policy*; do for i in 1 2; do echo $1 > $p/scaling_max_freq; echo $1 > $p/scaling_min_freq; done; done 2>/dev/null; cat /sys/devices/system/cpu/cpufreq/policy*/scaling_cur_freq | tr '\n' ' '; }
f 1600000; ./ocl save || exit 1; f 1228800; oc=0
for m in "$@"; do [ $oc = 1 ] && { ./ocl clk 1228 | tail -1; ./ocl restore || exit 1; oc=0; }; f 1228800
 if [ $m = 1600 ]; then f 1600000; else ./ocl clk $m | tail -1; oc=1; fi
 echo "#### CPU $m MHz"; ./ocl run 1 8 ref | grep -E "loop"; ./tgv -v -f 2 bench-shared | grep -E "SHARED|PASS|FAIL"; echo "gpu_clk $(cat /sys/kernel/debug/clk/gpu_clk/clk_rate)"; tail -1 mon; done
if [ "$ALL" = 1 ]; then ./tgv -k all > g-all 2>&1; echo "ALL-TESTS RC $? $(tail -1 g-all)"; for t in xfer image-copy; do ok=0; for i in $(seq 50); do ./tgv $t > g-one 2>&1 && ok=$((ok+1)) || tail -2 g-one; done; echo "REPEAT $t $ok of 50"; done; tail -1 mon; fi
[ $oc = 1 ] && { ./ocl clk 1228 | tail -1; ./ocl restore; }; for r in /sys/class/regulator/regulator.*; do case $(cat $r/name) in buck1|dldo4) echo $(cat $r/name) $(cat $r/microvolts);; esac; done; dmesg -l err,crit,alert,emerg | tail -3
