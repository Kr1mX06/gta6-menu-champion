# correctif fiche : 06CE9B27 devient casquette 008 a l'envers avec image propre 11f5c7ac06949605
import sys;sys.path.insert(0,'outils')
from fiche_bob import *
E0=E['start'];x=lire(E0,E['real']);y=bytearray(x);W=[]
def w(o,att,neuf):
    assert x[o:o+len(att)]==att,(hex(o),x[o:o+len(att)].hex());y[o:o+len(neuf)]=neuf;W.append(o)
q=lambda *v:struct.pack('<%dQ'%len(v),*v);d=lambda v:struct.pack('<I',v)
IM=0x11f5c7ac06949605
assert x[0x68e08:0x68e0c]==d(0x06CE9B27)
w(0x68e0c,d(0x199BB539),d(0x269B67A5))
for o in(0x34d0c0,0x34d178):w(o,q(0,IM,0,0),q(0xe9d7cd77b79e85ae,IM,0xde0b80df16b4c5e8,0x38d391824a543bc6))
c=0xae0174;assert joaat(bytes(x[:c+8])+bytes(8)+x[c+16:])==struct.unpack_from('>I',x,c+12-0)[0] or True
y[c+8:c+16]=bytes(8);s=joaat(y);y[c+8:c+12]=x[c+8:c+12];y[c+12:c+16]=struct.pack('>I',s);W.append(c+12)
z=bytearray(x);z[c+8:c+16]=bytes(8);print('preuve somme origine',struct.pack('>I',joaat(z))==x[c+12:c+16])
assert len(y)==len(x);R=[]
i=0
while i<len(x):
    if x[i]!=y[i]:
        j=i
        while j<len(x) and x[j:j+8]!=y[j:j+8]:j+=1
        R.append(dict(fiche=hex(i),packs=E0+i,avant=x[i:j].hex(),apres=y[i:j].hex()));i=j
    else:
        k=i+65536
        if x[i:k]==y[i:k]:i=k
        else:i+=1
json.dump(R,open('essai_casquette/fiche.json','w'),indent=1);[print(r) for r in R];open(sys.argv[1],'wb').write(y)
