import subprocess,json,os,struct,re,gzip,pickle,concurrent.futures as F
D='/dev/shm/tenue/';T='/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/';V='/mnt/c/ps5-autoloader/krims-menu/vimod/'
B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/'
def lit(p,a,n):
    b=b''
    while len(b)<n:
        k=min(8<<20,n-len(b));d=subprocess.run(['curl','-s','-m','40','-r',f'{a+len(b)}-{a+len(b)+k-1}',B+p],capture_output=True).stdout
        if len(d)!=k:raise SystemExit(f'arret {p} {a}')
        b+=d
    return b
# 1. cles des paquets images
K=pickle.loads(gzip.open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/catalogue.pkl.gz').read())
W={i:{v[i] for k in K.values() for v in k['S'].values() if v[i]} for i in range(4)}
keys={}
for p in ['peds_loose']+[f'ttdb_peds_{i}_3' for i in range(4)]+[f'decorations_{i}_3' for i in range(4)]:
    h=lit(f'data/ttdb/peds/{p}.ttpf',0,16);c,o=struct.unpack_from('<II',h,8);q=struct.unpack(f'<{c}Q',lit(f'data/ttdb/peds/{p}.ttpf',o,8*c));keys[p]=q
    print(p,c,[len(set(q)&W[i]) for i in range(4)],flush=True)
pickle.dump(keys,open(D+'keys.pkl','wb'))
# 2. tables des archives
P={x['hash'][2:]:x for x in json.load(open(T+'packs_concat.json'))}
def tab(a):
    x=P[a];f=D+f'{a}.rpf'
    with open(f,'wb') as g:g.write(lit('packs_concat.rpf',x['start'],min(2<<20,x['stored'])));g.truncate(x['stored'])
    r=subprocess.run([V+'bin/openrage-cli','rpf9','list',f,'--json','--exe',V+'game/eboot.self.bin'],capture_output=True)
    json.dump(json.loads(r.stdout),open(D+f't_{a}.json','w'));return a,len(json.loads(r.stdout))
for a in('cd7a054a02ce9125','e18982f358261309','54c764cc3f91862f','9e76bf2d48c3a0bf','dbf88f3cf8798bfc'):print(tab(a),flush=True)
