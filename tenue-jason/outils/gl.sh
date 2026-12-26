cd /dev/shm/tenue; V=/mnt/c/ps5-autoloader/krims-menu/vimod; O=$V/bin/openrage-cli; X=$V/game/eboot.self.bin
for a in cd7a054a02ce9125 e18982f358261309 54c764cc3f91862f 9e76bf2d48c3a0bf; do timeout 60 $O rpf9 export $a.rpf --out g --as open --exe $X > g_$a.log 2>&1; echo $a; tail -2 g_$a.log | cut -c1-250; done
find g -type f | head -60; du -sm g; df -m /dev/shm | tail -1
