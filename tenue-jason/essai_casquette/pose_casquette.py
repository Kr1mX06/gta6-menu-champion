# Essai casquette Tn blanche a l'envers. ECRIT SUR CONSOLE sauf "blanc". Lancer seulement apres accord patron.
#   blanc            : verif sur PC seulement, rien ecrit nulle part
#   prepare fiche|image : GTA OUVERT (menu titre ou pause) : lit original, corrige au vol, depose dans /data/krm/tenue, relit. jeu pas touche
#   pose    fiche|image : GTA FERME : met fichier prepare en service (renommage)
#   retire  fiche|image : GTA FERME : sort fichier du service, jeu reprend original
import sys,json,hashlib,subprocess,time,os
U='ftp://'+__import__('os').environ['PS5_HOST']+':2121';J='/mnt/sandbox/PPSA38500_000/app0/';O='/data/homebrew/backports/PPSA38500/';D='/data/krm/tenue/';M=8<<20
ICI=os.path.dirname(os.path.abspath(__file__))+'/';b=lambda n:open(ICI+n,'rb').read()
F={'fiche':('packs.rpf',60898224,[(r['packs'],bytes.fromhex(r['avant']),bytes.fromhex(r['apres'])) for r in json.load(open(ICI+'fiche.json'))]),
   'image':('data/ttdb/peds/ttdb_peds_1_3.ttpf',2802380800,[(0xaff9000,b('image_origine.bin'),b('image_neuve.bin'))])}
def c(*a,**k):return subprocess.run(['curl.exe','-sS',*a],capture_output=True,**k)
def taille(p):
    for l in c('-m','15',U+p.rsplit('/',1)[0]+'/').stdout.decode('latin1').splitlines():
        w=l.split()
        if len(w)>8 and w[-1]==p.rsplit('/',1)[1]:return int(w[4])
def etat():
    for l in c('-m','10',U+'/data/ps5-fg-ng/status.txt').stdout.decode('latin1').splitlines():
        if l.startswith('state='):return l[6:].strip()
def morceaux(p,n):
    for a in range(0,n,M):
        z=min(M,n-a)
        for _ in range(3):
            d=c('-m','60','-r',f'{a}-{a+z-1}',U+p).stdout
            if len(d)==z:break
            time.sleep(2)
        else:sys.exit(f'arret : lecture incomplete {p} a {a}')
        yield a,d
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
def ferme():
    for _ in range(2):
        if etat()!='waiting-for-game':sys.exit('arret : GTA pas ferme')
        time.sleep(15)
def main(q,n):
    f,t,R=F[n];neuf=D+f.rsplit('/',1)[-1]+'.neuf'
    if q=='prepare':
        if taille(J+f)!=t:sys.exit('arret : GTA pas ouvert ou taille differente')
        if taille(O+f) is not None:sys.exit('arret : fichier deja en service, original pas lisible')
        if taille(neuf) is not None:sys.exit('arret : fichier prepare existe deja')
        h=hashlib.sha256();v=0;p=subprocess.Popen(['curl.exe','-sS','--ftp-create-dirs','-T','-',U+neuf],stdin=subprocess.PIPE)
        for a,d in morceaux(J+f,t):
            d,k=corrige(a,d,R);v+=k;h.update(d);p.stdin.write(d)
        p.stdin.close()
        if p.wait() or v!=sum(len(x) for _,x,_ in R) or taille(neuf)!=t:sys.exit('ECHEC envoi, jeu pas touche')
        g=hashlib.sha256()
        for _,d in morceaux(neuf,t):g.update(d)
        print('relu identique' if g.digest()==h.digest() else 'ECHEC relecture, ne pas poser',h.hexdigest())
    elif q=='pose':
        if taille(neuf)!=t:sys.exit('arret : rien de prepare')
        if n=='image':c('-m','20','--ftp-create-dirs','-Q','MKD '+O+'data/ttdb/peds',U+'/','-o','NUL')
        ferme();renomme(neuf,O+f);print('en service',O+f,taille(O+f))
    elif q=='retire':
        ferme();renomme(O+f,neuf+time.strftime('.retire_%d%H%M'));print('retire, jeu reprend original')
if sys.argv[1:]==['blanc']:
    f,t,R=F['fiche'];h=hashlib.sha256();g=hashlib.sha256();v=0;n=0
    for a,d in morceaux(J+f,t):
        e,k=corrige(a,d,R);v+=k;n+=sum(x!=y for x,y in zip(d,e)) if d!=e else 0
        r,_=corrige(a,e,[(o,y,x) for o,x,y in R]);assert r==d and len(e)==len(d);h.update(d);g.update(e)
    print('fiche : taille',t,'octets changes',n,'zones',len(R),'/ retour = original OK\n avant',h.hexdigest(),'\n apres',g.hexdigest())
    o,x,y=F['image'][2][0];assert c('-m','60','-r',f'{o}-{o+len(x)-1}',U+J+F['image'][0]).stdout==x and len(x)==len(y);print('image : zone console = original garde, meme taille',len(x))
elif len(sys.argv)==3 and sys.argv[1] in('prepare','pose','retire') and sys.argv[2] in F:main(*sys.argv[1:])
else:print(open(__file__,encoding='utf8').read().split('import')[0])
