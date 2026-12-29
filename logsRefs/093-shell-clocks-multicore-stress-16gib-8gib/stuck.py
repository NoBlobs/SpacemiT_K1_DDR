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
cmd("native 2666"); cmd("stress 2 core=3"); s.write(b"stress 2 core=5\r"); r=wait(rb"press a key for the DDR shell",60); print(r[:200])
s.write(b" "); wait(rb"DDR> $",5); cmd("cpu"); cmd("native 2666"); cmd("stress 2 core=2"); s.write(b"quit\r"); wait(rb"~\]\$ ",190); print("Linux, cores",re.findall(r"^\d+$",lsh.run("nproc"),re.M))
