import sys
from uni2 import D,np,I
from rendu import *
SUF=sys.argv[1] if len(sys.argv)>1 else ''
L=lambda n:(np.asarray(I.open(f'../tenue_blanche/{n}{SUF}.png').convert('RGB'))/255.)**2.2
def tex(m,uv):
    c=m['c'];S=len(c);u=np.floor((uv%1)*S).astype(int)%S;return c[u[:,1],u[:,0]],None
G=[]
for h,n in(('36529b073df3de94','uni_veste'),('41fd0cfaba1214be','uni_pantalon'),('cf3d6947ec1e613a','f_requin'),('e9d7cd77b79e85ae','f_casquette')):c=L(n);G+=[{**m,'c':c,'n':n} for m in D(h)]
ec=lambda r:(np.clip(r/255.,0,1)**.9*255).astype('u1')
def vue(F,a,p,w,h,cen,e):return ec(rend(F,a,p,w,h,tex=tex,cen=np.array(cen),ech=e))
f=lambda *n:[m for m in G if m['n'] in n]
if __name__=='__main__':
    a=np.hstack([vue(G,q,3,390,800,(0,-.09,0),385) for q in(0,45,90,180)]);C=f('f_casquette');S=[{**m,'F':m['F'][(m['P'][m['F']][...,0]>0).all(1)]} for m in f('f_requin')]
    b=np.hstack([vue(C,q,8,390,390,(0,.735,0),1650) for q in(180,215,20)]+[vue(f('uni_pantalon','f_requin'),40,6,390,390,(.14,-.86,.02),1300)])
    c=np.hstack([vue(S,q,p,520,400,(.155,-.93,.02),1500) for q,p in((95,8),(40,18),(-155,12))])
    I.fromarray(np.vstack([a,b,c])).save('../choix/F.png')
