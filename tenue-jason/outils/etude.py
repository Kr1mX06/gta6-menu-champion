import pickle,gzip,collections,re
D='/c/ps5-autoloader/krims-menu/krm-tenue/'.replace('/c/','C:/')
L=lambda n:pickle.loads(gzip.open(D+n+'.pkl.gz').read())
K=L('catalogue');I=L('index_images');R=L('renvois_images')
def ch(n):
    o=[]
    while n in K and len(o)<12:o.append(n);n=K[n]['p']
    return o
def im(k):
    if not k:return '-'
    a=I.get(k)
    if a:
        w=int(a[0][2][:8],16);w=int.from_bytes(bytes.fromhex(a[0][2][:8]),'little');return f'{k:016x}@{a[0][0]}#{a[0][1]} {(w&0x3fff)+1}x{((w>>14)&0x3fff)+1}'
    if k in R:return f'{k:016x}->'+im(R[k])
    return f'{k:016x} ABSENT'
M={'veste':0xcea56b422d81b6d2,'pantalon':0x7fb79912967115f5,'casquette':0xe9d7cd77b79e85ae,'baskets':0xcf3d6947ec1e613a}
def fmt(k):
    if k in R and k not in I:k=R[k]
    if k not in I:return None
    return int.from_bytes(bytes.fromhex(I[k][0][2].replace(' ','')[8:16]),'little')>>3&0xff
