from propres import *
MOT={h:W(o) for h,o in WW.items()}
CC=[c for c in CAT if CAT[c][4]==3];print({W(CAT[c][0]):'%x'%c for c in CC})
G=defaultdict(set)
for h in F:
    c=u(F[h]+0x18)
    if c not in CC or genre(h)!=0:continue
    st_={}
    for k in anc(h):
        for s,z in SS[k].items():
            e=st_.setdefault(s,[0,0])
            for i in(0,1):e[i]=e[i] or z[i]
    for s,(m,i) in st_.items():G[(c,s,m,i)].add(h)
if __name__=='__main__':
    for (c,s,m,i),v in sorted(G.items(),key=lambda a:(a[0][0],a[0][2],a[0][1])):
        com=i in(0x2e67967223889f9d,0xd2288f458ac8c7e2,0)
        if not com:print(W(CAT[c][0])[:18],'|',MOT.get(s,'%08X'%s),'| mod %016x img %016x'%(m,i),inf(i),'fiches',US[i],'pieces',len(v),[nom(h)+'/%08X'%h for h in sorted(v)[:3]])
