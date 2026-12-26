# WSL RAM : dechiffre archives langues, cherche texte
import subprocess,json,os,sys,re
from concurrent.futures import ThreadPoolExecutor as T
R='/mnt/c/ps5-autoloader/krims-menu/';B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/data_concat.rpf';D='/dev/shm/lg/';os.makedirs(D,exist_ok=True)
L=[x for x in json.load(open(R+'krm-tenue/tetes/data_concat.json')) if 26e6<x['real']<45e6]
def un(x):
    d=subprocess.run(['curl','-s','-m','60','-r',f"{x['start']}-{x['start']+(1<<20)-1}",B],capture_output=True).stdout;f=D+x['hash'];open(f+'.rpf','wb').write(d);os.truncate(f+'.rpf',x['real'])
    r=subprocess.run([R+'vimod/bin/openrage-cli','rpf9','list',f+'.rpf','--json','--exe',R+'vimod/game/eboot.self.bin'],capture_output=True,text=True)
    try:J=json.loads(r.stdout)
    except Exception:return x['hash'],r.stderr[-200:]
    return x['hash'],x['real'],len(J),sorted([(e['real'] or 0,e['hash'],e['kind'],e['cipher']) for e in J],reverse=True)[:4]
with T(4) as e:
    for o in e.map(un,L):print(o)
