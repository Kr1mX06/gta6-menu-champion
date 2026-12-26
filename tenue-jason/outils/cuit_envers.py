# casquette 277CA394 (008 envers) : image 512 blanche + logos, puis rendu
import peint;from peint import *
import sys
P0='../candidats/e263ce4a6e5e6e18/*.gltf'
g,ms=charge(glob.glob(P0)[0])
if 'cuire' in sys.argv:
    X,NN,J=cuire(ms);P=ms[0]['P'];lo,hi=P.min(0),P.max(0);w,h=(hi-lo)[:2];Hh=np.zeros((N,N),'f4')
    A=base(X,(.96,.962,.97))
    print('swoosh',pose(A,Hh,X,NN,swoosh(),(0,hi[1]-.20*h,.075),((1,0,0),(0,.8,-.6)),.30*w,(0,.6,.8)))
    print('badge',pose(A,Hh,X,NN,badge(),(0,hi[1]-.42*h,-.075),((-1,0,0),(0,1,0)),.27*w,(0,0,-1)))
    # coutures et ombres d'origine : gardees legeres pour volume
    A=np.clip(A,0,1)**(1/2.2);Image.fromarray((A*255).astype('u1')).resize((512,512),Image.LANCZOS).save('../essai_image/casquette_512.png')
def vue(f,out):
    C=(np.asarray(Image.open(f).convert('RGB'))/255.)**2.2;S=C.shape[0];R=np.asarray(Image.open('../candidats/img_418226d3d88ce25d.png').convert('RGB'))/127.5-1
    def tex(m,uv):
        u=np.floor((uv%1)*S).astype(int)%S;xy=R[u[:,1],u[:,0],:2];return C[u[:,1],u[:,0]],np.c_[xy,np.sqrt(np.clip(1-(xy**2).sum(1),.05,1))]
    Image.fromarray(np.hstack([rend(ms,a,b,520,480,tex=tex) for a,b in((0,8),(-35,10),(180,8))])).save(out)
vue(sys.argv[1],sys.argv[2])
