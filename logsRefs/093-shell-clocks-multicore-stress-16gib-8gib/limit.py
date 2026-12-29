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
cmd("native 2666"); cmd("cpu 614"); cmd("stress 3 core=8")
hot=lambda: [cmd(c,show=0) for c in ("wdt 30","volt vdd=1050","cpu 1600")]
info=lambda: print("\n".join(cmd("info",show=0).split("\n")[2:7]),flush=True)
hot(); info(); cmd("stress 60 core=8",90); info(); s.write(b"stress 60 core=8\r"); time.sleep(3); cmd("",15)
for rate in sys.argv[4:]:
    for t in (1,2):
        s.write(f"train rate={rate} cl=32 rxodt=5 rxdrv=5 socodt=6 vdd=1160 vdd1=1950 mem=4\r".encode()); r=wait(rb"\nDDR> $|press a key for the DDR shell",60); hang="press a key" in r
        print(f"=== {rate} #{t}"," ".join(x for x in r.split("\n") if re.match("PASS|FAIL|narrow",x)),flush=True)
        for c in ("stress 10 core=1","stress 40 core=8"):
            if hang or "PASS" not in r: break
            s.write(c.encode()+b"\r"); q=wait(rb"\nDDR> $|press a key for the DDR shell",90); hang="press a key" in q
            if hang and "wrong words" not in q: print("  ",c,"-> HANG, watchdog",re.findall("cores 0x.*",q),flush=True); break
            print("  ",c,"->"," ".join(re.findall(r"\d+ MB/s, \d+ wrong words|rank 0: .*",q)),flush=True)
            if " 0 wrong" not in q: cmd("train rate=2666 vdd1=1800",show=0) if 0 else None
            if "no good training" in q: break
        if hang: s.write(b" "); wait(rb"DDR> $",5); hot()
cmd("train rate=2666 mem=4 vdd=1050 vdd1=1800"); cmd("stress 10 core=8")
s.write(b"quit\r"); wait(rb"~\]\$ ",190); time.sleep(3); print("Linux, cores",re.findall(r"^\d+$",lsh.run("nproc"),re.M))
