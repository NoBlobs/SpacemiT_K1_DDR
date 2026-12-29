"""lin.py TTY LOG NAME VDD VDD1 SECS "train settings": terminal -> training -> U-Boot -> Linux from RAM (eMMC only read) with a fixed core
voltage -> memory test, bandwidth, latency -> back to the terminal. A hang ends by the SoC watchdog."""
import sys, time, re, gzip, base64, json, pathlib
H = pathlib.Path(__file__).resolve().parent; sys.path.insert(0, str(H.parent / "ambiente/kitfix")); import serial, ymodem
tty, log, name, vdd, vdd1, secs, train = sys.argv[1:8]; s = serial.Serial(tty, 115200, timeout=0.05); f = open(log, "ab"); buf = b""; T0 = time.time()
CCI = sys.argv[8].split() if len(sys.argv) > 8 else []        # "mux:div mux:div ...", each measured, in this order
import os; KV = os.environ["KV"]; MIB = os.environ["MIB"]; out = {"name": name, "vdd": vdd, "vdd1": vdd1, "train": train}
def say(*a): print(f"[{time.time() - T0:5.0f}]", *a, flush=True)
def rd():
    global buf
    d = s.read(s.in_waiting or 1)
    if d: f.write(d); f.flush(); buf += d
    return d
def wait(need, secs, start=0):
    e = time.time() + secs
    while time.time() < e:
        for n in need:
            if n in buf[start:]: return n
        if b"press a key for the DDR shell" in buf[start:]: s.write(b" "); end("RESET: the board started again")
        if b"usb download handler" in buf[start:]: end("RESET: the board started again, in FDL")
        rd()
    return None
def end(m):
    out["end"] = m; say(m); txt = buf[-1500:].decode("utf-8", "replace"); 
    if not m.startswith("OK"): print(txt)
    R = pathlib.Path(os.environ["LINJSON"]); l = json.loads(R.read_text()) if R.exists() else []; l.append(out); R.write_text(json.dumps(l, indent=1)); sys.exit(0 if m.startswith("OK") else 1)
def back():
    """return to the terminal: by the watchdog when nothing else answers"""
    global buf
    buf = b""; k = 0; e = time.time() + 300
    # the SoC watchdog, 1 s: a board started by the FDL button comes back in FDL, so the image of the RAM can be loaded again
    if CCI: s.write(b"\n/tmp/cci w1\n"); time.sleep(3); rd()
    s.write(b"""\npython3 -c 'import mmap,os,ctypes as C;f=os.open("/dev/mem",os.O_RDWR|os.O_SYNC);m=mmap.mmap(f,4096,offset=0xd4080000)\nfor r,v in((0xbc,256),(0xc8,1)):\n  for a,x in((0xb0,0xbaba),(0xb4,0xeb10),(r,v)):C.c_uint32.from_buffer(m,a).value=x'\n""")
    while time.time() < e:
        rd()
        if b"press a key for the DDR shell" in buf[k:]: s.write(b" "); time.sleep(1); rd(); return say("terminal again")
        if b"usb download handler" in buf[k:]: return say("FDL again")
def term(c, secs=25):
    global buf
    buf = b""
    for ch in c.encode(): s.write(bytes([ch])); time.sleep(0.002)
    s.write(b"\r")
    if c.startswith("train"):    # the prompt may be a repeated one: wait for the result line
        e = time.time() + secs
        while time.time() < e and not re.search(rb"SWEEP \d+ fp[^\n]*(PASS|FAIL)[^\n]*\n", buf):
            rd()
            if b"press a key for the DDR shell" in buf: s.write(b" "); return None
        k = time.time() + 1.5
        while time.time() < k: rd()
        return buf.decode("utf-8", "replace") if b"SWEEP" in buf else None
    return wait([b"\nDDR> "], secs) and buf.decode("utf-8", "replace")
N = 0
def ub(c, secs=15):
    global buf, N
    N += 1
    time.sleep(0.05); rd(); buf = b""; s.write(c.encode() + b"; echo DO''NE%dz\n" % N)
    if not wait([b"\nDONE%dz" % N], secs): end("no U-Boot prompt after " + c)
    return buf.decode("utf-8", "replace")
def sh(c, secs=20, quiet=False):
    global buf, N
    N += 1
    buf = b""; z = f"{c}; echo RC''=$?={N}z\n".encode(); last = time.time()
    for i in range(0, len(z), 32): s.write(z[i:i + 32]); time.sleep(0.13 if int(vdd) <= 950 else 0.006)   # at 0.95 V Linux turns the UART interrupt off and polls it 10 times a second
    e = time.time() + secs
    while time.time() < e:
        if rd(): last = time.time()
        if re.search(rb"RC=\d+=%dz" % N, buf): return buf.decode("utf-8", "replace").replace("\r", "")
        if b"press a key" in buf or b"usb download handler" in buf: s.write(b" "); end("RESET during: " + c[:60])
    return None
def dsh(c, secs=30):
    """one command of the DDR shell; None if the board started again"""
    global buf
    buf = b""; s.write(c.encode() + b"\r"); e = time.time() + secs
    while time.time() < e:
        rd()
        if b"press a key for the DDR shell" in buf: s.write(b" "); time.sleep(1); rd(); return None
        if re.search(rb"\nDDR> $", buf): return buf.decode("latin1").replace("\r", "")
    return None
if not dsh("", 3):      # from Linux
    buf = b""; s.write(b"\x03"); time.sleep(.3); s.write(b"sudo -n reboot\r"); e = time.time() + 220
    while b"press a key for the DDR shell" not in buf and time.time() < e: rd()
    s.write(b" "); time.sleep(1); rd()
dsh("wdt 30"); a = dsh(train); r = re.search(r"\n(PASS|FAIL)[^\n]*", a or ""); out["narrow"] = re.findall(r"narrowest[^\n]*", a or ""); say(r and r[0].strip(), out["narrow"])
if not a or r[1] != "PASS": end("HANG in training" if not a else "training failed")
a = dsh("info"); out["info"] = a; say(re.findall(r"Vref[^\n]*", a or ""))
for c in ("cpu 1600", "cci 819"): dsh(c)
out["stress"] = []
for c in ("stress 10 core=1", "stress 40 core=8"):
    a = dsh(c, 90); q = " ".join(re.findall(r"\d+ MB/s, \d+ wrong words|rank 0: .*|words with .*", a)) if a else "HANG"
    out["stress"].append([c, q]); say(c, "->", q)
    if not a: end("HANG in stress")
buf = b""; s.write(b"continue 200\r")
if not wait([b"stop autoboot"], 40): say("no U-Boot"); wait([b"zzz"], 5); end("HANG between the training and U-Boot")
s.write(b" "); wait([b"=> "], 5); time.sleep(0.3); say("U-Boot"); 
ub("mmc dev 0"); buf = b""; s.write(b"loady 0x1a000000\n"); wait([b"Ready for binary"], 8)
def getc(t=1.0):
    e = time.time() + t
    while time.time() < e:
        d = s.read(1)
        if d: return d[0]
    return None
g = re.search(r"-g\d+", name); ok = ymodem.send(H / f"dtb/t{vdd}{g[0] if g else ''}.dtb", s.write, getc, None)   # name with -g819 or -g1000: the GPU clock
time.sleep(1); buf = b""; s.write(b"\n"); 
if not ok or not wait([b"=> "], 8): end("DTB not sent")
for v, p in (("0x10000000", f"vmlinuz-{KV}"), ("0x1b000000", f"initramfs-{KV}.img")):
    a = ub(f"load mmc 0:6 {v} /boot/{p}", 30); m = re.search(r"(\d+) bytes read", a)
    if not m: end(f"load {p}: {a[-200:]}")
ub("setenv rs ${filesize}"); ub("setenv a 'root=UUID=" + os.environ["ROOT"] + " rootwait rootfstype=ext4 ro rootflags=noload fsck.mode=skip fastboot clk_ignore_unused pd_ignore_unused'")
ub("setenv b 'swiotlb=65536 console=ttyS0,115200 earlycon=sbi modprobe.blacklist=powervr initcall_blacklist=pcie_portdrv_init init=/bin/bash'"); ub('setenv bootargs "${a} ${b}"')
v = int(re.search(r"d4051020: ([0-9a-f]{8})", ub("md.l 0xd4051020 1"))[1], 16); w = int(re.search(r"d4050200: ([0-9a-f]{8})", ub("md.l 0xd4050200 1"))[1], 16)
ub(f"mw.l 0xd4050200 0x{w | 3:x}; mw.l 0xd4050200 0x{(w | 3) & ~4:x}")
for r, x in (("c0", "0"), ("bc", "0xf000" if CCI else "0x9600"), ("b8", "3"), ("c8", "1")): ub(f"mw.l 0xd40800b0 0xbaba; mw.l 0xd40800b4 0xeb10; mw.l 0xd40800{r} {x}")
ub(f"mw.l 0xd4051020 0x{v | 16:x}"); say("watchdog 150 s, starting Linux")
buf = b""; s.write(b"booti 0x10000000 0x1b000000:${rs} 0x1a000000\n")
n = wait([b"bash-5", b"]# ", b"Kernel panic", b"emergency"], 70)
if n not in (b"bash-5", b"]# "): say("Linux:", n); back(); end("Linux did not come up: " + str(n))
time.sleep(1); say("Linux shell"); sh("export PATH=/usr/bin:/usr/sbin; mount -t tmpfs t /tmp; dmesg -n 1; stty -echo cols 300")
c = sh("mount -t debugfs d /sys/kernel/debug; grep -E ' (cci550_clk|pll1_d8_307p2|cpu_c._core_clk|cpu_c._ace_clk|pmua_aclk) ' /sys/kernel/debug/clk/clk_summary") or ""; out["clk"] = re.findall(r"(\w+_a?clk)\s+\d+\s+\d+\s+\d+\s+(\d+)", c); say("clocks", out["clk"])
for n in ("mt", "bw") + (("cci",) if CCI else ()):
    z = base64.encodebytes(gzip.compress((H / f"{n}.c").read_bytes(), 9)); s.write(f"base64 -d | gzip -d > /tmp/{n}.c\n".encode()); time.sleep(0.4)
    for i in range(0, len(z), 770): s.write(z[i:i + 770]); time.sleep(0.075)
    time.sleep(0.4); s.write(b"\x04"); time.sleep(0.4)
for k in range(4):
    a = sh("cd /tmp; gcc -O2 -w -o mt mt.c -lpthread && gcc -O3 -march=rv64gcv -o bw bw.c -lpthread" + (" && gcc -O2 -w -o cci cci.c" if CCI else "") + " && echo COMPILED", 40)
    if a and "\nCOMPILED" in a: break
    m = re.findall(r"[^\n]*(?:signal|error|fault)[^\n]*", a or "silence")[:2]; say("compiler failed:", m); out.setdefault("gcc", []).append(m)
else: back(); end("gcc failed 4 times in Linux")
st = "for r in /sys/class/regulator/regulator.*; do case $(cat $r/name) in buck*|aldo*|dldo*) echo V $(cat $r/name) $(cat $r/microvolts);; esac; done; echo CPU $(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq); grep ' / ' /proc/mounts"
a = sh(st); out["volts"] = dict(re.findall(r"\nV (\S+) (\d+)", a or "")); out["cpu"] = re.findall(r"\nCPU (\d+)", a or ""); say(out["volts"], "CPU", out["cpu"], re.findall(r"\n(\S+ / ext4 [^ ,]+)", a or ""))
import os
if name.startswith("reboot"):    # PMIC restart from Linux: does the board start from the eMMC again?
    buf = b""; s.write(b"sync; reboot -f\n"); k = wait([b"U-Boot SPL"], 40); wait([b"zzzz"], 1); say("after reboot:", k)
    # wait() answers "press a key" and ends the script
    wait([b"zzzz"], 20); end("OK no terminal message")
if name.startswith("pmic"):
    z = base64.encodebytes(gzip.compress((H / "pmicrd.py").read_bytes(), 9)); s.write(b"base64 -d | gzip -d > /tmp/r.py\n"); time.sleep(0.4)
    for i in range(0, len(z), 400): s.write(z[i:i + 400]); time.sleep(0.075)
    time.sleep(0.4); s.write(b"\x04"); time.sleep(0.4)
    z = (sh("ls -la /sys/kernel/debug/regmap/8-0041/; head -c 300 /sys/kernel/debug/regmap/8-0041/registers; modprobe i2c-dev; [ -e /dev/i2c-8 ] || mknod /dev/i2c-8 c 89 8; python3 /tmp/r.py", 30) or "no answer")
    out["pmic"] = z; say("PMIC", z.strip())
    back(); end("OK")
if name.startswith("hold"):   # keep Linux running and pass on the commands that hold.py leaves in build/hold; the board feeds the watchdog itself
    D = H / os.environ.get("HOLDDIR", "build/hold"); D.mkdir(exist_ok=True); [x.unlink() for x in D.iterdir()]
    say((re.findall(r"CCI [^\n]*", sh(f"./cci {CCI[0]}") or "") or ["no answer"])[0])
    sh("(while :; do /tmp/cci w60 > /dev/null; sleep 10; done) & echo $! > /tmp/feed")
    if os.environ.get("HOLDFILE"):    # one file over the serial, for a board without a network cable
        import hashlib
        d = pathlib.Path(os.environ["HOLDFILE"]).read_bytes(); z = base64.encodebytes(d); s.write(b"base64 -d > /tmp/hold.bin\n"); time.sleep(0.4)
        for i in range(0, len(z), 770): s.write(z[i:i + 770]); time.sleep(0.072)
        time.sleep(0.4); s.write(b"\x04"); time.sleep(0.4); say("file", "sent" if hashlib.sha256(d).hexdigest() in (sh("sha256sum /tmp/hold.bin", 15) or "") else "DAMAGED")
    say("ready"); (D / "ready").write_text("1")
    while not (D / "quit").exists():
        if (D / "cmd").exists():
            time.sleep(0.1); c = (D / "cmd").read_text().rstrip("\n"); (D / "cmd").unlink(); a = sh(c, 40)
            if a is None: s.write(b"\x03\n"); time.sleep(1); rd(); a = sh("echo STILL ALIVE", 15); a = "TIMEOUT 40 s, then " + ("alive" if a else "SILENCE"); say(c[:80], a)
            (D / "tmp").write_text(a); (D / "tmp").rename(D / "ans")
            if "SILENCE" in a: wait([b"press a key for the DDR shell", b"usb download handler"], 80); end("HANG while Linux was held")
        elif rd() is None or b"press a key" in buf or b"usb download handler" in buf: s.write(b" "); end("RESET while Linux was held")
    sh("kill $(cat /tmp/feed)"); back(); end("OK")
if CCI:
    out["cci"] = []; bad = 0
    say((re.findall(r"CCI [^\n]*", sh("./cci") or "") or ["no answer"])[0])
    for x in CCI:
        a = sh(f"./cci {x}", 6); r = (re.findall(r"CCI [^\n]*", a or "") or ["no answer: hang"])[0]; say(r, *re.findall(r"PLL2 before[^\n]*", a or ""))
        if "MHz" not in r: out["cci"].append([x, r]); break
        if x == "3" and "WDT 65" not in (sh("./cci w65") or ""): say("no short watchdog"); break
        a = sh(f"./bw; echo 3 > /proc/sys/vm/drop_caches; dd if=/dev/mmcblk0 of=/dev/null bs=1M count=300 iflag=direct 2>&1 | tail -1; ./mt {MIB} {secs} 8", float(secs) + 90)
        if a is None: say("silence: hang"); out["cci"].append([x, r, "hang"]); bad = 1; break
        y = [re.findall(r"copied, [^\n]*", a), re.findall(r"BW (\d threads \w+ [\d.]+)", a), re.findall(r"LATENCY (\d+ MiB [\d.]+)", a), re.findall(r"RESULT ([^\n]*)|(STAT [^\n]*)", a)]; say(*y)
        out["cci"].append([x, r, y]); bad |= " bad 0 " not in str(y)
        if x == "3":
            t = time.time(); a = sh("sleep 10; dmesg -l err,crit,alert,emerg | tail -3; date +ALIVE%s", 25); say("10 s idle at 1 GHz:", "alive" if a and "ALIVE" in a else "HANG")
            if not a: bad = 1; break
    if "3" in CCI and not bad: say(*re.findall(r"CCI [^\n]*", sh("./cci w65; ./cci 2") or ""))
    a = sh("dmesg -l err,crit,alert,emerg | tail -5; echo V alive 1")
    if not a: say("no answer, once more"); s.write(b"\x03\n"); time.sleep(1); rd(); a = sh("echo V alive 1")
    if not a: say("silence: hang"); bad = 1
    say("after:", re.findall(r"\nV (\S+) (\d+)", a or "")); back(); end("MEMORY ERRORS or hang" if bad else "OK")
a = sh("./bw", 60); out["bw"] = re.findall(r"BW (\d threads \w+ [\d.]+)", a or ""); out["lat"] = re.findall(r"LATENCY (\d+ MiB [\d.]+)", a or ""); say(out["bw"], out["lat"])
a = sh(f"./mt {MIB} {secs} 8", float(secs) + 90)
if a is None: say("silence in the memory test"); out["mt"] = "silence"; back(); end("HANG in the memory test")
out["mt"] = re.findall(r"RESULT ([^\n]*)", a); out["badlines"] = re.findall(r"BAD [^\n]*", a)[:8] + re.findall(r"BITS [^\n]*", a) + re.findall(r"STAT [^\n]*", a)[-1:] + re.findall(r"[^\n]*(?:dumped|Killed|Bus error)[^\n]*", a); say(out["mt"], *out["badlines"])
a = sh(st + "; dmesg -l err,crit,alert,emerg | tail -5; dmesg | grep -ciE 'oops|segfault|BUG:|unable to handle|I/O error'") or ""; out["volts_after"] = dict(re.findall(r"\nV (\S+) (\d+)", a)); out["dmesg"] = a[-500:]; say("after:", out["volts_after"], "kernel faults", re.findall(r"\n(\d+)\nRC", a))
back(); end("OK" if out["mt"] and " bad 0 " in out["mt"][0] else "MEMORY ERRORS")
