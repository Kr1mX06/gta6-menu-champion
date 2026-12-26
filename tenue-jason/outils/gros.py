from voirb import *
def serre(ms):
    r=[]
    for m in ms:
        k=(m['P'][m['F']][:,:,0]>0).all(1);j=np.unique(m['F'][k])
        if len(j):t=np.full(len(m['P']),-1);t[j]=np.arange(len(j));r.append(dict(P=m['P'][j],F=t[m['F'][k]],N=m['N'][j],U=[z[j] for z in m['U']],mat=m['mat']))
    return r
G={'croco_veste':('veste',12,0,(.105,.40,.1),2600),'croco_pantalon':('pantalon',38,0,(-.145,-.195,.09),2600),'tn_cote':('baskets',90,8,None,None),'tn_talon':('baskets',180,8,None,None),'casq_dos':('casquette',180,8,None,None),'casq_face':('casquette',0,8,None,None)}
for k in sys.argv[1:]:
    n,a,b,c,e=G[k];ms=mod(n);ms=serre(ms) if n=='baskets' else ms;f=S_+(n if n!='casquette' else 'casquette_zoneB')+'_relue.png'
    Image.fromarray(rend(ms,a,b,460,380,tex=tx(f,n),cen=np.array(c) if c else None,ech=e)).save(S_+f'gros_{k}.png')
