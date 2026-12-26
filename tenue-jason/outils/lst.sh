cd /dev/shm/tenue
python3 - <<'P'
import os
for r in 'dp':
    for b,_,fs in os.walk(r):
        for f in fs:
            q=os.path.join(b,f);x=open(q,'rb').read()
            for h in(0x1EDEE47E,0x4EEB5CCD,0xEBC1D7A8,0x2633887D):
                c=x.count(h.to_bytes(4,'little'))
                if c:print(q,len(x),hex(h),c,x[:4])
P
