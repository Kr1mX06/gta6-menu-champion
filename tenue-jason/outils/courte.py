from chau import D,hx
from rendu import *;from PIL import Image
import sys
C1=(np.asarray(Image.open('../choix/veste_marine_croco.png').convert('RGB'))/255.)**2.2;C2=(np.asarray(Image.open('../tenue_blanche/baskets.png').convert('RGB'))/255.)**2.2;L=[]
for h,c in(('36529b073df3de94',C1),('8c2ec5c0370b2d34',hx('041936')),('b4a9155293cbe54c',C2),('cfeb8c4c2570b0fc',hx('DCDCDC'))):
    for m in D(h):L.append({**m,'c':c})
for m in D('ce6bf193f4c6d5b5'):   # jambe approximative
    P=m['P'].copy()
    for g in(P[:,0]>0,P[:,0]<=0):
        c=P[g].mean(0);P[g,0]=c[0]+(P[g,0]-c[0])*.80;P[g,2]=c[2]+(P[g,2]-c[2])*.80
    k=P[:,1]>-.80;P[k,1]=-.80+(P[k,1]+.80)*1.45;L.append({**m,'P':P,'F':m['F'][(m['P'][m['F']][...,1]>-.84).all(1)],'c':hx('C99A7C')})
def tex(m,uv):
    c=m['c']
    if c.ndim==1:return np.tile(c,(len(uv),1)),None
    S=len(c);u=np.floor((uv%1)*S).astype(int)%S;return c[u[:,1],u[:,0]],None
ec=lambda r:(lambda b,m:(np.where(m,np.clip(b**.62+.015,0,1),b)*255).astype('u1'))(r/255.,((r.mean(-1,keepdims=True)<90)&(r[...,2:]>r[...,:1].astype(int)+8)))
Image.fromarray(np.hstack([ec(rend(L,a,3,520,800,tex=tex,cen=np.array((0,-.09,0)),ech=385)) for a in(0,40,180)])).save('../choix/T5.png')
B=[m for m in L if m['c'] is C2 or m['P'][:,1].max()<-.3 and m['c'].ndim==1];Image.fromarray(np.hstack([rend(B,a,4,780,430,tex=tex,cen=np.array((0,-.88,0)),ech=1500) for a in(35,125)])).save('../choix/T5_bas.png')
