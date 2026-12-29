"""swap.py LOG...: does a wrong word of mt hold the value of a neighbour of the same cache line?"""
import re,sys,collections
def val(k,off,ref_off,want):
    d=(off-ref_off)
    if k==1: return want+d
    if k==2: return want-d&(1<<64)-1
    b=want.bit_length()-1+d//8
    return 1<<(b%64)
for f in sys.argv[1:]:
    c=collections.Counter(); rate="?"
    for l in open(f,errors="replace"):
        m=re.search(r"training at (\d+)",l) or re.search(r"rate=(\d+)",l)
        if m: rate=m[1]
        m=re.search(r"BAD pat (\d) off 0x([0-9a-f]+) got ([0-9a-f]{16}) want ([0-9a-f]{16})",l)
        if not m: continue
        k=int(m[1]); o,g,w=(int(m[i],16) for i in (2,3,4)); line=o&~63
        if k not in(1,2,5): c[rate,"pattern %d"%k]+=1; continue
        n=[(p-o) for p in range(line,line+64,8) if p!=o and val(k,p,o,w)==g]
        c[rate,"from %+d, line part %d"%(n[0],(o>>4)&3) if n else "OTHER"]+=1
    print(f); [print("  ",*k,v) for k,v in sorted(c.items())]
