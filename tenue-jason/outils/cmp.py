from table import *
print('blocs',NB,'fiches',len(F))
C=defaultdict(lambda:[0,0,0])
for h,o in F.items():
    c=u(o+0x18);f=CAT.get(c,(0,0,0,0,0,0))[5];C[c][2 if f&4 else genre(h)]+=1
D=[(sum(v[1:4])-sum(C[c]),hex(c),v[1:4],C[c],v[5]) for c,v in CAT.items()]
print('categories egales',sum(list(d[2])==d[3] for d in D),'/',len(CAT));D.sort(key=lambda d:-d[0])
for d in D[:40]+D[-8:]:print(d)
print('hors menu',[(hex(c),n) for c,n in C.items() if c not in CAT][:12])
