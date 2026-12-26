import sys,glob,numpy as np;from PIL import Image;from rendu import *
H=dict(l.split() for l in open('h.txt'));F={'sweat_ferme':'veste','pant012':'pantalon','envers008':'casquette','bask062':'baskets'}
def tex(n,G=1):
    C=(np.asarray(Image.open(f'../blanc/{F[n]}_couleur.png'))/255.)**2.2;R=np.asarray(Image.open(f'../blanc/{F[n]}_relief.png'))/127.5-1;S=C.shape[0]
    def f(m,uv):
        u=np.floor((uv%1)*S).astype(int)%S;c=C[u[:,1],u[:,0]];r=R[u[:,1],u[:,0]].copy();xy=r[:,:2]
        if m['mat']!=0:c=np.full(c.shape,.75)
        return c,np.c_[xy,np.sqrt(np.clip(1-(xy**2).sum(1),.05,1))]
    return f
def fais(n,vues,W=700,Hh=700,f=None):
    g,ms=charge(glob.glob(f'../modeles/{H[n]}/*.gltf')[0]);
    if f:ms=f(ms)
    return [rend(ms,a,b,W,Hh,tex=tex(n)) for a,b in vues]
if __name__=='__main__':
    n=sys.argv[1];V={'sweat_ferme':[(0,0),(25,0),(180,0)],'pant012':[(0,0),(35,0),(180,0)],'envers008':[(0,8),(-35,10),(180,8)],'bask062':[(90,8),(-55,20),(180,10)]}[n]
    def un(ms):
        if n!='bask062':return ms
        o=[]
        for m in ms:
            k=(m['P'][m['F']][:,:,0]>0).all(1)&(m['P'][m['F']][:,:,1].min(1)>-9);o.append({**m,'P':np.where(m['P'][:,:1]>0,m['P'],m['P'][m['P'][:,0]>0].mean(0) if (m['P'][:,0]>0).any() else m['P']),'F':m['F'][k]})
        return [m for m in o if len(m['F'])]
    Image.fromarray(np.hstack(fais(n,V,f=un))).save(f'../blanc/rendu_{F[n]}.png')
