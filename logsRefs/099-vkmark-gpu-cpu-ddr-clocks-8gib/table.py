# table.py RUNS...: means of vkmark per DDR rate, CPU clock, load and GPU clock, and the gains
import re,sys,collections as C
S="clear cube vertex desktop effect2d:kernel=blur".split(); D=C.defaultdict(list)
for f in sys.argv[1:]:
    r=re.search(r"(2666|3200)",f)[1]
    for m in re.finditer(r"VKL (\d+) (\d+) (\w+) (\S+) \d+ frames, ([\d.]+) FPS RC 0",open(f,errors="replace").read()): D[r,m[2],m[3],m[4],m[1]].append(float(m[5]))
me=lambda *k: sum(D[k])/len(D[k])
R=sorted({k[0] for k in D})
print("runs",sum(map(len,D.values())),"spread max %.1f %%"%max((max(v)/min(v)-1)*100 for v in D.values()))
for l in ("idle","read"):
    print("\nCPU",l,": 819 -> 1000, FPS and gain")
    for r in R:
        for c in ("1600","1800"):
            g=[(me(r,c,l,s,"819"),me(r,c,l,s,"1000")) for s in S]; p=[(b/a-1)*100 for a,b in g]
            print(r,c,*("%s %.1f>%.1f %+.1f%%"%(s[:7],a,b,q) for s,(a,b),q in zip(S,g,p)),"| mean %+.1f%% %+.1f FPS"%(sum(p)/5,sum(b-a for a,b in g)/5))
    print("CPU 1600 -> 1800")
    for r in R:
        for g in ("819","1000"):
            p=[(me(r,"1800",l,s,g)/me(r,"1600",l,s,g)-1)*100 for s in S]; print(r,g,*("%+.1f%%"%x for x in p),"| %+.1f%%"%(sum(p)/5))
    if len(R)==2:
        print("DDR 2666 -> 3200")
        for c in ("1600","1800"):
            for g in ("819","1000"):
                p=[(me("3200",c,l,s,g)/me("2666",c,l,s,g)-1)*100 for s in S]; print(c,g,*("%+.1f%%"%x for x in p),"| %+.1f%%"%(sum(p)/5))
        p=[(me("3200","1800",l,s,"1000")/me("2666","1600",l,s,"819")-1)*100 for s in S]; print("all three",*("%+.1f%%"%x for x in p),"| %+.1f%%"%(sum(p)/5))
