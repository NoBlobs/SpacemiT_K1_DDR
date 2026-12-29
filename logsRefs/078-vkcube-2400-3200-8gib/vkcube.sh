#!/bin/bash
# vkcube.sh TAG RATE...: vkcube without a display, in three sizes, three times each, with the GPU at 1 GHz and at 819.2 MHz
cd "$(dirname "$0")"; T=$1; shift; H() { python3 hold.py "$1" | tr -d '\r'; }
cat > build/cube-board.sh <<'B'
. /tmp/vkenv.sh; cd /tmp
for i in 1 2 3; do for s in "500 500 1500" "1920 1080 600" "3840 2160 250"; do set -- $s; echo "CUBE $1x$2 $(timeout 40 env LD_PRELOAD=/tmp/novideo.so vkcube --wsi xcb --c $3 --present_mode 1 --width $1 --height $2 2>&1 | grep NOVIDEO | grep -oE 'FNV .*|[0-9]+ frames.*|, mode.*' | tr '\n' ' ') RC ${PIPESTATUS[0]}"; done; done
[ -x tgv ] && { ./tgv bench-throughput; echo "RC $?"; }; dmesg | grep -iE "powervr|pvr" | grep -viE "loaded firmware|FW version|Initialized|unsupported hardware" | tail -3
B
for r in "$@"; do
  n=hold-vkcube$T-$r; O=../logs/run-lin-$n.out; rm -f $O; echo "== $r $(date +%T)"
  if [ $r -gt 2666 ]; then w=1900 a="rate=$r fp=2 cl=32 rxodt=5 rxdrv=5 socodt=6 vdd2=1100 mem=4 dm=2 rxfix=4"; else w=1800 a="rate=$r fp=2 vdd2=1100"; fi
  ./holdlin.sh $n 1100 $w 30 2 $a > ../logs/holdlin-$n.txt 2>&1 & P=$!
  for i in $(seq 330); do sleep 1; grep -q '\] ready' $O 2>/dev/null && break; kill -0 $P 2>/dev/null || break; done
  grep -q '\] ready' $O 2>/dev/null || { echo "no Linux"; tail -4 $O | cut -c1-300; wait $P; continue; }
  grep -a training $O; sleep 1; ok=1; for f in "gpuload.sh gpuload.sh" "vkenv.sh vkenv.sh" "build/novideo-riscv.so novideo.so" "build/cube-board.sh cube.sh" "build/tgv-riscv tgv"; do ./sendb.sh $f || ok=0; done
  [ $ok = 1 ] || { python3 hold.py quit; wait $P; continue; }; H 'chmod +x /tmp/tgv' > /dev/null
  for g in 1000000000 819200000; do
    a=$(H "bash /tmp/gpuload.sh $g"); grep -aE "^gpu_clk" <<< "$a"; grep -q "^gpu_clk $g" <<< "$a" || { echo "GPU not started: $a"; break; }
    H 'rm -f /tmp/cube.*t /tmp/g-end; (setsid bash -c "bash /tmp/cube.sh > /tmp/cube.txt 2>&1; echo ALL > /tmp/g-end" > /dev/null 2>&1 &)' > /dev/null
    for i in $(seq 40); do sleep 5; a=$(H 'ls /tmp/g-end'); grep -q '^/tmp/g-end' <<< "$a" && break; grep -qE 'SILENCE|NO ANSWER' <<< "$a" && { echo "$a"; break 2; }; done
    echo "-- GPU $g"; H 'grep -vE "FINISHME|WARNING" /tmp/cube.txt; echo "gpu_clk $(cat /sys/kernel/debug/clk/gpu_clk/clk_rate)"' | grep -avE "archlinux|2004|^RC="
  done
  H 'for r in /sys/class/regulator/regulator.*; do case $(cat $r/name) in buck1|dldo4) echo $(cat $r/name) $(cat $r/microvolts);; esac; done; cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq' | grep -vE "archlinux|2004|RC="
  python3 hold.py quit; for i in $(seq 240); do kill -0 $P 2>/dev/null || break; sleep 1; done; tail -1 $O
done; echo "ALL DONE $(date +%T)"
