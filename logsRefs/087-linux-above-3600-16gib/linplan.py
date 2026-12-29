# SPDX-License-Identifier: GPL-2.0-or-later
"""linplan.py BOARD(16|8) TAG STEP...: Linux from RAM at several rates. STEP: top (every rate once at 1160/1950 mV), down (for each rate that was clean:
core down at VDD1 1950, then VDD1 up from 1800 at the lowest clean core; two clean boots confirm), or RATE:MV:VDD1[xN]. Environment: CL (32), EXTRA (more train settings), RATES, LOGF. Boots already recorded are not repeated."""
import sys, os, json, subprocess, time, pathlib, re
T = pathlib.Path(__file__).resolve().parent; B = T.parent; R = str(B / "ambiente/run.sh"); b, tag = sys.argv[1:3]
TTY, KV, ROOT, MIB = {"16": ("/dev/ttyUSB0", "7.4.0-rc4-simpledrm-00016-gb41e95f868af", "ROOT_UUID_16GIB", "13600"),
                      "8": ("/dev/ttyUSB1", "7.4.0-00022-gc83ecaf35c99", "ROOT_UUID_8GIB", "6800")}[b]
J = B / f"logs/lin2-{b}g.json"; LOG = (T / os.environ.get("LOGF", f"build/log-lin{b}")).read_text().strip(); RATES = [int(x) for x in os.environ.get("RATES", "3200 3300 3400 3500 3600").split()]
TR = f"fp=2 cl={os.environ.get('CL', '32')} rxodt=5 rxdrv=5 socodt=6 vdd2=1100 mem=4 dm=2 rxfix=4 {os.environ.get('EXTRA', '')}".strip(); seen = {}; lost = 0
rec = lambda n: [y for y in (json.loads(J.read_text()) if J.exists() else []) if y["name"] == n]
def term():
    for _ in range(3):
        o = subprocess.run([R, "timeout", "10", "python3", "ddrsh.py", "cmd", "volt", "--secs", "4", "--tty", TTY, "--log", LOG], cwd=T, capture_output=True, text=True).stdout
        if "vdd1" in o: return True
        subprocess.run([R, "timeout", "200", "python3", "regain.py", TTY, LOG, "190"], cwd=T, capture_output=True, text=True)
    return False
def boot(r, v, w):
    global lost
    k = seen.setdefault((r, v, w), []); n = f"b{b}-{r}-{v}-{w}-{tag}{len(k) + 1}"; x = rec(n); old = bool(x)
    if not x:
        if not term(): print("== the board does not answer, stopped", flush=True); sys.exit(1)
        subprocess.run([R, f"KV={KV}", f"ROOT={ROOT}", f"MIB={MIB}", f"LINJSON={J}", "timeout", "700", "python3", "lin2.py", TTY, LOG, n, str(v), str(w), "40", f"rate={r} {TR}", "2"], cwd=T, stdout=open(B / f"logs/run-lin-{n}.out", "w"), stderr=subprocess.STDOUT); x = rec(n)
    if not x:
        lost += 1; print(f"{time.strftime('%T')} {n}: no record", flush=True)
        if lost > 3: sys.exit("== too many boots without a record")
        return boot(r, v, w)
    x = x[-1]; c = x.get("cci") or [[0, 0, "stopped"]]; q = c[0][2]; ok = False; sp = ""
    m = [z[0] for z in q[3] if z[0]] if isinstance(q, list) else []
    if m: ok = " bad 0 " in m[-1]; t = " ".join(m[-1].split()[2:8]); sp = " | ".join(q[1][3:] + q[2][-1:]).replace("8 threads ", "")
    else: t = "no result: " + str(q)[:100] + " / " + x["end"][:100]
    if not x.get("volts") or x["volts"].get("buck1") != str(v * 1000): t += " (buck1 %s)" % x.get("volts", {}).get("buck1")
    k.append(ok); print(f"{time.strftime('%T')} {r} {v}/{w} {'PASS' if ok else 'FAIL'} {t}   {sp}{'   (earlier)' if old else ''}", flush=True); return ok
two = lambda *a: boot(*a) and boot(*a)
for s in sys.argv[3:]:
    if s == "top": [boot(r, 1160, 1950) for r in RATES]
    elif s == "down":
        for r in RATES:
            top = seen.get((r, 1160, 1950)) or [boot(r, 1160, 1950)]
            if not top[0] or len(top) > 1 and not all(top):
                len(top) > 1 or boot(r, 1160, 1950); print(f"== {r}: not clean at the highest voltages", flush=True); continue
            low = 1160
            for v in (1100, 1050, 1000):
                if boot(r, v, 1950): low = v; continue
                if not boot(r, v, 1950): break          # 1 of 2 clean: not stable, but look further down
            pick = next((w for w in (1800, 1850, 1900, 1950) if two(r, low, w)), None); print(f"== {r}: lowest core {low}, VDD1 {pick}", flush=True)
            if pick != 1800 and low < 1160: print(f"== {r}: 1160/1800 {'clean' if two(r, 1160, 1800) else 'not clean'}", flush=True)
    else:
        m = re.fullmatch(r"(\d+):(\d+):(\d+)(?:x(\d+))?", s); [boot(*map(int, m.groups()[:3])) for _ in range(int(m[4] or 1))]
term(); print(subprocess.run([R, "timeout", "15", "python3", "ddrsh.py", "cmd", "volt vdd=900 vdd2=1100 vdd1=1800", "--tty", TTY, "--log", LOG], cwd=T, capture_output=True, text=True).stdout[-200:]); print("plan done", flush=True)
