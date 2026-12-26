# survet bleu en position « dans les bottes » (mollet resserre, imite) + vraie basket basse F808CA61 et sa chaussette
from chau import D,hx
from rendu import *;from PIL import Image
L=lambda p:(np.asarray(Image.open(p).convert('RGB'))/255.)**2.2
C2=L('../tenue_blanche/baskets_relue.png');ms=D('b4a9155293cbe54c');P=np.concatenate([m['P'] for m in ms]);q=P[P[:,0]>0];print('basket haut',q[:,1].max(),'bas',q[:,1].min())
for y in np.arange(-.92,-.70,.02):
    r=q[abs(q[:,1]-y)<.012]
    if len(r)>3:print(round(y,2),'x',r[:,0].min().round(3),r[:,0].max().round(3),'z',r[:,2].min().round(3),r[:,2].max().round(3))
ec=lambda r:(lambda b,m:(np.where(m,np.clip(b**.62+.015,0,1),b)*255).astype('u1'))(r/255.,((r.mean(-1,keepdims=True)<90)&(r[...,2:]>r[...,:1].astype(int)+8)))
def tex(m,uv):
    c=m['c']
    if c.ndim==1:return np.tile(c,(len(uv),1)),None
    S=len(c);u=np.floor((uv%1)*S).astype(int)%S;return c[u[:,1],u[:,0]],None
o=[]
for f in(0,.45):
    G=[{**m,'c':C2} for m in ms]
    for m in D('41fd0cfaba1214be'):
        Q=m['P'].copy();k=np.clip((-.60-Q[:,1])/.12,0,1)*f;s=np.sign(Q[:,0]);Q[:,0]=Q[:,0]*(1-k)+s*.150*k;Q[:,2]=Q[:,2]*(1-k)-.062*k;G.append({**m,'P':Q,'c':hx('041936')})
    o.append(np.hstack([ec(rend(G,a,4,520,520,tex=tex,cen=np.array((0,-.80,0)),ech=1050)) for a in(35,90,180)]))
Image.fromarray(np.vstack(o)).save('../choix/C1.png')
