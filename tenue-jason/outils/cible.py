# objectif 26/12 20h30 : rendu seulement
import peint;from peint import *
from logos import croco,swoosh,badge
from PIL import Image as I
peint.N=1024;D=lambda h:charge((glob.glob(f'../candidats/{h}/*.gltf')+glob.glob(f'../modeles/{h}/*.gltf'))[0])[1]
hx=lambda c:np.array([int(c[i:i+2],16)/255 for i in(0,2,4)])**2.2
BL=hx('081427')
def peau(h,base,dess):
    ms=D(h);X,NN,J=cuire(ms,1024);A=np.empty((1024,1024,3),'f4');A[:]=base;H=np.zeros((1024,1024),'f4')
    for im,c,ax,l,f in dess:print(h[:6],pose(A,H,X,NN,im,c,ax,l,f))
    return ms,A
Z=np.asarray(I.open('../candidats/img_0abaf107f8e5ab42.png').convert('RGB'))/255.
v,A=peau('36529b073df3de94',BL,[]);A=np.where(Z[...,:1]>.5,hx('B6B7B7'),BL).astype('f4');X,NN,J=cuire(v,1024);H=np.zeros((1024,1024),'f4');P=np.concatenate([m['P'] for m in v]);print('veste',P.min(0).round(2),P.max(0).round(2));print(pose(A,H,X,NN,croco(),(.105,.430,.13),((1,0,0),(0,1,0)),.055,(0,0,1)))
p=D('41fd0cfaba1214be');Q=np.concatenate([m['P'] for m in p]);q=Q[(Q[:,0]>.08)&(abs(Q[:,1]+.74)<.03)];print('mollet G',q.min(0).round(3),q.max(0).round(3))
G=[{**m,'c':A} for m in v]
xs,zs=q[:,0].max(),q[:,2]
Xp,Np,_=cuire(p,1024);B=np.empty((1024,1024,3),'f4');B[:]=BL;print(pose(B,np.zeros((1024,1024),'f4'),Xp,Np,croco(),(.15,-.74,q[:,2].max()-.01),((1,0,0),(0,1,0)),.055,(0,0,1)))
G+=[{**m,'c':B} for m in p]
G+=[{**m,'c':(np.asarray(I.open('../tenue_blanche/baskets_relue.png').convert('RGB'))/255.)**2.2} for m in D('b4a9155293cbe54c')]
M=np.asarray(I.open('../tenue_blanche/casquette_zoneB.png').convert('RGB'))/255.;w=np.clip(M[...,2:]+M[...,:1],0,1);C=hx('E8E6E2')*w+hx('232222')*(1-w)
G+=[{**m,'c':C} for m in D('09382bd8ac627e35')]
def tex(m,uv):
    c=m['c']
    S=len(c);u=np.floor((uv%1)*S).astype(int)%S;return c[u[:,1],u[:,0]],None
ec=lambda r:(np.clip(r/255.,0,1)**.8*255).astype('u1')
a=np.hstack([ec(rend(G,x,3,520,800,tex=tex,cen=np.array((0,-.09,0)),ech=385)) for x in(0,40,180)])
K=[m for m in G if m['c'] is C];V=[m for m in G if m['c'] is A];W_=[m for m in G if m['P'][:,1].max()<.2]
b=np.hstack([ec(rend(V,8,0,390,420,tex=tex,cen=np.array((.08,.42,.1)),ech=1500)),ec(rend(W_,15,3,390,420,tex=tex,cen=np.array((.14,-.80,.05)),ech=1000)),ec(rend(K,20,4,390,420,tex=tex,ech=1300,cen=np.concatenate([m['P'] for m in K]).mean(0))),ec(rend(K,180,8,390,420,tex=tex,ech=1300,cen=np.concatenate([m['P'] for m in K]).mean(0)))])
I.fromarray(np.vstack([a,b])).save('../choix/T8.png')
