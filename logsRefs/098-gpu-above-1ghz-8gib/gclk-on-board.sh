# on the board: gclk.sh PLLSCAN MHZ...: PLLSCAN "3200 3300 ..." through the CPU at half of it, then the GPU at each clock (PLL2 = 3 x MHZ)
. /tmp/vkenv.sh; cd /tmp; (./ocl mon 3000 > mon 2>&1 &); S=$1; shift
f() { for p in /sys/devices/system/cpu/cpufreq/policy*; do for i in 1 2; do echo $1 > $p/scaling_max_freq; echo $1 > $p/scaling_min_freq; done; done 2>/dev/null; }
f 1600000; ./ocl save || exit 1
if [ -n "$S" ]; then f 1228800; for x in $S; do ./ocl half $x; ./ocl run 1 8 ref | grep "core 0"; done; ./ocl clk 1228 | tail -1; ./ocl restore; f 1600000; fi
for g in "$@"; do echo "#### GPU $g MHz"; PLL2=$((g*3)) bash gpuload.sh 1000000000 > gl 2>&1; grep -E "PLL2|CLOCK NOT|FW version" gl; ./ocl stat
 ./tgv -k -b 5 -i 4096 pre-cdm 2>&1 | grep -aE "min|avg|PASS|FAIL" | tail -2
 b=$(./tgv -v -f 1 bench-shared 2>&1); echo "BENCH-SHARED $(grep -c "errors 0" <<< "$b") of 17 good"; grep -aE "^FAIL" <<< "$b"
 timeout 120 ./tgv -k all > g-all 2>&1; r=$?; echo "ALL-TESTS RC $r $(tail -1 g-all)"; grep -aE "^FAIL" g-all | head -5; bad=0
 for t in xfer image-copy; do ok=0; for i in $(seq 20); do timeout 20 ./tgv $t > g-one 2>&1 && ok=$((ok+1)); done; echo "REPEAT $t $ok of 20"; [ $ok = 20 ] || bad=1; done; tail -1 mon; dmesg | grep -iE "powervr.*(fail|err|reset|lost|timeout)" | tail -2
 [ $r = 0 ] && [ $bad = 0 ] && grep -q "^PASS" <<< "$b" || { echo "STOP: errors at $g"; break; }; done
for r in /sys/class/regulator/regulator.*; do [ $(cat $r/name) = buck1 ] && echo buck1 $(cat $r/microvolts); done
