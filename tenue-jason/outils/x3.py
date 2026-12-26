import sys;exec(open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/mod.py').read().split('# 1.')[0])
P={x['hash'][2:]:x for x in json.load(open(T+'packs_concat.json'))}
want,L=json.load(open(D+'want.json'))
for n,h in want.items():
    for a in L[n][::-1]:
        if a not in P or not os.path.exists(D+f't_{a}.json'):print(n,a,a in P);continue
        J=json.load(open(D+f't_{a}.json'));e=[x for x in J if x['hash'][2:]==h]
        if not e:print(n,a,'pas la');continue
        e=e[0];s=sorted(x['start'] for x in J)+[P[a]['stored']];z=min(q for q in s if q>e['start'])-e['start']
        b=lit('packs_concat.rpf',P[a]['start']+e['start'],z)
        with open(D+f'{a}.rpf','r+b') as g:g.seek(e['start']);g.write(b)
        print(n,a,z,'ok',flush=True);break
