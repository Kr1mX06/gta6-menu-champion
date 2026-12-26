from noir import D,hx,np,I
from rendu import *
import sys
SUF=sys.argv[1] if len(sys.argv)>1 else ''
L=lambda n:(np.asarray(I.open(f'../tenue_blanche/{n}{SUF}.png').convert('RGB'))/255.)**2.2
def tex(m,uv):
    c=m['c'];S=len(c);u=np.floor((uv%1)*S).astype(int)%S;return c[u[:,1],u[:,0]],None
G=[]
for h,n in(('36529b073df3de94','noir_veste'),('41fd0cfaba1214be','noir_pantalon'),('b4a9155293cbe54c','baskets'),('cfeb8c4c2570b0fc','noir_casquette')):
    c=(np.asarray(I.open(f'../tenue_blanche/baskets{SUF}.png').convert('RGB'))/255.)**2.2 if n=='baskets' else L(n)
    G+=[{**m,'c':c,'n':n} for m in D(h)]
ec=lambda r:(np.clip(r/255.,0,1)**.9*255).astype('u1')
def vue(F,a,p,w,h,cen,e):return ec(rend(F,a,p,w,h,tex=tex,cen=np.array(cen),ech=e))
a=np.hstack([vue(G,q,3,390,800,(0,-.09,0),385) for q in(0,45,90,180)])
f=lambda *n:[m for m in G if m['n'] in n]
b=np.hstack([vue(f('noir_veste'),10,0,390,420,(.06,.40,.1),1050),vue(f('noir_pantalon','baskets'),35,3,390,420,(.12,-.76,0),900),vue(f('noir_casquette'),180,6,390,420,(0,.735,0),1700),vue(f('noir_casquette'),15,8,390,420,(0,.735,0),1700)])
I.fromarray(np.vstack([a,b])).save('../choix/N.png')
