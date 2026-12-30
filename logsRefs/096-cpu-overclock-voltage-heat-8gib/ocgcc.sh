#!/bin/bash
# ocgcc.sh BUILDS: 8 GiB board, CPU 1800 MHz, DDR 3200 CL32, core 1.10 V, VDD1 1.90 V: U-Boot builds in Linux compared with log 072, temperature all the time, then CPU and memory load together
N=$1; REF=89ba4d274e04170c; IP=fe80::110; PC=$(cat /sys/class/net/enp2s0f1/address >/dev/null; ip -6 -o addr show enp2s0f1 scope link | awk "{print \$4}" | cut -d/ -f1); n=hold-ocgcc; B=$HOME/tests; cd $B/testing_driver; D=build/hold8; O=$B/logs/oclin-$n.out; R=$B/logs/ocgcc.out; :> $R; rm -f $D/ready
../ambiente/run.sh HOLDDIR=$D HOLDFILE=cpuload.c KV=7.4.0-00022-gc83ecaf35c99 ROOT=UUID MIB=6800 LINJSON=$B/logs/oclin-8g.json timeout 4000 python3 lin5.py /dev/ttyUSB0 $B/logs/20261229-oclin-8gb.log $n 1100 1900 30 "train rate=3200 cl=32 rxodt=5 rxdrv=5 socodt=6 mem=4 vdd=1100 vdd1=1900" 2 > $O 2>&1 & P=$!
for i in $(seq 330); do sleep 1; grep -q "ready$" $O && break; kill -0 $P 2>/dev/null || { echo "Linux did not start"; tail -4 $O; exit 1; }; done
H() { HOLDDIR=$D python3 hold.py "$1" | tr -d '\r\033'; }; alive() { kill -0 $P 2>/dev/null || { echo "HANG $(date +%T)" | tee -a $R; tail -3 $O; exit 1; }; }
H "modprobe realtek; modprobe k1_emac; sleep 1; ip link set lo up; ip link set eth0 up; ip addr add $IP/64 dev eth0 nodad; sleep 6; echo CARRIER \$(cat /sys/class/net/eth0/carrier); (timeout 100 python3 -c 'import socket;s=socket.create_server((\"::\",5555),family=socket.AF_INET6);c,a=s.accept();f=open(\"/tmp/src.zst\",\"wb\");[f.write(d) for d in iter(lambda:c.recv(65536) if a[0].startswith(\"$PC\") else b\"\",b\"\")];f.close();open(\"/tmp/got\",\"w\")' &) ; sleep 1" | grep CARRIER
timeout 60 python3 -c "import socket;s=socket.create_connection(('$IP%enp2s0f1',5555),20);s.sendall(open('build/ub-src.tar.zst','rb').read());s.close()" || { echo "source not sent"; HOLDDIR=$D python3 hold.py quit; exit 1; }
H 'sleep 2; ls /tmp/got; mount -o remount,size=6500m /tmp; mkdir /tmp/a; cd /tmp/a; zstd -dc ../src.zst | tar xf -; echo UNPACKED $?' | grep UNPACKED
H 'cp /tmp/hold.bin /tmp/cpuload.c; cd /tmp; gcc -O3 -march=rv64gcv -w -o cpuload cpuload.c -lpthread && echo BUILT; for p in /sys/devices/system/cpu/cpufreq/policy*; do echo 1228800 > $p/scaling_max_freq; echo 1228800 > $p/scaling_min_freq; cat $p/scaling_cur_freq; done; ./cpuload ref > ref; ./cpuload clk 1800 | tail -1; ./cpuload run 2 8 ref | grep -E "loop|CPULOAD"' | grep -vE '^RC|root@|^$' | tee -a $R
Z=$(gzip -9c gccloop.sh | base64 -w0)
H "echo $Z | base64 -d | gzip -d > /tmp/gccloop.sh; (setsid /tmp/cpuload mon 4000 > /tmp/mon 2>&1 &); (setsid bash /tmp/gccloop.sh $N > /dev/null 2>&1 &)" > /dev/null
for i in $(seq 200); do sleep 20; alive; a=$(H 'cat /tmp/builds; tail -1 /tmp/mon'); grep -aE '^(BUILD|END|T |HOT)' <<< "$a" > $R.now; grep -qE '^(END|HOT)' $R.now && break; done
cat $R.now | tee -a $R; H 'cat /tmp/mon' | grep -a '^T ' >> $R
grep -q ^END $R.now || exit 1
echo "## CPU and memory load together, 120 s" | tee -a $R
H 'cd /tmp; rm -rf o; (setsid sh -c "./cpuload run 120 8 ref > c.txt 2>&1" &); (setsid sh -c "./mt 3000 115 8 > m.txt 2>&1" &) ; sleep 1' > /dev/null
for i in 1 2 3 4 5; do sleep 26; alive; done; H 'sleep 10; grep -E "loop|PEAK|CPULOAD|wrong" /tmp/c.txt; grep -E "RESULT|BITS" /tmp/m.txt; tail -1 /tmp/mon; /tmp/cpuload clk 1228 | tail -1; dmesg -l err,crit,alert,emerg | tail -2' | grep -vE '^RC|root@|^$' | tee -a $R
HOLDDIR=$D python3 hold.py quit; wait $P; tail -1 $O
