#!/bin/bash
# gpucci.sh TAG: at 3200 MT/s, the GPU at 1 GHz and at 819.2 MHz with the CCI at 491.52 and 819.2 MHz, each twice in turn, in one boot
cd "$(dirname "$0")"; T=$1; H() { python3 hold.py "$1" | tr -d '\r'; }; n=hold-gpucci$T-3200; O=../logs/run-lin-$n.out; rm -f $O
./holdlin.sh $n 1100 1900 30 2 rate=3200 fp=2 cl=32 rxodt=5 rxdrv=5 socodt=6 vdd2=1100 mem=4 dm=2 rxfix=4 > ../logs/holdlin-$n.txt 2>&1 & P=$!
for i in $(seq 330); do sleep 1; grep -q '\] ready' $O 2>/dev/null && break; kill -0 $P 2>/dev/null || break; done
grep -q '\] ready' $O 2>/dev/null || { echo "no Linux"; tail -4 $O | cut -c1-300; exit 1; }
grep -a training $O; sleep 1; ./sendb.sh build/tgv-riscv tgv && ./sendb.sh gpuload.sh gpuload.sh && ./sendb.sh gpurun.sh gpurun.sh || { python3 hold.py quit; wait $P; exit 1; }
H 'chmod +x /tmp/tgv' > /dev/null
for g in 1000000000 819200000; do
  a=$(H "bash /tmp/gpuload.sh $g"); grep -aE "^gpu_clk|FW version|pll1_d3" <<< "$a"; grep -q "^gpu_clk $g" <<< "$a" || { echo "GPU not started: $a"; break; }
  for c in 2 0 2 0; do     # the GPU stays on, so the source of the CCI stays open
    a=$(H "/tmp/cci $c; for t in bench-bandwidth bench-memlat; do timeout 25 bash /tmp/gpurun.sh \$t -f 4; done; grep -hE 'PASS|FAIL|ERROR|/read|/64MiB|/frame|RC' /tmp/g-bench-*; /tmp/cci")
    echo "-- GPU $g CCI $c"; grep -aE "CCI|PASS|FAIL|ERROR|/read|/64MiB|/frame|RC [^0]|SILENCE|TIMEOUT" <<< "$a"; grep -qE "SILENCE|NO ANSWER" <<< "$a" && break 2
  done
done
H '/tmp/cci 2; /tmp/bw' | grep -E "8 threads|1024|CCI"; H '/tmp/cci 0; /tmp/bw' | grep -E "8 threads|1024|CCI"
H 'for r in /sys/class/regulator/regulator.*; do case $(cat $r/name) in buck1|dldo4) echo $(cat $r/name) $(cat $r/microvolts);; esac; done; cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq; dmesg -l err,crit,alert,emerg | tail -3' | grep -vE "archlinux|2004|RC="
python3 hold.py quit; for i in $(seq 240); do kill -0 $P 2>/dev/null || break; sleep 1; done; tail -1 $O; echo "ALL DONE $(date +%T)"
