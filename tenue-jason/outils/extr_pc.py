import struct,subprocess,sys,os,shutil
R='/mnt/c/ps5-autoloader/krims-menu/';E=R+'krm-tenue/';C=R+'vimod/bin/openrage-cli';P=128;N=int(sys.argv[1]);D='/dev/shm/ex/';shutil.rmtree(D,ignore_errors=True);os.makedirs(D)
g=open(E+'tenue_blanche/ttdb_peds_2_3.original','rb');h=g.read(512<<10);n=struct.unpack_from('<I',h,8)[0];e=lambda i:16+16*i;pg=lambda i:struct.unpack_from('<I',h,e(i)+8)[0]&0x1fffff;a,b=pg(N),pg(N+1);z=(b-a)*4096;g.seek(a*4096);o=g.read(z)
E2=[bytearray(h[e(i):e(i)+16]) for i in(N,N+1)];K=h[16+16*n+8*N:][:16];print('cle',K[:8][::-1].hex(),z)
for v,p in zip(E2,(P,P+b-a)):struct.pack_into('<I',v,8,struct.unpack_from('<I',v,8)[0]&~0x1fffff|p)
m=h[:8]+struct.pack('<I',2)+h[12:16]+E2[0]+E2[1]+K;m+=bytes(P*4096-len(m));open(D+'a.ttpf','wb').write(m+o+bytes(65536*4));r=subprocess.run([C,'ttpf','export',D+'a.ttpf',D+'x','--index','0'],capture_output=True,text=True);print((r.stdout+r.stderr)[-160:])
[shutil.copy(D+'x/'+y,E+f'candidats/pc_{N}.png') for y in os.listdir(D+'x')]
