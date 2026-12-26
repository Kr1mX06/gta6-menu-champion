from propres import *
import json,sys
Z=json.load(open('palettes.json'));MOT={h:W(o) for h,o in WW.items()}
ab=lambda p,i:(lambda v:'%02X%02X%02X'%(v&255,v>>8&255,v>>16&255))(Z['hash_%08X'%p][i]) if 'hash_%08X'%p in Z else '?'
E=defaultdict(set)
for h in SS:
    if h not in F:continue
    c=u(F[h]+0x18)
    if c not in CAT or genre(h)==1:continue
    for s,z in SS[h].items():
        i=z[1] if z[1] in I else R.get(z[1])
        if i in I:E[i].add((W(CAT[c][0]),h,s,z[0]))
for pk in sys.argv[1:]:
    for i,v in sorted(E.items(),key=lambda q:sorted(q[1])[0][0]):
        if I[i][0][0]!='ttdb_peds_'+pk:continue
        n=sorted(v);h=n[0][1];t=x[F[h]+0x20:F[h]+0x23];p=u(F[h]+0x1c)
        print(pk,'%016x'%i,inf(i)[:2],n[0][0],nom(h),'%08X'%h,'mod %016x'%n[0][3],len({q[1] for q in n}),[ab(p,j) for j in t] if p else '',','.join(sorted({MOT.get(q[2]) or '%08X'%q[2] for q in n}))[:90])
