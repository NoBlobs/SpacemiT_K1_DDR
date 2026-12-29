"""cen.py TTY LOG: restart from Linux into the DDR shell (SPL with training details) and check the cen...= switches. Leaves the board in the shell."""
import sys,time,re,serial
s=serial.Serial(sys.argv[1],115200,timeout=0.05); f=open(sys.argv[2],"ab"); nbad=0
def wait(p,t):
    b=b""; e=time.time()+t
    while time.time()<e:
        d=s.read(4096); b+=d; f.write(d)
        if re.search(p,b): return b.decode("latin1").replace("\r","")
    print("STOP no",p,b[-400:],flush=True); sys.exit(1)
def cmd(c): s.write(c.encode()+b"\r"); return wait(rb"\nDDR> $",60)
def rule(w,mid):
    k=max(w); i=[n for n,x in enumerate(w) if x==k]; return sum(i)//len(i) if mid else i[0]
def go(c,eye=1,dmi=1,rxv=1,txv=1):
    global nbad
    t0=time.time(); t=cmd(c); dt=time.time()-t0; e=[]
    if "PASS" not in t: e.append("no PASS")
    has="eye training done" in t
    if has!=bool(eye): e.append("eye %d"%has)
    if ("narrowest" in t)!=bool(eye and c.startswith("train")): e.append("narrowest line")
    n=len(re.findall(r"dmi was",t))
    if n!=(16 if eye and dmi else 0): e.append("dmi lines %d"%n)
    if eye:
        for m in re.finditer(r"rx vref ([AB]) best (\d+) \(min window \d+\) widths ([\d ]+)",t):
            w=[int(x) for x in m[3].split()]
            if int(m[2])!=rule(w,rxv): e.append("rx vref %s %s of %s"%(m[1],m[2],w))
        m=re.search(r"tx mr14 best (\d+) \(min window \d+\) widths ([\d ]+)",t); x=[int(i) for i in re.findall(r"tx mr14 \d+ width (\d+)",t)]
        w=[int(i) for i in m[2].split()]+x
        if int(m[1])-21!=rule(w,txv): e.append("mr14 %s of %s"%(m[1],w))
        if bool(x)!=bool(txv): e.append("search above 36: %d"%len(x))
        v="mr14 %s, rx vref %s"%(m[1],"/".join(re.findall(r"rx vref [AB] best (\d+)",t)))
    else: v="no eye"
    nbad+=bool(e); print(f"{'ok ' if not e else 'BAD'} {c}: {dt:.2f} s, {v} {e or ''}",flush=True)
def no(c,w):
    global nbad
    t=cmd(c); ok=w in t and "training at" not in t; nbad+=not ok; print("ok " if ok else "BAD","refused:",c,"->",repr(t[len(c)+1:-6][-70:]),flush=True)
s.write(b"\x03"); time.sleep(.3); s.write(b"sudo -n reboot\r")
wait(rb"press a key for the DDR shell",220); s.write(b" "); wait(rb"DDR> $",5); cmd("wdt 30")
h=cmd("help"); print("help:",re.findall(r"  cen\w+.*",h))
for b in ("native 2666","train rate=2666"):
    go(b); go(b+" ceneye=0",eye=0); go(b+" cendmi=0",dmi=0); go(b+" cenrxv=0",rxv=0); go(b+" centxv=0",txv=0)
    go(b+" cendmi=0 cenrxv=0 centxv=0",dmi=0,rxv=0,txv=0); go(b+" ceneye=0 cendmi=1",eye=0); go(b)
no("native 2666 cl=26","cl: not accepted"); no("native 2666 3a0[15:8]=9","not accepted"); no("native 2666 mem=2","mem: not accepted"); no("volt cendmi=0","not accepted")
no("train rate=2666 cendmi=2","limited to 0..1"); no("train rate=2666 dm=0","not accepted"); no("train rate=2666 ceneye=0 rxfix=5","need ceneye=1")
O="rxodt=5 rxdrv=5 socodt=6"
go(f"train rate=3200 cl=32 {O} vdd=1050 vdd1=1900"); go(f"train rate=3200 cl=32 {O} cendmi=0 cenrxv=0 centxv=0",dmi=0,rxv=0,txv=0); go(f"train rate=2666 {O} vdd=900 vdd1=1800")
print("BAD total",nbad)
