cd /dev/shm/tenue; V=/mnt/c/ps5-autoloader/krims-menu/vimod; O=$V/bin/openrage-cli
find g -type f | head; f=$(ls m/casq001/*); xxd -l 96 $f
S=$(python3 -c "
import json;print([x['start'] for x in json.load(open('t_e18982f358261309.json')) if x['hash']=='0xa63f8699db08ee7a'][0])"); echo $S
for o in 0 16 32; do timeout 20 $O rpf scan-export e18982f358261309.rpf $((S+o)) c_$o.glb 2>&1 | tail -3 | cut -c1-400; done; ls -l c_*
timeout 20 $O rpf scan-open e18982f358261309.rpf $((S+16)) 2>&1 | head -40 | cut -c1-220
