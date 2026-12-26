# WSL RAM : cherche mots dont empreinte = libelles voulus
import subprocess,os,re,sys
from concurrent.futures import ThreadPoolExecutor as T
R='/mnt/c/ps5-autoloader/krims-menu/';B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/';n='common.rpf';D='/dev/shm/jt/';os.makedirs(D,exist_ok=True)
z=58576848;
with T(3) as e:open(D+n,'wb').write(b''.join(e.map(lambda a:subprocess.run(['curl','-s','-m','40','-r',f'{a}-{min(z,a+(8<<20))-1}',B+n],capture_output=True).stdout,range(0,z,8<<20))))
os.truncate(D+n,58598208 if 0 else os.path.getsize(D+n))
r=subprocess.run([R+'vimod/bin/openrage-cli','rpf9','extract',D+n,D+'o','--decrypt','--exe',R+'vimod/game/eboot.self.bin'],capture_output=True,text=True);print((r.stdout+r.stderr)[:200])
import collections
W={0x6ad8395f:'casq bas prix',0xf44e99dd:'noir delave',0x08b0aa6a:'logo mid',0xf667206e:'camo gris',0x422f937e:'fiche'}
tk=set();src={}
for d,_,F in os.walk(D+'o'):
    for f in F:
        b=open(d+'/'+f,'rb').read()
        if b.count(b'\0')>len(b)//4:continue
        for t in re.findall(rb'[A-Za-z0-9_]{5,70}',b):
            t=t.lower()
            if t not in src:src[t]=f
print('mots',len(src));open(D+'m','wb').write(b'\n'.join(src))
c=r'''#include <stdio.h>
#include <string.h>
int main(){char s[256];while(fgets(s,256,stdin)){s[strcspn(s,"\n")]=0;unsigned h=0;for(char*p=s;*p;p++){h+=(unsigned char)*p;h+=h<<10;h^=h>>6;}h+=h<<3;h^=h>>11;h+=h<<15;printf("%08x %s\n",h,s);}}'''
import shutil
if shutil.which('gcc'):
    open(D+'h.c','w').write(c);subprocess.run(['gcc','-O2',D+'h.c','-o',D+'h']);o=subprocess.run([D+'h'],stdin=open(D+'m'),capture_output=True,text=True).stdout
    for l in o.splitlines():
        if int(l[:8],16) in W:print(W[int(l[:8],16)],l,src[l[9:].encode()])
else:print('pas gcc')
