from tbl import *
S={n:a for a,(n,s) in syms.items()}
def raw(n): a=S[n]; o=v2o(a); return b[o:o+syms[a][1]]
def txt(n,o): t=raw(n); return t[o:t.index(b'\0',o)].decode()
if __name__=='__main__':
    for c,t in(('kVehClass','kVehText'),('kWeapClass','kWeapText')):
        r=raw(c); st=12
        for i in range(len(r)//st):
            a,n,z=struct.unpack_from('<HHI',r,i*st); print(c,a,n,txt(t,z) if z<len(raw(t)) else z)
    for c,t in(('kPlaceCats','kPlaceText'),('kSecretCats','kSecretText'),('kModelCats','kModelText')):
        r=raw(c)
        for i in range(len(r)//12):
            z,a,n,h=struct.unpack_from('<IHHI',r,i*12); print(c,a,n,txt(t,z),hex(h))
    for c in 'ABC':
        r=raw('kPostFx'+c); print(c,[txt('kPostFxText',struct.unpack_from('<I',r,i)[0]) for i in range(0,len(r),8)])
    r=raw('kVehCat')
    for i in range(0,len(r),8): h,o,g,x=struct.unpack_from('<IHBB',r,i); print(i//8,hex(h),txt('kVehCatNames',o),g,x,end='; ')
    r=raw('kVeh')
    for i in range(0,120*16,16): print(struct.unpack_from('<IIIBBH',r,i))
    r=raw('kWeap')
    for i in range(0,60*28,28): print(r[i:i+28].hex(' ',4))
    for i in range(6): print(raw('kWeather').hex(' ',4)[:0]); break
    print(raw('kOutfitNames')[:48].hex(' ',4), raw('kModels')[:240].hex(' ',4))
    for k in(12,14,17,22,24,31,47,48): print(k, end=' ')
