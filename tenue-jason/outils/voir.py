import re,sys,glob,os,numpy as np;from PIL import Image,ImageDraw;from rendu import *
from multiprocessing import Pool
H=dict(l.split() for l in open('h.txt'))
def un(a):
    n,p=a
    try:
        g,ms=charge(p);q=ms if len(ms)<12 else ms
        im=np.hstack([rend(q,y,10 if 'bask' in n or 'casq' in n else 0,300,300,ss=1) for y in(0,90,180)]);return n,im,sum(len(m['F']) for m in ms),len(ms),[m['attrs'] for m in ms][:1],os.path.basename(p)
    except Exception as e:return n,None,repr(e),0,0,p
if __name__=='__main__':
    J=[(n,p) for n,h in H.items() if re.match(sys.argv[1],n) for p in glob.glob(f'../modeles/{h}/*.gltf')[:1]]
    R=Pool(4).map(un,J);R=[r for r in R if print(r[0],*r[2:]) or r[1] is not None]
    c=Image.new('RGB',(1840,((len(R)+1)//2)*320));d=ImageDraw.Draw(c)
    for i,r in enumerate(R):c.paste(Image.fromarray(r[1]),(i%2*920,i//2*320+16));d.text((i%2*920+4,i//2*320+2),r[0]+' '+r[5],fill='white')
    c.save(r'C:\Users\UTILISATEUR\AppData\Local\Temp\essais\s\892486249954\scratchpad\mod_'+sys.argv[2]+'.png')
