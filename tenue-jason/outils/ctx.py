import sys;exec(open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/mod.py').read().split('# 1.')[0])
b=lit('textures.rpf',0,1490352);open(D+'textures.rpf','wb').write(b)
r=subprocess.run([V+'bin/openrage-cli','rpf9','list',D+'textures.rpf','--json','--exe',V+'game/eboot.self.bin'],capture_output=True,text=True)
J=json.loads(r.stdout);print(len(J));[print({k:x[k] for k in('hash','start','stored','real','kind','name')}) for x in J[:14]]
for n,k in(('bask062_n',0x52fd0016f3298ab7),('sweat_c3',0x54a7dd72e9a5ee3b),('casq008_n',0xe3d8ccd08261e7be)):
    i=b.find(struct.pack('<Q',k));print(n,hex(i))
    for o in range(i-32,i+48,16):print('  ',hex(o),b[o:o+16].hex(' ',4))
