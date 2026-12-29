#!/bin/bash
# shared.sh TAG RATE...: the CPU and the GPU (1 GHz) on the memory alone and together: bench-shared, then vkmark with loaded cores
cd "$(dirname "$0")"; T=$1; shift; H() { python3 hold.py "$1" | tr -d '\r'; }
for r in "$@"; do
  n=hold-shared$T-$r; O=../logs/run-lin-$n.out; rm -f $O; echo "== $r $(date +%T)"
  if [ $r -gt 2666 ]; then w=1900 a="rate=$r fp=2 cl=32 rxodt=5 rxdrv=5 socodt=6 vdd2=1100 mem=4 dm=2 rxfix=4"; [ $r -gt 3200 ] && w=1950; else w=1800 a="rate=$r fp=2 vdd2=1100"; fi
  ./holdlin.sh $n 1100 $w 30 2 $a > ../logs/holdlin-$n.txt 2>&1 & P=$!
  for i in $(seq 330); do sleep 1; grep -q '\] ready' $O 2>/dev/null && break; kill -0 $P 2>/dev/null || break; done
  grep -q '\] ready' $O 2>/dev/null || { echo "no Linux"; tail -4 $O | cut -c1-300; wait $P; continue; }
  grep -a training $O; sleep 1; ok=1; for f in "gpuload.sh gpuload.sh" "vkenv.sh vkenv.sh" "build/vkm.tgz vkm.tgz" "build/shared-riscv tgv" "build/cpuload-riscv cpuload" "shared/vkload.sh vkload.sh"; do ./sendb.sh $f || ok=0; done
  [ $ok = 1 ] || { python3 hold.py quit; wait $P; continue; }; H 'cd /tmp; chmod +x tgv cpuload; tar xzf vkm.tgz; ls vkm' > /dev/null
  for g in 1000000000; do
    a=$(H "bash /tmp/gpuload.sh $g"); grep -aE "^gpu_clk" <<< "$a"; grep -q "^gpu_clk $g" <<< "$a" || { echo "GPU not started: $a"; break; }
    H "rm -f /tmp/cube.txt /tmp/g-end; (setsid bash -c \". /tmp/vkenv.sh; { /tmp/tgv -v -f 2 bench-shared; echo RC \\\$?; bash /tmp/vkload.sh; } > /tmp/cube.txt 2>&1; echo ALL > /tmp/g-end\" > /dev/null 2>&1 &)" > /dev/null
    for i in $(seq 80); do sleep 5; a=$(H 'ls /tmp/g-end'); grep -q '^/tmp/g-end' <<< "$a" && break; grep -qE 'SILENCE|NO ANSWER' <<< "$a" && { echo "$a"; break 2; }; done
    echo "-- GPU $g"; H 'grep -vE "FINISHME|WARNING" /tmp/cube.txt; echo "gpu_clk $(cat /sys/kernel/debug/clk/gpu_clk/clk_rate)"' | grep -avE "archlinux|2004|^RC="
  done
  H 'for r in /sys/class/regulator/regulator.*; do case $(cat $r/name) in buck1|dldo4) echo $(cat $r/name) $(cat $r/microvolts);; esac; done; cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq' | grep -vE "archlinux|2004|RC="
  python3 hold.py quit; for i in $(seq 240); do kill -0 $P 2>/dev/null || break; sleep 1; done; tail -1 $O
done; echo "ALL DONE $(date +%T)"
