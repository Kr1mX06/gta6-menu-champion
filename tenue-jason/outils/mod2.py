import sys;exec(open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/mod.py').read().split('# 1.')[0])
P={x['hash'][2:]:x for x in json.load(open(T+'packs_concat.json'))}
C={'sweat002':'19489f901a2de416','sweat005':'bfe24ad8b443553c','veste007':'c8c309337f84ab9e','veste008':'cee2a8311173bbeb','pant003':'9e54475a7d372e97','pant005':'41fd0cfaba1214be','pant012':'7fb79912967115f5','pant013':'665898383a2af131','pant014':'ba5f33d460d35c44',
'casq000':'1e517f3668f62751','casq001':'a63f8699db08ee7a','casq006':'a7b64c49936c8180','casq007':'8ccef4723148d358','casq008':'8a2ec80771f92029','casq009':'0666e65bdca46dd8',
'bask004':'334205ae54311c63','bask000':'4abfdc6851df9ef0','bask050':'c463f5d4f6dfcce2','bask003':'3ded90a3a5fbf3e2','bask062':'cf3d6947ec1e613a','bask027':'ee82dba648b764dd','bask001':'891e30a04b239dd2','bask020':'6d187905420a4322','bask0001':'c2c0357aca0daaab','bask011':'c6ce5462b7013ec3','bask025':'a20b8513651fa4b9','bask008':'331f0bbdfc29b6be','bask054':'a4d21011891d4762'}
os.makedirs(D+'m',exist_ok=True)
tot=0
for a in('cd7a054a02ce9125','e18982f358261309','54c764cc3f91862f','9e76bf2d48c3a0bf','dbf88f3cf8798bfc'):
    L=json.load(open(D+f't_{a}.json'));s=sorted(x['start'] for x in L)+[P[a]['stored']]
    for n,h in C.items():
        e=[x for x in L if x['hash'][2:]==h]
        if not e:continue
        e=e[0];z=e['stored'] or min(q for q in s if q>e['start'])-e['start']
        b=lit('packs_concat.rpf',P[a]['start']+e['start'],z);tot+=z
        with open(D+f'{a}.rpf','r+b') as g:g.seek(e['start']);g.write(b)
        r=subprocess.run([V+'bin/openrage-cli','rpf9','extract',D+f'{a}.rpf',D+'m/'+n,'--entry','0x'+h,'--exe',V+'game/eboot.self.bin'],capture_output=True,text=True)
        print(n,a[:6],e['index'],e['kind'],z,b[:4],(r.stdout+r.stderr).strip().split('\n')[-1][:110],flush=True)
print(tot)
