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
hot()
for t in range(4):
    r=cmd("train rate=3600 cl=32 rxodt=5 rxdrv=5 socodt=6 vdd=1160 vdd1=1950 mem=4",60,0); q=cmd("stress 20 core=8",60,0)
    n=int(re.search(r"(\d+) wrong words",q)[1]); print("training",t+1,"wrong words",n,flush=True)
    if n: break
def ask(a):
    s.write(b"continue 60\r"); q=wait(rb"\[y/N\] $",10); print("\n".join(q.split("\n")[1:]),end=""); print(repr(a),flush=True); s.write(a.encode()+b"\r")
for a in ("","n","Yes?"): ask(a); print("  back in the shell:",bool(wait(rb"\nDDR> $",5)),flush=True)
ask("y"); b=b""; e=time.time()+50
while time.time()<e and b"stop autoboot" not in b: b+=s.read(4096)
print("  using the training:",b"using the training of the shell" in b,"U-Boot:",b"stop autoboot" in b,flush=True)
s.write(b" "); time.sleep(1); s.write(b"\x03"); time.sleep(.5); s.reset_input_buffer(); s.write(b"reset\r"); shell()
hot(); cmd("train rate=3600 cl=32 rxodt=5 rxdrv=5 socodt=6 vdd=1160 vdd1=1950 mem=4",60,0); q=cmd("stress 20 core=8",60,0); print("again, wrong words",re.search(r"(\d+) wrong words",q)[1],flush=True)
cmd("train rate=2666 mem=4 vdd=1050 vdd1=1800"); cmd("stress 5 core=8"); s.write(b"continue\r"); r=wait(rb"~\]\$ |y/N",190); print("new training, asked:","y/N" in r); time.sleep(3)
print("Linux, cores",re.findall(r"^\d+$",lsh.run("nproc"),re.M))
