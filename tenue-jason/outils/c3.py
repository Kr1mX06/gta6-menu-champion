import sys;sys.path.insert(0,'/mnt/c/ps5-autoloader/krims-menu/krm-tenue/outils');from fx import *;import collections,pickle,gzip
D='/mnt/c/ps5-autoloader/krims-menu/krm-tenue/';L=lambda n:pickle.loads(gzip.open(D+n+'.pkl.gz').read());K=L('catalogue');I=L('index_images');V=L('renvois_images')
def inf(k):
    k=V.get(k,k) if k not in I else k
    if k not in I:return ('?','?',0)
    b=bytes.fromhex(I[k][0][2].replace(' ',''));a=int.from_bytes(b[:4],'little');return (I[k][0][0],int.from_bytes(b[4:8],'little')>>3&0xff,(a&0x3fff)+1)
def cat(n):
    while n in K:
        if K[n]['cat']:return K[n]['cat']
        n=K[n]['p']
M={'hash_70D4BE6A':'veste','hash_1D4C528A':'pantalon','hash_9925C067':'casquette','hash_D7C6BADD':'baskets'}
t=xm('cat.bin');c=collections.Counter();ex=collections.defaultdict(list);kn=''
for m in re.finditer(r'<KitName>(\w+)<|<Key>(\w+)</Key>\s*<Value type="(\w+)">(.*?)</Value>',t,re.S):
    if m[1]:kn=m[1];continue
    for f,v in re.findall(r'<(\w+) value="(\d+)"/>',m[4]):
        if v!='0':
            z=inf(int(v));k=(m[2],m[3],f,z[1],z[0][:5]);c[k]+=1
            if len(ex[k])<400:ex[k].append((M.get(cat(kn),''),kn,'%016x'%int(v),z[2]))
print(len(c))
for k,n in c.most_common(45):
    e=ex[k];w=collections.Counter(x[0] for x in e if x[0]);print(n,k,dict(w),([x for x in e if x[0]] or e)[0])
