# requin : photo AJ2029-100 redressee (choix/ref2.png) plaquee sur modele 017
from uni import *
from logos import badge
from peint import SG
from PIL import ImageFilter
from tn import droit,MOD
import sys
MOD=sys.argv[1] if len(sys.argv)>1 else MOD;NOM=sys.argv[2] if len(sys.argv)>2 else 't';Q=int(sys.argv[3]) if len(sys.argv)>3 else 2048
im=I.open('../choix/ref2.png').convert('RGB');F0=np.asarray(im).astype('f4')/255
# contours releves sur la photo : bas de semelle, haut de chaussure (chaussure de devant)
BX=[205,232,300,400,520,640,760,860,930,1000,1090,1180,1290,1345,1420,1500,1530];BY=[930,985,1024,1064,1088,1094,1086,1062,990,962,985,1006,994,972,964,948,940]
TX=[205,235,330,440,530,620,740,880,1000,1060,1110,1160,1230,1290,1340,1380,1420,1450,1480,1530];TY=[880,835,797,775,752,712,655,588,540,520,540,565,582,578,530,446,446,446,446,446]
ms=droit(D(MOD));X,NN,J=cuire(ms,Q);ok=~np.isnan(X[...,0]);x,y,z=(np.nan_to_num(X[...,i],nan=9) for i in range(3));P=np.concatenate([m['P'][np.unique(m['F'])] for m in ms if len(m['F'])]);lo,hi=P.min(0),P.max(0);h=y-lo[1];mx=.5*(lo[0]+hi[0])
CH=np.zeros((Q,Q),bool);CH[:,int(.892*Q):]=True;pied=ok&(CH|((np.hypot(x-mx,(z+.055)*.85)<.047)&(h>.055)&(MOD=='cd1ff3df9b11724f')))
zs=np.linspace(lo[2],hi[2],64);COL={'cd1ff3df9b11724f':[.122,.124,.100,.088,.104,.122,.124],'c6ce5462b7013ec3':[.104,.107,.096,.088,.100,.119,.126]}
if MOD in COL:col=np.interp(zs,[-.137,-.120,-.095,-.06,-.02,.005,.03],COL[MOD])
else:
    col=[]
    for q in zs:
        r=P[(abs(P[:,2]-q)<.014)&((np.hypot(P[:,0]-mx,(P[:,2]+.055)*.9)>.049))];col.append(min(r[:,1].max()-lo[1],.132) if len(r) else .1)
V=[]
for i,q in enumerate(zs):
    if q<.03:V.append(col[i]);continue
    r=P[(abs(P[:,2]-q)<.012)];V.append(r[:,1].max()-lo[1])
V=np.convolve(np.pad(V,2,'edge'),np.ones(5)/5,'valid');print('profil',[round(float(v),3) for v in V[::8]])
u=np.clip((hi[2]-z)/(hi[2]-lo[2]),0,1);p0=212+u*(1530-212);Vz=np.interp(z,zs,V);t=np.clip(h/Vz,0,1);b=np.interp(p0,BX,BY);a=np.interp(p0,TX,TY);py=(b-10)+((a+12)-(b-10))*t;fin_=np.interp(py,[440,470,560,620,700,765,790,830,900,940],[1385,1412,1436,1446,1462,1474,1500,1512,1514,1500]);px=212+u*(fin_-212);px=np.where(u<.55,p0,p0+(px-p0)*np.clip((u-.55)/.35,0,1))
def pris(G,px,py):
    x0=np.clip(px,0,G.shape[1]-2);y0=np.clip(py,0,G.shape[0]-2);i=y0.astype(int);j=x0.astype(int);fx=(x0-j)[...,None];fy=(y0-i)[...,None];return (G[i,j]*(1-fx)+G[i,j+1]*fx)*(1-fy)+(G[i+1,j]*(1-fx)+G[i+1,j+1]*fx)*fy
C=pris(F0,px,py)
# eclairage de la photo retire en douceur, blanc remonte, lavande et coutures renforcees
f2=np.asarray(im.filter(ImageFilter.GaussianBlur(38))).astype('f4')/255;L0=pris(f2,px,py).mean(-1,keepdims=True);lum=C.mean(-1,keepdims=True)
C=C*np.clip(.90/np.maximum(L0,.72),.95,1.22);m=C.mean(-1,keepdims=True);C=m+(C-m)*np.array((1.12,1.12,1.0));C=np.clip(.93+(C-.90)*1.22,0,1)
som=np.clip(1-h/.004,0,1)[...,None]*(np.abs(NN[...,1:2])>.6);C=C*(1-som)+.86*som
lac=ok&(np.abs(x-mx)<np.interp(z,[-.01,.03,.09,.11],[.026,.022,.016,0]))&(z>-.02)&(z<.11)&(h>.06);C[lac]=C[lac]*.25+.75*np.array((.965,.966,.975));C[pied|(ok&(h>Vz+.003)&(z<.06))]=(.955,.957,.965);co=ok&(z<.012)&(t>.90)&~pied;C[co]=(.930,.938,.968);ar=np.clip((-NN[...,2]-.45)/.25,0,1);pil=np.exp(-((np.abs(x-mx)-.0165)/.0016)**6)*ar*ok*(h<.036)*(h>.004);C[...]=C*(1-pil[...,None])+.94*pil[...,None]
if MOD!='cd1ff3df9b11724f':ti=ok&~pied&(np.abs(x-mx)<.0135)&(z<lo[2]+.022)&(h>.052)&(h<.100);C[ti]=(.945,.949,.968)
A=np.full((Q,Q,3),.95,'f4');A[ok]=C[ok];A=(A**2.2).astype('f4');H=np.zeros((Q,Q),'f4');print('badge',pose(A,H,X,NN,badge(),(mx,lo[1]+.090,lo[2]+.008),((-1,0,0),(0,1,0)),.030,(0,0,-1),m=~pied));TT=ok&(z>-.005)&(z<.035)&(np.abs(x-mx)<.022)&(h>Vz-.012);
if TT.any():
    zc=float(np.median(z[TT]));hc=float(np.median(h[TT]));print('languette',round(zc,3),round(hc,3),pose(A,H,X,NN,badge(),(mx,lo[1]+hc-.004,zc+.004),((1,0,0),(0,.75,-.66)),.027,(0,.6,.8),m=~pied))
sauve(NOM+'_requin',A,1024)
# relief : coutures et vitres en creux, d'apres ecart local de lumiere
g=np.asarray(im.convert('L').filter(ImageFilter.GaussianBlur(1.2))).astype('f4')/255;gf=np.asarray(im.convert('L').filter(ImageFilter.GaussianBlur(14))).astype('f4')/255;R=pris(np.clip((g-gf),-.45,.12)[...,None],px,py)[...,0]*.0042;R[~ok|pied|lac]=0
from tn import relief as rel
rel(R.astype('f4'),X,ok);import shutil;shutil.copy('../tenue_blanche/h_relief.png',f'../tenue_blanche/{NOM}_relief.png')
