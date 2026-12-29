"""v6check.py TTY LOG: restart from Linux, open the DDR shell of the eMMC, check it, quit and wait for the Linux login."""
import sys,time,re,serial
s=serial.Serial(sys.argv[1],115200,timeout=0.05); f=open(sys.argv[2],"ab"); T=time.time(); bad=0
def wait(p,t):
    b=b""; e=time.time()+t
    while time.time()<e:
        d=s.read(4096); b+=d; f.write(d)
        if re.search(p,b): return b
    print("STOP no",p,b[-500:],flush=True); sys.exit(1)
def say(*a): print("[%4.0f]"%(time.time()-T),*a,flush=True)
def cmd(c,need,t=60):
    global bad
    s.write(c.encode()+b"\r"); t0=time.time(); b=wait(rb"\nDDR> $",t); ok=re.search(need,b); bad+=not ok
    say("ok " if ok else "BAD",c,"%.1f s"%(time.time()-t0),"" if ok else b)
s.write(b"\r"); wait(rb"login:|~\]\$ ",80); s.write(b"\x03"); time.sleep(.3); s.write(b"sudo -n reboot\r")
wait(rb"press a key for the DDR shell",200); s.write(b" "); wait(rb"DDR> $",5); say("shell from the eMMC")
cmd("help",rb"vdd +900\.\.1160"); cmd("wdt 20",rb"DDR")
cmd("train rate=2666",rb"0 wrong words[\s\S]*PASS")
v="fp=2 cl=32 rxodt=5 rxdrv=5 socodt=6 rxfix=4"
cmd("train rate=3200 "+v+" mem=4 vdd=1100 vdd1=1900",rb"4 MiB in each rank, 0 wrong words[\s\S]*PASS")
cmd("train rate=3200 "+v+" mem=20",rb"20 MiB in each rank, 0 wrong words[\s\S]*PASS")
s.write(b"quit\r"); wait(rb"vdd 900 mV, vdd2 1100 mV, vdd1 1800 mV",5); wait(rb"successful! running at 2666",20); say("quit: 2666, normal voltages")
wait(rb"login:|~\]\$ ",110); say("Linux"); say("RESULT",bad,"wrong")
