cd /dev/shm/tenue; O=/mnt/c/ps5-autoloader/krims-menu/vimod/bin/openrage-cli; T=/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes
for h in cd7a054a02ce9125 e18982f358261309 54c764cc3f91862f 9e76bf2d48c3a0bf dbf88f3cf8798bfc badbbbfdbef4830b 0f8c796556a2821e d089220d31225193; do $O meta to-xml p/hash_$h l_$h.xml --anyway 2>&1 | grep -v Wrote | cut -c1-200 & done; wait; ls -l l_*.xml
python3 - <<'P'
import json,re
T='/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/'
for a,w in(('e18982f358261309','a63f8699db08ee7a'),('54c764cc3f91862f','cee2a8311173bbeb'),('badbbbfdbef4830b','82cd3e39cd7b11c1')):
    t=open(f'/dev/shm/tenue/l_{a}.xml').read();d=str(int(w,16))
    for m in list(re.finditer(d,t))[:2]:print('#',a,t[max(0,m.start()-150):m.start()+900].replace('\n',' ')[:1000])
for a in('cd7a054a02ce9125','e18982f358261309','9e76bf2d48c3a0bf','dbf88f3cf8798bfc','54c764cc3f91862f'):
    try:L=json.load(open(T+f'n_{a}.json'));print(a,len(L),L[0])
    except Exception as e:print(a,e)
P
