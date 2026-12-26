import sys;exec(open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/mod.py').read().split('# 1.')[0])
import zlib
exec("C="+open(T+'mod2.py').read().split('\nC=')[1].split('\nos.makedirs')[0])
K=pickle.loads(gzip.open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/catalogue.pkl.gz').read())
idx={}
for p in ['peds_loose']+[f'ttdb_peds_{i}_3' for i in range(4)]+[f'decorations_{i}_3' for i in range(4)]:
    P=f'data/ttdb/peds/{p}.ttpf';h=lit(P,0,16);c=struct.unpack_from('<I',h,8)[0]
    b=lit(P,16,24*c);q=struct.unpack_from(f'<{c}Q',b,16*c)
    for i,k in enumerate(q):idx.setdefault(k,[]).append((p,i,b[16*i:16*i+16].hex(' ',4)))
pickle.dump(idx,open(D+'idx.pkl','wb'));print('cles',len(idx))
v={int(h,16):n for n,h in C.items()};done=set()
for k,e in K.items():
    for s,w in e['S'].items():
        n=v.get(w[1])
        if n and n not in done:done.add(n);print(n,[(c,idx.get(w[i],['ABSENT'])[0]) for i,c in((0,'alb'),(2,'nor'),(3,'mat'))])
for h in(0x37A29ED574D17007,0xB0DD2D9F04D6A12F,0x99A3D30746654363,0x2e67967223889f9d):print(f'{h:x}',idx.get(h))
