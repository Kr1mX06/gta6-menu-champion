from voirb import *
def serre(ms):
    r=[]
    for m in ms:
        k=(m['P'][m['F']][:,:,0]>0).all(1);j=np.unique(m['F'][k])
        if len(j):t=np.full(len(m['P']),-1);t[j]=np.arange(len(j));r.append(dict(P=m['P'][j],F=t[m['F'][k]],N=m['N'][j],U=[z[j] for z in m['U']],mat=m['mat']))
    return r
V={'veste':[(0,0),(35,0),(180,0)],'pantalon':[(0,0),(40,0),(180,0)],'baskets':[(90,8),(-55,20),(180,10)],'casquette':[(0,8),(-35,10),(180,8)]}
o=[]
for n in sys.argv[2:]:
    ms=mod(n);ms=serre(ms) if n=='baskets' else ms;f=S_+(n if n!='casquette' else 'casquette_zoneB')+'.png';o.append(np.hstack([rend(ms,a,b,520,430,tex=tx(f,n)) for a,b in V[n]]))
Image.fromarray(np.vstack(o)).save(sys.argv[1])
