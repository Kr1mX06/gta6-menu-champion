import glob,sys;from rendu import *;from PIL import Image
hx=lambda c:np.array([int(c[i:i+2],16)/255 for i in(0,2,4)])**2.2
D=lambda h:charge((glob.glob(f'../candidats/{h}/*.gltf')+glob.glob(f'../modeles/{h}/*.gltf'))[0])[1]
Z=np.asarray(Image.open('../candidats/img_0abaf107f8e5ab42.png').convert('RGB'))/255.
P={'T1':[('36529b073df3de94',('041936','B6B7B7','041936')),('7fb79912967115f5','111E31'),('cf3d6947ec1e613a','E4E3E3'),('cfeb8c4c2570b0fc','DCDCDC')],
   'T2':[('7427ed34cc3ae1ab','ECECEA'),('665898383a2af131','E7E7E7'),('cf3d6947ec1e613a','E4E3E3'),('cfeb8c4c2570b0fc','DCDCDC')],
   'T3':[('36529b073df3de94',('F0F0F0','0B4A33','F0F0F0')),('665898383a2af131','E7E7E7'),('cf3d6947ec1e613a','E4E3E3'),('cfeb8c4c2570b0fc','DCDCDC')]}
def go(t):
    L=[]
    for h,c in P[t]:
        for m in D(h):L.append({**m,'c':c})
    def tex(m,uv):
        c=m['c']
        if isinstance(c,str):return np.tile(hx(c),(len(uv),1)),None
        S=len(Z);u=np.floor((uv%1)*S).astype(int)%S;z=Z[u[:,1],u[:,0]];return np.where(z[:,:1]>.5,hx(c[1]),np.where(z[:,2:3]>.5,hx(c[2]),hx(c[0]))),None
    A=np.concatenate([m['P'] for m in L]);print(t,A.min(0).round(2),A.max(0).round(2))
    Image.fromarray(np.hstack([rend(L,a,3,520,800,tex=tex,cen=np.array((0,-.09,0)),ech=385) for a in(0,40,180)])).save(f'../candidats/{t}.png')
for t in sys.argv[1:]:go(t)
