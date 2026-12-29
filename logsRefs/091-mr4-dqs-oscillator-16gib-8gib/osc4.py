"""osc4.py TTY LOG MIB: baseline of the oscillator, 150 s of memory load in Linux, restart, and the oscillator while the DRAM cools"""
import sys,time,re,base64,gzip,pathlib,statistics as st
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); import lsh
s=lsh.s; f=lsh.f; s.timeout=0.01
def wait(p,t):
    b=b""; e=time.time()+t
    while time.time()<e:
        d=s.read(4096); b+=d; f.write(d)
        if re.search(p,b): return b.decode("latin1").replace("\r","")
    print("STOP no",p,b[-300:],flush=True); sys.exit(1)
def cmd(c,t=30): s.write(c.encode()+b"\r"); return wait(rb"\nDDR> $",t)
def count():
    m=dict((int(x[1]),re.findall(r"0:([0-9a-f]{8})",x[2])) for x in re.finditer(r"^mr(\d+) (.*)$",cmd("osc 28 13200000"),re.M))
    return [(int(h[p:p+2],16)<<8)|int(l[p:p+2],16) for l,h in zip(m[18],m[19]) for p in (6,4)]
def show(name,n=100):
    r=[count() for _ in range(n)]; a=sorted(x[0] for x in r); q=[x[1]/x[0] for x in r if x[0]>100]
    print(f"{name}: die 0 median {st.median(a)} top5 {a[-5:]} die1/die0 {st.mean(q):.5f} mr4 {cmd('mrr 4').split(chr(10))[1]}",flush=True)
show("idle in the shell")
s.write(b"quit\r"); wait(rb"~\]\$ ",170); time.sleep(3); s.timeout=0.05
src=base64.encodebytes(gzip.compress((pathlib.Path(__file__).resolve().parent/"mt.c").read_bytes(),9)); lsh.run("stty -echo"); s.write(b"base64 -d | gzip -d > /tmp/mt.c\n"); time.sleep(.5)
for i in range(0,len(src),770): s.write(src[i:i+770]); time.sleep(.08)
s.write(b"\n\x04"); time.sleep(1); lsh.run("stty echo"); lsh.run("gcc -O2 -w -pthread -o /tmp/mt /tmp/mt.c",60)
print(re.findall(r"RESULT.*",lsh.run(f"/tmp/mt {sys.argv[3]} 150 8 | grep RESULT",230)),flush=True)
s.write(b"sudo -n reboot\r"); t=time.time(); s.timeout=0.01
wait(rb"press a key for the DDR shell",220); s.write(b" "); wait(rb"DDR> $",5); assert "PASS" in cmd("native 2666")
while time.time()-t<330: show("%.0f s after the load"%(time.time()-t)); time.sleep(20)
