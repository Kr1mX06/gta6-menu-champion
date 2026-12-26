from chau import D,hx
from rendu import *;from PIL import Image
import sys
C1=(np.asarray(Image.open('../choix/veste_marine_croco.png').convert('RGB'))/255.)**2.2;C2=(np.asarray(Image.open('../tenue_blanche/botte_nike.png').convert('RGB'))/255.)**2.2
ec=lambda r:(lambda b,m:(np.where(m,np.clip(b**.62+.015,0,1),b)*255).astype('u1'))(r/255.,((r.mean(-1,keepdims=True)<90)&(r[...,2:]>r[...,:1].astype(int)+8)))
def tex(m,uv):
    c=m['c']
    if c.ndim==1:return np.tile(c,(len(uv),1)),None
    S=len(c);u=np.floor((uv%1)*S).astype(int)%S;return c[u[:,1],u[:,0]],None
B=[{**m,'c':C2} for m in D('be1efd5c8de2ab04')]
Image.fromarray(np.hstack([rend(B,a,5,520,620,tex=tex) for a in(35,90,180)])).save('../choix/B_gros.png')
def tenue(bas,coupe=None):
    L=[]
    for h,c in(('36529b073df3de94',C1),bas,('be1efd5c8de2ab04',C2),('cfeb8c4c2570b0fc',hx('DCDCDC'))):
        for m in D(h):
            if coupe is not None and h==bas[0]:m={**m,'F':m['F'][(m['P'][m['F']][...,1]>coupe).any(1)]}
            L.append({**m,'c':c})
    return L
if len(sys.argv)>1:
    o=[]
    for b,k in((('41fd0cfaba1214be',hx('041936')),None),(('7fb79912967115f5',hx('111E31')),None),(('41fd0cfaba1214be',hx('041936')),-.615)):
        L=tenue(b,k);V=[m for m in L if m['P'][:,1].max()<.2];o.append(np.hstack([ec(rend(V,a,4,500,560,tex=tex,cen=np.array((0,-.70,0)),ech=780)) for a in(35,90,180)]))
    Image.fromarray(np.vstack(o)).save('../choix/B_bas.png')
