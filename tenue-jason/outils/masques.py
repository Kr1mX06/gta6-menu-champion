import subprocess,json,re
R='/mnt/c/ps5-autoloader/krims-menu/';x=[e for e in json.load(open(R+'krm-tenue/tetes/data.json')) if e['hash']=='0x6ab81b1b19b674e2'][0];print(x)
d=subprocess.run(['curl','-s','-m','50','-r',f"{x['start']}-{x['start']+x['stored']-1}",'ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/data.rpf'],capture_output=True).stdout[:x['real']]
open('/dev/shm/m.pso','wb').write(d);print(subprocess.run([R+'vimod/bin/openrage-cli','meta','to-xml','/dev/shm/m.pso','/dev/shm/m.xml','--anyway'],capture_output=True,text=True).stdout[-200:])
s=open('/dev/shm/m.xml').read();c=lambda v:'%02X%02X%02X/%02X'%(int(v)&255,int(v)>>8&255,int(v)>>16&255,int(v)>>24)
for k in('50F04C46','10EA866F','967C1800','4D7DEA4D','F808CA61','3CE8C9BC','3A96E69F','B3914FD3','DBE1E458','48CF114E','EA96A76D','C7192C60'):
    i=s.find(f'<Key>hash_{k}</Key>')
    if i<0:print(k,'absent');continue
    p=s[i:s.find('</Value>',i)];t=re.findall(r'<MaskTextures>(.*?)</MaskTextures>',p,re.S);m=re.findall(r'<MaskTints>(.*?)</MaskTints>',p,re.S)
    print(k,c(re.search(r'ColorTint value="(\d+)"',p)[1]),['%016x'%int(v) for v in re.findall(r'value="(\d+)"',t[0])] if t else '',[c(v) for v in re.findall(r'value="(\d+)"',m[0])] if m else '',re.findall('<MaskFlags>(.*?)<',p))
