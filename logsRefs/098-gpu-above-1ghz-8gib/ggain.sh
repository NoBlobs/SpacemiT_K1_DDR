# on the board: ggain.sh "" MHZ...: bench-shared and five scenes of vkmark at each GPU clock, then all tests five times at the last one
. /tmp/vkenv.sh; cd /tmp; (./ocl mon 3000 > mon 2>&1 &); shift
for g in "$@"; do echo "#### GPU $g MHz"; PLL2=$((g*3)) bash gpuload.sh 1000000000 > gl 2>&1; grep -E "CLOCK NOT" gl; ./ocl stat
 [ $g -ge 1060 ] && ./tgv -v -f 1 bench-shared 2>&1 | grep -aE "^SHARED|^FAIL"
 [ -d vkm ] && for r in 1 2; do for b in clear cube vertex desktop effect2d:kernel=blur; do a=$(cd vkm; timeout 25 taskset -c 0,1 env LD_PRELOAD=/tmp/vkm/grabvk.so GRAB=0 SKIP=10 ./vkmark --winsys headless --winsys-dir . --data-dir data -s 1920x1080 -b $b:duration=2 2>&1); echo "VKL $g $b $(grep -oE '[0-9]+ frames, [0-9.]+ FPS' <<< "$a")"; done; done; tail -1 mon; done
for i in 1 2 3; do timeout 200 ./tgv -k all > g-all 2>&1; echo "ALL-TESTS $i at $g RC $? $(tail -1 g-all)"; grep -aE "^FAIL" g-all | head -4; ok=0; for k in $(seq 20); do for t in xfer image-copy; do timeout 20 ./tgv $t > g-one 2>&1 && ok=$((ok+1)); done; done; echo "REPEAT $ok of 40"; done; tail -1 mon
for r in /sys/class/regulator/regulator.*; do [ $(cat $r/name) = buck1 ] && echo buck1 $(cat $r/microvolts); done; dmesg | grep -iE "powervr.*(reset|lost|timeout|fault)" | tail -2
