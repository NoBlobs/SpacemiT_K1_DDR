# on the board: vkload.sh: five scenes of vkmark on the cores 0 and 1, with the cores 2 to 7 idle, computing, reading or writing
. /tmp/vkenv.sh; cd /tmp/vkm
for round in 1 2; do for m in idle compute read write; do
  rm -f /tmp/stop; if [ $m != idle ]; then /tmp/cpuload $m 2 6 /tmp/stop > /tmp/load.txt & for i in $(seq 100); do grep -q LOADED /tmp/load.txt && break; sleep 0.2; done; [ $m = compute ] || { sleep 2; touch /tmp/stop; wait; echo "ALONE $(tail -1 /tmp/load.txt)"; rm -f /tmp/stop; /tmp/cpuload $m 2 6 /tmp/stop > /tmp/load.txt & for i in $(seq 100); do grep -q LOADED /tmp/load.txt && break; sleep 0.2; done; }; fi
  for b in clear cube vertex desktop effect2d:kernel=blur; do
    a=$(timeout 25 taskset -c 0,1 env LD_PRELOAD=/tmp/vkm/grabvk.so GRAB=0 SKIP=10 ./vkmark --winsys headless --winsys-dir . --data-dir data -s 1920x1080 -b $b:duration=2 2>&1); r=$?
    echo "VKL $m $b $(grep -oE '[0-9]+ frames, [0-9.]+ FPS' <<< "$a") RC $r"; done
  [ $m = idle ] || { touch /tmp/stop; wait; echo "WITH $(tail -1 /tmp/load.txt)"; }; done; done
dmesg | grep -iE "powervr|pvr" | grep -viE "loaded firmware|FW version|Initialized|unsupported hardware|Kernel command" | tail -3
