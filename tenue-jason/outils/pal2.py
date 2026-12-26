exec(open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/outils/palettes.py').read().split("K=pickle")[0]);
x=prend('packs.rpf','packs','0xb16f061babc6dca8','/dev/shm/p');c=lambda v:'%02X%02X%02X'%(v>>16&255,v>>8&255,v&255)
Z={m[0]:[int(v) for v in re.findall(r'value="(\d+)"',m[1])] for m in re.findall(r'<palette>(hash_\w+)</palette>\s*<hash_08676A67>(.*?)</hash_08676A67>',x,re.S)}
json.dump(Z,open(R+'krm-tenue/palettes.json','w'));print({k:len(v) for k,v in Z.items()})
for p,I in(('hash_05317603',(0,1,2,3,4,7,8,16,41,75,97,127,157,175,190,191,196)),('hash_A7C8D8E0',(0,1,2,5,133,255)),('hash_2071BB12',(16,21,22)),('hash_2451ECAF',(0,1,5,6))):
    if p in Z:print(p,[(i,c(Z[p][i])) for i in I if i<len(Z[p])],hex(Z[p][0]))
    else:print(p,'vide')
i=x.find('</hash_E457962D>');print(x[i:i+300])
