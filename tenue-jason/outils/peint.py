import sys,glob,numpy as np;from PIL import Image,ImageFilter;from rendu import *;from logos import *
import os;H=dict(l.split() for l in open('h.txt'));N=2048;SO='../blanc';os.makedirs(SO,exist_ok=True)
def cuire(ms,N=N):
    X=np.full((N,N,3),np.nan,'f4');NN=np.zeros((N,N,3),'f4');J=np.full((N,N),-1,'i1')
    for mi,m in enumerate(ms):
        if m['mat']!=0:continue
        U=m['U'][0]
        for f in m['F']:
            t=U[f];t=(t-np.floor(t.min(0)))*N
            x0,y0=np.maximum(np.floor(t.min(0)).astype(int)-1,0);x1,y1=np.minimum(np.ceil(t.max(0)).astype(int)+2,N)
            a,b,c=t;D=(b[0]-a[0])*(c[1]-a[1])-(c[0]-a[0])*(b[1]-a[1])
            if abs(D)<1e-9 or x1<=x0 or y1<=y0 or (x1-x0)*(y1-y0)>600000:continue
            x,y=np.meshgrid(np.arange(x0,x1)+.5,np.arange(y0,y1)+.5);v=((x-a[0])*(c[1]-a[1])-(c[0]-a[0])*(y-a[1]))/D;w=((b[0]-a[0])*(y-a[1])-(x-a[0])*(b[1]-a[1]))/D;e=1.2/max(abs(D)**.5,1);k=(v>-e)&(w>-e)&(v+w<1+e)
            W=np.stack([1-v-w,v,w],-1)[k];S=np.s_[y0:y1,x0:x1];X[S][k]=W@m['P'][f];NN[S][k]=W@m['N'][f];J[S][k]=mi
    return X,NN,J
def pose(A,Hh,X,NN,im,c,ax,larg,face,rot=0,ep=.0008,m=None):
    """im projete : ax = axes monde (droite, haut), face = direction visible"""
    a=np.asarray(im).astype('f4')/255;h,w=a.shape[:2];r,u=map(np.array,ax);t=np.radians(rot);r,u=r*np.cos(t)+u*np.sin(t),u*np.cos(t)-r*np.sin(t)
    d=X-np.array(c);px=(d@r/larg+.5)*w;py=(.5*h/w-d@u/larg)*w;k=(px>=0)&(px<w-1)&(py>=0)&(py<h-1)&(NN@np.array(face)>.25)&(np.abs(d@np.array(face))<.07)
    if m is not None:k&=m
    s=np.asarray(im.resize((max(int(w),1),h))).astype('f4')/255;v=s[py[k].astype(int),px[k].astype(int)];al=v[:,3:]
    A[k]=A[k]*(1-al)+v[:,:3]**2.2*al;Hh[k]+=al[:,0]*ep;return int(k.sum()),(X[k].mean(0).round(3) if k.any() else None)
def fin(n,A,Hh,rel,X,ech):
    """ech = metres par texel ; relief origine + ajouts"""
    k=np.isnan(X[...,0]);R=np.asarray(Image.open(f'../origine/{rel}.png').convert('RGB').resize((N,N),Image.BICUBIC)).astype('f4')/127.5-1
    if n=='baskets':
        y,x=np.mgrid[0:N,0:N]/N;R=R.copy()
        for a,b,c,d in((.16,.382,.54,.70),(.0,.155,.50,.565),(.01,.155,.60,.665)):R[(x>a)&(x<b)&(y>c)&(y<d),:2]*=.12
    gy,gx=np.gradient(np.asarray(Image.fromarray(Hh.astype('f4')).filter(ImageFilter.GaussianBlur(.8))) if 0 else Hh);nx=np.clip(R[...,0]-gx/ech,-1,1);ny=np.clip(R[...,1]-gy/ech*SG,-1,1)
    A=np.clip(A,0,1)**(1/2.2);Image.fromarray((A*255).astype('u1')).save(f'{SO}/{n}_couleur.png')
    Image.fromarray((np.stack([nx,ny,np.zeros_like(nx)],-1)*127.5+127.5).clip(0,255).astype('u1')).save(f'{SO}/{n}_relief.png')
SG=1
def base(X,c):
    A=np.empty(X.shape,'f4');A[:]=np.array(c)**2.2;return A
def losange(p=9):
    y,x=np.mgrid[0:N,0:N];return (((x+y)//p+(x-y)//p)%2).astype('f4')
def trait(Hh,A,d,l=.0016,pr=.0012,som=.72):
    k=np.exp(-(d/l)**2);k[np.isnan(k)]=0;Hh-=k*pr;A*=(1-(1-som)*k)[...,None]
def go(n):
    f=n;g,ms=charge(glob.glob(f'../modeles/{H[n]}/*.gltf')[0]);X,NN,J=cuire(ms);Hh=np.zeros((N,N),'f4');P=np.concatenate([m['P'] for m in ms]);lo,hi=P.min(0),P.max(0);y,x=np.mgrid[0:N,0:N]/N
    print(n,'bornes',lo.round(3),hi.round(3))
    if n in('sweat_ferme','pant012'):
        A=base(X,(.945,.948,.955));L=losange();A*=(1-.035*L)[...,None];Hh+=L*.00004
    if n=='sweat_ferme':
        av=(y>.45)&(y<.945)&(x<.435);ar=(y>.45)&(y<.945)&(x>.435)&(x<.86);T=X[av];yh=np.nanmax(T[:,1]);yb=np.nanmin(T[:,1]);ht=yh-yb;print('torse',yb,yh)
        for fr in(.27,.42):
            z=X[...,1]-(yh-fr*ht)
            for q in((av,ar) if fr==.27 else (av,)):
                d=np.where(q,z,np.nan);trait(Hh,A,d,som=.88);trait(Hh,A,d+.007,.0006,.0004,.88)
        c=(.45*np.nanmax(X[av][:,0]),yh-.232*ht,np.nanpercentile(X[av][:,2],80));print('croco',c,pose(A,Hh,X,NN,croco(),c,((1,0,0),(0,1,0)),.036,(0,0,1),m=av))
        fin('veste',A,Hh,'sweat_ferme_0_c1',X,.0007)
    if n=='pant012':
        c=(-.62*hi[0],hi[1]-.265*(hi[1]-lo[1]),.05);print('croco',pose(A,Hh,X,NN,croco(),c,((.8,0,.6),(0,1,0)),.036,(-.6,0,.8)))
        fin('pantalon',A,Hh,'pant012_0_c1',X,.0007)
    if n=='envers008':
        A=base(X,(.96,.962,.97));w=hi[0]-lo[0];h=hi[1]-lo[1];print('swoosh',pose(A,Hh,X,NN,swoosh(),(0,hi[1]-.185*h,.082),((1,0,0),(0,.8,-.6)),.20*w,(0,.6,.8),rot=0,ep=.0006))
        zz=X[...,2];dos=zz<0;print('badge',pose(A,Hh,X,NN,badge(),(0,hi[1]-.42*h,-.09),((-1,0,0),(0,1,0)),.16*w,(0,0,-1),ep=.002))
        fin('casquette',A,Hh,'casq008_n',X,.0004)
    if n=='bask062':
        A=base(X,(.95,.952,.965));cx=np.abs(X[...,0]);mx=(lo[1]*0+.5*(np.nanpercentile(cx,1)+np.nanpercentile(cx,99)));sx=cx-mx;zz=X[...,2];yy=X[...,1]
        print('centre',mx);tige=(yy>-.990)&(yy<-.90)&(np.abs(NN[...,1])<.93)&(x<.88)&~((y<.42)&(x<.76)&(x>.07))
        t=(yy+.99)/.09;f=zz+.030*np.sin(t*4.2-.6)+.035*t;q=np.abs((f/.021)%1-.5)*.021;z=np.where(tige&(zz>-.11)&(zz<.15),.0105-q,np.nan);trait(Hh,A,z,.0009,.0007,.86)
        lav=tige&(((f/.042)%1)<.42)&(zz<.05)&(zz>-.125);A[lav]*=np.array((.90,.90,.955))
        bas=(yy>-.992)&(yy<-.982);A[bas]*=np.array((.86,.87,.91))
        X2=X.copy();X2[...,0]=mx+np.abs(sx);n2=np.abs(NN);print('swoosh',pose(A,Hh,X2,n2,swoosh((206,207,228),(150,152,190)),(mx+.04,-.950,.012),((0,0,-1),(0,1,0)),.040,(1,0,0),rot=-24,ep=.0004,m=tige))
        X2=X.copy();X2[...,0]=cx;n2=NN;mt=float(np.nanmean(cx[zz<lo[2]+.012]));print('talon',mt)
        print('badge',pose(A,Hh,X2,n2,badge(),(mt,-.926,lo[2]),((-1,0,0),(0,1,0)),.020,(0,0,-1),ep=.001))
        for a,b,c_,d in((.066,.198,.752,.785),(.058,.192,.862,.895),(.325,.367,.695,.77)):
            k=((x-(a+b)/2)/((b-a)/2))**4+((y-(c_+d)/2)/((d-c_)/2))**4<1;A[k]=np.array((.50,.55,.55))**2.2*1.0
        fin('baskets',A,Hh,'bask062_n',X,.0003)
    np.savez_compressed(f'cuit_{n}.npz',X=X.astype('f2'),N=NN.astype('f2'))
if __name__=='__main__':go(sys.argv[1])
