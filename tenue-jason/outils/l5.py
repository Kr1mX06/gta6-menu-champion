exec(open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/outils/l3.py').read().split("tx=[")[0])
def ch(k):
    while k in K:
        yield k;k=K[k]['p']
def eff(k):
    for x in ch(k):
        if K[x]['lay']:return K[x]['lay']
T=collections.defaultdict(collections.Counter);F_=collections.defaultdict(collections.Counter);E={}
for k,v in K.items():
    al=[w[0] for x in ch(k) for w in K[x]['S'].values() if w[0]][:1]
    if not al:continue
    a=al[0];g='blanc' if a==0x2e67967223889f9d else {71:'masque',72:'peint',99:'peint'}.get(inf(a)[1])
    l=eff(k)
    if not g:continue
    if l not in P:T[g]['sans reglage' if not l else 'introuvable']+=1;continue
    p=P[l];T[g][re.search('<Features>(.*?)<',p)[1]]+=1;t=re.findall(r'<Item>(\w+)</Item>|<Item/>',p)[:8];F_[g].update(set(t));E.setdefault(g,[]).append((k,l))
for g in T:print(g,sum(T[g].values()),T[g].most_common(8))
for g in F_:print(g,'tuiles',F_[g].most_common(5))
print('tuiles propres au peint',[(a,n) for a,n in F_['peint'].most_common(60) if F_['masque'][a]+F_['blanc'][a]<n/10][:10])
c=lambda x:re.sub(r'<(hash_\w+|\w+) value="([^"]*)"/>',r'\1=\2',re.sub(r'\n\s*',' ',x))
for l in('hash_DDD0CD26','hash_CC09D149'):print('##',l,c(P[l])[:2600])
