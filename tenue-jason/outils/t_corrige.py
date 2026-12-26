# corrige() : chaque image tombe au bon endroit, a toute decoupe, et jamais ailleurs
__file__='C:/ps5-autoloader/krims-menu/krm-tenue/tenue_blanche/pose_blanche.py';import sys,io,contextlib,json,hashlib;sys.argv=['x']
I='C:/ps5-autoloader/krims-menu/krm-tenue/tenue_blanche/'
s=open(I+'pose_blanche.py',encoding='utf8').read()
with contextlib.redirect_stdout(io.StringIO()):exec(compile(s,I+'pose_blanche.py','exec'))
Q=json.load(open(I+'correctifs.json'));f,t,R=F['logosA'];E=16<<20;v=0
print(f,t,len(R))
for k in('veste_marine','baskets'):
    q=Q[k];o=open(I+k+'_origine.bin','rb').read();n=open(I+k+'_neuve.bin','rb').read();assert hashlib.sha256(n).hexdigest()==q['sha_neuve'] and len(o)==len(n)==q['octets'],k
    a0=q['position']//E*E;g=b''
    for a in(a0,a0+E):
        d=bytearray(b'\xa5'*E)
        for m in('veste_marine','baskets'):
            w=Q[m];oo=open(I+m+'_origine.bin','rb').read()
            for i in range(max(a,w['position']),min(a+E,w['position']+len(oo)),1<<12):d[i-a:i-a+4096]=oo[i-w['position']:i-w['position']+4096]
        x,c=corrige(a,bytes(d),R);assert len(x)==E;g+=x
    p=q['position']-a0;assert g[p:p+len(n)]==n,k;print(k,'ok',hex(q['position']))
