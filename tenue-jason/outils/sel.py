import sys;sys.path.insert(0,'/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes')
src=open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/cat.py',encoding='utf8').read()
a,b=src.index('K={}\nr=E'),src.index('def chain');exec(src[:a]+"K=pickle.load(open(D+'K.pkl','rb'))\n"+src[b:].split("if __name__")[0])
import gzip,struct,glob,collections
gzip.open(M+'catalogue.pkl.gz','wb').write(pickle.dumps(K))
fam=collections.defaultdict(list)
for h,n in N.items():
    k='hash_'+h.upper()
    if k in K and 'Male' in tag(k,'pedType'):
        for f in('Sweat à capuche zippé','Veste de survêtement','Pantalon de survêtement','Casquette','Baskets'):
            if re.match(re.escape(f)+r' \d',n):fam[f].append((n,k))
al=set()
for f,v in fam.items():
    G=collections.defaultdict(list)
    for n,k in v:
        s=st(k);b=s.get('BASE') or next(iter(s.values()),[0]*4)
        G[b[1]].append((n,k,b,s))
    print('##',f,len(v),'formes',len(G))
    for d,q in sorted(G.items(),key=lambda z:-len(z[1]))[:40 if f!='Baskets' else 70]:
        if f=='Casquette' and not any('hash_1465A09B' in e[3] for e in q):continue
        n,k,b,s=q[0];print(f'{d:016x}',len(q),n,k[5:],'env' if 'hash_1465A09B' in s else '','alb',len({e[2][0] for e in q}),f'{b[0]:016x} {b[2]:016x} {b[3]:016x}',len({K[c]["lay"] for e in q for c in chain(e[1])}),len(s))
    for e in v:
        for w in st(e[1]).values():al|=set(w)
al.discard(0)
for p in('peds_loose','ttdb_peds_0_3'):
    x=open(M+f'tetes/{p}.head','rb').read();c,o=struct.unpack_from('<II',x,8);ks=struct.unpack_from(f'<{c}Q',x,o) if o+8*c<len(x) else ();print(p,c,hex(o),'cles',[f'{q:016x}' for q in ks[:3]],'communs',len(al&set(ks)),'/',len(al))
