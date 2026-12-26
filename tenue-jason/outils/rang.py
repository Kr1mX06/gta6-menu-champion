from table import *
import math
a=s_.index('D_W[19927] = {')+14;b=bytes(int(i)&255 for i in s_[a:s_.index('}',a)].replace('\n','').split(',') if i.strip())
W=lambda o:b[o:b.index(b'\0',o)].decode()
WW={int(p,16):int(y) for p,y in re.findall(r'\{0x([0-9a-f]+)u,(\d+)u\}',bl('D_WWORD[442]'))}
NN={int(p,16):int(y) for p,y in re.findall(r'\{0x([0-9a-f]+)u,(\d+)u\}',bl('D_WNAME[7236]'))}
a=s_.index('D_WN[62081]');a=s_.index('{',a)+1;wn=bytes(int(i)&255 for i in s_[a:s_.index('}',a)].replace('\n','').split(',') if i.strip())
a=s_.index('D_WSTEM[357]');a=s_.index('{',a)+1;ST=[int(i.strip().rstrip('u'),0) for i in s_[a:s_.index('}',a)].replace('\n','').split(',') if i.strip()]
def nom(h):
    if h in NN:
        o=NN[h];t=W(ST[(wn[o]-1)*255+wn[o+1]-1]);z=wn[o+2:wn.index(0,o+2)].decode();return t+(' '+z if z else '')
    p=[]
    for t in(0xa9473ab4,0xe60617ae,0x7b0e292d):
        v=tag(h,t)
        if v and v[0] in WW:p.append(W(WW[v[0]]))
    return ' '.join(p)+' %04X'%(h&0xffff) if p else 'Pièce %08X'%h
if __name__=='__main__':
    for h in(0x277ca394,0x3ce8c9bc,0x3a96e69f,0x3db36a5d,0xf808ca61):
        c=u(F[h]+0x18);s=genre(h);L=sorted(k for k,o in F.items() if u(o+0x18)==c and genre(k)==s);i=L.index(h);N=CAT[c][1+s];E=N-len(L);p=h/2**32
        m=i+1+E*p;d=1.96*math.sqrt(E*p*(1-p));print('\n%08X'%h,nom(h),'genre',s,'connu',i+1,'/',len(L),'menu',N,'estime %.0f +-%.0f'%(m,d),'depuis bas %.0f'%(N-m+1))
        print('  ',[(nom(k),'%08X'%k) for k in L[max(0,i-4):i]],'>>',[(nom(k),'%08X'%k) for k in L[i+1:i+5]])
    print({(d_:=re.findall(r'\{(\d+),(\d+),(\d+)\}',s_[s_.index('D_WGRP[10][3]'):][:300])) and 0})
    cs=list(CAT);G=[tuple(map(int,g)) for g in d_]
    for c in(0x9925c067,0xb82d0dba,0x1d4c528a,0xd7c6badd):
        i=cs.index(c);g=[j for j,(t,f,n) in enumerate(G) if f<=i<f+n][0];print(W(G[g][0]),'ligne',g+1,'/',len(G),'|',W(CAT[c][0]),'ligne',i-G[g][1]+1,'/',G[g][2])
