import sys;sys.argv=['x',sys.argv[1],sys.argv[2]]
src=open('outils/autres_cat.py').read().split("for x in t:")[0].replace("with T(3) as e","with T(2) as e");exec(src)
W={n:struct.pack('<I',n) for n in(0x05317603,0xa7c8d8e0,0xfcef23e3,0x2451ecaf)}
for x in t:
    b=d[x['start']:x['start']+(x['stored'] or x['real'] or 0)];c=[b.count(w) for w in W.values()]
    if sum(c):print(p,x['hash'],x['kind'],x['real'],b[:4],c);n32=x.get('name32')
for x in t:
    for n in W:
        if (int(x['hash'],16)&0xffffffff)==n or (x.get('name32') and int(x['name32'],16)==n):print('NOM',hex(n),x['hash'],x['kind'],x['real'])
if p=='data.rpf':
    x=[x for x in t if x['hash']=='0x4cea80659ef19fb7'][0]
