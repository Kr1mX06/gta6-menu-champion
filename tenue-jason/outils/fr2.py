import subprocess,json,os
from concurrent.futures import ThreadPoolExecutor as T
R='/mnt/c/ps5-autoloader/krims-menu/';B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/data_concat.rpf'
L=[x for x in json.load(open(R+'krm-tenue/tetes/data_concat.json')) if 33e6<x['real']<45e6];D='/dev/shm/fr/';os.makedirs(D,exist_ok=True)
C=[R+'vimod/bin/openrage-cli','rpf9'];X=['--exe',R+'vimod/game/eboot.self.bin']
def g(x,a,n):return subprocess.run(['curl','-s','-m','60','-r',f"{x['start']+a}-{x['start']+a+n-1}",B],capture_output=True).stdout
def un(x):
    f=D+x['hash']+'.rpf'
    with open(f,'wb') as h:h.write(g(x,0,1<<20));h.truncate(x['real'])
    J=json.loads(subprocess.run(C+['list',f,'--json']+X,capture_output=True,text=True).stdout);S=sorted(e['start'] for e in J)+[x['real']]
    y=[e for e in J if e['hash']=='0x01a3b20c5137700f'][0];n=min(s for s in S if s>y['start'])-y['start']
    with open(f,'r+b') as h:h.seek(y['start']);h.write(g(x,y['start'],n))
    r=subprocess.run(C+['export',f,'--out',D+'p'+x['hash'],'--under',x['hash']+'.rpf/'+y['hash'].replace('0x','hash_')+'*','--as','open']+X,capture_output=True,text=True)
    r2=subprocess.run(C+['extract',f,D+'x'+x['hash'],'--entry',y['hash'],'--decrypt']+X,capture_output=True,text=True)
    o=[(q,open(d+'/'+q,'rb').read()[:700]) for b in('p','x') for d,_,F in os.walk(D+b+x['hash']) for q in F]
    return x['hash'],n,o,r.stderr[-200:] if not o else ''
print(un(L[0]));
