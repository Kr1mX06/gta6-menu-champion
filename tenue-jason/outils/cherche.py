import re,struct,json,subprocess,time,collections
T='../krm-tenue/tetes/';B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/packs_concat.rpf'
S,N=718363216,185378656;t=time.time();b=bytearray()
while len(b)<N:
    k=min(16<<20,N-len(b));a=S+len(b)
    for e in range(3):
        d=subprocess.run(['curl.exe','-s','-m','25','-r',f'{a}-{a+k-1}',B],capture_output=True).stdout
        if len(d)==k:break
    else:raise SystemExit(f'arret {a}')
    b+=d
b=bytes(b);print('lu',len(b),round(time.time()-t),'s',flush=True)
names={}
for l in open('../krm-tenue/candidats.md',encoding='utf8'):
    m=re.match(r'([0-9a-f]{8}) (.+)',l)
    if m:names[int(m[1],16)]=m[2]
L=sorted(json.load(open(T+'n_323df7ea46ec4c21.json')),key=lambda x:x['start']);st=[x['start'] for x in L]
import bisect
import numpy as np
W=np.array(sorted(names),dtype='<u4');H=collections.defaultdict(set)
for o in range(4):
    v=np.frombuffer(b,'<u4',(len(b)-o)//4,o);p=np.minimum(np.searchsorted(W,v),len(W)-1)
    for j in np.nonzero(W[p]==v)[0]:
        i=bisect.bisect(st,int(j)*4+o)-1
        if i>=0:H[i].add(int(v[j]))
found=set().union(*H.values()) if H else set();print('fiches',len(H),'codes',len(found),'/',len(names))
out=[]
for i,s in H.items():
    e=st[i+1] if i+1<len(st) else N;out.append((L[i]['hash'],st[i],e-st[i],sorted(s)))
json.dump(out,open(T+'hits.json','w'))
for h,s,n,c in sorted(out,key=lambda x:-len(x[3]))[:25]:print(h,s,n,len(c),[names[x] for x in c[:3]])
