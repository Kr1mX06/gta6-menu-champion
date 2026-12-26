# 27/12 : casquette 008 comme FN9888, requin TN sur modele a lacets 062, chaussettes Nike
from uni import *
from logos import badge
BLANC=hx('F4F4F3')
def casq():
    ms=D('e9d7cd77b79e85ae');X,NN,J=cuire(ms,1024);A,H=vide(BLANC);P=np.concatenate([m['P'] for m in ms]);lo,hi=P.min(0),P.max(0);h=hi[1]-lo[1]
    print('virgule',pose(A,H,X,NN,swoosh(),(0,hi[1]-.20*h,.075),((1,0,0),(0,.8,-.6)),.052,(0,.6,.8),rot=8));print('badge',pose(A,H,X,NN,badge(),(0,hi[1]-.42*h,lo[2]+.07),((-1,0,0),(0,1,0)),.038,(0,0,-1)));sauve('f_casquette',A,512)
def droit(ms):return [{**m,'F':m['F'][(m['P'][m['F']][...,0]>0).all(1)]} for m in ms]
def requin():
    ms=droit(D('cf3d6947ec1e613a'));X,NN,J=cuire(ms,1024);P=np.concatenate([m['P'][np.unique(m['F'])] for m in ms if len(m['F'])]);lo,hi=P.min(0),P.max(0);print('062',lo.round(3),hi.round(3));A,H=vide(hx('F4F4F6'))
    x,y,z=(np.nan_to_num(X[...,i],nan=9) for i in range(3));ok=~np.isnan(X[...,0]);mx=.5*(lo[0]+hi[0]);y0=lo[1]
    # semelle : jusqu'a 2,9 cm au talon, 2,2 cm devant
    ys=y0+np.interp(z,[lo[2],.02,hi[2]],[.034,.027,.022]);sem=ok&(y<ys);tige=ok&~sem&(y<-.80);bas=mx
    A[sem]=hx('E9EAEE');A[sem&(np.abs(y-ys)<.0016)]=hx('C9CAD6')
    t=(y-y0-.03)/.09;f=z+.030*np.sin(t*4.2-.6)+.035*t;per=.021;q=np.abs((f/per)%1-.5)*per
    col=(y<np.interp(z,[lo[2],-.09,-.04,.02,.05,hi[2]],[-.900,-.905,-.925,-.905,-.895,-.94]));T=tige&(z<.135)&col
    w=np.where(T,np.exp(-((.0105-q)/.0011)**2),0);A*=(1-.24*w)[...,None]
    g=np.clip((.055-z)/.14,0,1)[...,None];lav=T&(((f/(2*per))%1)<.45);A=np.where(lav[...,None],A*(1-g*(1-np.array((.80,.80,.95)))),A).astype('f4')
    # pare-boue bas de tige, gris lavande tres clair
    pb=T&(y<ys+.012);A[pb]*=np.array((.93,.93,.965))
    # bulles : parois rentrantes de la fenetre du modele + fenetres peintes a l'avant
    for c,l,hh in((-.058,.054,.0135),(.055,.022,.007),(.085,.022,.007)):
        k=sem&(np.abs(z-c)<l/2)&(np.abs(y-(y0+.0145))<hh/2)&(np.abs(NN[...,0])>.45);A[k]=hx('B9C3CC');b=sem&(np.abs(z-c)<l/2+.0018)&(np.abs(y-(y0+.0145))<hh/2+.0018)&(np.abs(NN[...,0])>.45)&~k;A[b]=hx('8F98A6')
    X2=X.copy();X2[...,0]=mx+np.abs(np.nan_to_num(X[...,0],nan=9)-mx);print('virgule',pose(A,H,X2,np.abs(NN),swoosh((178,181,222),(122,125,178)),(mx+.04,-.957,.045),((0,0,-1),(0,1,0)),.050,(1,0,0),rot=16,m=T));print('badge',pose(A,H,X,NN,badge(),(mx,-.930,lo[2]+.006),((-1,0,0),(0,1,0)),.026,(0,0,-1)))
    # chaussette du modele : blanche, petite virgule
    ch=ok&(y>-.885)&~T;A[ch]=hx('F4F4F4');sauve('f_requin',A,1024)
def chaus():
    ms=droit(D('3bded2e1b6d3eb47'));X,NN,J=cuire(ms,1024);A,H=vide(hx('F4F4F3'));P=np.concatenate([m['P'][np.unique(m['F'])] for m in ms if len(m['F'])]);lo,hi=P.min(0),P.max(0);mx=.5*(lo[0]+hi[0]);print('chaussette',lo.round(3),hi.round(3));yy=np.nan_to_num(X[...,1],nan=-9)
    a=np.arctan2(X[...,0]-mx,X[...,2]+.055);c=.5+.5*np.cos(np.nan_to_num(a)*58);k=yy>-.93;A[k]*=(1-.10*c[k]**3)[...,None]
    X2=X.copy();X2[...,0]=mx+np.abs(X[...,0]-mx);print(pose(A,H,X2,np.abs(NN),swoosh((20,20,24),None),(mx+.04,-.888,-.055),((0,0,-1),(0,1,0)),.026,(1,0,0),rot=14));sauve('f_chaussette',A,512)
if __name__=='__main__':casq();requin();chaus()
