s=open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/img.py').read()
import json,glob
R='/mnt/c/ps5-autoloader/krims-menu/krm-tenue/'
H=dict(l.split() for l in open(R+'tetes/h.txt'))
S={}
for n in('sweat_ferme','pant012','envers008','bask062'):
    for p in glob.glob(R+'modeles/'+H[n]+'/*.gltf'):
        g=json.load(open(p))
        for m in g['materials']:
            print(n,m['name'],m['extras']['rage']['shader'],len(m['extras']['rage']['textures']))
            for t in m['extras']['rage']['textures']:S[n+'_'+m['name'][7:]+'_c'+t['parameter'][-1]]=int(t['texture'][5:],16)
a,b=s.index("S={"),s.index("sz={")
exec(s[:a]+"S=S\n"+s[b:])
for n,k in S.items():
    if k not in idx:print('ABSENT',n,f'{k:016x}')
