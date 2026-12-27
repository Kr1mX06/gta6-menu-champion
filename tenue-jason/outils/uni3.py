# 27/12 : crocodile en haut de cuisse, dos LACOSTE en arc entre 2 arcs de cercle
from uni import *
import uni,math
def arc_lacoste(k=3):
    W,Hh=1000,560;im=I.new('RGBA',(W*k,Hh*k));d=ImageDraw.Draw(im);bl=(236,235,231,255);cx,cy=W/2,760;R1,R2=690,480
    for R,e in((R1,9),(R1-20,4),(R2+20,4),(R2,9)):d.arc([(cx-R)*k,(cy-R)*k,(cx+R)*k,(cy+R)*k],270-41,270+41,fill=bl,width=e*k)
    f=ImageFont.truetype('C:/Windows/Fonts/arialbd.ttf',138*k);T='LACOSTE';w=[f.getlength(c)/k for c in T];sp=22;tot=sum(w)+sp*(len(T)-1);r=(R1+R2)/2;a=-tot/2
    for c,l in zip(T,w):
        t=(a+l/2)/r;g=I.new('RGBA',(260*k,260*k));ImageDraw.Draw(g).text((130*k,130*k),c,font=f,fill=bl,anchor='mm');g=g.rotate(-math.degrees(t),I.BICUBIC);px=cx+r*math.sin(t);py=cy-r*math.cos(t);im.alpha_composite(g,(int((px-130)*k),int((py-130)*k)));a+=l+sp
    c=CR.resize((int(CR.width*k*250/CR.width),int(CR.height*k*250/CR.width)),I.LANCZOS);im.alpha_composite(c,(int((cx-125)*k),int(355*k)));return im
def rond_lacoste(k=3):
    W=700;im=I.new('RGBA',(W*k,W*k));d=ImageDraw.Draw(im);bl=(236,235,231,255);c0=W/2
    for R,e in((338,10),(222,7)):d.ellipse([(c0-R)*k,(c0-R)*k,(c0+R)*k,(c0+R)*k],outline=bl,width=e*k)
    def texte(T,h,r,bas,sp):
        f=ImageFont.truetype('C:/Windows/Fonts/arialbd.ttf',h*k);w=[f.getlength(c)/k for c in T];a=-(sum(w)+sp*(len(T)-1))/2
        for c,l in zip(T,w):
            t=(a+l/2)/r;g=I.new('RGBA',(200*k,200*k));ImageDraw.Draw(g).text((100*k,100*k),c,font=f,fill=bl,anchor='mm');g=g.rotate(math.degrees(t) if bas else -math.degrees(t),I.BICUBIC);px=c0+r*math.sin(t);py=c0+(r if bas else -r)*math.cos(t);im.alpha_composite(g,(int((px-100)*k),int((py-100)*k)));a+=l+sp
    texte('LACOSTE',92,281,0,26);texte('1933',66,281,1,16);c=CR.resize((330*k,int(CR.height*330*k/CR.width)),I.LANCZOS);im.alpha_composite(c,(int(c0*k-c.width/2),int(c0*k-c.height/2)));return im
def veste3():
    T=.052;X,NN,J=cuire(D('36529b073df3de94'),1024);Z=np.asarray(I.open('../candidats/img_0abaf107f8e5ab42.png').convert('RGB').resize((1024,1024)))/255.
    for nom,im,y,l in(('g_veste_A',arc_lacoste(),.400,.270),('g_veste_B',rond_lacoste(),.385,.200)):
        A,H=vide(BLEU);w=np.clip((Z[...,:1]-.25)/.5,0,1);A=(A*(1-w)+CLAIR*w).astype('f4');print('croco',pose(A,H,X,NN,CR,(.105,.442,.13),((1,0,0),(0,1,0)),T,(0,0,1)));print('dos',pose(A,H,X,NN,im,(0,y,-.10),((-1,0,0),(0,1,0)),l,(0,0,-1)));sauve(nom,A,1024)
def pant3():
    # refait sans crocodile bas : repeint a partir de pantalon()
    s=open('uni.py',encoding='utf8').read();i=s.index('def pantalon(w)');j=s.index('def tn()',i);b=s[i:j].replace("abs(P[:,1]+.70)<.03","abs(P[:,1]+.215)<.03").replace("(.150,-.70,zf-.012)","(-.135,-.215,zf-.03)").replace("(0,1,0)),.060","(0,1,0)),.052").replace("'uni_pantalon'","'g_pantalon'");e=dict(globals());exec(b,e);w=.013946943;e['pantalon'](w)
if __name__=='__main__':veste3();pant3()
