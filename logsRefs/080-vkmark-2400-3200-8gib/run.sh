# on the board: run.sh SIZE...: the default benchmarks of vkmark, 3 s each, once for each SIZE; frames per second between frame 10 and the last one
. /tmp/vkenv.sh; cd /tmp/vkm
for s in "$@"; do for b in vertex:device-local=true vertex:device-local=false texture:anisotropy=0 texture:anisotropy=16 shading:shading=gouraud shading:shading=blinn-phong-inf shading:shading=phong shading:shading=cel effect2d:kernel=edge effect2d:kernel=blur desktop cube clear; do
  a=$(timeout 25 env LD_PRELOAD=/tmp/vkm/grabvk.so GRAB=0 SKIP=10 ./vkmark --winsys headless --winsys-dir . --data-dir data -s $s -b $b:duration=3 2>&1); r=$?
  echo "VKM $s $b $(grep -oE '[0-9]+ frames, [0-9.]+ FPS' <<< "$a") vkmark $(grep -oE 'FPS: [0-9]+' <<< "$a" | head -1) RC $r"; done; done
dmesg | grep -iE "powervr|pvr" | grep -viE "loaded firmware|FW version|Initialized|unsupported hardware|Kernel command" | tail -3
