# tenue unie 26/12 21h45 : veste, pantalon, casquette entierement peints (vraies couleurs). images -> tenue_blanche/uni_*.png
import glob,sys;import peint;from peint import *
from logos import croco,swoosh
from PIL import Image as I,ImageDraw,ImageFont
D=lambda h:charge((glob.glob(f'../candidats/{h}/*.gltf')+glob.glob(f'../modeles/{h}/*.gltf'))[0])[1]
hx=lambda c:np.array([int(c[i:i+2],16)/255 for i in(0,2,4)])**2.2
BLEU=hx('16305A');CLAIR=hx('D9D8D4');Nn=1024;peint.N=Nn
def sauve(n,A,t):I.fromarray((np.clip(A,0,1)**(1/2.2)*255+.5).astype('u1')).resize((t,t),I.LANCZOS).save(f'../tenue_blanche/{n}.png')
def vide(c):A=np.empty((Nn,Nn,3),'f4');A[:]=c;return A,np.zeros((Nn,Nn),'f4')
CR=croco()
def veste():
    X,NN,J=cuire(D('36529b073df3de94'),Nn);A,H=vide(BLEU);Z=np.asarray(I.open('../candidats/img_0abaf107f8e5ab42.png').convert('RGB').resize((Nn,Nn)))/255.
    w=np.clip((Z[...,:1]-.25)/.5,0,1);A=(A*(1-w)+CLAIR*w).astype('f4');k=(Z[...,0]>.6)&(NN[...,0]>.5)
    print('croco veste',pose(A,H,X,NN,CR,(.105,.430,.13),((1,0,0),(0,1,0)),.060,(0,0,1)));sauve('uni_veste',A,1024);return A
def largeur():
    # largeur du trait de manche, en metres : surface / longueur
    ms=D('36529b073df3de94');X,NN,J=cuire(ms,Nn);Z=np.asarray(I.open('../candidats/img_0abaf107f8e5ab42.png').convert('RGB').resize((Nn,Nn)))/255.;k=(Z[...,0]>.5)&~np.isnan(X[...,0])&(X[...,0]>.2)
    dx=np.linalg.norm(np.nan_to_num(X[:,1:]-X[:,:-1]),axis=-1);dy=np.linalg.norm(np.nan_to_num(X[1:]-X[:-1]),axis=-1);a=(np.minimum(dx[1:,:],.01)*np.minimum(dy[:,1:],.01))[k[1:,1:]].sum();P=X[k];L=np.linalg.norm(np.percentile(P,99,axis=0)-np.percentile(P,1,axis=0));print('trait manche',int(k.sum()),'surface',a,'long',L,'large',a/L);return a/L
def pantalon(w):
    ms=D('41fd0cfaba1214be');X,NN,J=cuire(ms,Nn);A,H=vide(BLEU);x,y,z=(np.nan_to_num(X[...,i],nan=9) for i in range(3));ok=~np.isnan(X[...,0])
    P=np.concatenate([m['P'] for m in ms]);T=[]
    for s in(1,-1):
        ys=np.arange(-.90,.12,.02);zc=[]
        for q in ys:
            r=P[(abs(P[:,1]-q)<.03)&(P[:,0]*s>0)]
            if len(r)<4:zc.append(np.nan);continue
            zc.append(.5*(r[:,2].min()+r[:,2].max()))      # milieu avant/arriere = cote de jambe
        zc=np.array(zc);v=~np.isnan(zc);zc=np.interp(ys,ys[v],zc[v]);zc=np.convolve(np.pad(zc,4,'edge'),np.ones(9)/9,'valid')
        k=ok&(x*s>0)&(NN[...,0]*s>.35)&(y<9);d=np.abs(z-np.interp(y,ys,zc))*np.sqrt(1+(np.clip(NN[...,2]/np.maximum(NN[...,0]*s,.35),-2,2))**2)
        g=np.where(k,np.clip((w/2-d)/.0012+.5,0,1),0)[...,None];A=(A*(1-g)+CLAIR*g).astype('f4');T.append(int((g>.5).sum()))
    print('trait jambes',T);r=P[(P[:,0]>.08)&(abs(P[:,1]+.70)<.03)];zf=r[:,2].max()
    print('croco pantalon',pose(A,H,X,NN,CR,(.150,-.70,zf-.012),((1,0,0),(0,1,0)),.060,(0,0,1)));sauve('uni_pantalon',A,1024);return A
def tn():
    k=2;im=I.new('RGBA',(760*k,520*k));d=ImageDraw.Draw(im);f=ImageFont.truetype('C:/Windows/Fonts/ariblk.ttf',330*k);h=ImageFont.truetype('C:/Windows/Fonts/arialbd.ttf',86*k)
    hexa=[(380,10),(735,105),(735,375),(380,505),(25,375),(25,105)];d.polygon([(a*k,b*k) for a,b in hexa],fill=(22,22,26,255));t=[(380+(a-380)*.93,257+(b-257)*.92) for a,b in hexa];d.polygon([(a*k,b*k) for a,b in t],fill=(247,205,60,255))
    d.text((380*k,205*k),'Tn',font=f,fill=(22,22,26,255),anchor='mm');d.text((380*k,408*k),'AIR',font=h,fill=(200,30,40,255),anchor='mm');return im
def casquette():
    ms=D('cfeb8c4c2570b0fc');X,NN,J=cuire(ms,Nn);A,H=vide(hx('EDEBE6'));P=np.concatenate([m['P'] for m in ms]);lo,hi=P.min(0),P.max(0);print('casquette',lo.round(3),hi.round(3));h=hi[1]-lo[1]
    print('Tn dos',pose(A,H,X,NN,tn(),(0,hi[1]-.40*h,-.085),((-1,0,0),(0,1,0)),.085,(0,0,-1)));X2=X.copy();X2[...,0]=np.abs(X[...,0]);N2=np.abs(NN);print('virgules cotes',pose(A,H,X2,N2,swoosh((22,22,26),None),(.082,hi[1]-.46*h,.020),((0,0,-1),(0,1,0)),.055,(1,0,0),rot=14))
    sauve('uni_casquette',A,512);return A
if __name__=='__main__':
    w=largeur();w=w if .006<w<.02 else .011;print('largeur retenue',w);V=veste();B=pantalon(w);C=casquette()
