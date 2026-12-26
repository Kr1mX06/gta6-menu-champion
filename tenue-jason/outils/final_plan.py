from botte_plan import *
G=[]
for h,c in(('36529b073df3de94',C1),('41fd0cfaba1214be',hx('041936')),('b4a9155293cbe54c',L('../tenue_blanche/baskets.png')),('cfeb8c4c2570b0fc',hx('DCDCDC'))):
    for m in D(h):G.append({**m,'c':c})
a=np.hstack([ec(rend(G,q,3,520,800,tex=tex,cen=np.array((0,-.09,0)),ech=385)) for q in(0,40,180)])
B=[m for m in G if m['P'][:,1].max()<.2];b=np.hstack([ec(rend(B,q,4,780,520,tex=tex,cen=np.array((0,-.89,0)),ech=1500)) for q in(40,90)])
Image.fromarray(np.vstack([a,b])).save('../choix/T7.png')
