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
cmd("info"); cmd("stress 5"); cmd("native 2666"); cmd("info"); cmd("stress 5"); cmd("stress 0"); cmd("stress 9999")
s.write(b"stress 60\r"); time.sleep(3); print("stopped by a key:",cmd("",10,0)[-120:].strip().split("\n")[0]); time.sleep(.3)
s.write(b"\r"); wait(rb"DDR> $",3,0)
cmd("stress 60",90); cmd("info"); cmd("stress",30)
cmd("native 2666 ceneye=0"); cmd("info"); cmd("stress 3")
cmd("train rate=3200 cl=32 rxodt=5 rxdrv=5 socodt=6 mem=2 vdd=1050 vdd1=1900"); cmd("info"); cmd("stress 20",60)
cmd("train rate=2666 mem=4 vdd=900 vdd1=1800"); cmd("stress 5")
s.write(b"continue\r"); r=wait(rb"~\]\$ ",190); print("continue:",re.findall(r"k1-ddr:.*",r)[-2:]); time.sleep(3); print("Linux",flush=True)
src=base64.encodebytes(gzip.compress((pathlib.Path(__file__).resolve().parent/"mt.c").read_bytes(),9)); lsh.run("stty -echo"); s.write(b"base64 -d | gzip -d > /tmp/mt.c\n"); time.sleep(.5)
for i in range(0,len(src),770): s.write(src[i:i+770]); time.sleep(.08)
s.write(b"\n\x04"); time.sleep(1); lsh.run("stty echo"); lsh.run("gcc -O2 -w -pthread -o /tmp/mt /tmp/mt.c",60)
print(re.findall(r"RESULT MiB.*",lsh.run(f"/tmp/mt {sys.argv[3]} 60 8 | tail -4",150)),"kernel errors:",re.findall(r"^\d+$",lsh.run("sudo -n dmesg | grep -ciE 'oops|panic|segfault|unhandled'"),re.M))
