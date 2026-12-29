"""osc2.py TTY LOG MIB: in the shell of the test SPL, look for the oscillator commands in the three ports with the MPC codes; then heat the DRAM in Linux and read MR4 again"""
import sys,time,re,base64,gzip,pathlib,threading
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); import lsh
s=lsh.s; f=lsh.f; s.timeout=0.01
def wait(p,t,die=1):
    b=b""; e=time.time()+t
    while time.time()<e:
        d=s.read(4096); b+=d; f.write(d)
        if re.search(p,b): return b.decode("latin1").replace("\r","")
    if die: print("STOP no",p,b[-300:],flush=True); sys.exit(1)
def cmd(c,t=30,die=1): s.write(c.encode()+b"\r"); return wait(rb"\nDDR> $",t,die)
def mr(t): return dict((int(m[1]),m[2].split()) for m in re.finditer(r"^mr(\d+) (.*)$",t,re.M))
def shell(): wait(rb"press a key for the DDR shell",220); s.write(b" "); wait(rb"DDR> $",5); cmd("wdt 10")
def train(): return "PASS" in cmd("native 2666")
def mr4(w): print("MR4",w,cmd("mrr 4").split("\n")[1],flush=True)
print("train",train()); base=mr(cmd("osc 20")); t0=time.time(); hangs=0; n=hits=lost=0
def look(port,words,name):
    global hangs,n,hits,lost
    n+=1; t=cmd("osc %x "%port+" ".join("%x"%w for w in words),4,0)
    if not t: hangs+=1; print(name,"HANG",flush=True); shell(); train(); return
    m=mr(t)
    if m.get(18)!=base[18] or m.get(19)!=base[19]: hits+=1; print("HIT",name,m,re.search(r"status (\w+)",t)[1],flush=True)
    if m.get(5)!=base[5]: lost+=1; print(name,"MR5",m.get(5),flush=True); train()
C=0x13000000
for port in (0x20,0x24,0x28):
    for b in (None,*range(8,24)):
        if port==0x24 and b in (16,17): continue   # mode register read and write
        x=0 if b is None else 1<<b
        look(port,[C|x|0x4b,C|x|0x4d],"port %x bit %s codes 4b 4d"%(port,b))
print("codes: %d tries, %d hits, %d hangs, %d lost, %.0f s"%(n,hits,hangs,lost,time.time()-t0),flush=True)
n=0; t1=time.time()
for a in range(24):
    for b in range(24):
        if a!=b and time.time()-t1<60 and hangs<8: look(0x28,[C|1<<a,C|1<<b],"port 28 bits %d %d"%(a,b))
print("port 28 pairs: %d tries, %d hits, %d hangs, %d lost"%(n,hits,hangs,lost),flush=True)
print("train",train()); mr4("before the load")
s.write(b"quit\r"); wait(rb"~\]\$ ",170); time.sleep(3); s.timeout=0.05
T="grep -H . /sys/class/thermal/thermal_zone*/temp"
print(lsh.run(T)[-300:]); src=base64.encodebytes(gzip.compress((pathlib.Path(__file__).resolve().parent/"mt.c").read_bytes(),9)); lsh.run("stty -echo"); s.write(b"base64 -d | gzip -d > /tmp/mt.c\n"); time.sleep(.5)
for i in range(0,len(src),770): s.write(src[i:i+770]); time.sleep(.08)
s.write(b"\n\x04"); time.sleep(1); lsh.run("stty echo"); lsh.run("gcc -O2 -w -pthread -o /tmp/mt /tmp/mt.c",60)
print(lsh.run(f"/tmp/mt {sys.argv[3]} 240 8 | grep RESULT; {T}",330)[-400:],flush=True)
s.write(b"sudo -n reboot\r"); t=time.time(); s.timeout=0.01; shell(); train(); print("%.0f s after the load"%(time.time()-t)); mr4("after the load")
for i in range(6): time.sleep(20); mr4("%.0f s"%(time.time()-t))
