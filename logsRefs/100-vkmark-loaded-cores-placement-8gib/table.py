# table.py ddr-RATE.txt...: vkmark with the memory loaded by different cores: means, loss against no load, gain of each clock
import re,sys,collections as C
P=["none","3","7","6,7","3,7","5,6,7","2,3,7","4,5,6,7","2,3,6,7","0,1,2,3,4,5,6,7"]; N=["no load","1: cluster 0","1: cluster 1","2: same","2: 1+1","3: same","3: 2+1","4: same","4: 2+2","all 8"]
D=C.defaultdict(list); W={}; A={}; bad=0
for f in sys.argv[1:]:
    r=re.search(r"(2666|3200)",f)[1]
    for l in open(f,errors="replace"):
        if not l.startswith("VKC"): continue
        p=l.split("|"); h=p[0].split(); v=[float(x) for x in h[6:]] if "BAD" not in h else []
        if len(v)!=5: bad+=1; continue
        k=(r,h[2],h[3],h[4],h[5]); D[k].append(v)
        if len(p)>1: W.setdefault(k,[]).append(float(re.search(r"([\d.]+) GB/s",p[1])[1])); bad+=("errors 0" not in p[1])
        if len(p)>2 and "GB" in p[2]: A[k]=float(re.search(r"([\d.]+) GB/s",p[2])[1])
def F(*k): v=D[k]; return [sum(x)/len(v) for x in zip(*v)]
def rel(a,b): return sum((x/y-1)*100 for x,y in zip(a,b))/5
R=sorted({k[0] for k in D}); G=("819","1000"); M=("1600","1800")
print("steps",sum(map(len,D.values())),"bad",bad,"spread max %.1f %%"%max((max(c)/min(c)-1)*100 for v in D.values() if len(v)>1 for c in zip(*v)))
for mo in ("read","write"):
    K=lambda r,g,m,s:(r,g,m,"idle" if s=="none" else mo,s)
    for r in R:
        for g in G:
            for m in M:
                b=F(*K(r,g,m,"none")); print(f"\n## {mo} DDR {r} GPU {g} CPU {m}: FPS clear cube vertex desktop blur | mean FPS | mean change | CPU GB/s with vkmark, alone")
                for s,n in zip(P,N):
                    v=F(*K(r,g,m,s)); w=W.get(K(r,g,m,s)); print("%-13s"%n,*("%6.1f"%x for x in v),"| %6.1f | %+6.1f %%"%(sum(v)/5,rel(v,b)),"| %5.2f %5.2f"%(sum(w)/len(w),A[K(r,g,m,s)]) if w else "")
    if len(R)<2: continue
    B=("2666","819","1600")
    print(f"\n## {mo}: mean change of FPS against GPU 819, CPU 1600, DDR 2666 with the same load: GPU | CPU | DDR | GPU+CPU | GPU+DDR | CPU+DDR | all three")
    for s,n in zip(P,N):
        b=F(*K(*B,s)); print("%-13s"%n,*("%+6.1f"%rel(F(*K(*c,s)),b) for c in (("2666","1000","1600"),("2666","819","1800"),("3200","819","1600"),("2666","1000","1800"),("3200","1000","1600"),("3200","819","1800"),("3200","1000","1800"))))
