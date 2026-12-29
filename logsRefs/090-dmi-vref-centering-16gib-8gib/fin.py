"""fin.py TTY LOG MIB: restart from Linux into the shell of the eMMC, read the MR14 chosen in 8 trainings, quit, and test the memory in Linux with 8 threads for 60 s."""
import sys,time,re,base64,gzip,pathlib
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); import lsh
s=lsh.s; f=lsh.f
def wait(p,t):
    b=b""; e=time.time()+t
    while time.time()<e:
        d=s.read(4096); b+=d; f.write(d)
        if re.search(p,b): return b.decode("latin1").replace("\r","")
    print("STOP no",p,b[-400:],flush=True); sys.exit(1)
def cmd(c): s.write(c.encode()+b"\r"); return wait(rb"\nDDR> $",60)
s.write(b"\x03"); time.sleep(.3); s.write(b"sudo -n reboot\r")
wait(rb"press a key for the DDR shell",220); s.write(b" "); wait(rb"DDR> $",5); cmd("wdt 30"); r=[]
for i in range(8):
    t=cmd("native 2666"); v=re.search(r"30c=(\w+)",cmd("read 30c")); r.append(("PASS" if "PASS" in t else "FAIL",int(v[1],16)>>16&63 if v else None))
print("native 2666, MR14:",r,flush=True)
t=cmd("train rate=3200 cl=32 rxodt=5 rxdrv=5 socodt=6 mem=8 vdd=1050 vdd1=1900"); print(re.findall(r"memory:.*|narrow.*|PASS.*|FAIL.*",t),flush=True)
s.write(b"quit\r"); t=wait(rb"successful! running at 2666",20); wait(rb"~\]\$ ",150); time.sleep(3); print("Linux",flush=True)
src=base64.encodebytes(gzip.compress((pathlib.Path(__file__).resolve().parent/"mt.c").read_bytes(),9)); lsh.run("stty -echo"); s.write(b"base64 -d | gzip -d > /tmp/mt.c\n"); time.sleep(.5)
for i in range(0,len(src),770): s.write(src[i:i+770]); time.sleep(.08)
s.write(b"\n\x04"); time.sleep(1); lsh.run("stty echo")
print(lsh.run("gcc -O2 -w -pthread -o /tmp/mt /tmp/mt.c && free -m | sed -n 2p",60)[-200:],flush=True)
print(lsh.run(f"/tmp/mt {sys.argv[3]} 60 8 | tail -4",150)[-500:]); print(lsh.run("sudo -n dmesg | grep -ciE 'oops|panic|segfault|unhandled'")[-60:])
