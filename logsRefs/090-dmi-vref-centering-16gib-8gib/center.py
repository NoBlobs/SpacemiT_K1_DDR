"""center.py TTY LOG: restart from Linux into the DDR shell (SPL with training details) and measure the centering of DMI and Vref. Leaves the board in the shell."""
import sys,time,re,serial
s=serial.Serial(sys.argv[1],115200,timeout=0.05); f=open(sys.argv[2],"ab")
def wait(p,t):
    b=b""; e=time.time()+t
    while time.time()<e:
        d=s.read(4096); b+=d; f.write(d)
        if re.search(p,b): return b.decode("latin1").replace("\r","")
    print("STOP no",p,b[-400:],flush=True); sys.exit(1)
def show(c):
    s.write(c.encode()+b"\r"); t0=time.time(); t=wait(rb"\nDDR> $",60); dt=time.time()-t0
    print(f"## {c}: {'PASS' if 'PASS' in t else 'FAIL'} {dt:.2f} s, eye ms",[int(x)//1000 for x in re.findall(r"training done in (\d+) us",t)])
    fp=re.findall(r"indep: eye training at fp(\d)",t)[-1:] or ["2"]; k=fp[0]
    for m in re.findall(rf"fp{k} (rx vref [AB]|tx mr14) best (\d+) \(min window (\d+)\) widths ([\d ]+)",t): print("   %s best %s window %s: %s"%m)
    x=re.findall(rf"fp{k} tx mr14 (\d+) width (\d+)",t)
    if x: print("   mr14 above 36:"," ".join("%s=%s"%i for i in x))
    for w in ("rx","tx"): print("   dmi",w," ".join("%s/%s+%s"%m for m in re.findall(rf"fp{k} cs\d {w} b\d dmi was (\d+) window (-?\d+)\+(\d+)",t)))
    sys.stdout.flush()
s.write(b"\x03"); time.sleep(.3); s.write(b"sudo -n reboot\r")
wait(rb"press a key for the DDR shell",220); s.write(b" "); wait(rb"DDR> $",5); s.write(b"wdt 30\r"); wait(rb"DDR> $",5)
for i in range(8): show("native 2666")
for i in range(2): show("train rate=2666 dm=0"); show("train rate=2666 dm=1")
for i in range(5): show("train rate=3200 cl=32 rxodt=5 rxdrv=5 socodt=6"+(" vdd=1050 vdd1=1900" if not i else ""))
print("DONE")
