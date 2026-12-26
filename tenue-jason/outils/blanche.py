# images blanches : veste 3CE8C9BC, pantalon 3A96E69F, baskets F808CA61, casquette 50F04C46 -> ../tenue_blanche
import peint;from peint import *
import sys
S_='../tenue_blanche/';MO={'veste':'9fca452946812ac5','pantalon':'ba5f33d460d35c44','baskets':'b4a9155293cbe54c','casquette':'09382bd8ac627e35'};IM={'veste':'4e7b7190322c28cc','pantalon':'ebf709c8b06a7875','baskets':'aa8dd0f56b218ba2','casquette':'ecd64ba79b649cf7'}
def mod(n):return charge((glob.glob(f'../candidats/{MO[n]}/*.gltf')+glob.glob(f'../modeles/{MO[n]}/*.gltf'))[0])[1]
def ori(n):return np.asarray(Image.open(f'../candidats/img_{IM[n]}.png').convert('RGB').resize((1024,1024),Image.BICUBIC)).astype('f4')/255
def droit(ms):
    o=[]
    for m in ms:
        k=(m['P'][m['F']][:,:,0]>0).all(1)
        if k.any():o.append({**m,'F':m['F'][k]})
    return o
flou=lambda a,r:np.asarray(Image.fromarray((np.clip(a,0,1)*255).astype('u1')).filter(ImageFilter.GaussianBlur(r))).astype('f4')/255
def sauve(n,A,t):Image.fromarray((np.clip(A,0,1)**(1/2.2)*255+.5).astype('u1')).resize((t,t),Image.LANCZOS).save(S_+n+'.png')
def go(n):
    peint.N=1024;ms=mod(n);ms=droit(ms) if n=='baskets' else ms;X,NN,J=cuire(ms,1024);O=ori(n);H=np.zeros((1024,1024),'f4');P=np.concatenate([m['P'] for m in ms]);lo,hi=P.min(0),P.max(0);y,x=np.mgrid[0:1024,0:1024]/1024;L=O.mean(-1)
    if n=='veste':
        A=base(X,(.945,.948,.955));d=np.clip((L-flou(L,14))*.45,-.035,.02);d[flou((L<.2).astype('f4'),6)>.05]=0;A*=(1+d)[...,None]
        z=(np.abs(x-.263)<.006)&(y>.60)&(y<.90);A[z]*=.80
        print(pose(A,H,X,NN,croco(),(.105,.400,.12),((1,0,0),(0,1,0)),.040,(0,0,1)));sauve(n,A,1024)
    if n=='pantalon':
        A=base(X,(.945,.948,.955));b=(L>.6)&(y>.08)
        for a,c in((.215,.345),(.645,.775)):A[(x>a)&(x<c)&(y>.07)]*=np.array((.90,.905,.915))
        for e in(.215,.345,.645,.775):A[(np.abs(x-e)<.0025)&(y>.07)]*=.80
        print(pose(A,H,X,NN,croco(),(-.133,hi[1]-.265*(hi[1]-lo[1]),.075),((.8,0,.6),(0,1,0)),.066,(-.6,0,.8)));sauve(n,A,512)
    if n=='baskets':
        A=base(X,(.95,.952,.965));cx=X[...,0];yy=X[...,1];zz=X[...,2];mx=.5*(np.nanpercentile(cx,1)+np.nanpercentile(cx,99));bas=x<.165;nr=L<.3
        det=np.clip((L-flou(L,10))*.0,0,0)
        A[bas&nr]=np.array((.80,.82,.85))**2.2
        fen=bas&nr&((x<.055)|(x>.103));A[fen]=np.array((.80,.85,.87))**2.2
        ch=x>.90;st=(x>.765)&(x<.90)&(y<.56);sem=(x>.70)&(x<.90)&(y>.50)&nr;A[sem]=np.array((.86,.87,.89))**2.2
        tige=(x>.165)&(x<.765)&(y<.90)&(yy>-.995);lan=(x>.31)&(x<.59)&(y<.60)&nr&(np.abs(x-.45)<.135)
        sx=cx-mx;t=(yy+.99)/.09;f=zz+.030*np.sin(t*4.2-.6)+.035*t;per=.021;q=np.abs((f/per)%1-.5)*per
        T=tige&~lan&(zz<.135);z=np.where(T,.0105-q,np.nan);k=np.exp(-(z/.0011)**2);k[np.isnan(k)]=0;A*=(1-.22*k)[...,None]
        g=np.clip((.045-zz)/.12,0,1)[...,None];lav=T&(((f/(2*per))%1)<.42);A=np.where(lav[...,None],A*(1-g*(1-np.array((.86,.86,.965)))),A).astype('f4')
        A[lan]*=np.array((.90,.90,.93))
        X2=X.copy();X2[...,0]=mx+np.abs(sx);n2=np.abs(NN);print('swoosh',pose(A,H,X2,n2,swoosh((186,188,222),(130,132,178)),(mx+.04,-.945,.010),((0,0,-1),(0,1,0)),.046,(1,0,0),rot=14,m=tige))
        print('badge',pose(A,H,X,NN,badge(),(mx,-.918,lo[2]+.004),((-1,0,0),(0,1,0)),.024,(0,0,-1)))
        sauve(n,A,512)
    if n=='casquette':
        w,h=(hi-lo)[:2];A=np.ones((1024,1024,3),'f4');print(pose(A,H,X,NN,swoosh((0,0,0),None),(0,hi[1]-.21*h,.075),((1,0,0),(0,.8,-.6)),.32*w,(0,.6,.8)))
        bd=np.asarray(badge()).copy();print(pose(A,H,X,NN,Image.fromarray(bd),(0,hi[1]-.44*h,-.085),((-1,0,0),(0,1,0)),.33*w,(0,0,-1)))
        A=np.asarray(Image.fromarray((np.clip(A,0,1)**(1/2.2)*255).astype('u1')).resize((512,512),Image.LANCZOS))/255.;l=A.mean(-1);r=(A[...,0]>.6)&(A[...,1]<.45);k=(l<.5)&~r
        m0=np.asarray(Image.open(f'../candidats/img_{IM[n]}.png').convert('RGB')).astype('f4')/255
        for nm,c in(('B',2),('R',0)):
            M=m0.copy();rw=np.clip((A[...,0]-A[...,1]-.15)/.5,0,1);kw=np.clip((.93-l)/.6,0,1)*(1-rw);M[...,c]=1-np.clip(rw+kw,0,1);M[...,2-c]=rw;Image.fromarray((M*255).astype('u1')).save(S_+f'casquette_zone{nm}.png')
if __name__=="__main__":
    for n in sys.argv[1:]:print(n);go(n)
