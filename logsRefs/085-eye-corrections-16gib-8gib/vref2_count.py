"""vref2_count.py LOG: per training of the terminal v5: rate, result, false windows of the one-burst search, and whether the old search would have taken one"""
import re, sys, collections
t = open(sys.argv[1], "rb").read().decode("latin1").replace("\r", "").replace("\0", "")
fw, best, C = [], {}, collections.OrderedDict()
for l in t.split("\n"):
    if m := re.search(r"FALSE WINDOW fp\d sub (\d) step (\d+): one burst (\d+), two bursts (\d+)", l): fw.append(tuple(map(int, m.groups())))
    elif m := re.search(r"rx vref ([AB]) best (\d+) \(min window (\d+)", l): best["AB".index(m[1])] = int(m[3])
    elif m := re.search(r"(?:SWEEP|NATIVE) (\d+) (fp\d) .*? (PASS|FAIL)", l):
        k = (m[1], m[2]); c = C.setdefault(k, collections.Counter()); c["trainings"] += 1; c[m[3]] += 1
        c["with a false window"] += bool(fw); c["false 32"] += any(o == 32 for _, _, o, _ in fw)
        c["old search would take it"] += any(o > best.get(s, 99) for s, _, o, _ in fw); fw, best = [], {}
for k, c in C.items(): print(*k, dict(c))
