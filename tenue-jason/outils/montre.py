import glob,os,sys;from PIL import Image,ImageDraw
S=__import__('os').path.expanduser('~/vimod_essais/')
F=sorted(glob.glob(S+'i/*.png'))[:15];n=(len(F)+4)//5;c=Image.new('RGB',(1650,350*n));d=ImageDraw.Draw(c)
for k,f in enumerate(F):
    i=Image.open(f).convert('RGBA');print(os.path.basename(f),i.size,i.getextrema());c.paste(i.convert('RGB').resize((330,330)),(k%5*330,k//5*350+15));d.text((k%5*330,k//5*350),os.path.basename(f))
c.save(S+'m.jpg',quality=82)
