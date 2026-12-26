# GTA FERME. retour version 26/12 16h56 : paquet precedent garde sur PS5 + menu v20. renommages seulement
import sys,os,io,contextlib,subprocess
sys.argv=['x'];I=os.path.dirname(os.path.abspath(__file__))+'/'
with contextlib.redirect_stdout(io.StringIO()):exec(compile(open(I+'pose_blanche.py',encoding='utf8').read(),__file__,'exec'))
V=D+'ttdb_peds_2_3.ttpf.neuf.retire_262219';S=O+'data/ttdb/peds/ttdb_peds_2_3.ttpf'
if taille(V)!=T_['ttdb_peds_2_3.ttpf']:sys.exit('arret : ancien paquet absent')
ferme(True)
if taille(S) is not None:renomme(S,D+'ttdb_peds_2_3.ttpf.uni')
renomme(V,S);print('ancien paquet remis',taille(S));sys.stdout.flush()
subprocess.run([sys.executable,I+'../menu_v21/envoi_v21.py','retour'])
