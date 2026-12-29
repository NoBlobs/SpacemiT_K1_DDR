"""diag.py TTY LOG MIB: restart from Linux into the shell of the eMMC; info and stress, cold and hot; then stress, continue to Linux and the memory test there"""
import sys,time,re,base64,gzip,pathlib
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); import lsh
s=lsh.s; f=lsh.f
def wait(p,t,die=1):
    b=b""; e=time.time()+t
    while time.time()<e:
        d=s.read(4096); b+=d; f.write(d)
        if re.search(p,b): return b.decode("latin1").replace("\r","")
    print("STOP no",p,b[-500:],flush=True)
    if die: sys.exit(1)
def cmd(c,t=40,show=1,die=1):
    t0=time.time(); s.write(c.encode()+b"\r"); r=wait(rb"\nDDR> $",t,die)
    if show: print(f"--- {c} ({time.time()-t0:.1f} s)\n"+"\n".join((r or "").split("\n")[1:-1]),flush=True)
    return r
def shell(): wait(rb"press a key for the DDR shell",220); s.write(b" "); wait(rb"DDR> $",5); cmd("wdt 30",show=0)
s.write(b"\r"); wait(rb"DDR> $",5)
def rails(vdd,vdd1,show=0):
    r=cmd("volt",show=0); m=re.search(r"vdd (\d+) mV, vdd2 (\d+) mV, vdd1 (\d+) mV",r)
    if show: print("   rails",m and m.groups(),flush=True)
    if not m or [abs(int(a)-b)>5 for a,b in zip(m.groups(),(vdd,1100,vdd1))]!=[False]*3:
        print("RAIL CHANGED, stopped:",r,flush=True); s.write(b"quit\r"); sys.exit(1)
hot=lambda: [cmd(c,show=0) for c in ("wdt 30","volt vdd=1050","cpu 1600","cci 819")]
info=lambda: print("\n".join(cmd("info",show=0).split("\n")[2:7]),flush=True)
T0=time.time()
def temp():
    r=cmd("info",show=0); return re.findall(r"[^\n]*\b\d+ C\b[^\n]*",r) or [x for x in r.split("\n") if "emp" in x or "MR4" in x]
hot(); print("cold:",temp(),flush=True)
for rate in sys.argv[4:]:
    r=cmd(f"train rate={rate} cl=32 rxodt=5 rxdrv=5 socodt=6 vdd=1160 vdd1=1950 mem=4",60,0); print("===",rate," ".join(x for x in r.split("\n") if re.match("PASS|FAIL|narrow",x)),flush=True)
    for n in range(9):
        s.write(b"stress 20 core=8\r"); q=wait(rb"\nDDR> $|press a key for the DDR shell",60); h="press a key" in q
        print(f"  {time.time()-T0:4.0f} s"," ".join(re.findall(r"\d+ MB/s, \d+ wrong words|words with .*",q)) or "HANG","" if h else temp(),flush=True)
        if h: s.write(b" "); wait(rb"DDR> $",5); hot(); break
hot(); cmd("train rate=2666 mem=4 vdd=1050 vdd1=1800"); cmd("stress 10 core=8")
s.write(b"quit\r"); wait(rb"~\]\$ ",190); time.sleep(3); print("Linux, cores",re.findall(r"^\d+$",lsh.run("nproc"),re.M))
