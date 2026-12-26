cd /dev/shm/tenue; V=/mnt/c/ps5-autoloader/krims-menu/vimod; O=$V/bin/openrage-cli; X=$V/game/eboot.self.bin
f(){ $O rpf9 export $1.rpf --out g --as open --jobs 4 --memory 700 --exe $X > g_$1.log 2>&1; echo $1 $(grep Exported g_$1.log); }
f e18982f358261309 & f 54c764cc3f91862f; f 9e76bf2d48c3a0bf; wait
f cd7a054a02ce9125
while pgrep -f mod3.py >/dev/null; do sleep 2; done; f dbf88f3cf8798bfc
