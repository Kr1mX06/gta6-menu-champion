# lecture du binaire GTA sur PC : xref.py appels ADR | des ADR[:n]
import struct,sys,re,bisect
from capstone import *
import numpy as np
f=open('C:/ps5-autoloader/krims-menu/re/gta6_eboot_1002001.elf','rb').read();off,=struct.unpack_from('<Q',f,32);n,=struct.unpack_from('<H',f,56);PH=[struct.unpack_from('<IIQQQQQQ',f,off+56*i) for i in range(n)];T=[p for p in PH if p[0]==1][0];B=0x400000;base=T[2]-T[3]-B
def rd(a,k):
    for p in PH:
        if p[0]==1 and p[3]<=a-B<p[3]+p[5]:o=p[2]+a-B-p[3];return f[o:o+k]
C=np.frombuffer(f,'u1',T[5],T[2])
def appels(t):
    # e8/e9 rel32
    r=[]
    for op in(0xe8,0xe9):
        i=np.flatnonzero(C[:-5]==op);v=C[i+1].astype('i8')|C[i+2].astype('i8')<<8|C[i+3].astype('i8')<<16|C[i+4].astype('i8')<<24;v=np.where(v>=1<<31,v-(1<<32),v);k=i+5+v+T[3]+B==t;r+=[(int(a)+T[3]+B,op) for a in i[k]]
    return sorted(r)
md=Cs(CS_ARCH_X86,CS_MODE_64)
def des(a,k=60):
    for c,i in enumerate(md.disasm(rd(a,k*16),a)):
        if c>=k or i.mnemonic=='int3':break
        yield i
if __name__=='__main__':
    if sys.argv[1]=='appels':
        for t in sys.argv[2:]:
            L=appels(int(t,16));print(t,len(L),[hex(a) for a,_ in L][:80])
    else:
        for s in sys.argv[2:]:
            a,k=(s+':60').split(':')[:2];print('=====',a)
            for i in des(int(a,16),int(k)):print(hex(i.address),i.mnemonic,i.op_str)
