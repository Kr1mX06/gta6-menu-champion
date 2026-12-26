# WSL RAM : lit toutes tables francaises -> fr.json {cle hex: texte}
exec(open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/outils/fr2.py').read().split('def un(x)')[0])
import struct,sys
x=[x for x in L if x['hash']==(sys.argv[1] if len(sys.argv)>1 else '0xe545f7a2abc3d827')][0];f=D+'fr.rpf'
with T(4) as e:open(f,'wb').write(b''.join(e.map(lambda a:g(x,a,min(8<<20,x['real']-a)),range(0,x['real'],8<<20))))
r=subprocess.run(C+['extract',f,D+'t','--decrypt']+X,capture_output=True,text=True)
def lire(v):
    u=lambda o:struct.unpack_from('<I',v,o)[0];q=lambda o:struct.unpack_from('<Q',v,o)[0]
    if v[16:20]!=b'0DRP':return {}
    nb=struct.unpack_from('<H',v,0x4c)[0];bt=q(0x38)-0x50000000;B=[(u(bt+16*i),u(bt+16*i+4),q(bt+16*i+8)-0x50000000) for i in range(nb)];Z={}
    def res(p):
        b,o=p&0xfff,p>>20
        return (B[b-1][0],B[b-1][2]+o) if 1<=b<=nb and o<B[b-1][1] else None
    def txt(p,n=0):
        t=res(p)
        if not t:return None
        if t[0]==0x10:return v[t[1]:v.index(b'\0',t[1])].decode('utf8','replace')
        if n>2:return None
        for k in(0,8,16,24):
            if t[1]+k+8<=len(v):
                s=txt(q(t[1]+k),n+1)
                if s:return s
    for k,s,o in B:
        if k!=0x101:continue
        for i in range(s//272):
            for j in range(16):
                a=o+272*i+16+16*j
                if v[o+272*i+j]<0x80:
                    t=txt(q(a+8))
                    if t:Z['%08X'%u(a)]=t
    return Z
Z={};n=0;er=0
for d,_,F in os.walk(D+'t'):
    for q_ in F:
        n+=1
        try:Z.update(lire(open(d+'/'+q_,'rb').read()))
        except Exception as e:er+=1;le=repr(e)
print(n,'erreurs',er,le if er else '','textes',len(Z));S='/mnt/c/Users/UTILISATEUR/AppData/Local/Temp/essais/s/627537292564/scratchpad/fr.json'
json.dump({k:t for k,t in Z.items() if len(t)<70},open(S,'w'),ensure_ascii=False);print(os.path.getsize(S))
