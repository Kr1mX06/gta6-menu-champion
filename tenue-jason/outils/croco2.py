# crocodile brode : trace officiel (photos/croco_officiel.png) + fils, contour, bord blanc. couleurs de la tenue gardees
import numpy as np
from PIL import Image as I,ImageFilter as Fi,ImageChops as Ch
def flou(a,s):return np.asarray(I.fromarray((np.clip(a,0,1)*255).astype('u1')).filter(Fi.GaussianBlur(s))).astype('f4')/255
def gros(m,r):                                   # dilatation ronde par flou + seuil
    x=m.astype('f4')
    for _ in range(max(1,round(r/6))):x=(flou(x,6)>.16).astype('f4')
    return x>.5
def brode(L=1100):
    r=3840/1211;q=I.open('../photos/croco_officiel.png').convert('RGBA').crop((int(890*r),int(239*r),int(1210*r),int(443*r)));a=np.asarray(q).astype(int);al=a[...,3]>127
    ys,xs=np.nonzero(al);q=q.crop((xs.min(),ys.min(),xs.max()+1,ys.max()+1));e=L/q.width;q=q.resize((L,round(q.height*e)),I.LANCZOS);M=70;c=I.new('RGBA',(q.width+2*M,q.height+2*M));c.paste(q,(M,M));a=np.asarray(c).astype('f4')/255
    al=a[...,3]>.5;rouge=al&(a[...,0]>.5);vert=al&~rouge;h,w=al.shape;yy,xx=np.mgrid[0:h,0:w].astype('f4')
    # interieur plein : ecailles (petits trous) rebouches, gardees comme fils sombres
    plein=gros(al,14);inv=I.fromarray(((~al)*255).astype('u1')).convert('L')
    from PIL import ImageDraw
    f=inv.copy();ImageDraw.floodfill(f,(0,0),128);ff=np.asarray(f);trous=ff==255      # trous fermes = ecailles, oeil
    corps=vert|(trous&(xx<.66*w));oeil=trous&(xx>=.66*w)
    # fils droits, sens par zone (corps, queue, tete), un ton leger par fil
    d=sum(flou(corps.astype('f4'),s) for s in(10,22,45))/3;T=24.;rng=np.random.default_rng(3);tn=rng.uniform(-1,1,400)
    def fils(deg):
        t=np.radians(deg);p=(xx*np.cos(t)+yy*np.sin(t))/T+40;i=np.floor(p).astype(int)%400;u=p-np.floor(p);return np.clip(np.sin(np.pi*u)**.7,0,1),tn[i]
    F1,B1=fils(20);F2,B2=fils(62);F3,B3=fils(-18);zq=np.clip((.42*h-yy)/20,0,1)*(xx<.70*w);zt=np.clip((xx-.63*w)/20,0,1)
    fil=F1*(1-zq)+F2*zq;fil=fil*(1-zt)+F3*zt;br=B1*(1-zq)+B2*zq;br=br*(1-zt)+B3*zt
    lum=flou((d-flou(d,30))*2+.5,3);V=np.array((0,58,40),'f4')/255;V2=np.array((14,120,82),'f4')/255;V0=np.array((0,34,26),'f4')/255
    img=np.empty((h,w,3),'f4');img[:]=(.933,.945,.933);bord=.5+.5*np.cos(2*np.pi*(xx*.7+yy*.7)/15);img*=(1-.09*bord)[...,None]
    base=gros(al|trous,40)
    gx=np.gradient(flou(corps.astype('f4'),16),axis=0);vol=np.clip(gx*14,-.35,.35);k=np.clip(.18+.70*fil+.09*br+vol*.6,0,1.15)[...,None];g=V*(1-k)+V2*k;img[corps]=np.clip(g,0,1)[corps]
    ec=trous&(xx<.66*w);ec=flou(ec.astype('f4'),2.2)[...,None];img=np.where(corps[...,None],img*(1-ec*.9)+V0*ec*.9,img)          # ecailles : points sombres
    R=np.array((196,42,52),'f4')/255;fr=(.74+.36*fils(75)[0])[...,None];img=np.where(rouge[...,None],R*fr,img)
    img[oeil]=(.95,.95,.92)
    # contour sombre brode, a l'interieur du trace
    b=np.clip((flou((corps|rouge|oeil).astype('f4'),6)-.5)*2,0,1);ct=(np.exp(-(b/.72)**4)*(corps))[...,None];img=img*(1-ct*.92)+V0*ct*.92
    # ombre du corps sur l'ecusson
    o=np.clip(flou(al.astype('f4'),9)*1.3,0,1)*(~(al|trous));img*=(1-.30*o)[...,None]
    A=flou(base.astype('f4'),2.5);return I.fromarray((np.dstack([np.clip(img,0,1),A])*255).astype('u1'))
if __name__=='__main__':
    k=brode();k.save('../choix/croco2.png');a_=np.asarray(k).astype(int);g_=(a_[...,1]>a_[...,0]+25)&(a_[...,3]>200);print(k.size,'vert moyen',a_[g_][:,:3].mean(0).round());o=I.new('RGB',(1500,900),(22,48,90));o.paste(k.resize((960,int(960*k.height/k.width)),I.LANCZOS),(20,20),k.resize((960,int(960*k.height/k.width)),I.LANCZOS))
    for i,t in enumerate((44,88,176)):
        s=k.resize((t,int(t*k.height/k.width)),I.LANCZOS);f=I.new('RGB',s.size,(22,48,90));f.paste(s,(0,0),s);o.paste(f.resize((440,int(440*s.height/s.width)),I.BICUBIC),(1030,10+i*290))
    o.save('../choix/croco2_vue.png')
