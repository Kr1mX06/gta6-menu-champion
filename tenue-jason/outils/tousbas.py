from propres import *
import json,os
M=defaultdict(set)
for h in F:
    if genre(h)!=0:continue
    c=u(F[h]+0x18)
    if c not in(0x1d4c528a,0x7b420f92,0xd7c6badd,0x917311a8,0x4e347dc1,0x777ec6ef):continue
    n=W(CAT[c][0])
    if 'haus' in n or 'ott' in n:continue
    for s,z in SS[h].items():M['%016x'%z[0]].add((n,'%08X'%h,'%08X'%s,nom(h)))
json.dump({k:sorted(v) for k,v in M.items()},open('choix/tousbas.json','w'))
print(len(M));from collections import Counter
print(Counter(sorted(v)[0][0] for v in M.values()))
print('deja',[k for k in M if os.path.isdir('candidats/'+k) or os.path.isdir('modeles/'+k)])
