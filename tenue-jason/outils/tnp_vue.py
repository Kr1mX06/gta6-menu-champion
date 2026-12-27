import sys
from uni import *
from tn import droit,MOD
from rendu import *
n=sys.argv[1];MOD=sys.argv[2] if len(sys.argv)>2 else MOD;c=(np.asarray(I.open(f'../tenue_blanche/{n}.png').convert('RGB'))/255.)**2.2
def tex(m,uv):
    u=np.floor((uv%1)*1024).astype(int)%1024;return c[u[:,1],u[:,0]],None
Q=droit(D(MOD));ec=lambda r:(np.clip(r/255.,0,1)**.95*255).astype('u1')
I.fromarray(np.vstack([np.hstack([ec(rend(Q,a,p,760,480,tex=tex,cen=np.array(k),ech=2150)) for a,p,k in v]) for v in(((-92,6,(.155,-.955,.022)),(50,14,(.155,-.955,.022))),((15,22,(.155,-.945,.03)),(180,6,(.155,-.945,.0))))])).save(f'../choix/TN_{n}.png')
