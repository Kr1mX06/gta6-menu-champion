import sys,re
src=open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/sel.py',encoding='utf8').read().split("import gzip")[0];exec(src)
MO={}
for l in open(M+'tetes/noms.txt',encoding='utf8'):
    m=re.match(r'MOT ([0-9a-f]{8}) (.*)',l)
    if m:MO['hash_'+m[1].upper()]=m[2].strip()
import json,os
idx=pickle.load(open(D+'idx.pkl','rb'))
for k in('hash_48AE90F4','hash_19EB6048','hash_33CC5326','hash_3F2A326A','hash_555F1E19'):
    print(k,N.get(k[5:].lower()),chain(k),'pal',K[k]['pal'],K[k]['t'],K[k]['lay'])
    for s,v in st(k).items():print('  ',s,MO.get(s,''),f'{v[1]:016x} nor {v[2]:016x}',idx.get(v[2],['-'])[0][0])
for l in open(M+'tetes/noms.txt',encoding='utf8'):
    pass
