import xml.etree.ElementTree as E,re,sys,pickle,collections
D='/dev/shm/tenue/';M='/mnt/c/ps5-autoloader/krims-menu/krm-tenue/'
def tx(e):
    return (e.text or '').strip() if e is not None else ''
def tags(e):
    r={}
    if e is None:return r
    k=None
    for c in e:
        if c.tag=='Key':k=tx(c)
        elif c.tag=='Value':r[k]=[tx(i) for i in c.iter('Item')]
    return r
K={}
r=E.parse(D+'cat.xml').getroot()
for it in r.iter('Item'):
    n=it.find('KitName')
    if n is None or it.find('hash_EBACF18C') is None:continue
    S={}
    for s in it.find('hash_EBACF18C'):
        a=s.find('Asset');g=lambda t:int(a.find(t).get('value')) if a is not None and a.find(t) is not None else 0
        S[tx(s.find('StateName'))]=(g('hash_EAD733FC'),g('hash_41ACF8EB'),g('Normal'),g('hash_9D1000D8'))
    K[tx(n)]=dict(p=tx(it.find('hash_080EEC39')),S=S,cat=tx(it.find('hash_B53667BE')),pal=tx(it.find('Palette')),t=[it.find(f'Tint{i}').get('value') for i in range(3)],lay=tx(it.find('hash_E13EBAF8')),tags=tags(it.find('PropertyTags')))
pickle.dump(K,open(D+'K.pkl','wb'));print(len(K))
def chain(n):
    o=[];
    while n in K and len(o)<12:o.append(n);n=K[n]['p']
    return o
def tag(n,k):
    for c in chain(n):
        if K[c]['tags'].get(k):return K[c]['tags'][k]
    return []
def st(n):
    R={}
    for c in chain(n):
        for s,v in K[c]['S'].items():
            w=R.setdefault(s,[0]*4)
            for i in range(4):w[i]=w[i] or v[i]
    return R
N={l[:8]:l[9:].strip() for l in open(M+'tetes/noms.txt',encoding='utf8') if re.match(r'[0-9a-f]{8} ',l)}
if __name__=='__main__':
    print('etats',collections.Counter(s for k in K.values() for s in k['S']).most_common(45))
    print('colonnes non nulles',[sum(1 for k in K.values() for v in k['S'].values() if v[i]) for i in range(4)])
    fam=collections.defaultdict(list)
    for h,n in N.items():
        k='hash_'+h.upper()
        if k not in K:continue
        g=tag(k,'pedType')
        fam[re.sub(r'[ 0-9]+$','',n),tuple(sorted(set(g)))].append(k)
    for (n,g),v in sorted(fam.items(),key=lambda z:-len(z[1])):
        if re.search('urv|capuche|asquette|asket|haussur|neaker|zipp|sport',n):print(n,g,len(v),v[0])
