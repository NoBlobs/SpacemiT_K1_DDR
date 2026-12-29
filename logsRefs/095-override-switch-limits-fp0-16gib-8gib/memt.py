"""memt.py TTY LOG: 16 copies of 300 MiB of random data in the RAM of Linux, 8 at a time, each compared with the original"""
import re,base64
SH=b"""mkdir /tmp/mt && cd /tmp/mt && head -c 300M /dev/urandom > a
for p in 1 2; do
 for i in 1 2 3 4 5 6 7 8; do { cp a b$i && cmp a b$i && : > ok$p$i; } & done
 wait
done
echo "MEMT equal $(ls ok* | wc -l) of 16"; cd /; rm -r /tmp/mt
"""
def go(lsh):
    lsh.run("echo "+base64.b64encode(SH).decode()+" | base64 -d > /tmp/mt.sh"); o=lsh.run("bash /tmp/mt.sh; rm /tmp/mt.sh",100); print("Linux memory:",[l for l in o.split("\n") if "MEMT" in l or "differ" in l] or o)
if __name__=="__main__":
    import lsh; print(re.findall(r"^[0-9]+$",lsh.run("nproc"),re.M)); go(lsh)
