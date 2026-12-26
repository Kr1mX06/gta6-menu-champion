# Envoi leger : ne reecrit que les octets changes du paquet DEJA sur PS5 (notre copie dans l'overlay, jamais l'original du jeu). GTA FERME.
#   essai        : petit fichier temporaire de 300 Ko, prouve que le serveur sait ecrire au milieu sans couper
#   pose NOM     : essai, met paquet hors service (renomme), ecrit zones de NOM, relit zones + 40 bouts, remet en service
# NOM = uni (tenue unie) ou logosA (retour a la version du 26/12 16h56)
import sys,os,io,contextlib,ftplib,random,hashlib
ARG=sys.argv[1:];sys.argv=['x']
with contextlib.redirect_stdout(io.StringIO()):
    exec(compile(open(os.path.dirname(os.path.abspath(__file__))+'/pose_blanche.py',encoding='utf8').read(),__file__,'exec'))
H,PO=U[6:].split(':');Fp='ttdb_peds_2_3.ttpf';ORI=ICI+'ttdb_peds_2_3.original'
if os.environ.get('ESSAI_LOCAL'):      # zones distinctes dans petit faux paquet
    ORI=os.environ['ESSAI_LOCAL'];pos={'uni_veste_fmt':0x1084,'uni_casquette':1<<20,'botte_nike':1<<20,'veste_marine':3<<20,'uni_veste':3<<20,'uni_pantalon':9<<20,'baskets':14<<20,'baskets_1656':14<<20}
    for k,v in pos.items():Q[k]['position']=v
def stop(m):print('ARRET :',m,flush=True);sys.exit(1)
def ecrit(p,a,d):
    f=ftplib.FTP();f.connect(H,int(PO),20);f.login();f.voidcmd('TYPE I');s=f.transfercmd('STOR '+p,rest=a);s.sendall(d);s.close();f.voidresp();f.quit()
def lit(p,a,n):
    d=c('-m','30','-r',f'{a}-{a+n-1}',U+p).stdout
    if len(d)!=n:stop(f'lecture {p} {a}')
    return d
def essai():
    p=D+'essai_leger.bin';b=bytearray(random.randbytes(300000));r=c('-m','20','--ftp-create-dirs','-T','-',U+p,input=bytes(b))
    if r.returncode or taille(p)!=len(b):stop('essai : creation')
    for a,n in((100000,5000),(4228,4),(299000,1000)):
        x=random.randbytes(n);ecrit(p,a,x);b[a:a+n]=x
        if taille(p)!=len(b):c('-m','10','-Q','DELE '+p,U+'/','-o','NUL');stop('essai : serveur coupe fichier, envoi leger impossible')
    ok=lit(p,0,len(b))==bytes(b);c('-m','10','-Q','DELE '+p,U+'/','-o','NUL')
    if not ok:stop('essai : contenu different')
    print('essai OK : ecriture au milieu fiable',flush=True)
def zones(nom):return [(q['position'],b(k+'_neuve.bin')) for k in PQ[nom] for q in [Q[k]]]
def attendu(nom):
    # contenu voulu a une adresse : original PC + zones
    Z=zones(nom);g=open(ORI,'rb')
    def f(a,n):
        g.seek(a);e=bytearray(g.read(n))
        for o,y in Z:
            i,j=max(a,o),min(a+n,o+len(y))
            if i<j:e[i-a:j-a]=y[i-o:j-o]
        return bytes(e)
    return f
def pose(nom):
    t=T_[Fp];s=O+'data/ttdb/peds/'+Fp;w=D+Fp+'.leger'
    if os.path.getsize(ORI)!=t:stop('original PC')
    ferme()
    if taille(s)!=t or taille(w) is not None:stop('paquet pas en service, ou reste d un essai')
    essai();E=attendu(nom);M_=1<<20
    # zones de toutes versions : tout remettre a la valeur voulue, donc aucun reste de l'ancienne
    A=sorted({(Q[k]['position'],Q[k]['octets']) for n in('logosA','uni') for k in PQ[n]});autre=attendu('logosA' if nom=='uni' else 'uni');av=[lit(s,a,n) for a,n in A]
    if [autre(a,n) for a,n in A]!=av:stop('paquet en place pas celui attendu, rien ecrit')
    print('version en place reconnue, retour exact possible',flush=True)
    ferme();renomme(s,w);print('hors service, ecriture',sum(n for _,n in A),'octets',flush=True)
    for a,n in A:
        for i in range(a,a+n,M_):
            z=min(M_,a+n-i);ecrit(w,i,E(i,z))
        if taille(w)!=t:stop(f'taille changee, paquet laisse hors service : {w}. jeu utilise original')
    for a,n in A:
        for i in range(a,a+n,M_):
            z=min(M_,a+n-i)
            if lit(w,i,z)!=E(i,z):stop(f'relecture differente a {i:#x}, paquet laisse hors service')
    random.seed();P=[0,t-65536]+[random.randrange(t-65536) for _ in range(38)]+[max(0,a-65536) for a,_ in A]+[a+n for a,n in A]
    for i in P:
        if lit(w,i,65536)!=E(i,65536):stop(f'autre endroit different a {i:#x}, paquet laisse hors service')
    ferme();renomme(w,s);print('en service, zones relues identiques,',len(P),'bouts ailleurs identiques',taille(s))
if ARG==['essai']:joignable();essai()
elif len(ARG)==2 and ARG[0]=='pose' and ARG[1] in('uni','logosA'):pose(ARG[1])
else:print(open(__file__,encoding='utf8').read().split('import')[0])
