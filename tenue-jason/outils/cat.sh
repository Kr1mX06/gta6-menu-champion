cd /dev/shm/tenue; K=/mnt/c/ps5-autoloader/krims-menu; O=$K/vimod/bin/openrage-cli; X=$K/vimod/game/eboot.self.bin
f=p/hash_f06b207fe115dd02
timeout 40 $O rpf scan-open packs.rpf --help 2>&1 | head -8 | cut -c1-300
timeout 40 $O rpf scan-open $f 0 2>&1 | head -30 | cut -c1-300
xxd -l 256 $f
python3 - <<'P'
import struct,re,collections
x=open('/dev/shm/tenue/p/hash_f06b207fe115dd02','rb').read()
i=x.find(b'\xf5\x4c\xcb\x8d')
while i>=0:print('classe',hex(i),x[i-32:i+48].hex(' ',4));i=x.find(b'\xf5\x4c\xcb\x8d',i+1)
for h,n in((0x83af5914,'veste 001 001'),(0xad617cec,'pant 002 001'),(0x555f1e19,'casq 000 001')):
    p=struct.pack('<I',h);i=x.find(p);o=[]
    while i>=0:o.append(i);i=x.find(p,i+1)
    print(n,[hex(q) for q in o])
    for q in o[:3]:print(x[q-32:q+192].hex(' ',4))
P
