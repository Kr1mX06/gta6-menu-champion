import sys;sys.argv=['x'];exec(open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/pso.py').read().split("if __name__")[0])
for m in(b'PSCH',b'PMAP',b'PSIN',b'STRE',b'STRS',b'PSIG',b'CHKS',b'PFOR',b'PSST'):
    i=x.find(m);print(m,hex(i),x[i:i+16].hex(' ') if i>=0 else '')
print('fin calc',hex(a));import re
i=0x94cc00
for o in range(a-64,a+0x140,16):print(hex(o),x[o:o+16].hex(' ',4))
# zeros/trous: afficher 48 octets autour debut calcule de chaque bloc
for b in range(1,28):print(b,hex(T[b-1][0]),hex(st[b-1]),x[st[b-1]-32:st[b-1]].hex(' ',4),'|',x[st[b-1]:st[b-1]+48].hex(' ',4))
