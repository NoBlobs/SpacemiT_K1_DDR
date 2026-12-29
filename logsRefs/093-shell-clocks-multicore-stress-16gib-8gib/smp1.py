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
cmd("cpu"); cmd("native 2666"); cmd("stress 3 core=9"); cmd("stress core=0")
for n in (1,2,2,4,5,8,8): 
    r=cmd(f"stress 3 core={n}",40,die=0)
    if not r or "did not stop" in r: print("STOPPED HERE"); sys.exit(1)
cmd("volt vdd=1050"); cmd("cpu 1600"); cmd("stress 5 core=4"); cmd("stress 5 core=8"); cmd("stress 5"); cmd("cpu 614"); cmd("stress 3 core=8"); cmd("cpu 1600"); cmd("native 2666"); cmd("stress 5 core=8")
s.write(b"continue\r"); r=wait(rb"~\]\$ ",190); print("continue:",re.findall(r"k1-ddr:.*",r)[-2:]); time.sleep(3); print("Linux, cores",re.findall(r"^\d+$",lsh.run("nproc"),re.M),flush=True)
src=base64.encodebytes(gzip.compress((pathlib.Path(__file__).resolve().parent/"mt.c").read_bytes(),9)); lsh.run("stty -echo"); s.write(b"base64 -d | gzip -d > /tmp/mt.c\n"); time.sleep(.5)
for i in range(0,len(src),770): s.write(src[i:i+770]); time.sleep(.08)
s.write(b"\n\x04"); time.sleep(1); lsh.run("stty echo"); lsh.run("gcc -O2 -w -pthread -o /tmp/mt /tmp/mt.c",60)
print(re.findall(r"RESULT MiB.*",lsh.run(f"/tmp/mt {sys.argv[3]} 60 8 | tail -4",150)),"kernel errors:",re.findall(r"^\d+$",lsh.run("sudo -n dmesg | grep -ciE 'oops|panic|segfault|unhandled'"),re.M))
