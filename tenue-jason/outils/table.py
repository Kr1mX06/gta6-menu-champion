# table des fiches comme menu : lit cat2.bin (catalogue ; correctif bob = parent 06CE9B27 seulement, remis ici)
import struct,re
from collections import Counter,defaultdict
x=bytearray(open('C:/Users/UTILISATEUR/AppData/Local/Temp/essais/s/627537292564/scratchpad/cat2.bin','rb').read());x[0x68e0c:0x68e10]=struct.pack('<I',0x199BB539);x=bytes(x)
u=lambda o:struct.unpack_from('<I',x,o)[0];q=lambda o:struct.unpack_from('<Q',x,o)[0]
NB=27
st=[];a=0x9830
for i in range(NB):st.append(a);a+=(u(0x1c+16*i)+15)&~15
P=lambda o:(lambda v:st[(v&0xfffff)-2]+(v>>20) if v else 0)(q(o))
F={}
for b,n in((3,19827),(4,1)):
    for i in range(n):o=st[b-1]+88*i;F[u(o)]=o
def tag(h,t):
    for _ in range(8):
        o=F.get(h)
        if not o:return []
        a=P(o+0x30)
        for i in range(struct.unpack_from('<H',x,o+0x38)[0] if a else 0):
            e=a+24*i
            if u(e)==t and u(e+12):b=P(e+16);return [u(b+4*j) for j in range(u(e+12))]
        h=u(o+4)
    return []
def genre(h):
    v=tag(h,0x3a57a0fc)[:32];m=any(i in(0x1c2b2213,0x69bf94f9,0xec8426cf) for i in v);f=any(i in(0x6d155a1b,0x5c0bdd1f,0x581034ce) for i in v)
    return 0 if m and not f else 1 if f and not m else 2
s_=open('../krm-champion-v16/krm-toile/champ2/ch_wdata.h',encoding='utf8').read()
def bl(n):a=s_.index(n);return s_[a:s_.index('};',a)]
CAT={int(r[0],16):tuple(map(int,r[1:])) for r in re.findall(r'\{0x([0-9a-f]+)u,(\d+)u,(\d+),(\d+),(\d+),(\d+),(\d+)\}',bl('D_WCAT[515]'))}
