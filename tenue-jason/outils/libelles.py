# WSL RAM : dechiffre packs/data, cherche table piece -> libelle
import subprocess,os,struct,sys,shutil
from concurrent.futures import ThreadPoolExecutor as T
R='/mnt/c/ps5-autoloader/krims-menu/';B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/';n=sys.argv[1];D=f'/dev/shm/lb_{n}/';os.makedirs(D,exist_ok=True)
z=int(subprocess.run(['curl','-sI','-m','20',B+n],capture_output=True,text=True).stdout.split('Content-Length:')[1].split()[0])
with T(3) as e:open(D+n,'wb').write(b''.join(e.map(lambda a:subprocess.run(['curl','-s','-m','40','-r',f'{a}-{min(z,a+(8<<20))-1}',B+n],capture_output=True).stdout,range(0,z,8<<20))))
r=subprocess.run([R+'vimod/bin/openrage-cli','rpf9','extract',D+n,D+'o','--decrypt','--exe',R+'vimod/game/eboot.self.bin'],capture_output=True,text=True)
for d,_,F in os.walk(D+'o'):
    for f in F:
        b=open(d+'/'+f,'rb').read();c=[b.count(struct.pack('<I',i)) for i in(0x6ad8395f,0xf44e99dd,0x08b0aa6a,0x422f937e,0x3ce8c9bc)]
        if sum(c):
            print(n,f,len(b),b[:12],c)
            if c[0] and len(b)<12e6:shutil.copy(d+'/'+f,'/mnt/c/Users/UTILISATEUR/AppData/Local/Temp/essais/s/627537292564/scratchpad/lib_'+f)
