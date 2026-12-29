#!/bin/sh
# series16.sh PART...: the trainings of logs 060, 062, 063, 066, 067 and 070 on the 16 GiB board, same image (v3)
B=$HOME/bpi-f3-16gb-testes; cd $B/testing_driver
sc() { n=$1; shift; $B/ambiente/run.sh timeout 1500 python3 ddrsh.py scan "16g-$n" "$@" --tty /dev/ttyUSB0 --log "$(cat build/log-name-16)" --secs 60 2>&1 | tee -a $B/logs/run-16g-$n.out; echo "== $n $(date +%T)"; }
X() { a=$1; b=$2; for r in $a; do for c in $b; do echo "rate=$r $c"; done; done; }
for p in "$@"; do set --
 case $p in
 fp) while read x; do set -- "$@" "$x"; done <<Q
$(X "733 800 933 1066 1200 1333 1600" "fp=0 fp=1"; X "733 933 1066 1200 1333 1433 1600 1866 2133 2400 2666" "fp=2 fp=3")
Q
  sc fp 1 "mem=1" "$@";;
 cl2666) while read x; do set -- "$@" "$x"; done <<Q
$(X 2666 "cl=10 cl=16 cl=22 cl=26 cl=32 cl=36 cl=40"; X 2666 "fp=3")
Q
  sc cl2666 3 "mem=4" "$@";;
 clhigh) while read x; do set -- "$@" "$x"; done <<Q
$(X "2700 2800 2900 3000 3100 3200" "cl=16 cl=22 cl=26 cl=32 cl=40")
Q
  sc clhigh 3 "fp=2" "$@";;
 v4clhigh) while read x; do set -- "$@" "$x"; done <<Q
$(X "2700 2800 2900 3000 3100 3200" "cl=22 cl=26 cl=32 cl=40")
Q
  sc v4-clhigh 3 "fp=2" "$@";;
 v42800) sc v4-2800 9 "fp=2 mem=1" "rate=2800 cl=22" "rate=2800 cl=32";;
 v*) v=${p#v}; while read x; do set -- "$@" "$x"; done <<Q
$(X "3200 3300 3400 3500 3600" "cl=26 cl=32 cl=40")
Q
  sc $p 3 "fp=2 rxodt=5 rxdrv=5 socodt=6 dm=2 rxfix=4 mem=4 vdd=${v%-*} vdd1=${v#*-}" "$@";;
 top) while read x; do set -- "$@" "$x"; done <<Q
$(X "3700 3800 3866 3900 3933 3966 4000 4133 4266" "fp=2")
Q
  sc top 3 "cl=40 rxodt=5 rxdrv=5 socodt=6 mem=4 vdd=1160 vdd1=1950" "$@";;
 esac
done; echo "series done"
