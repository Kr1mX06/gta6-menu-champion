from propres import *
import json,sys
Z=json.load(open('palettes.json'));T=json.load(open('couleurs.json'))
ab=lambda p,i:(lambda v:'%02X%02X%02X'%(v&255,v>>8&255,v>>16&255))(Z['hash_%08X'%p][i]) if 'hash_%08X'%p in Z else '?'
P_=[int(a,16) for a in sys.argv[1:]]
for h in F:
    a=anc(h)
    for r in P_:
        if r in a:
            t=x[F[h]+0x20:F[h]+0x23];p=u(F[h]+0x1c);print('%08X'%r,'%08X'%h,nom(h),'g',genre(h),'pal %08x'%p,list(t),[ab(p,j) for j in t],T.get('%08X'%h),['%08x'%s for s in SS.get(h,{})][:4]);break
