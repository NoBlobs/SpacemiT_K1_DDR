#!/bin/bash
# gpuset.sh TAG RATE:CORE:VDD1:GPUHZ[,GPUHZ]...: 8 GiB board on ttyUSB1; for each boot and GPU clock: all of testGpuFwVulkan, xfer and image-copy
# 50 times each (the tests that found the errors of 1 GHz at 1.05 V), the CPU memory test and bench-shared
cd "$(dirname "$0")"; B=$(cd ..; pwd); T=$1; shift; H() { python3 hold.py "$1" | tr -d '\r'; }; L=$(cat build/log-gpu8)
R="$B/ambiente/run.sh"; term() { $R timeout 10 python3 ddrsh.py cmd volt --secs 4 --tty /dev/ttyUSB1 --log "$L" 2>/dev/null | grep -q vdd1 || $R timeout 345 python3 regain.py /dev/ttyUSB1 "$L" 330 > /dev/null; }
for x in "$@"; do IFS=: read r v w gs <<< "$x"
  n=hold-gpuset$T-$r-$v-$w; O=$B/logs/run-lin-$n.out; rm -f "$O"; echo "== $r core $v VDD1 $w $(date +%T)"; term
  a="rate=$r fp=2 cl=32 rxodt=5 rxdrv=5 socodt=6 vdd2=1100 mem=4 dm=2 rxfix=4"; [ $r -gt 2666 ] || a="rate=$r fp=2 vdd2=1100"     # up to 2666 the normal words, CL26, as in shared.sh
  $R KV=7.4.0-00022-gc83ecaf35c99 ROOT=ROOT_UUID_8GIB MIB=6800 LINJSON=$B/logs/lin2-8g.json HOLDFILE=build/gset.txz timeout 3000 python3 lin2.py /dev/ttyUSB1 "$L" $n $v $w 30 "$a" 2 > "$O" 2>&1 & P=$!
  for i in $(seq 330); do sleep 1; grep -q '\] ready' "$O" 2>/dev/null && break; kill -0 $P 2>/dev/null || break; done
  grep -q '\] ready' "$O" 2>/dev/null || { echo "no Linux"; tail -4 "$O" | cut -c1-300; wait $P; continue; }
  grep -a training "$O"; grep -q "file sent" "$O" || { echo "file not sent"; python3 hold.py quit; wait $P; continue; }
  H 'cd /tmp; tar xJf hold.bin; chmod +x tgv cpuload; ls tgv' > /dev/null
  for g in ${gs//,/ }; do
    a=$(H "bash /tmp/gpuload.sh $g"); grep -q "^gpu_clk $g" <<< "$a" || { echo "GPU not started: $a"; break; }
    H "rm -f /tmp/g-out /tmp/g-end; (setsid bash -c \"bash /tmp/gpuset.sh > /tmp/g-out 2>&1; echo ALL > /tmp/g-end\" > /dev/null 2>&1 &)" > /dev/null; t=$(date +%s)
    for i in $(seq 170); do sleep 5; a=$(H 'ls /tmp/g-end'); grep -q '^/tmp/g-end' <<< "$a" && break; grep -qE 'SILENCE|NO ANSWER' <<< "$a" && { echo "HANG: $a"; break 2; }; done
    echo "-- GPU $g ($(($(date +%s) - t)) s)"; H 'cat /tmp/g-out; echo "gpu_clk $(cat /sys/kernel/debug/clk/gpu_clk/clk_rate)"' | grep -avE "archlinux|2004|^RC=|FINISHME|WARNING"
  done
  H 'for r in /sys/class/regulator/regulator.*; do case $(cat $r/name) in buck1|dldo4) echo $(cat $r/name) $(cat $r/microvolts);; esac; done; cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq; ./cci' | grep -vE "archlinux|2004|RC="
  python3 hold.py quit; for i in $(seq 240); do kill -0 $P 2>/dev/null || break; sleep 1; done; tail -1 "$O"
done; term; $R timeout 15 python3 ddrsh.py cmd "volt vdd=900 vdd2=1100 vdd1=1800" --tty /dev/ttyUSB1 --log "$L" | tail -3; echo "ALL DONE $(date +%T)"
