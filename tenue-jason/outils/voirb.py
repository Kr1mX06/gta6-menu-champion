from blanche import *
def tx(f,n,cap=None):
    C=np.asarray(Image.open(f).convert('RGB'))/255.
    if n=='casquette':
        R=C[...,0:1]>.5;B=C[...,2:3]>.5;d=np.clip(1+(C[...,1:2]-.44)*.8,.6,1.2);C=np.clip(np.where(R,(.71,.035,.035),np.where(B,(.976,.965,.95),(.2,.2,.2)))*d,0,1)
    C=C**2.2;S=len(C)
    def tex(m,uv):
        u=np.floor((uv%1)*S).astype(int)%S;return C[u[:,1],u[:,0]],None
    return tex
if __name__=='__main__':
    n,f,o=sys.argv[1:4] if 0 else (sys.argv[0],None,None)
