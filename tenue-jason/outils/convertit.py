# WSL. fabrique correctifs images meme taille, 1 texture a la fois en RAM. console lecture seule
import struct,subprocess,os,hashlib,shutil,json
R='/mnt/c/ps5-autoloader/krims-menu/';E=R+'krm-tenue/tenue_blanche/';F_={}
W={'botte_nike':('2_3',230),'veste_marine':('2_3',263),'veste':('0_3',2081),'casquette_zoneB':('0_3',5838),'casquette_zoneR':('0_3',5838),'pantalon':('1_3',5955),'baskets':('2_3',4238)}
def fait(nom,pk,N):
    D=f'/dev/shm/bl_{nom}/';os.makedirs(D,exist_ok=True);PNG=E+nom+'.png'
    B=f'ftp://{__import__("os").environ["PS5_HOST"]}:2121/mnt/sandbox/PPSA38500_000/app0/data/ttdb/peds/ttdb_peds_{pk}.ttpf'
    def lit(a,n):
        d=subprocess.run(['curl','-s','-m','50','-r',f'{a}-{a+n-1}',B],capture_output=True).stdout;assert len(d)==n,len(d);return d
    h=bytearray(lit(0,512<<10));n=struct.unpack_from('<I',h,8)[0];e=lambda i:16+16*i;pg=lambda i:struct.unpack_from('<I',h,e(i)+8)[0]&0x1fffff
    a,b=pg(N),pg(N+1);z=(b-a)*4096;o=lit(a*4096,z);print('image a',hex(a*4096),'taille',z,'cle',h[16+16*n+8*N:][:8][::-1].hex())
    P=128
    # mini repertoire : entrees 424 et 425 seulement
    E2=[bytearray(h[e(i):e(i)+16]) for i in(N,N+1)];K=bytes(h[16+16*n+8*N:][:16])
    for v,p in zip(E2,(P,P+b-a)):struct.pack_into('<I',v,8,struct.unpack_from('<I',v,8)[0]&~0x1fffff|p)
    h=bytes(h[:8])+struct.pack('<I',2)+bytes(h[12:16])+E2[0]+E2[1]+K;h+=bytes(P*4096-len(h))
    f=bytes(h)+o+bytes(65536*4);open(D+'av.ttpf','wb').write(f)
    C=R+'vimod/bin/openrage-cli'
    def run(*x):
        r=subprocess.run([C,'ttpf',*x],capture_output=True,text=True);print(' '.join(x[:2]),r.returncode,(r.stdout+r.stderr).strip()[-400:])
    run('export',D+'av.ttpf',D+'av','--index','0')
    run('replace',D+'av.ttpf','#0',PNG,'-o',D+'ap.ttpf','--quality','high')
    g=open(D+'ap.ttpf','rb').read();dif=[i for i in range(0,len(f),4096) if f[i:i+4096]!=g[i:i+4096]]
    print('taille paquet',len(f),len(g),'pages changees',len(dif),hex(dif[0]),hex(dif[-1]),'hors image',[i for i in dif if not P*4096<=i<P*4096+z])
    m=g[P*4096:P*4096+z];open(E+nom+'_origine.bin','wb').write(o);open(E+nom+'_neuve.bin','wb').write(m)
    # relecture depuis disque C dans paquet d'origine
    q=open(E+nom+'_neuve.bin','rb').read();open(D+'re.ttpf','wb').write(bytes(h)+q+bytes(65536*4));run('export',D+'re.ttpf',D+'re','--index','0')
    for s,t in(('av',nom+'_origine.png'),('re',nom+'_relue.png')):
        for x in os.listdir(D+s):shutil.copy(D+s+'/'+x,E+t);print(x)
    print('sha origine',hashlib.sha256(o).hexdigest(),'neuve',hashlib.sha256(q).hexdigest())
    assert len(o)==len(q) and g[:P*4096]==f[:P*4096] and g[P*4096+z:]==f[P*4096+z:]
    F_[nom]=dict(paquet=f'ttdb_peds_{pk}.ttpf',index=N,position=a*4096,octets=z,sha_origine=hashlib.sha256(o).hexdigest(),sha_neuve=hashlib.sha256(q).hexdigest())
import sys
if os.path.exists(E+'correctifs.json'):F_=json.load(open(E+'correctifs.json'))
for k,v in W.items():
    if not sys.argv[1:] or k in sys.argv[1:]:print('=====',k);fait(k,*v)
json.dump(F_,open(E+'correctifs.json','w'),indent=1)
