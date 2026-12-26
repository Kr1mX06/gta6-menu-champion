cd /mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes; O=../../vimod/bin/openrage-cli; X=../../vimod/game/eboot.self.bin
g(){ $O rpf9 list n_$1.rpf --json --exe $X > /dev/shm/tenue/$1.json 2>/dev/shm/tenue/$1.err && [ -s /dev/shm/tenue/$1.json ] && cp /dev/shm/tenue/$1.json n_$1.json || tail -1 /dev/shm/tenue/$1.err | cut -c1-200; }
for h in $(python3 -c "import json;print(*[x['hash'][2:] for x in json.load(open('packs_concat.json'))])"); do [ -s n_$h.json ] && continue; [ -f n_$h.rpf ] || { echo absent $h; continue; }; g $h & while [ $(jobs -r | wc -l) -ge 4 ]; do sleep .2; done; done; wait
python3 lien.py
