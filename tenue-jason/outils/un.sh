cd /dev/shm/tenue; V=/mnt/c/ps5-autoloader/krims-menu/vimod; O=$V/bin/openrage-cli; X=$V/game/eboot.self.bin
for u in hash_a63f8699db08ee7a.drawable_dictionary 0xa63f8699db08ee7a; do timeout 20 $O rpf9 export e18982f358261309.rpf --under $u --out g1 --as open --exe $X 2>&1 | tail -2 | head -1| cut -c1-300; done; find g1 -type f 2>/dev/null
f=$(find g -name "*jackettrack*.gltf"); python3 - "$f" <<'P'
import json,sys
g=json.load(open(sys.argv[1]));print([ (n.get('name')) for n in g['nodes']][:12],len(g['meshes']))
for m in g['materials'][:4]:print(json.dumps(m)[:1500])
print(g.get('images'),g.get('extensionsUsed'))
P
ls -l $(dirname "$f")
