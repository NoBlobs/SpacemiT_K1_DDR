"""osc3.py TTY LOG: in the shell of the test SPL, repeat the DQS oscillator (port 28, bit 21) at several rates and supplies"""
import sys,time,re,serial,collections,statistics as st
s=serial.Serial(sys.argv[1],115200,timeout=0.01); f=open(sys.argv[2],"ab")
def cmd(c,t=30):
    s.write(c.encode()+b"\r"); b=b""; e=time.time()+t
    while time.time()<e:
        d=s.read(4096); b+=d; f.write(d)
        if re.search(rb"\nDDR> $",b): return b.decode("latin1").replace("\r","")
    print("STOP",c,b[-300:],flush=True); sys.exit(1)
def count(words="13200000"):
    m=dict((int(x[1]),re.findall(r"0:([0-9a-f]{8})",x[2])) for x in re.finditer(r"^mr(\d+) (.*)$",cmd("osc 28 "+words),re.M))
    return [(int(h[p:p+2],16)<<8)|int(l[p:p+2],16) for l,h in zip(m[18],m[19]) for p in (6,4)]
def show(name,n=40,words="13200000"):
    r=[count(words) for _ in range(n)]; a=[x[0] for x in r]; q=[x[1]/x[0] for x in r if x[0]>100]
    print(f"{name}: die 0 min {min(a)} median {st.median(a)} max {max(a)}; common {collections.Counter(a).most_common(4)}; die1/die0 {st.mean(q):.4f} +-{st.pstdev(q):.4f}",flush=True)
print("volt",cmd("volt").split("\n")[1]); assert "PASS" in cmd("native 2666")
show("2666",80); show("2666 start twice",40,"13200000 13200000"); show("2666 cs0 only",20,"11200000")
for v in (1060,1100,1170,1100): cmd(f"volt vdd2={v}"); show(f"2666 vdd2 {v}")
for v in (1700,1950,1800): cmd(f"volt vdd1={v}"); show(f"2666 vdd1 {v}")
for v in (1050,900): cmd(f"volt vdd={v}"); show(f"2666 vdd {v}")
for r in (2400,1333,1066): assert "PASS" in cmd(f"native {r}"); show(f"rate {r}")
print("train",("PASS" in cmd("native 2666")),cmd("volt").split("\n")[1])
