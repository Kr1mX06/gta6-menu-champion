exec(open('outils/etude.py').read())
from collections import defaultdict
# catalogue = (image, modele, normale, mat) -> remis en (modele, image, normale, mat)
for f in K.values():f['S']={s:(v[1],v[0],v[2],v[3]) for s,v in f['S'].items()}
N={}
for l in open('outils/noms.txt',encoding='utf8',errors='replace'):
    m=re.search(r'([0-9A-Fa-f]{8})',l)
    if m:N[m[1].upper()]=l.strip()
U=defaultdict(set)
for k,f in K.items():
    for s,v in f['S'].items():
        if v[1]:U[v[1]].add(k)
fis=defaultdict(list)
for k,f in K.items():fis[f['p']].append(k)
def tag(k,t):
    for x in ch(k):
        if t in K[x]['tags']:return K[x]['tags'][t]
    return []
def etat(k,s):
    o=[0]*4
    for x in ch(k):
        v=K[x]['S'].get(s)
        if v:
            for i in range(4):o[i]=o[i] or v[i]
    return o
def cat(k):
    for x in ch(k):
        if K[x]['cat'] and K[x]['cat']!='-':return K[x]['cat']
def etats(k):
    return sorted({s for x in ch(k) for s in K[x]['S']})
def sexe(k):
    t=tag(k,'pedType');h=any(x in t for x in('Male','hash_69BF94F9','hash_EC8426CF'));f=any(x in t for x in('Female','hash_6D155A1B','hash_5C0BDD1F','hash_581034CE'));return 'H' if h and not f else 'F' if f and not h else 'HF' if h else '?'
