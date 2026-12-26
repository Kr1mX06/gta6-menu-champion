# WSL : tables rpf (entete seulement, fichier creux RAM) -> tetes/
import subprocess,json,os,sys
from concurrent.futures import ThreadPoolExecutor as T
R='/mnt/c/ps5-autoloader/krims-menu/';B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/';D='/dev/shm/tb/';os.makedirs(D,exist_ok=True)
def un(p):
    n=p.split('/')[-1];f=D+n;z=int(subprocess.run(['curl','-sI','-m','20',B+p],capture_output=True,text=True).stdout.split('Content-Length:')[1].split()[0])
    with open(f,'wb') as g:
        for a in range(0,min(z,24<<20),8<<20):
            e=min(z,a+(8<<20))-1;d=subprocess.run(['curl','-s','-m','40','-r',f'{a}-{e}',B+p],capture_output=True).stdout;g.write(d)
            if a==0:pass
        g.truncate(z)
    r=subprocess.run([R+'vimod/bin/openrage-cli','rpf9','list',f,'--json','--exe',R+'vimod/game/eboot.self.bin'],capture_output=True,text=True)
    try:L=json.loads(r.stdout)
    except Exception:return n,z,(r.stdout+r.stderr)[-300:]
    json.dump(L,open(R+'krm-tenue/tetes/'+n[:-4]+'.json','w'))
    from collections import Counter
    return n,z,len(L),Counter((x['kind']) for x in L).most_common(8),sorted([(x['real'],x['hash'],x['name']) for x in L if x['kind']=='resource'],reverse=True)[:8]
with T(3) as e:
    for o in e.map(un,['pack/core_restofworld/core_restofworld.rpf','pack/story000/story000.rpf','pack/story000_restofworld/story000_restofworld.rpf']):print(o,flush=True)
