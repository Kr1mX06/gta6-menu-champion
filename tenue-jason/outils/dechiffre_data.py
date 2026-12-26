# WSL : dechiffre data.rpf en RAM, cherche categories
import shutil,subprocess,os,struct,sys
R='/mnt/c/ps5-autoloader/krims-menu/';B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/';D='/dev/shm/dt/';os.makedirs(D,exist_ok=True)
z=58576848 if 0 else int(subprocess.run(['curl','-sI','-m','20',B+'data.rpf'],capture_output=True,text=True).stdout.split('Content-Length:')[1].split()[0])
with open(D+'data.rpf','wb') as g:
    for a in range(0,z,8<<20):g.write(subprocess.run(['curl','-s','-m','40','-r',f'{a}-{min(z,a+(8<<20))-1}',B+'data.rpf'],capture_output=True).stdout)
r=subprocess.run([R+'vimod/bin/openrage-cli','rpf9','extract',D+'data.rpf',D+'o','--decrypt','--exe',R+'vimod/game/eboot.self.bin'],capture_output=True,text=True);print((r.stdout+r.stderr)[-300:])
C=(0x9925c067,0xb82d0dba,0x1d4c528a,0xd7c6badd,0x277ca394,0xf808ca61);n=0
for d,_,F in os.walk(D+'o'):
    for f in F:
        b=open(d+'/'+f,'rb').read();n+=1;c=[b.count(struct.pack('<I',i))+b.upper().count(b'%08X'%i) for i in C]
        if sum(c)>3:print(f,len(b),b[:16],c)
print(n);[shutil.copy(d+'/'+f,R+'krm-tenue/fiches_plus_'+f[-40:]) for d,_,F in os.walk(D+'o') for f in F if (lambda b:b.count(struct.pack('<I',C[2]))>200 and b.count(struct.pack('<I',0xE13EBAF8)))(open(d+'/'+f,'rb').read())]
