"""shtest.py TTY LOG PORT MODE: load the U-Boot driver shell into RAM through FDL and check it. MODE a: commands, limits, training, quit to U-Boot; b: watchdog, 3200, continue to U-Boot; c: SPL with overrides for 3200; d: overrides that must fail. Writes no storage."""
import sys, time, re, os, subprocess, pathlib
B = pathlib.Path(__file__).resolve().parent.parent; sys.path.insert(0, str(B / "ambiente/kitfix")); import serial, ymodem
tty, log, port, mode = sys.argv[1:5]; s = serial.Serial(tty, 115200, timeout=0.05); f = open(log, "ab"); buf = b""; bad = 0; T0 = time.time()
if port != "any": os.environ["FDLPORT"] = port
def say(*a): print(f"[{time.time() - T0:4.0f}]", *a, flush=True)
def rd():
    global buf
    d = s.read(s.in_waiting or 1); buf += d; f.write(d); f.flush()
def wait(pat, secs):
    e = time.time() + secs
    while time.time() < e:
        rd()
        if re.search(pat.encode(), buf): return True
    say("STOP: no", pat, repr(buf[-500:])); sys.exit(1)
IMG = {"a": "shell", "b": "shell", "c": "ov3200", "d": "ovfail"}[mode]
def load(prompt=True):
    global buf
    buf = b""
    for c in (["fastboot", "stage", str(B / f"build-fix/out-shell/FSBL-{IMG}.bin")], ["fastboot", "continue"]):
        r = subprocess.run(c, capture_output=True, text=True, timeout=60)
        if r.returncode: say("fastboot", r.stdout, r.stderr); sys.exit(1)
    if not prompt: return
    wait(r"press a key", 15); s.write(b" "); wait(r"DDR> $", 5); say("prompt")
def cmd(c, secs=40):
    global buf
    buf = b""
    for ch in c.encode(): s.write(bytes([ch])); time.sleep(0.002)
    s.write(b"\r"); wait(r"\nDDR> $", secs); return buf.decode("utf-8", "replace").replace("\r", "")
def want(c, *need, no=(), secs=40):
    global bad
    a = cmd(c, secs); miss = [n for n in need if not re.search(n, a)] + ["not " + n for n in no if re.search(n, a)]
    say("ok " if not miss else "BAD", c, "" if not miss else f"{miss}\n{a}"); bad += bool(miss); return a
def words(ref):
    a = {}
    for w in ref.split():
        o, v = w.split("="); got = re.search(r"\b%s=(\w{8})" % o, cmd("read " + o)); a[o] = (v, got and got[1])
    d = {k: v for k, v in a.items() if v[0] != v[1]}; global bad; bad += bool(d); say("ok  all timing words as in the test version" if not d else f"BAD words (expected, read): {d}")
def uboot():
    global buf
    wait(r"Trying to boot from UART", 20); say("sending u-boot.itb")
    def getc(t):
        s.timeout = t; d = s.read(1); s.timeout = 0.05; return d[0] if d else None
    ok = ymodem.send(B / "build-fix/v5/img/u-boot.itb", s.write, getc, None); say("itb", ok); buf = b""
    wait(r"stop autoboot", 40); s.write(b" "); wait(r"=> $", 5); say("U-Boot prompt")
    for c in ("mw.q 0x40000000 0xa5a5a5a55a5a5a5a 0x800000; crc32 0x40000000 0x4000000", "cp.q 0x40000000 0x200000000 0x800000; crc32 0x200000000 0x4000000"):
        buf = b""; s.write(c.encode() + b"\n"); wait(r"\n=> $", 60); say(re.findall(rb"==> (\w+)", buf))
if mode in "ab": load()
V0 = r"vdd 900 mV, vdd2 1100 mV, vdd1 1800 mV"
if mode == "a":
    want("help", r"rate +700\.\.3600", r"vdd +900\.\.1160", r"continue \[SECONDS\]")
    want("volt", V0); want("continue", "no good training"); want("read 300", "train rate=")
    for c in ("train rate=3700", "train rate=699", "volt vdd=1165", "volt vdd=850", "volt vdd2=1300", "volt vdd1=2500", "train rate=2666 vdd=1200", "train rate=2666 txfix=37"): want(c, "is limited to", "not accepted", no=("training at",))
    for c in ("train rate=2666 foo=1", "train rate=2666 cl=27", "train rate=2666 020=1", "train rate=2666 3a0[15:8]=256", "volt rate=2666", "train rate"): want(c, "not accepted", no=("training at",))
    want("train fp=2", "rate= is needed"); want("volt", V0)
    want("native 2400", "PASS: .* 2400 MT/s .fp2"); want("native 2133", "PASS: .* 2133 MT/s .fp3"); want("native 1200", "PASS: .* 1200 MT/s .fp0")
    want("train rate=2666", "PASS: .* 2666 MT/s .fp2", "0 wrong words"); words("300=00000c18 3b8=00000e00 38c=00430000 390=05350028 394=80a90151 398=017f017f 39c=00141414 3a0=07140a0a 3a8=00000213 3ac=36541838 3b0=1c180a18 3b4=08001000 13e4=15000802")
    want("train rate=2666 fp=3 trcd=20ns trp=26 trfc=280ns 3a0[15:8]=9 388=0c000000 rxodt=3 txfix=24", "2666 MT/s .fp3")
    for r in ("394 80bb0176", "3ac ....1b..", "3b0 ......1a", "3a0 ....09..", "388 0c000000", "30c ..18...."): o, v = r.split(); want("read " + o, f"{o}={v}")
    want("train rate=2666 fp=3", "PASS"); want("read 388", "388=0c800000"); want("train rate=1066 fp=0", "PASS: .* 1066 MT/s .fp0"); want("train rate=2000 fp=1", "at 2000 MT/s .fp1")
    want("train rate=2666 mem=64", "64 MiB in each rank, 0 wrong", "PASS", secs=120)
    want("volt vdd=1000 vdd2=1120 vdd1=1850", "vdd 1000 mV, vdd2 1120 mV, vdd1 1850 mV"); buf = b""
    s.write(b"quit\r"); wait(r"vdd 900 mV, vdd2 1100 mV, vdd1 1800 mV", 5); say("ok  quit sets the normal voltages"); wait(r"training successful! running at 2666 MT/s", 30); say("ok  the driver trains as usual"); uboot()
elif mode == "c":
    load(False)
    for p in (r"training requested at 3200 MT/s \(fp2\), with values of the configuration", r"vdd 1100 mV, vdd2 1100 mV, vdd1 1900 mV", r", 0 wrong words", r"detected LPDDR4X \d+ MB", r"training successful! running at 3200 MT/s", r"timings: CL32 WL14 .*1600 MHz"): wait(p, 20); say("ok ", p)
    uboot()
elif mode == "d":
    load(False)
    for p in (r"with values of the configuration", r"vdd 1000 mV", r"training at 3200 MT/s \(fp2\) failed!", r"vdd 900 mV, vdd2 1100 mV, vdd1 1800 mV", r"training requested at 2666", r"training successful! running at 2666 MT/s", r"timings: CL26 WL12 .*1333 MHz"): wait(p, 20); say("ok ", p)
    uboot()
else:
    want("wdt 1", "DDR> "); buf = b""; s.write(b"train rate=2666\r"); wait("usb download handler", 20); say("ok  'wdt 1' restarted the board during a training"); time.sleep(3); load()
    want("wdt 20", "DDR> ")
    for r in (2800, 3000, 3200, 3300, 3400): want(f"train rate={r} fp=2 cl=32 rxodt=5 rxdrv=5 socodt=6 rxfix=4 mem=4" + (" vdd=1100 vdd1=1900" if r == 2800 else ""), f"PASS: .* {r} MT/s")
    want("train rate=3200 fp=2 cl=32 rxodt=5 rxdrv=5 socodt=6 rxfix=4 mem=16", "PASS", secs=60); words(sys.argv[5]); buf = b""
    s.write(b"continue 200\r"); wait("using the training of the shell", 5); t = time.time(); uboot(); buf = b""
    wait("usb download handler|press a key", 220); say(f"ok  the watchdog of 'continue 200' restarted the board after {time.time() - t:.0f} s")
    if b"usb download handler" in buf: time.sleep(3); load(); want("volt", V0); want("train rate=2666", "PASS"); buf = b""; s.write(b"continue 5\r"); wait("usb download handler", 30); say("FDL again")
say("RESULT", "all as expected" if not bad else f"{bad} wrong")
