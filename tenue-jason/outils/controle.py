# apres copie : original complet, images d'origine aux bonnes places, paquet corrige = original sauf 2 images. rien sur console
__file__='C:/ps5-autoloader/krims-menu/krm-tenue/tenue_blanche/pose_blanche.py';import sys,io,contextlib,json,hashlib,os,struct;sys.argv=['x']
I=__file__[:-15]
with contextlib.redirect_stdout(io.StringIO()):exec(compile(open(__file__,encoding='utf8').read(),__file__,'exec'))
Q=json.load(open(I+'correctifs.json'));f,t,R=F['logosA'];E=16<<20;O_=I+'ttdb_peds_2_3.original';N=PQ['logosA'];print(N)
assert os.path.getsize(O_)==t
Z=[(Q[k]['position'],Q[k]['octets'],k) for k in N]
with open(O_,'rb') as g:
    for p,n,k in Z:
        g.seek(p);d=g.read(n);assert hashlib.sha256(d).hexdigest()==Q[k]['sha_origine'],k;print(k,'origine au bon endroit')
    g.seek(0);h0=hashlib.sha256();h1=hashlib.sha256();v=0;dif=0;vide=0
    for a in range(0,t,E):
        b=g.read(E);d,k=corrige(a,b,R);v+=k;h0.update(b);h1.update(d);assert len(d)==len(b);vide+=sum(b[i:i+65536].count(0)==65536 for i in range(0,len(b)-65535,65536))
        if d!=b:
            x=bytearray(d)
            for p,n,_ in Z:
                s,e=max(p,a),min(p+n,a+len(b))
                if s<e:dif+=e-s;x[s-a:e-a]=b[s-a:e-a]
            assert bytes(x)==b,'change hors images'
assert v==sum(n for _,n,_ in Z)==dif
print('octets',t,'changes',dif,'blocs 64 Ko vides',vide);print('original',h0.hexdigest());print('paquet  ',h1.hexdigest());print('CONTROLE OK')
