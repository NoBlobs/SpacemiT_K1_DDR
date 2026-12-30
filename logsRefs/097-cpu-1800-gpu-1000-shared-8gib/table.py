"""table.py FILE: groups the lines of bench-shared by DDR rate and CPU clock"""
import re,collections,sys
d=collections.OrderedDict(); err=cnt=0; ddr=cpu=None
for l in open(sys.argv[1],errors='replace'):
    if m:=re.match(r"== DDR (\d+)",l): ddr=m[1]
    elif m:=re.search(r"#### CPU (\d+)",l): cpu=m[1]
    elif m:=re.match(r"SHARED gpu (\w+)\s+cpu (\w+)\s*\| GPU\s+([\d.]+).*?CPU\s+([\d.]+) (\S+) \| errors (\d+)",l):
        cnt+=1; err+=int(m[6]); d.setdefault((m[1],m[2]),{}).setdefault((ddr,cpu),[]).append((float(m[3]),float(m[4])))
print("lines",cnt,"errors",err); K=[("2666","1600"),("2666","1800"),("3200","1600"),("3200","1800")]
for k,v in d.items():
    for s,n in ((0,"GPU"),(1,"CPU")):
        r=[[x[s] for x in v.get(q,[])] for q in K]
        if any(map(any,r)): print(f"gpu {k[0]:7} cpu {k[1]:7} {n}:"," | ".join(f"{sum(x)/len(x):8.3f} ({min(x):.3f}-{max(x):.3f}, {len(x)})" if x else "-" for x in r))
