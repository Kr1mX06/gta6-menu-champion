# tenue complete. args : vue(face|dos|profil|34) source(png|relue)
from voirb import *
v,src=sys.argv[1:3];suf={'png':'','relue':'_relue'}[src];CH={n:S_+(n if n!='casquette' else 'casquette_zoneB')+suf+'.png' for n in MO}
T={n:tx(CH[n],n) for n in MO};L=[]
for n in('veste','pantalon','baskets','casquette'):
    for m in mod(n):L.append({**m,'n':n})
def tex(m,uv):return T[m['n']](m,uv)
Y={'face':0,'dos':180,'profil':90,'34':35}[v]
Image.fromarray(rend(L,Y,3,620,900,tex=tex,cen=np.array((0,-.09,0)),ech=430,ss=2)).save(S_+f'complet_{v}.png')
