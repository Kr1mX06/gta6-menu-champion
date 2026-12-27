# 27/12 matin : crocodile brode (croco2) filtre au pixel. veste en 2048 (l_veste_2k) + secours 1024 (l_veste), pantalon 1024 (l_pantalon). place et tailles inchangees
import sys,peint
s=open('peint.py',encoding='utf8').read()
import uni3,uni
from uni import *
from uni3 import arc_lacoste
K=I.open('../choix/croco2.png');ECH=1240/1100;CORPS=296/360     # ancien corps = 296/360 de sa toile
def pose2(A,H,X,NN,im,c,ax,larg,face,m=None):
    r,u=map(np.array,ax);r=r/np.linalg.norm(r);d=X-np.array(c);U=d@r/larg+.5;Vv=.5*im.height/im.width-d@u/larg;k=(U>.002)&(U<.998)&(Vv>.002)&(Vv<im.height/im.width-.002)&(NN@np.array(face)>.25)&(np.abs(d@np.array(face))<.13)
    g=np.hypot(np.gradient(U,axis=1),np.gradient(U,axis=0));t=float(1/np.nanmedian(g[k]));w=max(24,round(t*1.25));p=im.resize((w,round(w*im.height/im.width)),I.LANCZOS);q=np.asarray(p).astype('f4')/255;al=q[...,3:];q=np.dstack([q[...,:3]**2.2*al,al])
    x=U[k]*w-.5;y=Vv[k]*w-.5;x=np.clip(x,0,p.width-1.001);y=np.clip(y,0,p.height-1.001);i=y.astype(int);j=x.astype(int);fx=(x-j)[:,None];fy=(y-i)[:,None];v=(q[i,j]*(1-fx)+q[i,j+1]*fx)*(1-fy)+(q[i+1,j]*(1-fx)+q[i+1,j+1]*fx)*fy
    A[k]=A[k]*(1-v[:,3:])+v[:,:3];print('   texels de large',round(t),'cible',round(t/ECH*1.0),'corps');return int(k.sum())
def dos(k=3):
    im=arc_lacoste(k);W=1000;y0=int(352*k);a=np.asarray(im).copy();a[y0:]=0;im=I.fromarray(a);L=250*CORPS*ECH;c=K.resize((round(L*k),round(L*k*K.height/K.width)),I.LANCZOS);im.alpha_composite(c,(round((W/2+3*250/360)*k-c.width/2),round((355+121*250/360)*k-c.height/2)));return im
def veste(N,nom):
    ms=D('36529b073df3de94');X,NN,J=cuire2(ms,N);Z=np.asarray(I.open('../candidats/img_0abaf107f8e5ab42.png').convert('RGB').resize((N,N),I.BICUBIC))/255.;w=np.clip((Z[...,:1]-.25)/.5,0,1);A=(BLEU*(1-w)+CLAIR*w).astype('f4')
    print(nom,pose2(A,None,X,NN,K,(.105,.442,.13),((1,0,0),(0,1,0)),.052*CORPS*ECH,(0,0,1)),pose2(A,None,X,NN,dos(),(0,.400,-.10),((-1,0,0),(0,1,0)),.270,(0,0,-1)));sauve(nom,A,N)
e={'__name__':'p2'};exec(compile(s.replace('>600000','>6000000'),'peint2','exec'),e);cuire2=e['cuire']
if __name__=='__main__':
    a=sys.argv[1]
    if a=='v2':veste(2048,'l_veste_2k')
    if a=='v1':veste(1024,'l_veste')
    if a=='p':
        t=open('uni.py',encoding='utf8').read();i=t.index('def pantalon(w)');j=t.index('def tn()',i);b=t[i:j].replace("abs(P[:,1]+.70)<.03","abs(P[:,1]+.215)<.03").replace("pose(A,H,X,NN,CR,(.150,-.70,zf-.012),((1,0,0),(0,1,0)),.060,(0,0,1))","pose2(A,H,X,NN,K,(-.135,-.215,zf-.03),((1,0,0),(0,1,0)),.052*CORPS*ECH,(0,0,1))").replace("'uni_pantalon'","'l_pantalon'");assert 'pose2' in b and 'l_pantalon' in b;g=dict(globals());exec(b,g);g['pantalon'](.013946943)
