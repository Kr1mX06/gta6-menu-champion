import sys;from PIL import Image,ImageDraw,ImageFont
R=sys.argv[1]
for s,d in(('8ijisy','veste_WH2661'),('e6363u','pantalon_WH2661')):
    Image.open(f'{R}/navigateur-blob-1798247823229-{s}.jpg').convert('RGB').crop((152,0,1059,908)).save(f'photos/{d}.jpg',quality=88)
F=lambda s:ImageFont.truetype('C:/Windows/Fonts/arialbd.ttf',s)
W,L=1500,430;H=60+780+4*(L+50);im=Image.new('RGB',(W,H),(243,243,243));d=ImageDraw.Draw(im)
def met(p,x,y,w,h,crop=None):
    i=Image.open(p).convert('RGB');i=i.crop(crop) if crop else i;i.thumbnail((w,h),Image.LANCZOS);im.paste(i,(x+(w-i.width)//2,y+(h-i.height)//2))
d.text((20,14),'TENUE JASON : apercu PC, pas une capture du jeu',font=F(28),fill=(20,20,20));met('blanc/rendu_tenue.png',0,60,W,770)
y=840
for t,r,ph in(('Veste','veste',['veste_WH2661']),('Pantalon','pantalon',['pantalon_WH2661']),("Casquette a l'envers",'casquette',['1206286','1206283']),('Baskets','baskets',['154069'])):
    d.line((20,y,W-20,y),fill=(170,170,170),width=2);d.text((20,y+8),t+' : jeu',font=F(24),fill=(20,20,20));d.text((1000,y+8),'photo reelle'+(' (noire, blanc demande)' if 'WH' in ph[0] else ''),font=F(24),fill=(20,20,20))
    i=Image.open(f'blanc/rendu_{r}.png').convert('RGB');met(f'blanc/rendu_{r}.png',10,y+42,480,L-6,(0,0,700,700));met(f'blanc/rendu_{r}.png',490,y+42,490,L-6,(1400,0,2100,700) if r=='casquette' else (700,0,1400,700))
    w=490//len(ph)
    for k,q in enumerate(ph):met(f'photos/{q}.jpg',1000+k*w,y+42,w-6,L-6)
    y+=L+50
im.save('apercu_tenue.jpg',quality=86,optimize=True)
