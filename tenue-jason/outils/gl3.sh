cd /dev/shm/tenue; V=/mnt/c/ps5-autoloader/krims-menu/vimod; O=$V/bin/openrage-cli; X=$V/game/eboot.self.bin
for p in $(pgrep -f 'tetes/gl2.sh') $(pgrep -f 'openrage-cli rpf9 export (e18982f358261309|9e76bf2d48c3a0bf).rpf --out g '); do [ $p != $$ ] && { ps -o pid,args -p $p | tail -1 | cut -c1-100; kill $p; }; done
python3 - > voulu.txt <<'P'
import json,re
T='/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/'
C=dict(l.split() for l in open(T+'h.txt'));w,_=json.load(open('want.json'));C.update(w)
open(T+'h.txt','w').write('\n'.join(f'{a} {b}' for a,b in C.items()))
for a in('cd7a054a02ce9125','e18982f358261309','54c764cc3f91862f','9e76bf2d48c3a0bf','dbf88f3cf8798bfc'):
    s={x['hash'][2:] for x in json.load(open(f't_{a}.json'))}
    for n,h in C.items():
        if h in s:print(a,h)
P
wc -l voulu.txt
e(){ [ -d g/$1.rpf/hash_$2.drawable_dictionary ] || timeout 60 $O rpf9 export $1.rpf --out g --under $1.rpf/hash_$2.drawable_dictionary --as open --exe $X 2>&1 | grep Exported | sed "s/^/$2 /" | cut -c1-90; }
export -f e; export O X; time xargs -P 4 -L 1 bash -c 'e $0 $1' < voulu.txt
bash /mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/cm.sh
