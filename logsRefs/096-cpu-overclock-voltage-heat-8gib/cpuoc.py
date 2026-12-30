"""cpuoc.py TTY LOG VDD SECS MHZ... : 8 GiB board, shell of the eMMC. DDR trained at 2666 with that core voltage, then stress core=8 at each CPU clock.
A hang is ended by the watchdog (30 s); a point that fails is tried once more, then the run stops. Stops above 95 C. START=linux restarts from Linux first."""
import sys,time,re,os,pathlib
VDD,SECS,PTS=sys.argv[3],int(sys.argv[4]),sys.argv[5:]
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); import lsh
s=lsh.s; f=lsh.f; K=rb"press a key for the DDR shell"
class Reset(Exception): pass
import subprocess,glob
START=os.environ.get("START"); IMG=str(pathlib.Path(__file__).resolve().parent/("build/FSBL-emmc-"+os.environ.get("IMG","oc2")+".bin"))
def dfu():
    """USB number of the board in FDL; it stays the same while the SPL that was loaded runs"""
    for p in glob.glob("/sys/bus/usb/devices/*/idVendor"):
        q=pathlib.Path(p)
        try:
            if q.read_text().strip()=="361c" and q.with_name("manufacturer").read_text().strip()=="DFU": return q.with_name("devnum").read_text().strip()
        except OSError: pass
DEV=dfu()
def load():
    global DEV
    time.sleep(2); DEV=dfu()
    for c in (["fastboot","stage",IMG],["fastboot","continue"]):
        q=subprocess.run(c,capture_output=True,text=True,timeout=60)
        if q.returncode: raise SystemExit("fastboot "+q.stdout+q.stderr)
def wait(p,t):
    b=b""; t0=t1=time.time(); e=t0+t
    while time.time()<e:
        d=s.read(4096); b+=d; f.write(d); f.flush()
        if K in b and p!=K: raise Reset
        if START in ("fdl","shell") and p!=K and not d and time.time()-t0>6 and time.time()-t1>1:
            t1=time.time()
            if dfu() not in (None,DEV): load(); wait(K,20); raise Reset
        if re.search(p,b): return b.decode("latin1").replace("\r","")
    raise SystemExit("STOP, no answer: "+b[-500:].decode("latin1"))
def cmd(c,t=45): s.write(c.encode()+b"\r"); return wait(rb"\nDDR> $",t+25)
def enter(first=0):
    if first: wait(K,220)
    s.write(b" "); wait(rb"DDR> $",8)
def setup():
    cmd("wdt 30"); r=cmd(f"train {os.environ.get('TRAIN','rate=2666')} mem=4 vdd={VDD} vdd1={os.environ.get('VDD1','1800')}"); cmd("cpu 1600"); r2=cmd("cpu 1228")+cmd("cci 819")   # 1600 opens the gate of PLL3/2, which the way down needs
    v=re.search(r"vdd (\d+) mV",cmd("volt"))
    if "PASS" not in r or "CCI at 819" not in r2 or not v or abs(int(v[1])-int(VDD))>5: raise SystemExit("STOP, setup: "+r+r2+str(v))
def temp():
    m=re.search(r"SoC temperature, C: (.*)",cmd("info")); return m[1] if m else "?"
def point(p):
    """MHZ or MHZ:DIV, DIV for the bus of the cores (image oc3)"""
    m,_,div=p.partition(":")
    try:
        r=cmd("cpu "+m+div); real=re.search(r"CPU at (\d+)",r)
        if not real or abs(int(real[1])-int(m))>5: return "CLOCK "+" ".join(r.split("\n")[1:-1]),0
        q=cmd(f"stress {SECS} core=8",SECS+60); t=temp(); cmd("cpu 1228")
        x=re.search(r"(\d+) MB/s, (\d+) wrong words",q); a=re.search(r"wrong calculations: (\d+)",q)
        if not x or not a: return "NO RESULT "+q[-300:],0
        if max(int(n) for n in re.findall(r"\b(\d\d+)\b",t) or [0])>95: print("above 95 C:",t); raise SystemExit("STOP, hot")
        return f"real {real[1]} | {x[1]} MB/s | wrong words {x[2]} | wrong calculations {a[1]} | {t}", x[2]=="0" and a[1]=="0"
    except Reset:
        enter(); setup(); return "HANG or reset",0
if os.environ.get("START")=="linux": s.write(b"\x03"); time.sleep(.3); s.write(b"sudo -n reboot\r"); enter(1)
if START=="fdl": load(); enter(1)
setup(); print(os.environ.get("TRAIN","rate=2666"),"vdd",VDD,"idle:",temp(),flush=True)
for m in PTS:
    ok=0
    for n in range(2):
        r,ok=point(m); print(time.strftime("%T"),m,r,flush=True)
        if ok: break
    if not ok: print("limit: below",m); break
print("left in the shell at 1228 MHz")
