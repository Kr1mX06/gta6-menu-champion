import peint;from peint import *
g,ms=charge(glob.glob('../modeles/09382bd8ac627e35/*.gltf')[0]);m0=np.asarray(Image.open('../candidats/img_ecd64ba79b649cf7.png').convert('RGB')).astype('f4')/255
MAIN=np.array((.2,.2,.2));RED=np.array((.71,.035,.035));WH=np.array((.976,.965,.95))
def coul(M,r,b):
    R=M[...,0:1]>.5;B=M[...,2:3]>.5;d=np.clip(1+(M[...,1:2]-.44)*.8,.6,1.2);return np.clip(np.where(R,r,np.where(B,b,MAIN))*d,0,1)
def vue(C):
    C=np.repeat(np.repeat(C**2.2,1,0),1,1);S=len(C)
    def tex(m,uv):
        u=np.floor((uv%1)*S).astype(int)%S;return C[u[:,1],u[:,0]],None
    return np.hstack([rend(ms,a,b,420,400,tex=tex) for a,b in((0,8),(-35,10),(180,8))])
# essai : tout en zone B (hyp. blanc), logos en principale + rouge
peint.N=1024;X,NN,J=cuire(ms,1024);P=np.concatenate([m['P'] for m in ms]);lo,hi=P.min(0),P.max(0);w,h=(hi-lo)[:2]
A=np.empty((1024,1024,3),'f4');A[:]=1.;H=np.zeros((1024,1024),'f4')
print(pose(A,H,X,NN,swoosh((0,0,0),None),(0,hi[1]-.20*h,.075),((1,0,0),(0,.8,-.6)),.30*w,(0,.6,.8)))
bd=np.asarray(badge()).copy();print(pose(A,H,X,NN,Image.fromarray(bd),(0,hi[1]-.42*h,-.085),((-1,0,0),(0,1,0)),.27*w,(0,0,-1)))
A=np.asarray(Image.fromarray((np.clip(A,0,1)**(1/2.2)*255).astype('u1')).resize((512,512),Image.LANCZOS))/255.
L=A.mean(-1);rouge=(A[...,0]>.6)&(A[...,1]<.45);noir=(L<.45)&~rouge
M=m0.copy();M[...,0]=0;M[...,2]=1;M[noir]=M[noir]*[0,1,0];M[rouge]=M[rouge]*[0,1,0]+[1,0,0]
Image.fromarray((M*255).astype('u1')).save('../essai_image/zones007_hypB.png')
o=np.vstack([vue(coul(m0,RED,WH)),vue(coul(m0,WH,RED)),vue(coul(M,RED,WH))]);Image.fromarray(o).save('../essai_image/rendu007.png')
