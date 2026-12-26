exec(open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/outils/l3.py').read().split("tx=[")[0])
use=collections.defaultdict(list)
for k,v in K.items():use[v['lay']].append(k)
M={'hash_70D4BE6A':'veste','hash_1D4C528A':'pantalon','hash_9925C067':'casquette','hash_D7C6BADD':'baskets'}
def cat(n):
    while n in K:
        if K[n]['cat']:return K[n]['cat']
        n=K[n]['p']
def par(p):
    return {b:re.findall(r'<Name>(\w+)</Name>\s*<hash_F4E53011 value="([^"]*)"/>\s*<hash_3DBCF2F4 value="(\d+)"/>\s*<hash_AADEB53E value="(\d+)"/>',(re.search(f'<{b}>(.*?)</{b}>',p,re.S) or [0,''])[1]) for b in('FloatParameters','ColorParameters','hash_9F6B5B03','hash_0F208402')}
Q={k:par(p) for k,p in P.items()}
img=collections.defaultdict(set);lc=collections.Counter()
for k,q in Q.items():
    for n,v,a,b in q['hash_0F208402']:
        if n=='hash_F4F6BFCC' and v!='0':img[int(v)].add(k);lc[a,b]+=1
print('images couleur distinctes',len(img),'emplacements',lc.most_common(10))
print('partage',collections.Counter(min(len(s),10) for s in img.values()))
B={'veste':'hash_6E15D749','pantalon':'hash_46780774','casquette':'hash_269B67A5','baskets':'hash_7666C046'}
enf=collections.defaultdict(list)
for k in K:enf[K[k]['p']].append(k)
al={x:n for n,b in B.items() for x in [b]}
bycat=collections.defaultdict(list)
for i,s in img.items():
    for k in s:
        for f in use.get(k,[]):
            if M.get(cat(f)):bycat[M[cat(f)]].append((i,k,f,K[f]['p']))
for n,b in B.items():
    d=[b];j=0
    while j<len(d):d+=enf[d[j]];j+=1
    z=[x for x in bycat[n] if x[2] in d];print('==',n,'fiches categorie avec image',len(bycat[n]),'images',len({x[0] for x in bycat[n]}),'| sur NOTRE modele',len(z))
    for i,k,f,p in (z or bycat[n])[:5]:
        L=[y for y in Q[k]['hash_0F208402'] if y[0]=='hash_F4F6BFCC'];print('  ','%016x'%i,inf(i),'preset',k,'usages',len(use[k]),'fiche',f,'partage images',len(img[i]),L[:3]);
        ly=L[0][3];print('      couche',ly,[(a,round(float(v),4),c) for a,v,c,e in Q[k]['FloatParameters'] if e==ly],[(a,hex(int(v)),c) for a,v,c,e in Q[k]['ColorParameters'] if e==ly],[(a,v,c) for a,v,c,e in Q[k]['hash_9F6B5B03'] if e==ly]);print('      tuiles',re.findall(r'<Item>(\w+)</Item>|<Item/>',P[k])[:24],re.search('<Features>(.*?)<',P[k])[1])
feat=collections.Counter((re.search('<Features>(.*?)<',P[k])[1],any(n=='hash_F4F6BFCC' and v!='0' for n,v,a,b in q['hash_0F208402'])) for k,q in Q.items());print(feat.most_common(14))
import json;json.dump({n:[['%016x'%x[0],x[1],x[2]] for x in v] for n,v in bycat.items()},open('/dev/shm/l4.json','w'))
sel=[]
for n in B:
    for x in bycat[n]:
        h='%016x'%x[0]
        if h not in sel and inf(x[0])[0]!='?' and sum(1 for s in sel if s in {'%016x'%y[0] for y in bycat[n]})<4:sel.append(h)
sel=sel[:15];print('SEL',sel)
sys.stdout.flush()
import os,shutil
r=subprocess.run(['python3',D+'outils/exp.py',*sel],capture_output=True,text=True);print(r.stdout[-2500:],r.stderr[-300:])
O='/mnt/c/Users/UTILISATEUR/AppData/Local/Temp/essais/s/627537292564/scratchpad/i/'
for f in os.listdir(O):os.remove(O+f)
for h in sel:
    p='/dev/shm/tenue/i/'+h
    if os.path.isdir(p):shutil.copy(p+'/'+os.listdir(p)[0],O+h+'.png')
