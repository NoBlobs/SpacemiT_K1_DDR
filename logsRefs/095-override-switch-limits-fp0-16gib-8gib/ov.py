"""ov.py TTY LOG "shell command;..." : restart from Linux, shell commands, quit, the lines of the training after it, Linux and a memory test there"""
import sys,time,re,pathlib
A=sys.argv[3]; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); import lsh
s=lsh.s; f=lsh.f
def wait(p,t):
    b=b""; e=time.time()+t
    while time.time()<e:
        d=s.read(4096); b+=d; f.write(d)
        if re.search(p,b): return b.decode("latin1").replace("\r","")
    print("STOP no",p,b[-900:].decode("latin1"),flush=True); sys.exit(1)
s.write(b"\x03"); time.sleep(.3); s.write(b"sudo -n reboot\r")
wait(rb"press a key for the DDR shell",220); s.write(b" "); wait(rb"DDR> $",5)
for c in ["wdt 30"]+[x for x in A.split(";") if x]:
    s.write(c.encode()+b"\r"); r=wait(rb"\nDDR> $",60)
    if c!="wdt 30": print("---",c,"\n"+"\n".join(r.split("\n")[1:-1]),flush=True)
s.write(b"quit\r"); r=wait(rb"~\]\$ ",190); print("--- quit\n"+"\n".join(l for l in r.split("\n") if "k1-ddr" in l or "DRAM:" in l),flush=True); time.sleep(3)
o=lsh.run("nproc; free -m | sed -n 2p; which memtester stress-ng; cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq"); print(o)
o=lsh.run("dmesg | grep -ciE 'oops|panic|segfault|unhandled'"); print("kernel errors:",o.split("\n")[1:3])
import memt; memt.go(lsh)
