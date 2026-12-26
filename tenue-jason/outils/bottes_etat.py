from propres import *
import json,pickle,gzip
Z=json.load(open('palettes.json'));T=json.load(open('couleurs.json'));K=pickle.loads(gzip.open('catalogue.pkl.gz').read())
ab=lambda p,i:(lambda v:'%02X%02X%02X'%(v&255,v>>8&255,v>>16&255))(Z['hash_%08X'%p][i]) if 'hash_%08X'%p in Z else '?'
for h in F:
    if genre(h)!=0:continue
    A=anc(h);r=next((k for k in A if 0xDE1A40C3 in SS.get(k,{}) or 0x90351576 in SS.get(k,{})),None)
    if not r:continue
    n=next((SS[k][0x44e21c90] for k in A if 0x44e21c90 in SS.get(k,{})),(0,0));b=next((SS[k].get(0x90351576) for k in A if 0x90351576 in SS.get(k,{})),None);H=next((SS[k].get(0xDE1A40C3) for k in A if 0xDE1A40C3 in SS.get(k,{})),None)
    t=x[F[h]+0x20:F[h]+0x23];p=u(F[h]+0x1c)
    print('%08X'%h,'r%08X'%r,nom(h),'mod %016x'%n[0],'img %016x'%n[1],'B' if b else '-','H' if H else '-','pal %08x'%p,[ab(p,j) for j in t],K['hash_%08X'%h]['lay'],T.get('%08X'%h))
