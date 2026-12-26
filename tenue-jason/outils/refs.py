from xref import *
def refs(L):
    o={t:[] for t in L};b=C.tobytes() if 0 else None
    for al in range(4):
        n=(len(C)-al)//4;v=np.frombuffer(C[al:al+4*n].tobytes(),'<i4').astype('i8');p=np.arange(n,dtype='i8')*4+al+T[3]+B;s=v+p
        for t in L:
            for k in(4,5,6,8):o[t]+=[int(a) for a in p[np.flatnonzero(s==t-k)]]
    return {t:sorted(x) for t,x in o.items()}
def ins(a):
    for s in range(a-2,a-9,-1):
        i=next(md.disasm(rd(s,16),s),None)
        if i and i.address+i.size>=a+4 and 'rip' in i.op_str:return i
if __name__=='__main__':
    for t,L in refs([int(x,16) for x in sys.argv[1:]]).items():
        print('==',hex(t),len(L))
        for a in L:
            i=ins(a)
            if i and (len(L)<25 or re.match(r'mov (qword|dword) ptr \[rip',i.mnemonic+' '+i.op_str) or i.mnemonic=='lea'):print('  ',hex(i.address),i.mnemonic,i.op_str)
