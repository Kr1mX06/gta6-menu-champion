from rang import *
import pickle,gzip,sys
I=pickle.loads(gzip.open('index_images.pkl.gz').read());R=pickle.loads(gzip.open('renvois_images.pkl.gz').read())
def anc(h):
    o=[]
    while h in F and len(o)<9:o.append(h);h=u(F[h]+4)
    return o
def S(h):
    o=F[h];n=u(o+12);p=P(o+16) if n else 0
    return {u(p+0xb8*i):[q(p+0xb8*i+8+8*j) for j in range(4)] for i in range(n)}
SS={h:S(h) for h in F};US=Counter(v for h in F for v in {z[1] for z in SS[h].values()})
def inf(i):
    j=R.get(i,i) if i not in I else i
    if j not in I:return None
    b=bytes.fromhex(I[j][0][2].replace(' ',''));return int.from_bytes(b[4:8],'little')>>3&255,(int.from_bytes(b[:4],'little')&0x3fff)+1,I[j][0][0]
if __name__=='__main__':
    for c in map(lambda a:int(a,16),sys.argv[1:]):
        print('=====',W(CAT[c][0]));G=defaultdict(list)
        for h in F:
            if u(F[h]+0x18)==c and genre(h)==0:
                for k in anc(h):
                    if 0x44e21c90 in SS[k] and SS[k][0x44e21c90][1]:
                        z=SS[k][0x44e21c90];mo=next((SS[y][0x44e21c90][0] for y in anc(k) if 0x44e21c90 in SS[y] and SS[y][0x44e21c90][0]),0);G[(z[1],mo)].append(h);break
        for (i,mo),v in sorted(G.items(),key=lambda a:len(a[1])):
            if i in(0x2e67967223889f9d,0xd2288f458ac8c7e2):continue
            print('%016x'%i,inf(i),'fiches',US[i],'mod %016x'%mo,'pieces',len(v),[nom(h)+'/%08X'%h for h in v[:6]])
