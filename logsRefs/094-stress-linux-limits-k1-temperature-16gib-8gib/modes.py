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
s.write(b"\x03"); time.sleep(.3); s.write(b"sudo -n reboot\r"); shell()
def rails(vdd,vdd1,show=0):
    r=cmd("volt",show=0); m=re.search(r"vdd (\d+) mV, vdd2 (\d+) mV, vdd1 (\d+) mV",r)
    if show: print("   rails",m and m.groups(),flush=True)
    if not m or [abs(int(a)-b)>5 for a,b in zip(m.groups(),(vdd,1100,vdd1))]!=[False]*3:
        print("RAIL CHANGED, stopped:",r,flush=True); s.write(b"quit\r"); sys.exit(1)
hot=lambda: [cmd(c,show=0) for c in ("wdt 30","volt vdd=1050","cpu 1600","cci 819")]
info=lambda: print("\n".join(cmd("info",show=0).split("\n")[2:7]),flush=True)
hot(); cmd("native 2666"); cmd("stress 5 core=8")
NAMES={0:"as v20",1:"half of the cores in each rank",2:"4 KiB pages scattered",3:"1+2",8:"read what another core wrote",18:"pages scattered, ranks alternate",26:"18+8",22:"18 without sync"}
M=[0,1,2,3,8,18,26,22]
for rnd in (1,2):
    ok=False
    for m in (M if rnd==1 else M[::-1]):
        if not ok:
            hot(); r=cmd(f"train rate={sys.argv[4]} cl=32 rxodt=5 rxdrv=5 socodt=6 vdd=1160 vdd1=1950 mem=4",60,0); ok=True
            print("=== training"," ".join(x for x in r.split("\n") if re.match("PASS|FAIL|narrow",x)),flush=True)
        s.write(f"stress {m}020 core=8\r".encode()); q=wait(rb"\nDDR> $|press a key for the DDR shell",60)
        print(f"   {m:2} {NAMES[m]:34} "," ".join(re.findall(r"\d+ MB/s, \d+ wrong words|rank 0: .*|cores 0x.*",q)) or "HANG",flush=True)
        if "press a key" in q: s.write(b" "); wait(rb"DDR> $",5); ok=False
hot(); cmd("train rate=2666 mem=4 vdd=1050 vdd1=1800"); cmd("stress 5 core=8")
s.write(b"quit\r"); wait(rb"~\]\$ ",190); time.sleep(3); print("Linux, cores",re.findall(r"^\d+$",lsh.run("nproc"),re.M))
