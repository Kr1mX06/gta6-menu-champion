# GTA FERME. retour version d'avant paquet noir (bleu, posee 26/12 22h19) + menu v22. renommages seulement
import sys,os,io,contextlib,subprocess
sys.argv=['x'];I=os.path.dirname(os.path.abspath(__file__))+'/'
with contextlib.redirect_stdout(io.StringIO()):exec(compile(open(I+'pose_blanche.py',encoding='utf8').read(),__file__,'exec'))
n='ttdb_peds_2_3.ttpf';L=sorted(l.split()[-1] for l in c('-m','15',U+D).stdout.decode('latin1').splitlines() if n+'.neuf.retire_' in l);V=D+L[-1];S=O+'data/ttdb/peds/'+n
if len(L)<2 or taille(V)!=T_[n]:sys.exit('arret : version bleue absente')
ferme(True)
if taille(S) is not None:renomme(S,D+n+'.final')
renomme(V,S);print('version precedente remise',L[-1],taille(S));sys.stdout.flush()
subprocess.run([sys.executable,I+'../menu_v24/envoi_v24.py','retour'])
