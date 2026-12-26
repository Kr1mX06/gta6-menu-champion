import sys;exec(open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/mod.py').read().split('# 1.')[0])
b=open(D+'textures.rpf','rb').read()[524288:];idx=pickle.load(open(D+'idx.pkl','rb'))
print(b[:64].hex(' ',4))
q=struct.unpack(f'<{len(b)//8}Q',b[:len(b)//8*8])
R={}
for off in(0,1):
    r={q[i]:q[i+1] for i in range(off,len(q)-1,2)}
    print(off,len(r),sum(v in idx for v in r.values()),sum(k in idx for k in r))
    for k,v in r.items():
        if v in idx:R.setdefault(k,v)
pickle.dump(R,open(D+'renvoi.pkl','wb'))
for n,k in(('bask062_n',0x52fd0016f3298ab7),('bask062_m',0x2bf86c57c1279d55),('casq008_m',0x440011ebeb3b8cb5),('sweat_c3',0x54a7dd72e9a5ee3b),('vide',0x5d7a3a87cc19967d)):
    v=R.get(k);print(n,v and f'{v:016x}',idx.get(v))
