import sys;sys.path.insert(0,'/mnt/c/ps5-autoloader/krims-menu/krm-tenue/outils');from fx import *;import collections,pickle,gzip
D='/mnt/c/ps5-autoloader/krims-menu/krm-tenue/';L=lambda n:pickle.loads(gzip.open(D+n+'.pkl.gz').read());K=L('catalogue');I=L('index_images');V=L('renvois_images')
def inf(k):
    k=V.get(k,k) if k not in I else k
    if k not in I:return ('?','?',0)
    b=bytes.fromhex(I[k][0][2].replace(' ',''));a=int.from_bytes(b[:4],'little');return (I[k][0][0],int.from_bytes(b[4:8],'little')>>3&0xff,(a&0x3fff)+1)
t=xm('lay.bin');i=t.find('\n  <SurfacePresets>');s=t[i:]
E=re.split(r'\n    <Key>(hash_\w+|\w+)</Key>\n',s);P=dict(zip(E[1::2],E[2::2]));print('presets',len(P))
print('gabarits',collections.Counter(re.search(r'<hash_53149A19>(.*?)<',p)[1] for p in P.values()).most_common(10))
tx=[(k,re.findall(r'<Name>(\w+)</Name>\s*<hash_F4E53011 value="(\d+)"/>\s*<hash_3DBCF2F4 value="(\d+)"/>\s*<hash_AADEB53E value="(\d+)"/>',p[p.find('<hash_0F208402>'):])) for k,p in P.items() if '<hash_0F208402>' in p]
use=collections.defaultdict(list)
for k,v in K.items():use[v['lay']].append(k)
print('presets avec images propres',len(tx),'utilises par fiches vetement',sum(1 for k,_ in tx if k in use))
c=collections.Counter((n,inf(int(v))[1]) for k,x in tx for n,v,a,b in x);print(c.most_common(20))
def cat(n):
    while n in K:
        if K[n]['cat']:return K[n]['cat']
        n=K[n]['p']
M={'hash_70D4BE6A':'veste','hash_1D4C528A':'pantalon','hash_9925C067':'casquette','hash_D7C6BADD':'baskets'}
q=0
for k,x in tx:
    u=[M.get(cat(f)) for f in use.get(k,[]) if M.get(cat(f))]
    if u and q<12:q+=1;print(k,collections.Counter(u),[(n,v,inf(int(v)),a,b) for n,v,a,b in x][:5])
B={'veste':'hash_6E15D749','pantalon':'hash_46780774','casquette':'hash_269B67A5','baskets':'hash_7666C046'}
enf=collections.defaultdict(list)
for k in K:enf[K[k]['p']].append(k)
for n,b in B.items():
    d=[b];j=0
    while j<len(d):d+=enf[d[j]];j+=1
    r=[]
    for f in d:
        p=P.get(K[f]['lay'])
        if not p:continue
        col=re.findall(r'<Name>(hash_F574261B|hash_1C85BDF6|hash_587B7F6D)</Name>\s*<hash_F4E53011 value="(\d+)"/>\s*<hash_3DBCF2F4 value="(\d+)"/>\s*<hash_AADEB53E value="(\d+)"/>',p)
        cl=[(int(v)>>16&255,int(v)>>8&255,int(v)&255) for m,v,a,e in col if m=='hash_F574261B' and a in('0','2')]
        r.append((round(sum(sum(z) for z in cl)/max(3*len(cl),1)),f,K[f]['lay'],len(use[K[f]['lay']]),cl[:4]))
    print('==',n,'variantes',len(d),'avec preset',len(r));[print('  ',z) for z in sorted(r,reverse=True)[:4]]
