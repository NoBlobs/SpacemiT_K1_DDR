"""table.py FILE...: means of bench-shared and vkmark for each GPU clock"""
import re,sys,collections
for f in sys.argv[1:]:
    d=collections.OrderedDict(); g=None; G=[]; e=0
    for l in open(f,errors='replace'):
        if m:=re.search(r"#### GPU (\d+)",l): g=m[1]; G.append(g) if g not in G else 0
        elif m:=re.search(r"SHARED gpu (\w+)\s+cpu (\w+)\s*\| GPU\s+([\d.]+).*?CPU\s+([\d.]+) (\S+) \| errors (\d+)",l):
            e+=int(m[6]); 
            for n,v in (("GPU",m[3]),("CPU",m[4])):
                if float(v): d.setdefault(f"gpu {m[1]}, cpu {m[2]}: {n}",{}).setdefault(g,[]).append(float(v))
        elif m:=re.search(r"VKL (\d+) (\S+) .*?([\d.]+) FPS",l): d.setdefault("vkmark "+m[2],{}).setdefault(m[1],[]).append(float(m[3]))
    print("==",f,"errors",e)
    for k,v in d.items():
        a=[sum(v[x])/len(v[x]) if x in v else 0 for x in G]
        print(f"{k:32}"," | ".join(f"{x}: {b:.3f} {[round(y,2) for y in v.get(x,[])]}" for x,b in zip(G,a)),f"| {(a[-1]/a[0]-1)*100:+.1f} %" if a[0] else "")
