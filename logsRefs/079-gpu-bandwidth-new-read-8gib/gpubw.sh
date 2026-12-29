#!/bin/bash
# gpubw.sh TAG RATE...: bench-bandwidth and bench-read with the GPU at 1 GHz and at 819.2 MHz; the test is compiled on the board
cd "$(dirname "$0")"; T=$1; shift; H() { python3 hold.py "$1" | tr -d '\r'; }
for r in "$@"; do
  n=hold-gpubw$T-$r; O=../logs/run-lin-$n.out; rm -f $O; echo "== $r $(date +%T)"
  if [ $r -gt 2666 ]; then w=1900 a="rate=$r fp=2 cl=32 rxodt=5 rxdrv=5 socodt=6 vdd2=1100 mem=4 dm=2 rxfix=4"; else w=1800 a="rate=$r fp=2 vdd2=1100"; fi
  ./holdlin.sh $n 1100 $w 30 2 $a > ../logs/holdlin-$n.txt 2>&1 & P=$!
  for i in $(seq 330); do sleep 1; grep -q '\] ready' $O 2>/dev/null && break; kill -0 $P 2>/dev/null || break; done
  grep -q '\] ready' $O 2>/dev/null || { echo "no Linux"; tail -4 $O | cut -c1-300; wait $P; continue; }
  grep -a training $O; sleep 1; ./sendb.sh gpuload.sh gpuload.sh && ./sendb.sh gpurun.sh gpurun.sh || { python3 hold.py quit; wait $P; continue; }
  if [ -s build/tgv2-riscv ]; then ./sendb.sh build/tgv2-riscv tgv; H 'chmod +x /tmp/tgv' > /dev/null
  else ./sendb.sh build/tgv2.tar.gz tgv.tgz; H 'cd /tmp; tar xzf tgv.tgz; cd testGpuFwVulkan; find . -name "*.h" -path "*build*" -exec touch {} +; (setsid bash -c "make -j8 > /tmp/make.txt 2>&1; echo MAKE \$? >> /tmp/make.txt" > /dev/null 2>&1 &)' > /dev/null
    for i in $(seq 40); do sleep 4; a=$(H 'tail -3 /tmp/make.txt'); grep -q "^MAKE" <<< "$a" && break; done; grep -a "^MAKE\|rror" <<< "$a"; H 'cp /tmp/testGpuFwVulkan/build/testGpuFwVulkan /tmp/tgv; sha256sum /tmp/tgv' | grep tgv; fi
  for g in 1000000000 819200000; do
    a=$(H "bash /tmp/gpuload.sh $g"); grep -aE "^gpu_clk|FW version" <<< "$a"; grep -q "^gpu_clk $g" <<< "$a" || { echo "GPU not started: $a"; break; }
    H 'rm -f /tmp/g-*; (setsid bash -c "bash /tmp/gpurun.sh bench-bandwidth; bash /tmp/gpurun.sh bench-read -f 4; echo ALL > /tmp/g-end" > /dev/null 2>&1 &)' > /dev/null
    for i in $(seq 45); do sleep 4; a=$(H 'ls /tmp/g-end'); grep -q '^/tmp/g-end' <<< "$a" && break; grep -qE 'SILENCE|NO ANSWER' <<< "$a" && { echo "$a"; break 2; }; done
    echo "-- GPU $g"; H 'grep -vE "FINISHME|WARNING" /tmp/g-bench-bandwidth; grep -vE "FINISHME|WARNING" /tmp/g-bench-read; echo "gpu_clk $(cat /sys/kernel/debug/clk/gpu_clk/clk_rate)"' | grep -avE "archlinux|2004|^RC="
  done
  H 'for r in /sys/class/regulator/regulator.*; do case $(cat $r/name) in buck1|dldo4) echo $(cat $r/name) $(cat $r/microvolts);; esac; done; cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq' | grep -vE "archlinux|2004|RC="
  python3 hold.py quit; for i in $(seq 240); do kill -0 $P 2>/dev/null || break; sleep 1; done; tail -1 $O
done; echo "ALL DONE $(date +%T)"
