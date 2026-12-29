#!/bin/bash
# gpuboots.sh TAG RATE ...: at 819.2 MHz and 1 GHz of the GPU: training, Linux, free GPU firmware, bench-hw, bench-bandwidth, bench-memlat and the CPU's own numbers
cd "$(dirname "$0")"; T=$1; shift; H() { python3 hold.py "$1" | tr -d '\r'; }
for r in "$@"; do
  n=hold-gpu$T-$r; O=../logs/run-lin-$n.out; R=../logs/gpu$T-$r.out; rm -f $O; :> $R; echo "== $r $(date +%T)"
  if [ $r -gt 2666 ]; then w=1900 a="rate=$r fp=2 cl=32 rxodt=5 rxdrv=5 socodt=6 vdd2=1100 mem=4 dm=2 rxfix=4"; else w=1800 a="rate=$r fp=2 vdd2=1100"; fi
  ./holdlin.sh $n 1100 $w 30 2 $a > ../logs/holdlin-$n.txt 2>&1 & P=$!
  for i in $(seq 330); do sleep 1; grep -q '\] ready' $O 2>/dev/null && break; kill -0 $P 2>/dev/null || break; done
  grep -q '\] ready' $O 2>/dev/null || { echo "no Linux"; tail -4 $O | cut -c1-300; wait $P; continue; }
  grep -aE "training|CCI" $O | tee -a $R; sleep 1
  ./sendb.sh build/tgv-riscv tgv && ./sendb.sh gpuload.sh gpuload.sh && ./sendb.sh gpurun.sh gpurun.sh || { python3 hold.py quit; wait $P; continue; }
  H 'cd /tmp; chmod +x tgv; ./bw' | grep -aE "^(BW|LAT)" | tee -a $R
  for g in 1000000000 819200000; do
    echo "-- GPU $g" | tee -a $R; a=$(H "bash /tmp/gpuload.sh $g"); grep -avE "archlinux|2004|^RC=" <<< "$a" | tee -a $R; grep -q "^gpu_clk $g" <<< "$a" || { echo "GPU not started" | tee -a $R; break; }
    H 'rm -f /tmp/g-*; (setsid bash -c "for t in bench-hw bench-bandwidth bench-memlat; do bash /tmp/gpurun.sh \$t; done; echo ALL > /tmp/g-end" > /dev/null 2>&1 &)' > /dev/null
    for i in $(seq 30); do sleep 6; a=$(H 'ls /tmp/g-end'); grep -q '^/tmp/g-end' <<< "$a" && break; grep -qE 'SILENCE|NO ANSWER' <<< "$a" && { echo "$a" | tee -a $R; break 2; }; done
    H 'for t in bench-hw bench-bandwidth bench-memlat; do grep -avE "FINISHME|WARNING" /tmp/g-$t; done; echo "gpu_clk $(cat /sys/kernel/debug/clk/gpu_clk/clk_rate)"; for r in /sys/class/regulator/regulator.*; do case $(cat $r/name) in buck1|dldo4) echo $(cat $r/name) $(cat $r/microvolts);; esac; done; cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq; dmesg -l err,crit,alert,emerg | tail -3' | grep -avE "archlinux|2004|^RC=" | tee -a $R
  done
  python3 hold.py quit; for i in $(seq 240); do kill -0 $P 2>/dev/null || break; sleep 1; done; tail -1 $O
done; echo "ALL DONE $(date +%T)"
