# WSL : couleurs reglages de fiches. args lay...
import subprocess,json,re,sys
R='/mnt/c/ps5-autoloader/krims-menu/';x=[e for e in json.load(open(R+'krm-tenue/tetes/data.json')) if e['hash']=='0x4cea80659ef19fb7'][0]
B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/data.rpf';d=b''
for a in range(0,x['real'],8<<20):d+=subprocess.run(['curl','-s','-m','40','-r',f"{x['start']+a}-{x['start']+min(x['real'],a+(8<<20))-1}",B],capture_output=True).stdout
open('/dev/shm/lay.pso','wb').write(d);print(len(d)==x['real']);subprocess.run([R+'vimod/bin/openrage-cli','meta','to-xml','/dev/shm/lay.pso','/dev/shm/lay.xml','--anyway'],capture_output=True)
t=open('/dev/shm/lay.xml',encoding='utf8').read();s=t[t.find('\n  <SurfacePresets>'):]
for k in sys.argv[1:]:
    i=s.find(f'\n    <Key>{k}</Key>');j=s.find('\n    <Key>',i+5);p=s[i:j];print('##',k,len(p));c=p[p.find("<ColorParameters>"):p.find("</ColorParameters>")];print([(n[-8:],"%02X%02X%02X"%(int(v)&255,int(v)>>8&255,int(v)>>16&255),a,z) for n,v,a,z in re.findall(r"<Name>(\w+)</Name>\s*<hash_F4E53011 value=\"(\d+)\"/>\s*<hash_3DBCF2F4 value=\"(\d+)\"/>\s*<hash_AADEB53E value=\"(\d+)\"/>",c)],p[-900:])
