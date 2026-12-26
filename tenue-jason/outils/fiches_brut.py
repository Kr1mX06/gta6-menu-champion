import subprocess,json,struct,sys
from concurrent.futures import ThreadPoolExecutor as T
sys.argv=['x','packs.rpf','packs']
src=open('outils/autres_cat.py').read().split("p,t=")[0];exec(src)
import os
SC=os.environ['SC']
for h in('0xf06b207fe115dd02','0x5b2d85e32f8bec06','0xfa5d24d6b6335a88','0x0145c00af3628261','0x654e18d36203be65'):
    x=[x for x in json.load(open('tetes/packs.json')) if x['hash']==h][0];n=x['real'];O=list(range(0,n,M))
    with T(2) as e:d=b''.join(e.map(lambda a:r('packs.rpf',x['start']+a,min(M,n-a)),O))
    assert len(d)==n
    print(h,n,{hex(c):d.count(struct.pack('<I',c)) for c in(0x9925c067,0xb82d0dba,0x1d4c528a,0xd7c6badd)},{hex(c):d.count(struct.pack('<I',c)) for c in(0x277ca394,0x3ce8c9bc,0x3a96e69f,0xf808ca61)})
    open(f'{SC}/{h[2:]}.pso','wb').write(d) if h in('0x5b2d85e32f8bec06',) else None
