# balaye archives console en memoire (rien ecrit) pour codes couches
import subprocess,json,pickle,gzip,collections,sys,numpy as np
from concurrent.futures import ThreadPoolExecutor as T
R='C:/ps5-autoloader/krims-menu/krm-tenue/'
f,js=sys.argv[1:3];noms=sys.argv[3:]
J=sorted([y for y in json.load(open(R+'tetes/'+js+'.json')) if y['stored']],key=lambda x:x['start']);J=[x for x in J if not noms or x['hash'][2:] in noms]
K=pickle.loads(gzip.open(R+'catalogue.pkl.gz').read());W=np.array(sorted({int(v['lay'][5:],16) for v in K.values() if v['lay'].startswith('hash_')}),'<u4')
B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/'+f;Q=8<<20
def un(a):
    s,n,h=a;b=subprocess.run(['curl.exe','-s','-m','50','-r',f'{s}-{s+n-1}',B],capture_output=True).stdout
    if len(b)!=n:return h,None,s
    v=np.frombuffer(b[:n//4*4],'<u4');p=np.minimum(np.searchsorted(W,v),len(W)-1);k=np.nonzero(W[p]==v)[0];return h,set(v[k].tolist()),(s+4*k[:3]).tolist()
A=[(x['start']+o,min(Q,x['stored']-o),x['hash']) for x in J for o in range(0,x['stored'],Q)];c=collections.defaultdict(set);e=0;pos={}
for h,s,o in T(4).map(un,A):
    if s is None:e+=1;continue
    if s:c[h]|=s;pos.setdefault(h,o)
print(f,'lu Mo',sum(a[1] for a in A)>>20,'echecs',e);[print(h,len(s),pos[h]) for h,s in sorted(c.items(),key=lambda z:-len(z[1]))[:8]]
