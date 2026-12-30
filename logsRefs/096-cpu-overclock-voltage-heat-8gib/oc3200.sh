#!/bin/sh
# oc3200.sh: CPU at 1800 MHz with the DDR at 3200, core 1.10 V, VDD1 1.90 V: stress in the shell, then Linux
Y=/dev/ttyUSB0; L=../logs/20261229-cpuoc-8gb.log; export TRAIN="rate=3200 cl=32 rxodt=5 rxdrv=5 socodt=6" VDD1=1900
../ambiente/run.sh START=shell IMG=oc4 "TRAIN=$TRAIN" VDD1=$VDD1 timeout 400 python3 cpuoc.py $Y $L 1100 40 1600 1800 1800 1800 2>&1 | tee ../logs/cpuoc-i.out
../ambiente/run.sh sh -c "stty -F $Y 115200 raw -echo; printf 'quit\r' > $Y"
../ambiente/run.sh timeout 200 python3 waitlinux.py $Y $L 190 || exit 1
rm -f build/hold8/ready; MEM=1800:4 HEAT=1800:300 sh oclin.sh 1100 oc3200 1800 2>&1 | tee ../logs/oclin-3200.out
