import glob,os,re
from rendu import *
D=lambda f:np.concatenate([m['P'] for m in charge(f)[1]])
B=D(glob.glob('../candidats/be1efd5c8de2ab04/*.gltf')[0]);B=B[B[:,0]>0]
def prof(P):
    o=[]
    for y in np.arange(-.98,-.60,.04):
        q=P[abs(P[:,1]-y)<.03]
        if len(q)<6:o.append(None);continue
        o.append((q[:,0].min(),q[:,0].max(),q[:,2].min(),q[:,2].max()))
    return o
b=prof(B);R=[]
for f in glob.glob('../modeles/*/*.gltf')+glob.glob('../candidats/*/*.gltf'):
    n=os.path.basename(f)
    if not re.search(r'pant|jean|trous|jogg|sweatp|track|short|legging|chino|lowr|bottom|capri|cargo',n,re.I):continue
    try:P=D(f)
    except Exception as e:print('ERR',n,e);continue
    P=P[P[:,0]>0]
    if P[:,1].max()>.35:continue
    d=[max(b_[0]-p[0],p[1]-b_[1],b_[2]-p[2],p[3]-b_[3]) for p,b_ in zip(prof(P),b) if p and b_]
    R.append((max(d) if d else -1,round(float(P[:,1].min()),3),f.split('/')[-2].split('\\')[-1],n[:80]))
R.sort()
for r in R:print('%.3f'%r[0],*r[1:])
print(len(R))
