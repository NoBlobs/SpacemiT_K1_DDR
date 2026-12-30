# table.py ddr-RATE.txt...: bandwidth of the GPU and of the loaded cores together, means of the rounds
import re,sys,collections as C
N={"00":"none","08":"1: cluster 0","80":"1: cluster 1","c0":"2: same","88":"2: 1+1","e0":"3: same","8c":"3: 2+1","f0":"4: same","cc":"4: 2+2","ff":"all 8"}
D=C.defaultdict(list); bad=0; X=r"BWC (\d) (\d+) (\d+) cores (\w\w) gpu (\w+) cpu (\w+) \| GPU ([\d.]+) GB/s busy (\d+) % \| CPU ([\d.]+) GB/s \| errors (\d+)"
for f in sys.argv[1:]:
    r=re.search(r"(2666|3200)",f)[1]
    for l in open(f,errors="replace"):
        if not l.startswith("BWC"): bad+=l.startswith("FAIL"); continue
        m=re.match(X,l); bad+=(not m or m[10]!="0")
        if m: D[r,m[2],m[3],m[5],m[6],m[4]].append((float(m[7]),float(m[9]),int(m[8])))
me=lambda k,i: sum(v[i] for v in D[k])/len(D[k])
print("phases",sum(map(len,D.values())),"bad",bad,"GPU busy min %d %%"%min(v[2] for x in D.values() for v in x),"spread max GPU %.1f %% CPU %.1f %%"%tuple(max((max(v[i] for v in x)/min(v[i] for v in x)-1)*100 for k,x in D.items() if x[0][i]>0) for i in (0,1)))
for g in ("read","write"):
    for c in ("read","write"):
        print(f"\n## GPU {g}, CPU {c}: GPU / CPU / sum, GB/s, by DDR-GPU-CPU clock"); K=[(r,a,b) for r in sorted({k[0] for k in D}) for a in ("819","1000") for b in ("1600","1800")]
        print("%-13s"%"",*("%17s"%"-".join(k) for k in K))
        for h,n in N.items():
            o=[]
            for k in K: q=(*k,g,"idle" if h=="00" else c,h); a,b=me(q,0),me(q,1); o.append("%5.2f/%5.2f/%5.2f"%(a,b,a+b))
            print("%-13s"%n,*o)
