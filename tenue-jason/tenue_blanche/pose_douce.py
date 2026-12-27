# Paquet veste, methode douce. Rien lance sans accord patron.
#   lire NOM      : GTA au MENU TITRE, patron absent. console -> PC (2,8 Go), 4 Mo puis pause 1 s, reprise possible. n'ecrit RIEN sur console
#   pousser NOM   : GTA FERME. PC -> /data/krm/tenue, 16 Mo ajoutes puis pause 0,5 s, relu. NOM = logosA
#   ensuite       : pose_blanche.py pose NOM  /  retire NOM (GTA ferme)
# arret net au 1er ralentissement, manque ou changement d'etat
import sys,os,time,hashlib
sys.argv,ARG=[sys.argv[0]],sys.argv[1:]
import io,contextlib
with contextlib.redirect_stdout(io.StringIO()):
    src=open(os.path.dirname(os.path.abspath(__file__))+'/pose_blanche.py',encoding='utf8').read();exec(compile(src,__file__,'exec'))
L=4<<20;E=16<<20;NOM=ARG[1] if len(ARG)>1 else 'logosA';ORI=ICI+Q[PQ[NOM][0]]['paquet'].replace('.ttpf','.original');LENT=2.0 if 'pause' in ARG else 3.0
P1=1.0 if not os.environ.get('ESSAI_LOCAL') else 0;P2=.5 if P1 else 0
def stop(m):print('ARRET :',m,flush=True);sys.exit(1)
REF=[0]
def pause():
    # partie chargee et en pause, accord patron 26/12 16:15 (carte). arret si manette touchee ou images/s chutent
    if not ouvert():stop('GTA pas ouvert')
    import re
    l=[x for x in c('-m','8',U+'/data/krm/load5.log').stdout.decode('utf8','replace').splitlines() if re.match(r'\[\d+s\]',x)]
    if l and not l[-1].rstrip().endswith('boutons 0'):stop('manette touchee : '+l[-1][-40:])
    m=re.search(r'game_fps=([\d.]+)',c('-m','8',U+'/data/ps5-fg-ng/status.txt').stdout.decode('utf8','replace'))
    if not m:stop('etat du jeu illisible')
    v=float(m[1]);REF[0]=REF[0] or v
    if v<REF[0]*.6:stop(f'images/s chutent {REF[0]} -> {v}')
def titre():
    if 'pause' in ARG:return pause()
    # journal du menu recree a chaque lancement : s'il dit joueur en jeu, patron joue
    if not ouvert():stop('GTA pas ouvert')
    d=c('-m','8','-r','0-600',U+'/data/krm/load5.log').stdout
    if b'joueur en jeu' in d:stop('partie en cours, pas menu titre')
def lire():
    import shutil
    f,t,_=F[NOM];n=os.path.getsize(ORI) if os.path.exists(ORI) else 0;n-=n%L
    if shutil.disk_usage(ICI).free<t-n+(3<<30):stop('moins de 3 Go resteraient sur PC')
    titre()
    if taille(J+f)!=t or taille(O+f) is not None:stop('paquet du jeu inattendu')
    T0=time.time();P=P1;bon=0;ref=None
    with open(ORI,'r+b' if n else 'wb') as g:
        g.truncate(n);g.seek(n)
        for k,a in enumerate(range(n,t,L)):
            if k%(10 if 'pause' in ARG else 25)==9:titre()
            z=min(L,t-a);t0=time.time();d=c('-m','8','-r',f'{a}-{a+z-1}',U+J+f).stdout;dt=time.time()-t0
            if len(d)!=z:stop(f'lecture incomplete a {a>>20} Mo, reprise possible')
            g.write(d);g.flush()
            if dt>LENT:stop(f'ralentissement {dt:.1f} s a {a>>20} Mo, reprise possible')
            if k%50==0 or k==20:print(a>>20,'Mo',f'{dt:.2f} s, pause {P:.2f}, {time.time()-T0:.0f} s',flush=True)
            # paliers : 10 morceaux rapides -> pause plus courte ; 1 lent -> retour a 1,5 s
            ref=dt if ref is None else min(ref*1.02,dt);bon=bon+1 if dt<max(.4,ref*1.8) else 0
            if not bon and P1:P=1.5
            elif bon and bon%10==0:P=max((.4 if 'pause' in ARG else .1) if P1 else 0,P*.6)
            time.sleep(P)
    print('original complet sur PC',os.path.getsize(ORI)==t)
def pousser(n):
    f,t,R=F[n];neuf=D+f.rsplit('/',1)[-1]+'.neuf'
    if os.path.getsize(ORI)!=t:stop('original PC incomplet')
    if taille(O+f) is not None and n not in('uni','noir','final','dosA','lac'):stop('fichier deja en service')     # uni : ancienne version reste en service, bascule apres relecture
    if taille(neuf)==t:stop('reste d un envoi')
    ferme();voitures();h=hashlib.sha256();v=0
    with open(ORI,'rb') as g:
        for a in range(0,t,E):
            if a%(256<<20)==0 and ouvert():stop('GTA rouvert')
            d,k=corrige(a,g.read(E),R);v+=k;h.update(d);t0=time.time()
            r=c('-m','40','--ftp-create-dirs',*(['-a'] if a else []),'-T','-',U+neuf,input=d);dt=time.time()-t0
            if r.returncode or taille(neuf)!=a+len(d):stop(f'envoi rate a {a>>20} Mo')
            if dt>8:stop(f'ralentissement envoi {dt:.1f} s a {a>>20} Mo')
            if a%(256<<20)==0:print(a>>20,'Mo',f'{dt:.2f} s',flush=True)
            time.sleep(P2)
    if v!=sum(len(x) for _,x,_ in R):stop('correctif incomplet')
    g=hashlib.sha256()
    for a in range(0,t,E):
        if a%(256<<20)==0 and ouvert():stop('GTA rouvert')
        z=min(E,t-a);d=c('-m','20','-r',f'{a}-{a+z-1}',U+neuf).stdout
        if len(d)!=z:stop('relecture incomplete')
        g.update(d);time.sleep(P2)
    print('relu identique, pret a activer' if g.digest()==h.digest() else 'ECHEC relecture, ne pas poser',h.hexdigest())
if len(ARG) in(2,3) and ARG[0]=='lire' and ARG[2:] in([],['pause']) and ARG[1] in F:lire()
elif len(ARG)==2 and ARG[0]=='pousser' and ARG[1] in F:pousser(ARG[1])
else:print(open(__file__,encoding='utf8').read().split('import')[0])
