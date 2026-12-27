# requin TN fidele a la photo AJ2029-100 sur modele 017 (basse, lacets, cotes lisses)
from uni import *
from logos import badge
from peint import SG
MOD='cd1ff3df9b11724f';QN=2048   # dessine 2 fois plus fin puis reduit : bords nets
def droit(ms):return [{**m,'F':m['F'][(m['P'][m['F']][...,0]>0).all(1)]} for m in ms]
def relief(R,X,ok):
    from PIL import ImageFilter
    # pente du relief le long des axes de l'image, en metres par texel ; fond : bosse generale d'origine floutee
    du=np.linalg.norm(np.nan_to_num(np.roll(X,-1,1)-X,nan=1),axis=-1);dv=np.linalg.norm(np.nan_to_num(np.roll(X,-1,0)-X,nan=1),axis=-1);du=np.clip(du,5e-5,3e-4);dv=np.clip(dv,5e-5,3e-4)
    F_=R.copy();ke=(.06,.24,.4,.24,.06)
    for ax in(0,1):F_=sum(k_*np.roll(F_,j-2,ax) for j,k_ in enumerate(ke))
    gx=(np.roll(F_,-1,1)-np.roll(F_,1,1))/(2*du);gy=(np.roll(F_,-1,0)-np.roll(F_,1,0))/(2*dv);gx[~ok]=gy[~ok]=0
    o=np.asarray(I.open('../candidats/pc_2876.png').convert('RGB').filter(ImageFilter.GaussianBlur(9)).resize(X.shape[:2],I.BICUBIC)).astype('f4')/127.5-1
    nx=np.clip(o[...,0]*.45-gx,-.9,.9);ny=np.clip(o[...,1]*.55-gy*SG,-.9,.9);b=np.sqrt(np.clip(1-nx*nx-ny*ny,0,1));I.fromarray(((np.stack([nx,ny,b],-1)+1)*127.5).round().astype('u1')).resize((512,512),I.LANCZOS).save('../tenue_blanche/h_relief.png')
def tn_():
    ms=droit(D(MOD));X,NN,J=cuire(ms,QN);P=np.concatenate([m['P'][np.unique(m['F'])] for m in ms if len(m['F'])]);lo,hi=P.min(0),P.max(0);print('017',lo.round(3),hi.round(3));A=np.empty((QN,QN,3),'f4');A[:]=hx('F6F6F8');H=np.zeros((QN,QN),'f4')
    def mx_(m,c):
        m=np.clip(m,0,1)[...,None].astype('f4');A[:]=A*(1-m)+hx(c)*m
    ok=~np.isnan(X[...,0]);x,y,z=(np.nan_to_num(X[...,i],nan=9) for i in range(3));y0=lo[1];h=y-y0;mx=.5*(lo[0]+hi[0]);cote=np.abs(NN[...,0]);s=lambda v:1/(1+np.exp(-np.clip(v,-40,40)))
    sem=np.interp(z,[-.135,-.10,-.05,-.01,.03,.08,.13,.18],[.040,.037,.033,.030,.028,.026,.027,.034]);S=ok&(h<sem);col=np.interp(z,[-.135,-.10,-.06,-.02,.02,.05,.08],[.128,.112,.092,.100,.118,.126,.13]);T=ok&~S&(h<col)
    # --- tige : bandes en S qui montent de la semelle aux lacets, tissu lavande entre elles
    t=np.clip((h-sem)/np.maximum(col-sem,.03),0,1);f=z+.013*np.sin(t*5.2-1.2)-.030*t+.020*t*t;per=.0235;k=((f+.2)/per)%1;d=np.abs(k-.5)*per          # d=0 : axe de bande
    larg=.0026+.0016*(1-t);b=s((larg-d)/.00035);avant=np.clip((z-.095)/.05,0,1);fond=np.clip(.12+.78*t-.75*avant-.25*(z>.04)*np.clip((z-.04)/.06,0,1),.06,.95)[...,None]
    mail=1-.05*(((np.floor(h/.0011)+np.floor(z/.0011))%2)[...,None]);C=(1-fond)*hx('F1F1F7')+fond*hx('D3D5EC');C=C*mail
    omb=np.exp(-((d-larg-.0007)/.0007)**2)[...,None];C=C*(1-.42*omb)+hx('A3A6CC')*.42*omb;C=C*(1-b[...,None])+hx('FAFAFC')*b[...,None];A[T]=C[T]
    # garde-boue avant et bande basse, lisses
    g=np.interp(z,[-.135,.06,.12,.155,.18],[.0055,.0050,.0055,.0075,.010]);B=T&(h-sem<g);A[B]=hx('F3F3F8');mx_(np.exp(-((h-sem-g)/.0006)**2)*T*.8,'B4B7D6')
    # talon : contrefort
    q=T&(z<-.112);A[q]=((1-.5)*hx('F4F4F9')+.5*hx('E2E3F2'))
    pied=ok&(np.hypot(x-mx,(z+.055)*.85)<.047)&(h>.055)
    # --- semelle : blanche, ombrages doux
    A[S]=hx('F6F6F7');mx_(np.exp(-((h-sem)/.0010)**2)*ok*.75,'A9ACC6');mx_(S*np.clip((.012-h)/.012,0,1)*.35,'C9CBD6');mx_(np.exp(-((h-sem+.0075)/.0007)**2)*S*(z<.13)*.45,'C2C5D2')
    cr=S*s((.0055-h)/.0003);mx_(cr*.6,'D5D7DE');mx_(cr*np.exp(-((((z+.2)/.0135)%1-.5)/.10)**2)*.75,'9A9EAE')
    Lz=S*np.clip((cote-.30)/.2,0,1)
    def ell(c,hc,a,bb,p=2.,inc=0.):
        zz,hh=z-c,h-hc;return np.abs((zz+inc*hh)/a)**p+np.abs(hh/bb)**p
    def bulle(c,hc,a,bb,p,bord,inc=0.,sep=0):
        e=ell(c,hc,a,bb,p,inc)**(1/p);w=.55*.0006/bb;m=lambda lim:s((lim-e)/w)*Lz                      # e : 1 = bord de vitre
        mx_(m(bord*1.10)*.55,'B9BDCB');mx_(m(bord),'FCFCFD');mx_(np.exp(-((e-bord*.985)/.05)**2)*Lz*.35,'C4C7D3')       # bourrelet blanc moule
        mx_(m(1.13)*.9,'9CA2B0');v=np.clip((h-hc)/bb*.5+.5,0,1)[...,None];vit=(1-v)*hx('DCE8E8')+v*hx('74868B');k=(m(1.0))[...,None];A[:]=A*(1-k)+vit*k      # vitre : sombre en haut, claire en bas
        mx_(m(.80)*np.exp(-((h-hc-bb*.42)/(bb*.16))**2)*.85,'EEF6F6');mx_(m(.92)*np.exp(-((h-hc+bb*.62)/(bb*.20))**2)*.55,'FFFFFF')             # reflets
        if sep:mx_(m(1.0)*np.exp(-((z-c+inc*(h-hc))/.0013)**4),'F7F8F9')
    # arche : creux gris clair qui descend entre bulles, comme photo
    u_=(z-.013)/.036;haut_=.0045+.0190*np.clip(1-np.abs(u_)**2.2,0,1);mx_(Lz*(np.abs(u_)<1.02)*s((haut_-h)/.0005),'CBD0D9');mx_(Lz*(np.abs(u_)<1.02)*np.exp(-((haut_-h)/.0008)**2)*.7,'9EA3B2');mx_(Lz*(np.abs(u_)<.8)*s((haut_*.42-h)/.0008)*.8,'8D93A3')
    bulle(-.104,.0215,.0170,.0072,3.6,1.42);bulle(-.052,.0195,.0078,.0092,2.3,1.62,0,1);bulle(.071,.0160,.0098,.0046,2.6,1.50,.35);bulle(.103,.0160,.0098,.0046,2.6,1.50,.35)
    # relief en metres : bandes et bourrelets sortis, fenetres creusees
    R=np.zeros((QN,QN),'f4');R[T]=(b*.0014)[T];R[B]=.0010;R[q]=.0010;R[pied]=0
    for c_,hc,a_,bb,p_ in((-.104,.0215,.0170,.0072,3.6),(-.052,.0195,.0078,.0092,2.3),(.071,.0160,.0098,.0046,2.6),(.103,.0160,.0098,.0046,2.6)):
        e_=ell(c_,hc,a_,bb,p_)**(1/p_);R+=(-.0020*s((1-e_)*14)+.0012*np.exp(-((e_-1.28)/.16)**2))*Lz
    R-=.0016*Lz*(np.abs(u_)<1.0)*s((haut_-h)/.0008);relief(R,X,ok)
    # logos
    X2=X.copy();X2[...,0]=mx+np.abs(x-mx);X2[~ok]=np.nan;sw=I.fromarray(np.asarray(swoosh((176,180,222),(122,126,180))));print('virgule',pose(A,H,X2,np.abs(NN),sw,(mx+.04,y0+.066,.012),((0,0,-1),(0,1,0)),.058,(1,0,0),rot=10,m=T))
    print('badge',pose(A,H,X,NN,badge(),(mx,y0+.086,lo[2]+.008),((-1,0,0),(0,1,0)),.032,(0,0,-1)))
    A[pied]=hx('F6F6F7');lac=ok&~S&(np.abs(x-mx)<np.interp(z,[-.01,.03,.09,.11],[.030,.026,.020,0]))&(z>-.02)&(z<.11)&(h>.05);A[lac]=hx('F7F7F9')
    A[ok&(h>=col)]=hx('F6F6F7');sauve('h_requin',A,1024)
if __name__=='__main__':
    tn_();from rendu import *
    c=(np.asarray(I.open('../tenue_blanche/h_requin.png').convert('RGB'))/255.)**2.2
    def tex(m,uv):
        u=np.floor((uv%1)*1024).astype(int)%1024;return c[u[:,1],u[:,0]],None
    Q=droit(D(MOD));ec=lambda r:(np.clip(r/255.,0,1)**.95*255).astype('u1')
    I.fromarray(np.vstack([np.hstack([ec(rend(Q,a,p,760,480,tex=tex,cen=np.array(k),ech=2150)) for a,p,k in v]) for v in(((92,6,(.155,-.955,.022)),(50,14,(.155,-.955,.022))),((-92,6,(.155,-.955,.022)),(-160,10,(.155,-.945,.0))))])).save('../choix/TN.png')
