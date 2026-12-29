"""mr4.py TTY LOG: restart from Linux into the shell of the test SPL, read MR4 and look for the commands of the DQS oscillator"""
import sys,time,re,serial
s=serial.Serial(sys.argv[1],115200,timeout=0.01); f=open(sys.argv[2],"ab")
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
s.write(b"\x03"); time.sleep(.3); s.write(b"sudo -n reboot\r"); shell(); print("train",train(),flush=True)
for r in (0,4,4,4,5,6,8,14,18,19): print(cmd(f"mrr {r}").split("\n")[1])
base=mr(cmd("osc 20")); print("base",base,flush=True)
def look(words):
    t=cmd("osc 20 "+" ".join("%x"%w for w in words),4,0)
    return t and (mr(t),(re.search(r"status (\w+)",t) or [0,"?"])[1])
def changed(m): return m.get(18)!=base[18] or m.get(19)!=base[19]
skip={0,2,3,4,6,7,12,13}; usable=[]; t0=time.time()
for b in range(24):
    if b in skip: continue
    r=look([0x13000000|1<<b])
    if not r: print("bit",b,"HANG"); shell(); train(); continue
    m,st=r; same=m.get(5)==base[5]
    print("USER_0 bit",b,"status",st,"mr5 ok" if same else m.get(5),"CHANGED %s %s"%(m.get(18),m.get(19)) if changed(m) else "",flush=True)
    if same: usable.append(b)
    else: print("retrain",train())
print("pairs of",usable,flush=True); hit=n=0
for a in usable:
    for b in usable:
        if a==b or time.time()-t0>90: continue
        n+=1; r=look([0x13000000|1<<a,0x13000000|1<<b])
        if not r: print("pair",a,b,"HANG"); shell(); train(); continue
        if changed(r[0]): hit+=1; print("PAIR",a,b,"status",r[1],r[0],flush=True)
        if r[0].get(5)!=base[5]: print("pair",a,b,"lost mr5"); train()
print("pairs",n,"hits",hit,"train after",train(),"secs %.0f"%(time.time()-t0)); print(cmd("mrr 4").split("\n")[1])
