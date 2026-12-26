# tenue 4 : survet marine ferme + crocodile (zone grise) + requins TN peintes. rendu seulement
import peint;from peint import *
peint.N=1024;D=lambda h:charge((glob.glob(f'../candidats/{h}/*.gltf')+glob.glob(f'../modeles/{h}/*.gltf'))[0])[1]
hx=lambda c:np.array([int(c[i:i+2],16)/255 for i in(0,2,4)])**2.2
ms=D('36529b073df3de94');X,NN,J=cuire(ms,1024);A=np.zeros((1024,1024,3),'f4');H=np.zeros((1024,1024),'f4');k=croco();a=np.asarray(k).copy();dedans=(a[...,3]>120)&(a[...,:3].astype(int).sum(-1)<560);a[...,:3]=np.where(dedans[...,None],255,0);a[...,3]=np.where(dedans,255,0)
from PIL import Image as I
print(pose(A,H,X,NN,I.fromarray(a.astype('u1')),(.105,.385,.13),((1,0,0),(0,1,0)),.046,(0,0,1)))
Z=np.asarray(I.open('../candidats/img_0abaf107f8e5ab42.png').convert('RGB'))/255.;Z=Z.copy();w=A[...,:1]
C1=np.where(Z[...,:1]>.5,hx('B6B7B7'),hx('041936'));C1=C1*(1-w)+hx('D8DADA')*w;I.fromarray((np.clip(C1,0,1)**(1/2.2)*255).astype('u1')).save('../choix/veste_marine_croco.png');np.save('../choix/zone_croco.npy',(w[...,0]*255).astype('u1'))
C2=(np.asarray(I.open('../tenue_blanche/baskets_relue.png').convert('RGB'))/255.)**2.2
L=[]
for h,c in(('36529b073df3de94',C1),('7fb79912967115f5',hx('111E31')),('b4a9155293cbe54c',C2),('cfeb8c4c2570b0fc',hx('DCDCDC'))):
    for m in D(h):L.append({**m,'c':c})
def tex(m,uv):
    c=m['c']
    if c.ndim==1:return np.tile(c,(len(uv),1)),None
    S=len(c);u=np.floor((uv%1)*S).astype(int)%S;return c[u[:,1],u[:,0]],None
ec=lambda r:(lambda b,m:(np.where(m,np.clip(b**.62+.015,0,1),b)*255).astype('u1'))(r/255.,(r.mean(-1,keepdims=True)<90))
I.fromarray(np.hstack([ec(rend(L,a,3,520,800,tex=tex,cen=np.array((0,-.09,0)),ech=385)) for a in(0,40,180)])).save('../choix/T4.png')
V=[m for m in L if m['c'] is C1];I.fromarray(ec(rend(V,14,0,520,430,tex=tex,cen=np.array((.05,.42,.1)),ech=1300))).save('../choix/T4_croco.png')
