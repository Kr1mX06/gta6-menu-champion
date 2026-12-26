import struct,glob,json,os,pickle,subprocess,re
D='/dev/shm/tenue/';M='/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/'
F={'sweat002':('19489f901a2de416','','',''),'sweat005':('bfe24ad8b443553c',),'veste008':('cee2a8311173bbeb','7451d2fd0934fd5a','752004bd2fea6f2f'),'veste007':('c8c309337f84ab9e','c0851b54b04a7a9c','a1dac7fbd6d4ab99'),
'pant003':('9e54475a7d372e97','337e9a975d8426a7','aee4071da63af8af'),'pant005':('41fd0cfaba1214be','1240228c669edcf4','aed01792c6508f98'),'pant012':('7fb79912967115f5','5d69563a43db767f','64be455e67ffdea4'),'pant013':('665898383a2af131','d98d326480575c4f','754d121d3fabecaf'),'pant014':('ba5f33d460d35c44','8b05906c69b848d5','0535e63d943c78e0'),
'casq000':('1e517f3668f62751','2a984576cb57329b','510dcf1bd7110269'),'casq001':('a63f8699db08ee7a','82cd3e39cd7b11c1','a634260b91d810a0'),'casq006':('a7b64c49936c8180','19b34af05e4545e3','5dbc20212840d179'),'casq007':('8ccef4723148d358','c5ddd0d4eaf8cddf','cf3ff7b0c13bb558'),'casq008':('8a2ec80771f92029','e3d8ccd08261e7be','440011ebeb3b8cb5'),'casq009':('0666e65bdca46dd8','eeba77b68767ea42','2803295871b12195'),
'bask004':('334205ae54311c63','13b3a5b916ac7f30','8dc90d4805245ed9'),'bask000':('4abfdc6851df9ef0','5abf98c846a3994c','1e9841ea45748886'),'bask050':('c463f5d4f6dfcce2','452bf498c952acaf','7ab49e16add92d28'),'bask003':('3ded90a3a5fbf3e2','6c17a12248823137'),'bask062':('cf3d6947ec1e613a','52fd0016f3298ab7','2bf86c57c1279d55'),'bask027':('ee82dba648b764dd','bab37b3f66d41931'),'bask001':('891e30a04b239dd2','d5a457b5a02b4c8f'),'bask020':('6d187905420a4322','e80ca454b8636db7'),'bask0001':('c2c0357aca0daaab','69867bd0b9953c15'),'bask011':('c6ce5462b7013ec3','e88520e16bc5b2c4'),'bask025':('a20b8513651fa4b9','d03757255b652b55'),'bask008':('331f0bbdfc29b6be','efa4283f70943b9f'),'bask054':('a4d21011891d4762','9ded8f0033d6b104')}
f={os.path.basename(q):open(q,'rb').read() for q in glob.glob(D+'p/*') if os.path.getsize(q)<2e6}
f={k:v for k,v in f.items() if b'\x7e\xe4\xde\x1e' in v}
print('listes',len(f))
tb={}
for q in glob.glob(M+'n_*.json'):
    for e in json.load(open(q)):tb[int(e['hash'],16)]=(q[-21:-5],e)
have={q[-21:-5] for q in glob.glob(M+'n_*.json')}
for n,w in F.items():
    o=[]
    for h in w:
        if not h:continue
        v=int(h,16);o.append((h[:6],[(k[5:],x.count(struct.pack('<Q',v))) for k,x in f.items() if struct.pack('<Q',v) in x][:3],'table' if v in tb else '',tb.get(v,('',{}))[0]))
    print(n,o)
print('tables manquantes',[q[-20:-4] for q in glob.glob(M+'n_*.rpf') if q[-20:-4] not in have])
