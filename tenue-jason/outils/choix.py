import glob,os,sys;from rendu import *;from PIL import Image
L=[a.split(':') for a in sys.argv[2:]];o=[]
for h,i in L:
    q=glob.glob(f'../candidats/{h}/*.gltf')+glob.glob(f'../modeles/{h}/*.gltf')
    if not q:print('absent',h);continue
    print(h,os.path.basename(q[0]));g,ms=charge(q[0]);f=f'../candidats/img_{i}.png'
    C=(np.asarray(Image.open(f).convert('RGB'))/255.)**2.2 if os.path.exists(f) else np.full((8,8,3),.8);S=len(C);sh='shoes' in q[0]
    def tex(m,uv):
        u=np.floor((uv%1)*S).astype(int)%S;return C[u[:,1],u[:,0]],None
    if sh:
        r=[]
        for m in ms:
            k=(m['P'][m['F']][:,:,0]>0).all(1);j=np.unique(m['F'][k])
            if len(j):
                t=np.full(len(m['P']),-1);t[j]=np.arange(len(j));r.append(dict(P=m['P'][j],F=t[m['F'][k]],N=m['N'][j],U=[z[j] for z in m['U']],mat=m['mat']))
        ms=r
    o.append(np.hstack([rend(ms,y,p,400,290,tex=tex) for y,p in(((90,8),(-55,20)) if sh else ((0,5),(180,5)))]))
while len(o)%2:o.append(np.full_like(o[0],255))
Image.fromarray(np.vstack([np.hstack(o[k:k+2]) for k in range(0,len(o),2)])).save(sys.argv[1])
