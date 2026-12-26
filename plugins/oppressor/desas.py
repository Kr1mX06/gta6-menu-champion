import sys,struct
from capstone import *
f=open('C:/ps5-autoloader/krims-menu/re/gta6_eboot_1002001.elf','rb'); h=f.read(64)
off,=struct.unpack_from('<Q',h,32); n,=struct.unpack_from('<H',h,56)
f.seek(off); ph=[struct.unpack('<IIQQQQQQ',f.read(56)) for _ in range(n)]
def rd(a,k):
    v=a-0x400000
    for t,fl,o,va,pa,fs,ms,al in ph:
        if t==1 and va<=v<va+fs: f.seek(o+v-va); return f.read(k)
md=Cs(CS_ARCH_X86,CS_MODE_64)
for s in sys.argv[1:]:
    a=int(s.split(':')[0],16); k=int(s.split(':')[1]) if ':' in s else 60
    print('=====',hex(a)); c=0
    for i in md.disasm(rd(a,2500),a):
        print(hex(i.address),i.mnemonic,i.op_str); c+=1
        if c>=k or i.mnemonic=='int3': break
import re
print('--- constantes')
for s in sys.argv[1:]:
    a=int(s.split(':')[0],16)
    for i in md.disasm(rd(a,2500),a):
        m=re.search(r'rip \+ (0x\w+)',i.op_str)
        if m and 'ss' in i.mnemonic or m and 'ps' in i.mnemonic:
            t=i.address+i.size+int(m.group(1),16); b=rd(t,16)
            if b: print(hex(i.address),i.mnemonic,struct.unpack('<4f',b))
        if i.mnemonic=='int3': break
