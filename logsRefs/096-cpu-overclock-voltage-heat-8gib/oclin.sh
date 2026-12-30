#!/bin/sh
# oclin.sh VOLT NAME MHZ...: 8 GiB board, image with the DDR shell in the eMMC: DDR at 2666, Linux with that fixed core voltage, cpufreq held at 1228, then cpuload and mt.c at each clock
V=$1; n=hold-$2; shift 2; B=$HOME/tests; cd $B/testing_driver; D=build/hold8; mkdir -p $D; O=$B/logs/oclin-$n.out
../ambiente/run.sh HOLDDIR=$D HOLDFILE=cpuload.c KV=7.4.0-00022-gc83ecaf35c99 ROOT=UUID MIB=6800 LINJSON=$B/logs/oclin-8g.json timeout 1500 python3 lin5.py ${TTYB:-/dev/ttyUSB0} $B/logs/20261229-oclin-8gb.log $n $V ${VDD1:-1800} 30 "train ${TRAIN:-rate=2666} mem=4 vdd=$V vdd1=${VDD1:-1800}" 2 > $O 2>&1 & P=$!
i=0; until [ -e $D/ready ] && [ $(stat -c %Y $D/ready) -ge $(stat -c %Y $O) ] || grep -q "ready$" $O; do kill -0 $P 2>/dev/null || { echo "Linux did not start"; tail -4 $O; exit 1; }; sleep 1; i=$((i+1)); [ $i -gt 330 ] && { echo timeout; exit 1; }; done
h() { HOLDDIR=$D python3 hold.py "$1"; }
h "cp /tmp/hold.bin /tmp/cpuload.c; cd /tmp; gcc -O3 -march=rv64gcv -w -o cpuload cpuload.c -lpthread && echo BUILT; for p in /sys/devices/system/cpu/cpufreq/policy*; do echo 1228800 > \$p/scaling_max_freq; echo 1228800 > \$p/scaling_min_freq; cat \$p/scaling_cur_freq; done; ./cpuload ref > ref; ./cpuload run 3 8 ref; for r in /sys/class/regulator/regulator.*; do grep -q buck1 \$r/name && cat \$r/microvolts; done"
f="for p in /sys/devices/system/cpu/cpufreq/policy*; do echo"
echo "#### 1600 MHz, reference"; h "$f 1600000 > \$p/scaling_max_freq; echo 1600000 > \$p/scaling_min_freq; cat \$p/scaling_cur_freq; done; cd /tmp; ./mt 3000 20 8 | tail -2"
h "$f 1228800 > \$p/scaling_min_freq; echo 1228800 > \$p/scaling_max_freq; cat \$p/scaling_cur_freq; done"
for m in "$@"; do echo "#### $m MHz"; h "cd /tmp; ./cpuload clk $m | tail -1; ./cpuload run 30 8 ref" ; kill -0 $P 2>/dev/null || { echo "HANG at $m"; tail -2 $O; exit 1; }
 h "cd /tmp; ./mt 3000 20 8 | tail -3; dmesg -l err,crit,alert,emerg | tail -2; ./cpuload clk 1228 | tail -1"; kill -0 $P 2>/dev/null || { echo "HANG at $m"; exit 1; }; done
# MEM=MHZ:N: N times 30 s of the memory test at that clock
if [ -n "$MEM" ]; then echo "#### memory: ${MEM%:*} MHz"; h "cd /tmp; ./cpuload clk ${MEM%:*} | tail -1"; i=0; while [ $i -lt ${MEM#*:} ]; do i=$((i+1)); h "cd /tmp; ./mt 3000 30 8 | tail -2"; kill -0 $P 2>/dev/null || { echo "HANG in memory test"; exit 1; }; done; h "/tmp/cpuload clk 1228 | tail -1"; fi
# HEAT=MHZ:SECS: the same load for longer, temperature each 10 s; stops itself at 90 C
if [ -n "$HEAT" ]; then m=${HEAT%:*}; t=${HEAT#*:}; echo "#### heat: $m MHz, $t s"; h "cd /tmp; ./cpuload clk $m | tail -1; nohup ./cpuload run $t 8 ref > heat.txt 2>&1 & sleep 1"
 i=0; while [ $i -lt $((t+15)) ]; do sleep 30; i=$((i+32)); h "tail -1 /tmp/heat.txt" | grep -aE "^T |PEAK|CPULOAD"; kill -0 $P 2>/dev/null || { echo "HANG during heat"; exit 1; }; done
 h "cat /tmp/heat.txt; /tmp/cpuload clk 1228 | tail -1; dmesg -l err,crit,alert,emerg | tail -2"; fi
HOLDDIR=$D python3 hold.py quit; wait $P; tail -2 $O
