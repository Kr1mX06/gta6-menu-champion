D=/dev/shm/tenue; mkdir -p $D/d $D/p; cd $D; rm -f kits.rpf
K=/mnt/c/ps5-autoloader/krims-menu; O=$K/vimod/bin/openrage-cli; X=$K/vimod/game/eboot.self.bin; T=$K/krm-tenue/tetes
B=ftp://${PS5_HOST:?adresse PS5}:${FTP_PORT:-2121}/mnt/sandbox/PPSA38500_000/app0
s=$(date +%s)
( curl -s -m 80 $B/data.rpf -o data.rpf; ls -l data.rpf; $O rpf9 extract data.rpf d --decrypt --exe $X 2>&1 | tail -1 | cut -c1-300 ) &
( cp $T/packs.rpf .; $O rpf9 extract packs.rpf p --decrypt --exe $X 2>&1 | tail -1 | cut -c1-300 ) &
wait; echo t $(( $(date +%s)-s ))
du -sm d p
python3 - <<'P'
import re,struct,os
names={}
for l in open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/candidats.md',encoding='utf8'):
    m=re.match(r'([0-9a-f]{8}) (.+)',l)
    if m:names[int(m[1],16)]=m[2]
S=set(names);import array,collections
for r in 'dp':
    for b,_,fs in os.walk(r):
        for f in fs:
            q=os.path.join(b,f);x=open(q,'rb').read();n=0
            a=array.array('I');a.frombytes(x[:len(x)//4*4]);h=S.intersection(a)
            c=x.count(b'\xf5\x4c\xcb\x8d');k=x.count(b'\x7e\xe4\xed\x1e')
            if len(h)>1 or c or k:print(q,len(x),'codes',len(h),'classe cat',c,'liste',k)
P
