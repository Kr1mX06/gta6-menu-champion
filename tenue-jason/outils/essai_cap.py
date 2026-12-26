from uni import *
from logos import badge
from rendu import *
R_=[]
for h in('e9d7cd77b79e85ae','ec34063ed5915db9','09382bd8ac627e35','73815c18f6e58f23'):
    ms=D(h);X,NN,J=cuire(ms,1024);A,H=vide(hx('F2F2F0'));P=np.concatenate([m['P'] for m in ms]);lo,hi=P.min(0),P.max(0);hh=hi[1]-lo[1]
    pose(A,H,X,NN,swoosh(),(0,hi[1]-.20*hh,.075),((1,0,0),(0,.8,-.6)),.06,(0,.6,.8),rot=8);pose(A,H,X,NN,badge(),(0,hi[1]-.42*hh,lo[2]+.07),((-1,0,0),(0,1,0)),.040,(0,0,-1))
    def tex(m,uv,A=A):
        S=1024;q=np.floor((uv%1)*S).astype(int)%S;return A[q[:,1],q[:,0]],None
    R_.append(np.hstack([rend(ms,a,12,330,330,tex=tex,cen=.5*(lo+hi),ech=1250) for a in(0,40,180,215)]))
I.fromarray(np.vstack(R_)).save('../choix/caps.png')
