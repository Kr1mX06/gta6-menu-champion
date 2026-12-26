import sys;H=[int(a,16) for a in sys.argv[1:]];sys.argv=['x','packs.rpf','packs']
src=open('outils/autres_cat.py').read().split("for x in t:")[0].replace("T(3)","T(1)");exec(src)
for x in t:
    b=d[x['start']:x['start']+(x['stored'] or x['real'] or 0)];c=[b.count(struct.pack('<Q',h)) for h in H]
    if sum(c):print(x['hash'],x['real'],c)
