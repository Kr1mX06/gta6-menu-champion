import json,numpy as np,os
CT={5120:'i1',5121:'u1',5122:'<i2',5123:'<u2',5125:'<u4',5126:'<f4'};NC={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
def charge(p):
    g=json.load(open(p,encoding='utf8'));B=[open(os.path.join(os.path.dirname(p),b['uri']),'rb').read() for b in g['buffers']]
    def acc(i):
        a=g['accessors'][i];v=g['bufferViews'][a['bufferView']];n=NC[a['type']];t=np.dtype(CT[a['componentType']]);o=v.get('byteOffset',0)+a.get('byteOffset',0);s=v.get('byteStride') or n*t.itemsize
        r=np.ndarray((a['count'],n),t,B[v['buffer']],o,(s,t.itemsize)).astype('f8')
        if a.get('normalized'):r/=np.iinfo(t).max
        return r
    out=[]
    for m in g['meshes']:
        for q in m['primitives']:
            A=q['attributes'];P=acc(A['POSITION'])[:,[0,2,1]]*[1,1,-1];F=acc(q['indices']).astype(int).reshape(-1,3) if 'indices' in q else np.arange(len(P)).reshape(-1,3)
            U=[acc(A[k]) for k in sorted(A) if k.startswith('TEXCOORD')]
            out.append(dict(P=P,F=F,N=acc(A['NORMAL'])[:,[0,2,1]]*[1,1,-1] if 'NORMAL' in A else None,U=U,mat=q.get('material'),attrs=sorted(A)))
    return g,out
def rend(ms,yaw=0,pitch=0,W=500,H=500,tex=None,uvi=0,cen=None,ech=None,ss=2):
    """tex(prim,uv,N)->rgb lineaire ; ombrage doux"""
    W*=ss;H*=ss;y,p=np.radians([yaw,pitch]);R=np.array([[1,0,0],[0,np.cos(p),-np.sin(p)],[0,np.sin(p),np.cos(p)]])@np.array([[np.cos(y),0,np.sin(y)],[0,1,0],[-np.sin(y),0,np.cos(y)]])
    A=np.concatenate([m['P'] for m in ms])@R.T
    c=(A.min(0)+A.max(0))/2 if cen is None else R@cen;s=.92*min(W/np.ptp(A[:,0]),H/np.ptp(A[:,1])) if ech is None else ech*ss
    Z=np.full((H,W),-1e9);T=np.full((H,W),-1);BC=np.zeros((H,W,3));K=np.zeros((H,W),int);M=[]
    for mi,m in enumerate(ms):
        V=(m['P']@R.T-c)*[s,-s,s]+[W/2,H/2,0]
        for ti,f in enumerate(m['F']):
            a,b,d=V[f];x0,x1=max(int(min(a[0],b[0],d[0])),0),min(int(max(a[0],b[0],d[0]))+2,W);y0,y1=max(int(min(a[1],b[1],d[1])),0),min(int(max(a[1],b[1],d[1]))+2,H)
            if x0>=x1 or y0>=y1:continue
            D=(b[0]-a[0])*(d[1]-a[1])-(d[0]-a[0])*(b[1]-a[1])
            if abs(D)<1e-9:continue
            X,Y=np.meshgrid(np.arange(x0,x1)+.5,np.arange(y0,y1)+.5)
            v=((X-a[0])*(d[1]-a[1])-(d[0]-a[0])*(Y-a[1]))/D;w=((b[0]-a[0])*(Y-a[1])-(X-a[0])*(b[1]-a[1]))/D;u=1-v-w
            z=u*a[2]+v*b[2]+w*d[2];ok=(u>=-1e-6)&(v>=-1e-6)&(w>=-1e-6)&(z>Z[y0:y1,x0:x1])
            if ok.any():
                S=np.s_[y0:y1,x0:x1];Z[S][ok]=z[ok];T[S][ok]=ti;K[S][ok]=mi;BC[S][ok]=np.stack([u,v,w],-1)[ok]
    I=np.full((H,W,3),.93)
    for mi,m in enumerate(ms):
        k=(T>=0)&(K==mi)
        if not k.any():continue
        f=m['F'][T[k]];b=BC[k][...,None];N=(m['N'][f]*b).sum(1);uv=(m['U'][uvi][f]*b).sum(1) if m['U'] else np.zeros((len(f),2))
        N/=np.linalg.norm(N,axis=1,keepdims=True)+1e-9
        col=np.full((len(f),3),.8)
        if tex:
            # tangentes par triangle
            P=m['P'][f];q=m['U'][uvi][f];e1,e2=P[:,1]-P[:,0],P[:,2]-P[:,0];d1,d2=q[:,1]-q[:,0],q[:,2]-q[:,0];r=d1[:,:1]*d2[:,1:]-d2[:,:1]*d1[:,1:];r=np.where(abs(r)<1e-12,1e-12,r)
            Tn=(e1*d2[:,1:]-e2*d1[:,1:])/r;Bn=(e2*d1[:,:1]-e1*d2[:,:1])/r;nr=lambda x:x/(np.linalg.norm(x,axis=1,keepdims=True)+1e-9);Tn,Bn=nr(Tn),nr(Bn)
            col,n=tex(m,uv)
            if n is not None:N=nr(Tn*n[:,:1]-Bn*n[:,1:2]*(-1)+N*n[:,2:])
        N=N@R.T;N=np.where(N[:,2:]<0,-N,N) 
        L=lambda v:np.clip(N@(np.array(v)/np.linalg.norm(v)),0,1)[:,None]
        I[k]=col*(.30+.12*N[:,1:2]+.50*L([-.5,.7,.6])+.16*L([.8,.2,.5])+.05)
    I=np.clip(I,0,1).reshape(H//ss,ss,W//ss,ss,3).mean((1,3));return (I**(1/1.6)*255).astype('u1')
