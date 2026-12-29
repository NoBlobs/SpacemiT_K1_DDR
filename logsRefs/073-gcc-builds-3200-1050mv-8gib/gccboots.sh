#!/bin/bash
# gccboots.sh BOOTS BUILDS VDD VDD1 TAG train settings: new training and Linux boot each time, BUILDS U-Boot builds, memory test
cd "$(dirname "$0")"; N=$1 B=$2 V=$3 W=$4 T=$5; shift 5; REF=89ba4d274e04170c; IP=BOARD_IP; ls -d dtb/t$V.dtb || exit 1
Z=$(gzip -9c gccloop.sh | base64 -w0); H() { python3 hold.py "$1" | tr -d '\r'; }
for b in $(seq $N); do
  n=hold-$T-b$b; O=../logs/run-lin-$n.out; R=../logs/gcc-$T-b$b.out; rm -f $O; :> $R; echo "== boot $b $(date +%T)"
  ./holdlin.sh $n $V $W 30 2 "$@" > ../logs/holdlin-$n.txt 2>&1 & P=$!
  for i in $(seq 330); do sleep 1; grep -q '\] ready' $O 2>/dev/null && break; kill -0 $P 2>/dev/null || break; done
  if ! grep -q '\] ready' $O 2>/dev/null; then echo "no Linux"; tail -4 $O | cut -c1-300; wait $P; continue; fi
  grep -a training $O; sleep 1
  H "modprobe realtek; modprobe k1_emac; sleep 1; ip link set lo up; ip addr add $IP/24 dev eth0; ip link set eth0 up; sleep 4; (timeout 100 python3 -c 'import socket;s=socket.create_server((\"$IP\",5555));c,a=s.accept();f=open(\"/tmp/src.zst\",\"wb\");[f.write(d) for d in iter(lambda:c.recv(65536) if a[0]==\"PC_IP\" else b\"\",b\"\")];f.close();open(\"/tmp/got\",\"w\")' &) ; sleep 1" > /dev/null
  timeout 60 python3 -c "import socket;s=socket.create_connection(('$IP',5555),20);s.sendall(open('build/ub-src.tar.zst','rb').read());s.close()" || echo "source not sent"
  H 'sleep 2; ls /tmp/got; sha256sum /tmp/src.zst; mount -o remount,size=6500m /tmp; mkdir /tmp/a; cd /tmp/a; zstd -dc ../src.zst | tar xf -; echo UNPACKED $?' | grep -E 'src.zst|UNPACKED|TIMEOUT'
  H "echo $Z | base64 -d | gzip -d > /tmp/gccloop.sh; (setsid bash /tmp/gccloop.sh $B > /dev/null 2>&1 &)" > /dev/null
  for i in $(seq 45); do sleep 20; a=$(H 'cat /tmp/builds'); grep -aE '^(BUILD|END)' <<< "$a" > $R; grep -q ^END $R && break; grep -qE 'SILENCE|NO ANSWER' <<< "$a" && { echo "$a" | tee -a $R; break; }; done
  cat $R; grep ^BUILD $R | grep -v "sum $REF" && { echo "NOT the reference files"; H 'diff /tmp/h1 /tmp/h2 | head -8; grep -aiE "internal compiler|segmentation|Error [0-9]" /tmp/b*.log | head -8; dmesg | tail -5' | tee -a $R; }
  if grep -q ^END $R; then H 'cd /tmp; rm -rf o; ./mt 6000 25 8 | grep -E "RESULT|BAD|BITS|STAT"; for r in /sys/class/regulator/regulator.*; do case $(cat $r/name) in buck1|buck6|dldo4) echo $(cat $r/name) $(cat $r/microvolts);; esac; done; cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq; /tmp/cci; dmesg -l err,crit,alert,emerg | tail -3' | grep -aE 'RESULT|BAD|BITS|STAT|buck|dldo|^[0-9]+$|CCI|\] ' | grep -v archlinux | tee -a $R; fi
  python3 hold.py quit; for i in $(seq 240); do kill -0 $P 2>/dev/null || break; sleep 1; done; tail -1 $O
done; echo "ALL DONE $(date +%T)"
