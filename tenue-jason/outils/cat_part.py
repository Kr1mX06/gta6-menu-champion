import sys;src=open('outils/autres_cat.py').read().split("for x in t:")[0]
C=[0x9925c067,0xb82d0dba,0x1d4c528a,0xd7c6badd];exec(src)
for x in t:
    b=d[x['start']:x['start']+(x['stored'] or x['real'] or 0)];c=[b.count(struct.pack('<I',i)) for i in C]
    if sum(c)>1:print(x['hash'],x['kind'],x['stored'],x['real'],b[:8].hex(),c)
c=[d.count(struct.pack('<I',i)) for i in C];print('total brut',c)
