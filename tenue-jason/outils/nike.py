from blanche import *
from logos import swoosh as sw
import peint;peint.N=1024
b=Image.open('../tenue_blanche/baskets_sans_nike.png' if os.path.exists('../tenue_blanche/baskets_sans_nike.png') else '../tenue_blanche/baskets.png').convert('RGB');b.save('../tenue_blanche/baskets_sans_nike.png')
ms=droit(mod('baskets'));X,NN,J=cuire(ms,1024);col=X[:,int(.945*1024),1];v=[i for i in range(1024) if abs(col[i]+.800)<.0015];print('ligne v',v[:1],v[-1:]);v=int(np.mean(v))//2
L=[int(np.mean([i for i in range(1024) if abs(col[i]-q)<.0015]))//2 for q in (-.800,-.892)];print(L)
s=sw((22,22,26),None);s=s.crop(s.getbbox());w=38;s=s.resize((w,round(w*s.height/s.width)),Image.LANCZOS);print(s.size);[b.paste(s,(484-w//2,v-s.height//2),s) for v in L];b.save('../tenue_blanche/baskets.png');b.crop((440,0,512,160)).resize((576,1280),0).save('../choix/bande.png')
