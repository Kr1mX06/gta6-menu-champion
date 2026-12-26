# WSL RAM : trouve archive francaise, sort textes vetements
import subprocess,json,os
from concurrent.futures import ThreadPoolExecutor as T
R='/mnt/c/ps5-autoloader/krims-menu/';B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/data_concat.rpf'
L=[x for x in json.load(open(R+'krm-tenue/tetes/data_concat.json')) if 33e6<x['real']<45e6]
def g(x,a,n):return subprocess.run(['curl','-s','-m','60','-r',f"{x['start']+a}-{x['start']+a+n-1}",B],capture_output=True).stdout
W=['délavé','à capuche','casquette']
def t(x):
    d=g(x,16<<20,4<<20);return x,[d.count(w.encode())+d.count(w.encode('utf-16-le')) for w in W],d[1000:1080]
with T(4) as e:Z=list(e.map(t,L))
for x,c,s in Z:print(x['hash'],c)
x=max(Z,key=lambda z:sum(z[1]))[0];D='/dev/shm/fr/';os.makedirs(D,exist_ok=True);f=D+'fr.rpf'
with T(3) as e:open(f,'wb').write(b''.join(e.map(lambda a:g(x,a,min(8<<20,x['real']-a)),range(0,x['real'],8<<20))))
r=subprocess.run([R+'vimod/bin/openrage-cli','rpf9','export',f,'--out',D+'o','--as','open','--exe',R+'vimod/game/eboot.self.bin'],capture_output=True,text=True);print(x['hash'],(r.stdout+r.stderr)[-300:])
n=0
for d,_,F in os.walk(D+'o'):
    for q in F:
        s=open(d+'/'+q,'rb').read().decode('utf8','replace');n+=1
        c=[s.lower().count(w) for w in ('délavé','capuche','casquette')]
        if sum(c)>30:print(q,len(s),c,s[:200])
print(n)
