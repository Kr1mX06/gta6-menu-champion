import json,subprocess,os,concurrent.futures as F
from collections import Counter
T='../krm-tenue/tetes';B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/packs_concat.rpf'
L=json.load(open(T+'/packs_concat.json'))
def g(x):
    p=f"{T}/n_{x['hash'][2:]}.rpf";n=min(1<<20,x['stored']);s=x['start']
    if not os.path.exists(p):subprocess.run(['curl.exe','-s','-m','25','-r',f'{s}-{s+n-1}',B,'-o',p])
    r=subprocess.run(['cmd','/c','bin\\openrage-wsl.cmd','rpf9','list',p,'--json','--exe','game/eboot.self.bin'],capture_output=True)
    try:q=json.loads(r.stdout);json.dump(q,open(p[:-3]+'json','w'));return x['hash'],x['stored'],len(q),dict(Counter(y['kind'] for y in q)),[y['name'] for y in q if y['name']][:2]
    except Exception:return x['hash'],x['stored'],r.stderr[-160:]
with F.ThreadPoolExecutor(4) as p:
    for r in p.map(g,L):print(*r)
