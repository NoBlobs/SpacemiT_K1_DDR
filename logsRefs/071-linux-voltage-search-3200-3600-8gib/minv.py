"""minv.py TAG RATE...: for each rate, Linux boots from 1160 mV / 1950 mV downwards until the memory test fails, then VDD1 at 1800 mV.
A pair passes with 0 wrong words; a pair that fails is run once more, and two clean boots confirm the lowest pair."""
import sys, json, subprocess, time, pathlib
T = pathlib.Path(__file__).resolve().parent; J = T.parent / "logs/lin.json"; tag = sys.argv[1]
VS = [1160, 1100, 1050, 1000, 950]; TR = "fp=2 cl=32 rxodt=5 rxdrv=5 socodt=6 vdd2=1100 mem=4 dm=2 rxfix=4"
seen = {}
def boot(r, v, w):
    k = seen.setdefault((r, v, w), []); n = f"m{r}-{v}-{w}-{tag}{len(k) + 1}"
    x = [y for y in json.loads(J.read_text()) if y["name"] == n]; old = bool(x)   # a boot already done is not repeated
    p = None if old else subprocess.run([str(T / "lincci.sh"), n, str(v), str(w), "40", "2", f"rate={r}", *TR.split()], capture_output=True, text=True)
    x = [y for y in json.loads(J.read_text()) if y["name"] == n]; t = "" if old else "no record: " + p.stdout[-80:].strip(); ok = False; sp = ""
    if not x:                                    # no training and no Linux: nothing was measured
        k.append(False); boot.lost += 1; print(f"{time.strftime('%T')} {n}: not run, {t}", flush=True)
        if boot.lost > 14: sys.exit("== the board does not answer, search stopped")
        k.pop(); time.sleep(20); seen.setdefault("lost", []).append(n); return boot(r, v, w)
    boot.lost = 0
    if x:
        x = x[-1]; c = x.get("cci") or [[0, 0, "stopped"]]; q = c[0][2]
        if isinstance(q, list) and "MiB 6800" in str(q[3]):
            m = [z[0] for z in q[3] if z[0]][-1]; ok = " bad 0 " in m; t = " ".join(m.split()[2:8]); sp = " | ".join(q[1][3:] + q[2][-1:]).replace("8 threads ", "")
        else: t = "no result: " + str(q)[:120] + " / " + x["end"][:120]
        if not x.get("volts") or x["volts"].get("buck1") != str(v * 1000): t += " (buck1 %s)" % x.get("volts", {}).get("buck1")
    k.append(ok); print(f"{time.strftime('%T')} {r} {v}/{w} {'PASS' if ok else 'FAIL'} {t}   {sp}{'   (earlier)' if old else ''}", flush=True); return ok
boot.lost = 0
if ":" in sys.argv[2]:                           # RATE:MV:VDD1 ...: two boots of each pair, the second only if the first is clean
    for x in sys.argv[2:]: q = tuple(map(int, x.split(":"))); print(f"== {q}: {'2 clean boots' if boot(*q) and boot(*q) else 'not clean'}", flush=True)
    sys.exit()
for r in map(int, sys.argv[2:]):
    low = None
    for v in VS:
        if boot(r, v, 1950): low = v; continue
        if boot(r, v, 1950): continue            # 1 of 2: not stable, but look further down
        break
    if low is None: print(f"== {r}: no clean pair", flush=True); continue
    pick = None
    for w in (1800, 1850, 1900, 1950):                 # the lowest VDD1 at the lowest core voltage, then higher core voltages at 1800
        if boot(r, low, w) and boot(r, low, w): pick = (low, w); break
    if pick and pick[1] != 1800:
        for v in [x for x in reversed(VS) if x > low]:
            if boot(r, v, 1800) and boot(r, v, 1800): print(f"== {r}: also {v}/1800", flush=True); break
    print(f"== {r}: lowest pair {pick}", flush=True)
