"""both.py ROUNDS RATE...: 16 GiB board; train, stress and Linux with the same training, one restart for each point"""
import subprocess,sys,json,pathlib,re,time
T=pathlib.Path(__file__).resolve().parent; B=T.parent; J=B/"logs/both-16g.json"; R=str(B/"ambiente/run.sh")
for n in range(int(sys.argv[1])):
    for r in sys.argv[2:]:
        for t in range(3):
            name=f"b16-{r}-n{n+1}-{int(time.time())}"
            subprocess.run([R,"KV=7.4.0-rc4-simpledrm-00016-gb41e95f868af","ROOT=5b7dac9d-e8ec-406c-9684-0a0eb3320ffa","MIB=13600",f"LINJSON={J}","timeout","700","python3","lin5.py","/dev/ttyUSB0",str(B/"logs/20261229-both-16gb.log"),name,"1160","1950","40",f"train rate={r} cl=32 rxodt=5 rxdrv=5 socodt=6 vdd=1160 vdd1=1950 mem=4","2"],cwd=T,stdout=open(B/f"logs/run-{name}.out","w"),stderr=subprocess.STDOUT)
            x=[y for y in (json.loads(J.read_text()) if J.exists() else []) if y["name"]==name]
            if x: break
            print(r,"no record",flush=True)
        else: sys.exit("stopped")
        x=x[0]; q=str(x.get("cci","")); print(time.strftime("%T"),r,x.get("narrow"),"| stress",[z[1] for z in x.get("stress",[])],"| Linux",x["end"][:70],re.findall(r"RESULT.*?bad \d+|passes \d+ secs \d+ bad \d+",q)[:2],"buck1",x.get("volts",{}).get("buck1"),flush=True)
