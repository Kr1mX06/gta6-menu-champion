# Tenue blanche, IMAGE SEULE. NOM = veste | veste+capB | veste+capR | pantalon | baskets | logosA (veste marine crocodile + requins TN, 1 paquet). ECRIT SUR CONSOLE sauf "blanc". Lancer seulement apres accord patron.
#   blanc            : verif sur PC seulement, rien ecrit nulle part
#   prepare NOM : GTA OUVERT (menu titre ou pause) : lit original, corrige au vol, depose dans /data/krm/tenue, relit. jeu pas touche
#   pose    NOM : GTA FERME : met fichier prepare en service (renommage)
#   retire  NOM : GTA FERME : sort fichier du service, jeu reprend original
import sys,json,hashlib,subprocess,time,os
U='ftp://'+__import__('os').environ['PS5_HOST']+':2121';J='/mnt/sandbox/PPSA38500_000/app0/';O='/data/homebrew/backports/PPSA38500/';D='/data/krm/tenue/';M=8<<20;PAUSE=15
if os.environ.get('ESSAI_LOCAL'):U='ftp://127.0.0.1:2199';PAUSE=1   # faux serveur du PC, jamais console
ICI=os.path.dirname(os.path.abspath(__file__))+'/';b=lambda n:open(ICI+n,'rb').read()
# paquet -> pieces. casquette : zoneB ou zoneR selon couleur visiere vue en jeu
Q=json.load(open(ICI+'correctifs.json'));PQ={'lac':['l_veste','l_veste_fmt','l_veste_2k','l_pantalon','f_casquette','t_requin','t_relief','f_chaussette','baskets'],'veste':['veste'],'veste+capB':['veste','casquette_zoneB'],'veste+capR':['veste','casquette_zoneR'],'pantalon':['pantalon'],'baskets':['baskets'],'logosA':['veste_marine','baskets_1656'],'dosA':['g_veste_A','g_veste_A_fmt','g_pantalon','f_casquette','t_requin','t_relief','f_chaussette','baskets'],'final':['uni_veste','uni_veste_fmt','uni_pantalon','f_casquette','f_requin','f_chaussette','baskets'],'noir':['noir_veste','noir_veste_fmt','noir_pantalon','noir_casquette','baskets'],'uni':['uni_veste','uni_veste_fmt','uni_pantalon','uni_casquette','baskets']}
T_={'ttdb_peds_0_3.ttpf':2787090432,'ttdb_peds_1_3.ttpf':2802380800,'ttdb_peds_2_3.ttpf':2717089792}
if os.environ.get('ESSAI_LOCAL'):
    T_={k:20<<20 for k in T_}
    for i in Q:Q[i]['position']=M-300000 if 'casq' not in i else 12<<20
F={k:('data/ttdb/peds/'+Q[v[0]]['paquet'],T_[Q[v[0]]['paquet']],[(Q[i]['position'],b(i+'_origine.bin'),b(i+'_neuve.bin')) for i in v]) for k,v in PQ.items()}
def c(*a,**k):return subprocess.run(['curl.exe','-sS',*a],capture_output=True,**k)
def taille(p):
    for l in c('-m','15',U+p.rsplit('/',1)[0]+'/').stdout.decode('latin1').splitlines():
        w=l.split()
        if len(w)>8 and w[-1]==p.rsplit('/',1)[1]:return int(w[4])
def etat():
    for l in c('-m','10',U+'/data/ps5-fg-ng/status.txt').stdout.decode('latin1').splitlines():
        if l.startswith('state='):return l[6:].strip()
RATES=[0]
def rate(m):
    RATES[0]+=1;print('rate',RATES[0],m,flush=True)
    if RATES[0]>=2:sys.exit('ARRET : 2 echecs, rien insiste. jeu pas touche')
    time.sleep(5)
def morceaux(p,n):
    for a in range(0,n,M):
        z=min(M,n-a)
        while 1:
            t0=time.time();d=c('-m','40','-r',f'{a}-{a+z-1}',U+p).stdout
            if len(d)==z:break
            rate(f'lecture {p} a {a} : {len(d)}')
        if time.time()-t0>20:rate(f'lecture lente a {a}')
        yield a,d
def morceaux_de(p,a,n):
    for i in range(a,a+n,M):yield i,c('-m','60','-r',f'{i}-{i+M-1}',U+p).stdout
def corrige(a,d,R):
    e=bytearray(d);v=0
    for o,x,y in R:
        i,j=max(a,o),min(a+len(d),o+len(x))
        if i<j:
            if e[i-a:j-a]!=x[i-o:j-o]:sys.exit(f'arret : original different a {i:#x}, jeu mis a jour ?')
            e[i-a:j-a]=y[i-o:j-o];v+=j-i
    return bytes(e),v
def renomme(x,y):
    if taille(y) is not None:sys.exit(f'arret : {y} existe deja')
    c('-m','30','-Q','RNFR '+x,'-Q','RNTO '+y,U+'/','-o','NUL')
    if taille(x) is not None or taille(y) is None:sys.exit(f'ECHEC renommage {x} -> {y}, voir listes')
def joignable():
    if not c('-m','15',U+'/data/').stdout.strip():sys.exit('arret : console injoignable')
def ouvert():return taille(J+'packs.rpf') is not None   # dossier du jeu visible seulement GTA lance
def ferme(retour=False):
    # pose : 2 preuves. retour : dossier du jeu absent suffit, car status.txt peut rester faux apres gel ou redemarrage
    for i in range(2):
        joignable()
        if ouvert():sys.exit('arret : GTA encore ouvert')
        if not retour and etat()!='waiting-for-game':sys.exit('arret : etat GTA pas sur : '+str(etat()))
        if not i:time.sleep(PAUSE)
def voitures():
    l=c('-m','15',U+'/data/krm/i8_desactive/').stdout.decode('latin1').splitlines()
    n=[(w.split()[-1],int(w.split()[4])) for w in l if '_neuf' in w]
    if n:
        time.sleep(PAUSE);l=c('-m','15',U+'/data/krm/i8_desactive/').stdout.decode('latin1').splitlines()
        if [(w.split()[-1],int(w.split()[4])) for w in l if '_neuf' in w]!=n:sys.exit('arret : envoi voitures en cours')
def main(q,n):
    f,t,R=F[n];neuf=D+f.rsplit('/',1)[-1]+'.neuf'
    if q=='prepare':
        if taille(J+f)!=t:sys.exit('arret : GTA pas ouvert ou taille differente')
        if taille(O+f) is not None:sys.exit('arret : fichier deja en service, original pas lisible')
        if taille(neuf)==t:sys.exit('arret : fichier prepare existe deja')   # envoi coupe avant : recommence par dessus
        voitures()
        h=hashlib.sha256();v=0;fait=0;pq=[];T0=time.time()
        def pousse():
            nonlocal fait
            b=b''.join(pq);pq.clear();t0=time.time()
            r=c('-m','90','--ftp-create-dirs',*(['-a'] if fait else []),'-T','-',U+neuf,input=b);fait+=len(b)
            if r.returncode or taille(neuf)!=fait:sys.exit(f'ARRET : envoi rate a {fait>>20} Mo, code {r.returncode} {r.stderr[-120:]}. jeu pas touche')
            if time.time()-t0>45:rate(f'envoi lent a {fait>>20} Mo')
            print(f'{fait>>20} Mo, {time.time()-T0:.0f} s',flush=True) if (fait>>25)%8==0 or fait==t else None
        for a,d in morceaux(J+f,t):
            d,k=corrige(a,d,R);v+=k;h.update(d);pq.append(d)
            if len(pq)==4:pousse()
        if pq:pousse()
        if v!=sum(len(x) for _,x,_ in R) or taille(neuf)!=t:sys.exit('ECHEC envoi, jeu pas touche')
        g=hashlib.sha256()
        for _,d in morceaux(neuf,t):g.update(d)
        print('relu identique' if g.digest()==h.digest() else 'ECHEC relecture, ne pas poser',h.hexdigest())
    elif q=='pose':
        if taille(neuf)!=t:sys.exit('arret : rien de prepare')
        c('-m','20','--ftp-create-dirs','-Q','MKD '+O+'data/ttdb/peds',U+'/','-o','NUL')
        ferme();voitures()
        if taille(neuf)!=t:sys.exit('arret : rien de prepare')
        renomme(neuf,O+f);print('en service',O+f,taille(O+f))
    elif q=='retire':
        joignable()
        if taille(O+f) is None:sys.exit('rien en service')
        ferme(True);renomme(O+f,neuf+time.strftime('.retire_%d%H%M'));print('retire, jeu reprend original')
if sys.argv[1:]==['blanc']:
    for k,(f,t,R) in F.items():
        ok=taille(J+f)==t
        for o,x,y in R:
            a=o//M*M;n=(o+len(x)-a+M-1)//M*M;d=b''.join(z for _,z in morceaux_de(J+f,a,n));e,v=corrige(a,d,[(o,x,y)]);r,_=corrige(a,e,[(o,y,x)]);ok&=v==len(x) and r==d and e[:o-a]==d[:o-a] and e[o-a+len(x):]==d[o-a+len(x):]
        print(k,f,t,'zones',len(R),'OK' if ok else 'ECHEC')
elif len(sys.argv)==3 and sys.argv[1] in('prepare','pose','retire') and sys.argv[2] in F:main(*sys.argv[1:])
else:print(open(__file__,encoding='utf8').read().split('import')[0])
