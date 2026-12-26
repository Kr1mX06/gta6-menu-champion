# sommaires archives packs_concat en RAM -> json compact dans tetes/
import sys,json,subprocess,os,struct,pickle,gzip,collections
R='/mnt/c/ps5-autoloader/krims-menu/';D='/dev/shm/tenue/';os.makedirs(D,exist_ok=True);B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/packs_concat.rpf'
P={x['hash'][2:]:x for x in json.load(open(R+'krm-tenue/tetes/packs_concat.json'))}
K=pickle.loads(gzip.open(R+'krm-tenue/catalogue.pkl.gz').read());L={int(v['lay'][5:],16) for v in K.values() if v['lay'].startswith('hash_')}
for a in sys.argv[1:]:
    x=P[a];n=min(3<<20,x['stored']);b=subprocess.run(['curl','-s','-m','30','-r',f"{x['start']}-{x['start']+n-1}",B],capture_output=True).stdout
    f=D+a+'.rpf';open(f,'wb').write(b);os.truncate(f,x['stored'])
    r=subprocess.run([R+'vimod/bin/openrage-cli','rpf9','list',f,'--json','--exe',R+'vimod/game/eboot.self.bin'],capture_output=True,text=True)
    try:J=json.loads(r.stdout)
    except Exception:print(a,len(b),r.stderr[-300:]);continue
    json.dump([[e['hash'][2:],e.get('name32'),e['kind'],e['start'],e['stored'],e['real'],e.get('name')] for e in J],open(D+a+'.json','w'))
    N={int(e['name32'],16) for e in J if e.get('name32')};H={int(e['hash'],16)&0xffffffff for e in J}|{int(e['hash'],16)>>32 for e in J}
    print(a,x['stored'],len(J),collections.Counter(e['kind'] for e in J),'nom32&lay',len(N&L),'hash&lay',len(H&L),J[0],J[-1],flush=True)
