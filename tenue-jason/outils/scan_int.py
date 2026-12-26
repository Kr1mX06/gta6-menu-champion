import subprocess,json,struct
from concurrent.futures import ThreadPoolExecutor as T
B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/';C=[struct.pack('<I',c) for c in(0x9925c067,0xb82d0dba,0x1d4c528a,0xd7c6badd,0xea24b45e)]
J=[]
for p,n in(('pack/story000/story000.rpf','story000'),('data_concat.rpf','data_concat'),('data.rpf','data')):
    for x in json.load(open(f'tetes/{n}.json')):
        z=x['stored'] or x['real'] or 0
        if x['kind']=='archive' and z<12e6:J.append((p,n,x['hash'],x['start'],z))
print(len(J),sum(j[4] for j in J)/1e6,'Mo')
def f(j):
    d=subprocess.run(['curl.exe','-s','-m','30','-r',f"{j[3]}-{j[3]+j[4]-1}",B+j[0]],capture_output=True).stdout
    return j[1],j[2],j[4],len(d),d[:4],d.count(b'PSIN'),[d.count(c) for c in C]
with T(4) as e:
    for o in e.map(f,J):print(o)
