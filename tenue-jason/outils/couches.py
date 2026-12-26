import subprocess,json,struct,pickle,gzip,collections
R='C:/ps5-autoloader/krims-menu/krm-tenue/';B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/packs.rpf'
from concurrent.futures import ThreadPoolExecutor as T
J=sorted(json.load(open(R+'tetes/packs.json')),key=lambda x:x['start']);N=max(x['start']+x['stored'] for x in J);Q=8<<20
g=lambda a:subprocess.run(['curl.exe','-s','-m','50','-r',f'{a}-{min(a+Q,N)-1}',B],capture_output=True).stdout
b=b''.join(T(3).map(g,range(0,N,Q)));print(len(b),N);assert len(b)==N
import numpy as np
K=pickle.loads(gzip.open(R+'catalogue.pkl.gz').read());L={int(v['lay'][5:],16) for v in K.values() if v['lay'].startswith('hash_')}
W=np.array(sorted(L),'<u4');v=np.frombuffer(b[:N//4*4],'<u4');p=np.minimum(np.searchsorted(W,v),len(W)-1);h=np.nonzero(W[p]==v)[0]*4
st=np.array([x['start'] for x in J]);c=collections.defaultdict(set);n=collections.Counter()
for o in h:
    i=np.searchsorted(st,o,'right')-1;c[J[i]['hash']].add(int(v[o//4]));n[J[i]['hash']]+=1
print('couches cherchees',len(L));[print(k,len(s),n[k]) for k,s in sorted(c.items(),key=lambda x:-len(x[1]))[:12]]
mats={int(x) for x in(0x1e17f2568aa10f53,0x64be455e67ffdea4,0x38d391824a543bc6,0x2bf86c57c1279d55,0x2e67967223889f9d)}
for m in mats:
    q=struct.pack('<Q',m);o=b.find(q);z=[]
    while o>=0 and len(z)<8:
        i=np.searchsorted(st,o,'right')-1;z.append((J[i]['hash'],hex(o-J[i]['start'])));o=b.find(q,o+1)
    print('%016x'%m,z)
