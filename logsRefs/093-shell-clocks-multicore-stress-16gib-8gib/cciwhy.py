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

def seq(*c):
    print("===",", ".join(c),flush=True); cmd("native 2666",show=0)
    for x in c:
        s.write(x.encode()+b"\r"); r=wait(rb"\nDDR> $|press a key for the DDR shell",60)
        if "press a key" in r: print("   HANG at:",x,flush=True); s.write(b" "); wait(rb"DDR> $",5); cmd("wdt 8",show=0); return
        if "stress" in x or "cci" in x: print("  ",x,"->"," ".join(re.findall(r"CCI at.*|needs.*|clock not set|\d+ MB/s, \d+ wrong words",r)),flush=True)
    print("   ok",flush=True); cmd("cci 491",show=0); cmd("cpu 614",show=0); cmd("volt vdd=900",show=0)
cmd("wdt 8",show=0); S="stress 3 core=8"
seq("volt vdd=950","cci 819",S); seq("volt vdd=950","cci 614",S,"cci 491",S); seq("volt vdd=1050","cci 819",S); seq("volt vdd=950","cpu 614","cci 819",S)
seq("volt vdd=950","cpu 1228","cci 819",S); seq("volt vdd=1050","cpu 1228","cci 819",S); seq("volt vdd=1050","cpu 1600","cci 819",S); seq("volt vdd=1050","cpu 1600","cci 614","cci 819",S)
seq("volt vdd=1050","cpu 1600","cci 1000",S)
s.write(b"quit\r"); wait(rb"~\]\$ ",190); print("Linux")
