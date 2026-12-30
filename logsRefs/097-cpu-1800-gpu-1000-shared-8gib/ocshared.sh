#!/bin/bash
# ocshared.sh: 8 GiB board, core 1.10 V, GPU 1 GHz: CPU and GPU on the memory alone and together, CPU at 1600 and 1800 MHz, DDR at 3200, then 2666 as the reference
B=$HOME/tests; cd $B/testing_driver; D=build/hold8; R=$B/logs/ocshared.out; :> $R; :> $R.live
one() { rate=$1 v1=$2 all=$3; shift 3; [ $rate = 2666 ] && t="rate=2666" || t="rate=$rate cl=32 rxodt=5 rxdrv=5 socodt=6"
 n=hold-ocshared$rate; O=$B/logs/oclin-$n.out; rm -f $D/ready; echo "== DDR $rate, core 1100, VDD1 $v1 $(date +%T)" | tee -a $R
 ../ambiente/run.sh HOLDDIR=$D HOLDFILE=build/ocg.txz KV=7.4.0-00022-gc83ecaf35c99 ROOT=UUID MIB=6800 LINJSON=$B/logs/oclin-8g.json timeout 3000 python3 lin5.py /dev/ttyUSB0 $B/logs/20261229-oclin-8gb.log $n 1100 $v1 30 "train $t mem=4 vdd=1100 vdd1=$v1" 2 > $O 2>&1 & P=$!
 for i in $(seq 330); do sleep 1; grep -q "ready$" $O && break; kill -0 $P 2>/dev/null || { echo "Linux did not start"; tail -4 $O; return 1; }; done
 H() { HOLDDIR=$D python3 hold.py "$1" | tr -d '\r\033'; }
 H 'cd /tmp; tar xJf hold.bin && chmod +x tgv; gcc -O3 -march=rv64gcv -w -o ocl ocl.c -lpthread && ./ocl ref > ref; echo READY' | grep READY
 a=$(H 'bash /tmp/gpuload.sh 1000000000'); grep "^gpu_clk" <<< "$a" | tee -a $R; grep -q "^gpu_clk 1000000000" <<< "$a" || { echo "GPU not started: $a"; HOLDDIR=$D python3 hold.py quit; wait $P; return 1; }
 H "(ALL=$all setsid bash -c 'bash /tmp/shr.sh $* > /tmp/g-out 2>&1; echo ALL > /tmp/g-end' > /dev/null 2>&1 &)" > /dev/null
 for i in $(seq 100); do sleep 15; kill -0 $P 2>/dev/null || { echo "HANG" | tee -a $R; tail -3 $O; return 1; }; x=$(H 'ls /tmp/g-end; tail -1 /tmp/g-out; tail -1 /tmp/mon'); grep -aE '^(SHARED|T |####|PLL3|HOT|REPEAT)' <<< "$x" >> $R.live; grep -q '^/tmp/g-end' <<< "$x" && break; done
 H 'cat /tmp/g-out' | grep -avE "^RC|root@|2004|^$" | tee -a $R; HOLDDIR=$D python3 hold.py quit; wait $P; tail -1 $O; }
one 3200 1900 1 1600 1800 1600 1800; one 2666 1800 0 1600 1800; echo "ALL DONE $(date +%T)"
