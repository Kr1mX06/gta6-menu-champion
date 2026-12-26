import subprocess,json,struct
from concurrent.futures import ThreadPoolExecutor as T
B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/';W=[struct.pack('<I',c) for c in(0x6ad8395f,0xf44e99dd,0x08b0aa6a,0xf667206e)]
J=[]
for p,n in(('pack/story000/story000.rpf','story000'),('pack/core_restofworld/core_restofworld.rpf','core_restofworld'),('pack/story000_restofworld/story000_restofworld.rpf','story000_restofworld'),('common.rpf','common'),('data_concat.rpf','data_concat')):
    for x in json.load(open(f'tetes/{n}.json')):
        z=x['stored'] or x['real'] or 0
        if 0<z<12e6 and not x.get('cipher'):J.append((p,n,x['hash'],x['kind'],x['start'],z))
print(len(J),sum(j[5] for j in J)/1e6)
def f(j):
    d=subprocess.run(['curl.exe','-s','-m','30','-r',f"{j[4]}-{j[4]+j[5]-1}",B+j[0]],capture_output=True).stdout
    return j[1:4],j[5],len(d),d[:8].hex(),[d.count(w) for w in W]
R=[]
import concurrent.futures as cf,time
t0=time.time()
J.sort(key=lambda j:(j[1]=='data_concat',j[5]))
ex=T(3)
for i in range(0,len(J),24):
    if time.time()-t0>85:print('arret a',i,J[i][1]);break
    R+=list(ex.map(f,J[i:i+24]))
print('lus',sum(r[1]==r[2] for r in R));[print(r) for r in R if sum(r[4])]
