from table import *
b=open('C:/Users/UTILISATEUR/AppData/Local/Temp/essais/s/627537292564/scratchpad/cat_b.bin','rb').read()
C=Counter(u(o+0x18) for o in F.values());W=0
G=sorted(((sum(v[1:4])-C[c],c) for c,v in CAT.items()),reverse=True);print('ecart total',sum(g for g,_ in G))
for g,c in G[:25]:print(hex(c),'ecart',g,'fiches',C[c],'second',b.count(struct.pack('<I',c)))
# etiquettes : fiches qui portent une categorie en valeur d'etiquette ou comme categorie supplementaire
T=defaultdict(Counter)
for h,o in F.items():
    a=P(o+0x30)
    for i in range(struct.unpack_from('<H',x,o+0x38)[0] if a else 0):
        e=a+24*i;n=u(e+12);p=P(e+16) if n else 0
        for j in range(n):
            v=u(p+4*j)
            if v in CAT:T[u(e)][v]+=1
for t,n in T.items():print('etiquette',hex(t),sum(n.values()),[(hex(a),k) for a,k in n.most_common(6)])
K7=[u(st[6]+88*i) for i in range(st[6] and 1295)];print('bloc 7 cles deja fiches',sum(k in F for k in K7),len(set(K7)))
