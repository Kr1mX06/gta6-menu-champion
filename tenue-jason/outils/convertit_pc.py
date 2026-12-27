# WSL. comme convertit.py, mais lit la copie PC (.original), jamais la console. fmt = octet de format force (0x43 = vraies couleurs)
import struct,subprocess,os,hashlib,shutil,json,sys
R='/mnt/c/ps5-autoloader/krims-menu/';E=R+'krm-tenue/tenue_blanche/';C=R+'vimod/bin/openrage-cli';P=128
W={'l_veste_2k':('2_3',4078,None),'l_veste':('2_3',263,0x43),'l_pantalon':('2_3',1727,None),'t_requin':('2_3',1696,None),'t_relief':('2_3',2876,None),'h_requin':('2_3',1696,None),'h_relief':('2_3',2876,None),'g_veste_A':('2_3',263,0x43),'g_veste_B':('2_3',263,0x43),'g_pantalon':('2_3',1727,None),'f_casquette':('2_3',230,None),'f_requin':('2_3',1696,None),'f_chaussette':('2_3',5507,None),'noir_veste':('2_3',263,0x43),'noir_pantalon':('2_3',1727,None),'noir_casquette':('2_3',230,None),'uni_veste':('2_3',263,0x43),'uni_pantalon':('2_3',1727,None),'uni_casquette':('2_3',230,None),'baskets':('2_3',4238,None)}
Q=json.load(open(E+'correctifs.json'));ref=lambda n:open(E+f'ttdb_peds_{W[n][0]}.original','rb')
def fait(nom):
    pk,N,fmt=W[nom];g=ref(nom);D=f'/dev/shm/pc_{nom}/';shutil.rmtree(D,ignore_errors=True);os.makedirs(D)
    h=g.read(512<<10);n=struct.unpack_from('<I',h,8)[0];e=lambda i:16+16*i;pg=lambda i:struct.unpack_from('<I',h,e(i)+8)[0]&0x1fffff;a,b=pg(N),pg(N+1);z=(b-a)*4096;g.seek(a*4096);o=g.read(z);cle=h[16+16*n+8*N:][:8][::-1].hex()
    E2=[bytearray(h[e(i):e(i)+16]) for i in(N,N+1)];K=h[16+16*n+8*N:][:16];av=E2[0][4]
    if fmt:E2[0][4]=fmt
    for v,p in zip(E2,(P,P+b-a)):struct.pack_into('<I',v,8,struct.unpack_from('<I',v,8)[0]&~0x1fffff|p)
    m=h[:8]+struct.pack('<I',2)+h[12:16]+E2[0]+E2[1]+K;m+=bytes(P*4096-len(m));f=m+o+bytes(65536*4);open(D+'av.ttpf','wb').write(f)
    def run(*x):
        r=subprocess.run([C,'ttpf',*x],capture_output=True,text=True)
        if r.returncode:sys.exit('ECHEC '+' '.join(x)+r.stdout+r.stderr)
        return (r.stdout+r.stderr).strip()[-90:]
    run('replace',D+'av.ttpf','#0',E+nom+'.png','-o',D+'ap.ttpf','--quality','high');t=open(D+'ap.ttpf','rb').read();assert len(t)==len(f) and t[:P*4096]==f[:P*4096] and t[P*4096+z:]==f[P*4096+z:]
    q=t[P*4096:P*4096+z];x=run('export',D+'ap.ttpf',D+'re','--index','0');[shutil.copy(D+'re/'+y,E+nom+'_relue.png') for y in os.listdir(D+'re')]
    open(E+nom+'_origine.bin','wb').write(o);open(E+nom+'_neuve.bin','wb').write(q);H=lambda b:hashlib.sha256(b).hexdigest()
    Q[nom]=dict(paquet=f'ttdb_peds_{pk}.ttpf',index=N,position=a*4096,octets=z,sha_origine=H(o),sha_neuve=H(q))
    if fmt:
        w=e(N)+4&~3;k=nom+'_fmt';oo=h[w:w+4];nn=bytes([fmt])+oo[1:];open(E+k+'_origine.bin','wb').write(oo);open(E+k+'_neuve.bin','wb').write(nn);Q[k]=dict(paquet=Q[nom]['paquet'],index=N,position=w,octets=4,sha_origine=H(oo),sha_neuve=H(nn));print('format',hex(av),'->',hex(fmt),'a',hex(w),oo.hex(),nn.hex())
    print(nom,cle,hex(a*4096),z,H(q)[:12],x)
for k in sys.argv[1:] or W:fait(k)
json.dump(Q,open(E+'correctifs.json','w'),indent=1);print('FINI')
