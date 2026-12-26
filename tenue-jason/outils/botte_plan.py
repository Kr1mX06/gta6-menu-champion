from chau import D,hx
from rendu import *;from PIL import Image,ImageDraw,ImageFont
L=lambda p:(np.asarray(Image.open(p).convert('RGB'))/255.)**2.2
C1=L('../choix/veste_marine_croco.png');C2=L('../tenue_blanche/botte_nike_relue.png')
ec=lambda r:(lambda b,m:(np.where(m,np.clip(b**.62+.015,0,1),b)*255).astype('u1'))(r/255.,((r.mean(-1,keepdims=True)<90)&(r[...,2:]>r[...,:1].astype(int)+8)))
def tex(m,uv):
    c=m['c']
    if c.ndim==1:return np.tile(c,(len(uv),1)),None
    S=len(c);u=np.floor((uv%1)*S).astype(int)%S;return c[u[:,1],u[:,0]],None
G=[]
for h,c in(('36529b073df3de94',C1),('41fd0cfaba1214be',hx('041936')),('be1efd5c8de2ab04',C2),('cfeb8c4c2570b0fc',hx('DCDCDC'))):
    for m in D(h):
        if h=='41fd0cfaba1214be':   # approche de la position « dans les bottes » : mollet resserre dans la tige
            P=m['P'].copy();k=np.clip((-.545-P[:,1])/.05,0,1);s=np.sign(P[:,0]);P[:,0]=P[:,0]*(1-.5*k)+s*.147*.5*k;P[:,2]=P[:,2]*(1-.5*k)-.056*.5*k;m={**m,'P':P}
        G.append({**m,'c':c})
if __name__!="__main__":G=[]
else:
  a=np.hstack([ec(rend(G,q,3,520,800,tex=tex,cen=np.array((0,-.09,0)),ech=385)) for q in(0,40,180)])
  B=[m for m in G if m['P'][:,1].max()<.2];b=np.hstack([ec(rend(B,q,4,520,620,tex=tex,cen=np.array((0,-.76,0)),ech=1000)) for q in(35,90,180)])
  Image.fromarray(np.vstack([a,b])).save('../choix/T6.png')
