#!/bin/bash
# gclk.sh VOLT DDR VDD1 PLLSCAN MHZ...: 8 GiB board: GPU clocks above 1 GHz with a fixed core voltage
B=$HOME/tests; cd $B/testing_driver; D=build/hold8; V=$1 rate=$2 v1=$3 scan=$4; shift 4; R=$B/logs/gclk-$V-$rate${TAG}.out; :> $R; :> $R.live
[ $rate = 2666 ] && t="rate=2666" || t="rate=$rate cl=32 rxodt=5 rxdrv=5 socodt=6"; n=hold-gclk$V-$rate$TAG; O=$B/logs/oclin-$n.out; rm -f $D/ready $O
../ambiente/run.sh HOLDDIR=$D HOLDFILE=build/ocg.txz KV=7.4.0-00022-gc83ecaf35c99 ROOT=UUID MIB=6800 LINJSON=$B/logs/oclin-8g.json timeout 3000 python3 lin5.py /dev/ttyUSB0 $B/logs/20261229-oclin-8gb.log $n $V $v1 30 "train $t mem=4 vdd=$V vdd1=$v1" 2 > $O 2>&1 & P=$!
for i in $(seq 330); do sleep 1; grep -q "ready$" $O && break; kill -0 $P 2>/dev/null || { echo "Linux did not start"; tail -4 $O; exit 1; }; done
H() { HOLDDIR=$D python3 hold.py "$1" | tr -d '\r\033'; }
H 'cd /tmp; tar xJf hold.bin 2>/dev/null; chmod +x tgv; gcc -O3 -march=rv64gcv -w -o ocl ocl.c -lpthread && ./ocl ref > ref; echo READY' | grep READY
if [ -n "$NET" ]; then mkdir -p build/srv; cp -u build/vkm.tgz build/srv/; H "modprobe realtek; modprobe k1_emac; sleep 1; ip link set eth0 up; ip addr add fe80::110/64 dev eth0 nodad; sleep 3" > /dev/null
 for k in 1 2 3 4 5; do A=; for i in $(seq 40); do A=$(ip -6 -o addr show enp2s0f1 scope link | awk '{print $4}' | cut -d/ -f1); [ -n "$A" ] && break; sleep 1; done; (cd build/srv && exec timeout 25 python3 -m http.server 8123 --bind "$A%enp2s0f1") > /dev/null 2>&1 & sleep 1
  x=$(H "cd /tmp; curl -Ssg -m 15 'http://[$A%25eth0]:8123/vkm.tgz' -o vkm.tgz; tar xzf vkm.tgz 2>/dev/null; echo VKM \$(ls vkm | wc -l)" | grep -aE "^VKM|curl"); echo "$x"; grep -q "VKM [1-9]" <<< "$x" && break; sleep 25; done; fi
H "(setsid bash -c 'bash /tmp/${BOARD:-gclk.sh} \"$scan\" $* > /tmp/g-out 2>&1; echo ALL > /tmp/g-end' > /dev/null 2>&1 &)" > /dev/null
for i in $(seq 150); do sleep 6; x=$(H 'ls /tmp/g-end; cat /tmp/g-out; tail -1 /tmp/mon'); grep -avE "^RC|root@|2004|^$" <<< "$x" > $R.live; grep -q '^/tmp/g-end' <<< "$x" && break; kill -0 $P 2>/dev/null || { cat $R.live; echo "HANG" | tee -a $R; tail -3 $O; exit 1; }; [ -s $R.live ] && cp $R.live $R.last; done
H 'cat /tmp/g-out' | grep -avE "^RC|root@|2004|^$" | tee -a $R; HOLDDIR=$D python3 hold.py quit; wait $P; tail -1 $O
