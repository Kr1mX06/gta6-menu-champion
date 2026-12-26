# WSL : modeles de vetements par cle -> candidats/<cle>. lecture seule console
import sys,shutil,glob;exec(open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/outils/mod.py').read().split('# 1.')[0])
A=('cd7a054a02ce9125','e18982f358261309','54c764cc3f91862f','9e76bf2d48c3a0bf','dbf88f3cf8798bfc')
os.makedirs(D,exist_ok=True);os.chdir(D);P={x['hash'][2:]:x for x in json.load(open(T+'packs_concat.json'))};O=T.replace('tetes/','candidats/');V_=set(sys.argv[1:])
def un(a):
    x=P[a];f=f'{a}.rpf'
    with open(f,'wb') as g:g.write(lit('packs_concat.rpf',x['start'],min(2<<20,x['stored'])));g.truncate(x['stored'])
    L=json.loads(subprocess.run([V+'bin/openrage-cli','rpf9','list',f,'--json','--exe',V+'game/eboot.self.bin'],capture_output=True).stdout);s=sorted(x['start'] for x in L)+[x['stored']];o=[]
    for e in L:
        h=e['hash'][2:].zfill(16)
        if h not in V_:continue
        z=e['stored'] or min(q for q in s if q>e['start'])-e['start']
        with open(f,'r+b') as g:g.seek(e['start']);g.write(lit('packs_concat.rpf',x['start']+e['start'],z))
        r=subprocess.run([V+'bin/openrage-cli','rpf9','export',f,'--out','c','--under',f'{f}/{e["hash"].replace("0x","hash_")}.drawable_dictionary','--as','open','--exe',V+'game/eboot.self.bin'],capture_output=True,text=True)
        d=glob.glob(f'c/{f}/*{h}*');o.append((h,a[:6],z,[os.path.basename(q) for q in glob.glob(d[0]+'/*.gltf')] if d else (r.stdout+r.stderr)[-200:]))
        if d:shutil.copytree(d[0],O+h,dirs_exist_ok=True)
    return o
with F.ThreadPoolExecutor(5) as ex:
    for o in ex.map(un,A):[print(q,flush=True) for q in o]
