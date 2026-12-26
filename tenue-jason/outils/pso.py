import struct,collections,re,sys
x=open('/dev/shm/tenue/p/hash_f06b207fe115dd02','rb').read()
u16=lambda o:struct.unpack_from('<H',x,o)[0];u32=lambda o:struct.unpack_from('<I',x,o)[0];u64=lambda o:struct.unpack_from('<Q',x,o)[0]
T=[(u32(0x18+16*i),u32(0x1c+16*i)) for i in range(27)]
A=0x250;st=[];a=A
for h,s in T:st.append(a);a+=(s+7)&~7
def P(o):
    v=u64(o);return st[(v&0xfffff)-1]+(v>>20) if v else 0
K={}
for b in(3,4):
    for i in range(T[b-1][1]//0x58):
        o=st[b-1]+i*0x58;K[u32(o)]=o
def tags(o):
    a=P(o+0x30);return {u32(a+i*24):[u32(P(a+i*24+16)+4*j) for j in range(u32(a+i*24+12))] if u32(a+i*24+12)<200 else None for i in range(u16(o+0x38))} if a else {}
if __name__=='__main__':
    print('fin',hex(a),hex(len(x)),'pieces',len(K))
    o=K.get(0x83af5914);print(hex(o or 0),x[o:o+0x58].hex(' ',4));a=P(o+0x30);print(x[a:a+0x48].hex(' ',4))
    while o:
        print('--',f'{u32(o):08x} parent {u32(o+4):08x} cat {u32(o+0x18):08x} etats {u32(o+0xc)}')
        if u32(o+0xc):
            s=P(o+0x10)
            for k in range(min(3,u32(o+0xc))):print(x[s+k*0xb8:s+k*0xb8+0xb8].hex(' ',4))
        o=K.get(u32(o+4)) if u32(o+4) else 0
    o=K[0x83af5914]
    while o:print({f'{k:08x}':[f'{y:08x}' for y in v or []][:8] for k,v in tags(o).items()});o=K.get(u32(o+4))
