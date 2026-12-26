import glob,sys,os;from rendu import *;from PIL import Image,ImageDraw
def planche(L,f,ang,ech,cy=None,w=460,h=300,col=3):
    o=Image.new('RGB',(w*col*len(ang)//len(ang)*1,h*((len(L)*len(ang)+col-1)//col)),'white');k=0;d=ImageDraw.Draw(o)
    for p in L:
        ms=charge(p)[1];P=np.concatenate([m['P'] for m in ms]);
        if 'shoes' in p:ms=[{**m,'F':m['F'][(m['P'][m['F']][...,0]>0).all(1)]} for m in ms];P=P[P[:,0]>0]
        c=.5*(P.min(0)+P.max(0))
        for a in ang:
            o.paste(Image.fromarray(rend(ms,a,8,w,h,tex=lambda m,uv:(np.tile(np.array((.75,.75,.78)),(len(uv),1)),None),cen=c,ech=ech)),(k%col*w,k//col*h));d.text((k%col*w+6,k//col*h+4),os.path.basename(p)[:34]+' '+p.replace('\\','/').split('/')[-2][:8],fill='red');k+=1
    o.save(f)
A=glob.glob('../modeles/*/*.gltf')+glob.glob('../candidats/*/*.gltf')
if __name__=='__main__':
    planche(sorted([p for p in A if 'shoessneak' in p],key=os.path.basename),'../choix/m_chau.png',[100],1300)
