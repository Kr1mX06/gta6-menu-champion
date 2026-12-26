# export images du jeu en RAM (/dev/shm), lecture seule console. args: cle...
import sys,os,struct,subprocess,pickle,gzip
R='/mnt/c/ps5-autoloader/krims-menu/';D='/dev/shm/tenue/';B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/data/ttdb/peds/'
os.makedirs(D+'i',exist_ok=True);I=pickle.loads(gzip.open(R+'krm-tenue/index_images.pkl.gz').read());V=pickle.loads(gzip.open(R+'krm-tenue/renvois_images.pkl.gz').read())
sz={'peds_loose':502124544,'ttdb_peds_0_3':2787090432,'ttdb_peds_1_3':2802380800,'ttdb_peds_2_3':2717089792,'ttdb_peds_3_3':2777649152}
T=0
def lit(p,a,n):
    global T
    d=subprocess.run(['curl','-s','-m','40','-r',f'{a}-{a+n-1}',B+p+'.ttpf'],capture_output=True).stdout
    if len(d)!=n:raise SystemExit(f'arret {p} {a} {len(d)}')
    T+=n;return d
for s in sys.argv[1:]:
    k=int(s,16);k=k if k in I else V[k];p,i,h=I[k][0];w0,w4,w8,_=struct.unpack('<4I',bytes.fromhex(h.replace(' ','')));w=(w0&0x3fff)+1;H=((w0>>14)&0x3fff)+1
    if p not in sz:
        l=subprocess.run(['curl','-sI',B+p+'.ttpf'],capture_output=True,text=True).stdout;sz[p]=int(l.split('Content-Length:')[1].split()[0])
    f=D+p+'.ttpf'
    if not os.path.exists(f):
        with open(f,'wb') as g:g.write(lit(p,0,512<<10));g.truncate(sz[p])
    off=(w8&0x1fffff)*4096;z=min(int(w*H*1.5)+(256<<10),sz[p]-off)
    with open(f,'r+b') as g:g.seek(off);g.write(lit(p,off,z))
    r=subprocess.run([R+'vimod/bin/openrage-cli','ttpf','export',f,D+'i/'+s,'--index',str(i)],capture_output=True,text=True);print(s,p,i,w,H,'fmt',hex(w4),w4>>3&0xff,(r.stdout+r.stderr).strip().split('\n')[0][-140:],flush=True)
print('octets RAM',T)
