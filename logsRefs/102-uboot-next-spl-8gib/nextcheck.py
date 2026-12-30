"""nextcheck.py TTY LOG auto|shell MIB: restart from Linux. auto: no key, the default training. shell: info, 3200 and stress, then 2666 and continue. Then Linux and its memory test"""
import sys,time,re,base64,gzip,pathlib
H=pathlib.Path(__file__).resolve().parent; sys.path.insert(0,str(H)); import lsh
s=lsh.s; f=lsh.f; MODE=sys.argv[3]
def wait(p,t):
    b=b""; e=time.time()+t
    while time.time()<e:
        d=s.read(s.in_waiting or 1); b+=d; f.write(d)
        if re.search(p,b): return b.decode("latin1").replace("\r","")
    print("STOP no",p,b[-900:].decode("latin1"),flush=True); sys.exit(1)
def cmd(c,t=60):
    t0=time.time(); s.write(c.encode()+b"\r"); r=wait(rb"\nDDR> $",t); print(f"--- {c} ({time.time()-t0:.1f} s)\n"+"\n".join(r.split("\n")[1:-1]),flush=True); return r
s.write(b"\x03"); time.sleep(.3); s.write(b"sudo -n reboot\r"); a=wait(rb"press a key for the DDR shell[^\n]*\n",120); print(a[a.rfind("U-Boot SPL"):],flush=True)
if MODE=="shell":
    s.write(b" "); wait(rb"DDR> $",8); cmd("wdt 30")
    for c in ("train rate=3200 cl=32 rxodt=5 rxdrv=5 socodt=6 vdd=1050 vdd1=1900 mem=4","info","stress 10 core=8","volt vdd=900 vdd1=1800","native 2666","stress 10 core=8"): cmd(c)
    s.write(b"continue\r")
a=wait(rb"~\]\$ ",200); print(a[:a.find("Starting kernel")][:3800] if MODE=="auto" else "\n".join(re.findall(r"^(?:U-Boot|DRAM|Core).*",a,re.M)),flush=True); time.sleep(3)
print("cores",re.findall(r"^\d+$",lsh.run("nproc"),re.M),lsh.run("free -m | sed -n 2p").split("\n")[-3:-1])
src=base64.encodebytes(gzip.compress((H/"mt.c").read_bytes(),9)); lsh.run("stty -echo"); s.write(b"base64 -d | gzip -d > /tmp/mt.c\n"); time.sleep(.5)
for i in range(0,len(src),770): s.write(src[i:i+770]); time.sleep(.075)
s.write(b"\n\x04"); time.sleep(1); lsh.run("stty echo"); lsh.run("gcc -O2 -w -pthread -o /tmp/mt /tmp/mt.c",60)
print(re.findall(r"RESULT MiB.*",lsh.run(f"/tmp/mt {sys.argv[4]} 60 8 | tail -4",150)),"kernel errors:",re.findall(r"^\d+$",lsh.run("sudo -n dmesg | grep -ciE 'oops|panic|segfault|unhandled'"),re.M)); print("CHECK END",MODE)
