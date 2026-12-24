from lib import *
# relocs
rel={}
sh=struct.unpack_from('<Q',b,0x28)[0]; n=struct.unpack_from('<H',b,0x3c)[0]
for i in range(n):
    o=sh+64*i
    if struct.unpack_from('<I',b,o+4)[0]==4:
        ro,rs=struct.unpack_from('<QQ',b,o+0x18)
        for q in range(ro,ro+rs,24):
            a,inf,ad=struct.unpack_from('<QQq',b,q)
            if inf&0xffffffff==8: rel[a]=ad
if __name__=='__main__':
    T={0:'action',1:'page',2:'bool',3:'slider',4:'liste',5:'nombre',6:'sect'}
    kp=[a for a,(n,s) in syms.items() if n=='kPages'][0]
    for p in range(syms[kp][1]//16):
        t=rel.get(kp+16*p); c=struct.unpack_from('<i',b,v2o(kp+16*p)+8)[0]
        print(f'== page {p} n={c} {sname(t) if t else None}')
        if not t: continue
        for k in range(c):
            a=t+64*k; w=struct.unpack_from('<I',b,v2o(a))[0]
            lab=cstr(rel.get(a+8,0)) if a+8 in rel else None
            v=rel.get(a+0x10); mn,mx,st=struct.unpack_from('<iii',b,v2o(a)+0x18)
            ops=rel.get(a+0x28); ol=''
            if ops and 0<=mx<80: ol=[cstr(rel.get(ops+8*j,0)) for j in range(mx+1)]
            iv=''
            if v:
                o=v2o(v); iv=struct.unpack_from('<i',b,o)[0] if o is not None and v<0xdc29c else 0
            print(f'  {T.get(w&255,w&255)} arg={w>>8:#x} {lab!r} var={sname(v) if v else None} def={iv} [{mn},{mx}] pas {st} {ol} fn={sname(rel[a+0x30]) if a+0x30 in rel else ""}')
