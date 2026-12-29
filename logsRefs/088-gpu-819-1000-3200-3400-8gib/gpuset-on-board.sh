. /tmp/vkenv.sh; cd /tmp
/tmp/tgv -k all > /tmp/g-all 2>&1; echo "ALL-TESTS RC $? $(tail -1 /tmp/g-all)"; grep -iE "fail" /tmp/g-all | head -8
for t in xfer image-copy; do ok=0; for i in $(seq 50); do /tmp/tgv $t > /tmp/g-one 2>&1 && ok=$((ok+1)) || tail -2 /tmp/g-one; done; echo "REPEAT $t $ok of 50"; done
/tmp/mt 6000 25 8 | grep -E "RESULT|STAT|BAD"
/tmp/tgv -v -f 2 bench-shared; echo "SHARED RC $?"
dmesg -l err,crit,alert,emerg | tail -4
