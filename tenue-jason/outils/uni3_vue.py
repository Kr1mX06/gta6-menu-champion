from uni2_vue import *
import uni2_vue as V
from PIL import ImageDraw,ImageFont
def gens(n):return [{**m,'c':L2(n if k=='uni_veste' else 'g_pantalon')} if (k:=m['n']) in('uni_veste','uni_pantalon') else m for m in G]
L2=lambda n:(np.asarray(I.open(f'../tenue_blanche/{n}.png').convert('RGB'))/255.)**2.2
GA,GB=gens('g_veste_A'),gens('g_veste_B');av=G
r=lambda X,q,cen,e,w,h,p=3:vue(X,q,p,w,h,cen,e)
a=np.hstack([r(GA,0,(0,-.09,0),385,390,800),r(GA,40,(0,-.09,0),385,390,800),r(GA,180,(0,-.09,0),385,390,800),r(GB,180,(0,-.09,0),385,390,800)])
f=lambda X,n:[m for m in X if m['n']==n]
b=np.hstack([r(f(GA,'uni_veste'),180,(0,.33,0),900,520,460),r(f(GB,'uni_veste'),180,(0,.33,0),900,520,460),r(f(GA,'uni_pantalon'),12,(.10,-.22,0),1000,520,460)])
c=np.hstack([r(f(av,'uni_veste'),8,(.06,.40,.1),1050,390,380),r(f(GA,'uni_veste'),8,(.06,.40,.1),1050,390,380),r(av,0,(.0,-.09,0),385,390,380),r(GA,0,(0,-.09,0),385,390,380)])
o=I.fromarray(np.vstack([a,b,c]));d=ImageDraw.Draw(o);F=ImageFont.truetype('C:/Windows/Fonts/arialbd.ttf',26)
for x,y,t in((800,8,'DOS A : arc'),(1190,8,'DOS B : rond'),(10,808,'DOS A de pres'),(530,808,'DOS B de pres'),(1050,808,'Crocodile haut de cuisse'),(10,1268,'veste AVANT'),(400,1268,'veste APRES'),(790,1268,'ensemble AVANT'),(1180,1268,'ensemble APRES')):d.text((x,y),t,fill='#c00',font=F)
o.save('../choix/G.png')
