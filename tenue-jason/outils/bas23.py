from propres import *
import json,pickle,gzip
Z=json.load(open('palettes.json'));T=json.load(open('couleurs.json'));K=pickle.loads(gzip.open('catalogue.pkl.gz').read());MOT={h:W(o) for h,o in WW.items()}
ab=lambda p,i:(lambda v:'%02X%02X%02X'%(v&255,v>>8&255,v>>16&255))(Z['hash_%08X'%p][i]) if 'hash_%08X'%p in Z else '?'
E=defaultdict(list)
for h in F:E[u(F[h]+4)].append(h)
def desc(h):
    o=[]
    for c in E[h]:o+=[c]+desc(c)
    return o
for h in F:
    c=u(F[h]+0x18)
    if c not in(0x1d4c528a,0x7b420f92,0xd7c6badd,0x917311a8,0x4e347dc1,0x777ec6ef) or genre(h)!=0:continue
    for s,z in SS[h].items():
        i=R.get(z[1],z[1]) if z[1] not in I else z[1]
        if i in I and I[i][0][0]=='ttdb_peds_2_3' and s in(0x44e21c90,):
            print('%016x'%i,inf(i)[:2],W(CAT[c][0]),nom(h),'%08X'%h,'mod %016x'%z[0])
            for k in [h]+desc(h):t=x[F[k]+0x20:F[k]+0x23];p=u(F[k]+0x1c);print('     %08X'%k,nom(k),'pal %08x'%p,list(t),[ab(p,j) for j in t],K['hash_%08X'%k]['lay'],T.get('%08X'%k))
