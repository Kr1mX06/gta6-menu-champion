# cherche structure des fiches (hash_E13EBAF8 + hash_B53667BE) dans archives : memoire seulement
import subprocess,json,struct,sys,zlib
from concurrent.futures import ThreadPoolExecutor as T
B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/';M=8<<20
S=[struct.pack(e,x) for x in(0xE13EBAF8,0xB53667BE) for e in('<I','>I')]
def r(p,a,n):
    for _ in range(3):
        d=subprocess.run(['curl.exe','-s','-m','40','-r',f'{a}-{a+n-1}',B+p],capture_output=True).stdout
        if d:return d
    return b''
p,t=sys.argv[1],json.load(open(f'tetes/{sys.argv[2]}.json'))
end=max(x['start']+(x['stored'] or x['real'] or 0) for x in t);O=list(range(0,end,M))
with T(3) as e:d=b''.join(e.map(lambda a:r(p,a,min(M,end-a)),O))
print(p,'lu',len(d),'/',end)
for x in t:
    b=d[x['start']:x['start']+(x['stored'] or x['real'] or 0)]
    c=[b.count(s) for s in S]
    if sum(c):print(x['hash'],x['kind'],x['stored'],x['real'],b[:8].hex(),c)
