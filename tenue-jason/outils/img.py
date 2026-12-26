import sys;exec(open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/mod.py').read().split('# 1.')[0])
idx=pickle.load(open(D+'idx.pkl','rb'))
O=V+'bin/openrage-cli'
S={'veste007_c0':0x37A29ED574D17007,'veste007_c1':0xC0851B54B04A7A9C,'veste007_c2':0xB0DD2D9F04D6A12F,'veste007_c3':0x99A3D30746654363,'blanc':0x2e67967223889f9d,'veste008_n':0x7451d2fd0934fd5a,'pant003_n':0x337e9a975d8426a7,'pant012_n':0x5d69563a43db767f,'pant013_n':0xd98d326480575c4f,
'casq008_n':0xe3d8ccd08261e7be,'casq009_n':0xeeba77b68767ea42,'bask000_n':0x5abf98c846a3994c,'bask003_n':0x6c17a12248823137,'bask008_n':0xefa4283f70943b9f,'bask011_n':0xe88520e16bc5b2c4,'bask027_n':0xbab37b3f66d41931}
sz={'peds_loose':502124544,'ttdb_peds_0_3':2787090432,'ttdb_peds_1_3':2802380800,'ttdb_peds_2_3':2717089792,'ttdb_peds_3_3':2777649152}
os.makedirs(D+'i',exist_ok=True)
for p in sorted({idx[k][0][0] for k in S.values() if k in idx}):
    f=D+p+'.ttpf'
    if not os.path.exists(f):
        n=512<<10
        with open(f,'wb') as g:g.write(lit(f'data/ttdb/peds/{p}.ttpf',0,n));g.truncate(sz[p])
    ent=open(f,'rb').read(200000)
    for n,k in S.items():
        if idx.get(k,[('',)])[0][0]!=p:continue
        i=idx[k][0][1];w0,w4,w8,w12=struct.unpack_from('<4I',ent,16+16*i)
        w=(w0&0x3fff)+1;h=((w0>>14)&0x3fff)+1;pg=w8&0x1fffff;off=pg*4096
        z=min(int(w*h*1.5)+(256<<10),sz[p]-off)
        with open(f,'r+b') as g:g.seek(off);g.write(lit(f'data/ttdb/peds/{p}.ttpf',off,z))
        r=subprocess.run([O,'ttpf','export',f,D+'i/'+n,'--index',str(i)],capture_output=True,text=True)
        print(n,p,i,w,h,(r.stdout+r.stderr).strip().split('\n')[0][-110:],flush=True)
