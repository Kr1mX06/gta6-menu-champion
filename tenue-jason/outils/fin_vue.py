from uni2 import D,np,I,hx
from rendu import *
from PIL import ImageDraw,ImageFont
L=lambda n:(np.asarray(I.open(f'../tenue_blanche/{n}_relue.png').convert('RGB'))/255.)**2.2
def tex(m,uv):
    c=m['c'];S=len(c);u=np.floor((uv%1)*S).astype(int)%S;return c[u[:,1],u[:,0]],None
G=[]
for h,n in(('36529b073df3de94','g_veste_A'),('41fd0cfaba1214be','g_pantalon'),('c6ce5462b7013ec3','t_requin'),('e9d7cd77b79e85ae','f_casquette')):c=L(n);G+=[{**m,'c':c,'n':n} for m in D(h)]
ec=lambda r:(np.clip(r/255.,0,1)**.9*255).astype('u1');vue=lambda F,a,p,w,h,cen,e:ec(rend(F,a,p,w,h,tex=tex,cen=np.array(cen),ech=e))
a=np.hstack([vue(G,q,3,390,800,(0,-.09,0),385) for q in(0,-45,90,180)])
S=[{**m,'F':m['F'][(m['P'][m['F']][...,0]>0).all(1)]} for m in G if m['n']=='t_requin']
b=np.hstack([vue(S,q,p,520,330,(.155,-.965,.022 if q<100 else 0),1480) for q,p in((-92,6),(15,24),(180,6))])
t=I.fromarray(np.vstack([a,b]));o=I.new('RGB',(1560,60+400+60+t.height),'#f4f4f4');d=ImageDraw.Draw(o);f=ImageFont.truetype('C:/Windows/Fonts/arialbd.ttf',32)
r=I.open('../choix/ref2.png').convert('RGB').crop((190,350,1560,1110)).resize((560,310));p=I.open('../photos/pantalon_WH2661.jpg').convert('RGB').crop((250,60,640,420)).resize((433,400));k=I.open('../photos/1206283.jpg').convert('RGB').crop((330,350,1220,1240)).resize((400,400))
d.text((20,12),'VRAIS MODELES',fill='#222',font=f);[o.paste(i,(x,60)) for i,x in((r,20),(p,620),(k,1100))];d.text((20,472),'DERNIER ENVOI',fill='#222',font=f);o.paste(t,(0,520));o.save('../choix/page2/dernier.jpg',quality=91)
