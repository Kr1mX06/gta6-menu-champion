import sys;exec(open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/mod.py').read().split('# 1.')[0])
import glob
P={x['hash'][2:]:x for x in json.load(open(T+'packs_concat.json'))}
K=pickle.loads(gzip.open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/catalogue.pkl.gz').read())
def ch(n):
    o=[]
    while n in K and len(o)<12:o.append(n);n=K[n]['p']
    return o
def st(n):
    R={}
    for c in ch(n):
        for s,v in K[c]['S'].items():
            w=R.setdefault(s,[0]*4)
            for i in range(4):w[i]=w[i] or v[i]
    return R
want={'sweat_ferme':'cea56b422d81b6d2','sweat_ouvert':'aa19577a8a497b68'}
for n,k in(('000','555F1E19'),('001','CD0CAD07'),('006','4D21479D'),('007','36A1613B'),('008','0EEF4CC3'),('009','A1D686E0')):
    v=st('hash_'+k);want['envers'+n]=f"{v['hash_1465A09B'][1]:016x}"
L={}
for f in glob.glob(D+'p/*'):
    x=open(f,'rb').read()
    for n,h in want.items():
        if os.path.getsize(f)<2e6 and struct.pack('<Q',int(h,16)) in x:L.setdefault(n,[]).append(os.path.basename(f)[5:])
for n in want:print(n,want[n],L.get(n))
json.dump([want,L],open(D+'want.json','w'))
