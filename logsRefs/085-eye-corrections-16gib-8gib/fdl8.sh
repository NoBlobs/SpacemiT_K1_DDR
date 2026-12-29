#!/bin/sh
# fdl8.sh: one FDL press of the 8 GiB board (USB 1-3.2): terminal v5, then the corrected driver and firmware up to U-Boot, then the driver with the Linux soak. RAM only.
B=$HOME/bpi-f3-tests; cd $B/testing_driver; Y=/dev/ttyUSB1; R="$B/ambiente/run.sh FDLPORT=1-3.2"; T0=$(date +%Y%m%d-%H%M%S); G=$B/logs/$T0-8gb-v7; L=$G-term.log; V=$B/build-fix
dfu() { for d in /sys/bus/usb/devices/1-3.2/idVendor; do e=$(dirname $d); [ "$(cat $d 2>/dev/null)" = 361c ] && [ "$(cat $e/manufacturer 2>/dev/null)" = DFU ] && { cat $e/devnum; return 0; }; done; return 1; }
wait_fdl() { i=0; until dfu > /dev/null; do i=$((i+1)); [ $i -gt $1 ] && { echo "NO FDL"; exit 9; }; sleep 1; done; sleep 2; echo "FDL $(date +%T) dev $(dfu)"; }
stage() { # NAME FSBL: load, itb by ymodem, U-Boot prompt
	wait_fdl 25; $R timeout 200 python3 $B/ambiente/fdl_auto.py $2 --tty $Y --done "Trying to boot from UART" --ymodem $V/v5/img/u-boot.itb --timeout 60 --fdl-wait 5 --log $G-$1.log --cmd version > $G-$1.txt 2>&1 || { echo "$1: U-BOOT STAGE FAILED"; tail -15 $G-$1.txt; exit 1; }
	echo "== $1"; tr -d '\0\r' < $G-$1.log | grep -aE "k1-ddr:|rx vref|mr14 best|rx b. |verify|DRAM:|DDR is" | cut -c1-190; }
probe() { set -- $1; n=$1; set --; while IFS= read -r x; do [ -n "$x" ] && set -- "$@" "$x"; done < $B/ambiente/probe8_v5.cmds; $R python3 $B/ambiente/ubm.py $Y $G-$n-probe.log "$@" > $G-$n-probe.txt 2>&1; echo "$n probe rc $?"; }
reset() { $R timeout 40 python3 ubreset.py $Y $G-reset.log | tail -2; }
echo "logs $G"; wait_fdl 3000
$R timeout 60 python3 ddrsh.py load $PWD/build/FSBL-v5.bin --tty $Y --log $L --secs 40 || exit 1
$R timeout 400 python3 ddrsh.py scan 8g-v5-$T0 20 "mem=1" "fp=3 rate=2833 cl=22" "fp=2 rate=2800 cl=32" --tty $Y --log $L --secs 60
$R timeout 200 python3 ddrsh.py scan 8g-v5b-$T0 3 "mem=1" "rate=2666 fp=2" "rate=2400 fp=2" "rate=3000 fp=2 cl=40" "rate=733 fp=2" --tty $Y --log $L --secs 60
tr -d '\0\r' < $L | grep -a "FALSE WINDOW" | sort | uniq -c
$R timeout 30 python3 reset_fdl.py $Y $L; [ "$1" = term ] && exit 0
stage drv $V/v7/FSBL-drv.bin; probe drv; reset
stage fw $V/v7/FSBL-fw.bin; probe fw; reset
stage drv2 $V/v7/FSBL-drv.bin; sh $B/ambiente/after_prompt.sh $Y $G-drv2 $G-drv2.log; echo "all done"
