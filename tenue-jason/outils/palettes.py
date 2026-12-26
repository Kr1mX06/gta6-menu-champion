import subprocess,json,re,collections,pickle,gzip
R='/mnt/c/ps5-autoloader/krims-menu/';O=R+'vimod/bin/openrage-cli';B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/'
def prend(a,j,h,o):
    x=[e for e in json.load(open(R+f'krm-tenue/tetes/{j}.json')) if e['hash']==h][0]
    d=subprocess.run(['curl','-s','-m','50','-r',f"{x['start']}-{x['start']+x['stored']-1}",B+a],capture_output=True).stdout[:x['real']];open(o+'.pso','wb').write(d);subprocess.run([O,'meta','to-xml',o+'.pso',o+'.xml','--anyway'],capture_output=True);return open(o+'.xml').read()
K=pickle.loads(gzip.open(R+'krm-tenue/catalogue.pkl.gz').read());s=prend('data.rpf','data','0x6ab81b1b19b674e2','/dev/shm/m')
T={k:int(v) for k,v in re.findall(r'<Key>(hash_\w+)</Key>\s*<Value>\s*<ColorTint value="(\d+)"',s)};c=lambda v:'%02X%02X%02X'%(v&255,v>>8&255,v>>16&255)
print(len(T))
for p in('hash_05317603','hash_A7C8D8E0','hash_2451ECAF','hash_FCEF23E3'):
    M=collections.defaultdict(list)
    for k,f in K.items():
        if f['pal']==p and k in T:M[int(f['t'][0])].append((c(T[k]),f['lay'][-8:],f['tags'].get('hash_E60617AE',[''])[0]))
    print(p,sum(map(len,M.values())));print('  ',[(t,v[:3]) for t,v in sorted(M.items())][:70])
for k in('C7192C60','A0FA4A0F','C5454894','E71565F7','EA96A76D','2E61F93A'):print(k,c(T['hash_'+k]) if 'hash_'+k in T else 'absent',K['hash_'+k]['pal'],K['hash_'+k]['t'])
x=prend('packs.rpf','packs','0xb16f061babc6dca8','/dev/shm/p');i=x.find('05317603');print(len(x),x[:300]);print(x[max(0,i-700):i+900])
