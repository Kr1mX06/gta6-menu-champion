import sys;exec(open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/mod.py').read().split('# 1.')[0])
W={0x52fd0016f3298ab7:'bask062_n',0x2bf86c57c1279d55:'bask062_m',0x54a7dd72e9a5ee3b:'sweat_c3',0x440011ebeb3b8cb5:'casq008_m',0x5d7a3a87cc19967d:'vide',0x13b3a5b916ac7f30:'n_defaut',0xaed01792c6508f98:'pant005_m',0x1240228c669edcf4:'pant005_n',0x19b34af05e4545e3:'casq006_n',0x452bf498c952acaf:'bask050_n'}
def ls(d):
    t=subprocess.run(['curl','-s','-m','20',B+d],capture_output=True,text=True).stdout
    return [(l.split()[0][0]=='d',int(l.split()[4]),l.split()[-1]) for l in t.splitlines() if l.split() and l.split()[-1] not in('.','..')]
F_=[]
def w(d,n=0):
    for q,z,f in ls(d):
        if q and n<3:w(d+f+'/',n+1)
        elif f.endswith('.ttpf'):F_.append((d+f,z))
w('pack/',-1);print(len(F_),F_[:12])
def one(a):
    p,z=a
    try:
        h=lit(p,0,16)
        if h[:4]!=b'ETPF':return p,z,h[:4],[]
        c=struct.unpack_from('<I',h,8)[0];q=struct.unpack(f'<{c}Q',lit(p,16+16*c,8*c));return p,z,c,[(W[k],i) for i,k in enumerate(q) if k in W]
    except SystemExit as e:return p,z,str(e),[]
with F.ThreadPoolExecutor(4) as x:
    for r in x.map(one,F_):
        if r[3] or not isinstance(r[2],int) :print(*r)
