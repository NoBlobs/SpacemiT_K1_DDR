#!/bin/bash
# gccloop.sh N: N full native U-Boot builds in RAM, -j8, same folder; every object is compared with the first build
export SOURCE_DATE_EPOCH=1766900000 KBUILD_BUILD_USER=t KBUILD_BUILD_HOST=t LC_ALL=C; cd /tmp/a/u-boot; make -s mrproper
for i in $(seq $1); do
  rm -rf /tmp/o; make -s O=/tmp/o spacemit_k1_defconfig > /tmp/b$i.log 2>&1; t=$(date +%s.%N)
  make -j8 O=/tmp/o CONFIG_PYLIBFDT= u-boot u-boot.bin spl/u-boot-spl.bin >> /tmp/b$i.log 2>&1; r=$?
  d=$(python3 -c "import time;print('%.1f'%(time.time()-$t))")
  (cd /tmp/o; find . -name '*.o' -o -name '*.a' -o -name u-boot -type f -o -name 'u-boot*.bin' | sort | xargs -P1 sha256sum) > /tmp/h$i
  echo "BUILD $i rc $r secs $d files $(wc -l < /tmp/h$i) differ $(diff /tmp/h1 /tmp/h$i | grep -c '^>') sum $(sha256sum < /tmp/h$i | cut -c1-16) compiler-errors $(grep -ciE 'internal compiler error|segmentation|signal' /tmp/b$i.log) kernel $(dmesg | grep -ciE 'oops|segfault|BUG:|unable to handle|unhandled signal')"
done > /tmp/builds 2>&1; echo END >> /tmp/builds
