# botte E8B80B13 (image 092bda94d92cd58e, ttdb_peds_2_3 #230) -> requin TN + chaussette Nike haute
from blanche import *
import peint
peint.N=1024;ms=droit(charge(glob.glob('../candidats/be1efd5c8de2ab04/*.gltf')[0])[1]);X,NN,J=cuire(ms,1024);H=np.zeros((1024,1024),'f4')
x,y,z=X[...,0],X[...,1],X[...,2];haut=np.nan_to_num(y,nan=-9);t=haut>-.90;mx=float(np.nanmean(x[(haut>-.75)]));cz=float(np.nanmean(z[haut>-.75]));bas=np.nanmean(x[haut<-.95]);print('centre',mx,cz,bas,np.nanmin(z),np.nanmax(z))
g=lambda *c:np.array(c,'f4')**2.2
A=base(X,(.95,.952,.965))
# chaussette
col=np.interp(np.nan_to_num(z),[-.135,-.10,-.055,-.01,.035,.06],[-.895,-.905,-.925,-.905,-.878,-.872]);soc=(haut>col)&(np.nan_to_num(z)<.062)
an=np.arctan2(x-mx,z-cz);cote=.5+.5*np.cos(an*58);A[soc]=np.array((.955,.957,.962))**2.2;k=soc&(haut<-.640);A[k]*=(1-.13*cote[k]**3)[...,None];A[soc&(haut>-.640)]*=.985
for q in(-.640,-.622):A[soc&(np.abs(y-q)<.0012)]*=.82
fr=soc&(haut<-.86);A[fr]*=(1-.10*(.5+.5*np.cos((haut[fr]*900))))[...,None]
# chaussure
ch=~soc&(haut>-.992)&(haut<-.5);ta=(y+.99)/.09;f=z+.030*np.sin(ta*4.2-.6)+.035*ta;per=.021;q=np.abs((f/per)%1-.5)*per;T=ch&(np.nan_to_num(z)<.125)&~((np.abs(x-bas)<.021)&(z>.0)&(z<.112))
d=np.where(T,.0105-q,np.nan);w=np.exp(-(d/.0011)**2);w[np.isnan(w)]=0;A*=(1-.22*w)[...,None]
gr=np.clip((.045-z)/.12,0,1)[...,None];lav=T&(((f/(2*per))%1)<.42);A=np.where(lav[...,None],A*(1-gr*(1-np.array((.86,.86,.965)))),A).astype('f4')
bord=(~soc)&(np.abs(haut-col)<.004)&(np.nan_to_num(z)<.062);A[bord]*=.80
la=ch&(np.abs(x-bas)<.021)&(z>.012)&(z<.108);A[la]*=np.array((.93,.93,.95));p=((z-.012)/.0125)%1;A[la&(p<.52)]=g(.985,.985,.99);A[la&((np.abs(p-.0)<.07)|(np.abs(p-.52)<.07))]*=.62;A[ch&(np.abs(np.abs(x-bas)-.021)<.0016)&(z>.005)&(z<.110)]*=.72
ga=ch&(haut<-.972);A[ga]*=np.array((.93,.935,.95))
# semelle : blanche, bulles d'air
se=(haut<=-.992)&(haut>-5);A[se]=g(.94,.945,.955);per2=.048;b=((z+.135)/per2)%1;bu=se&(haut>-1.012)&(haut<-.998)&(b>.16)&(b<.84)&(np.abs(NN[...,1])<.75);A[bu]=g(.52,.60,.60);A[se&(NN[...,1]<-.75)]=g(.80,.82,.85);A[se&(haut<=-1.013)&(NN[...,1]>=-.75)]=g(.82,.84,.87)
sx=x-mx;X2=X.copy();X2[...,0]=mx+np.abs(sx);n2=np.abs(NN)
print('swoosh chaussette',pose(A,H,X2,n2,swoosh((20,20,24),None),(mx+.058,-.700,cz),((0,0,-1),(0,1,0)),.074,(1,0,0),rot=14,m=soc))
X3=X.copy();X3[...,0]=bas+np.abs(x-bas);print('swoosh chaussure',pose(A,H,X3,n2,swoosh((186,188,222),(130,132,178)),(bas+.04,-.945,.020),((0,0,-1),(0,1,0)),.050,(1,0,0),rot=14,m=ch))
print('badge',pose(A,H,X,NN,badge(),(bas,-.925,float(np.nanmin(z))+.004),((-1,0,0),(0,1,0)),.027,(0,0,-1),m=ch))
v=np.isnan(y);A[v]=g(.93,.933,.94);sauve('botte_nike',A,512)
