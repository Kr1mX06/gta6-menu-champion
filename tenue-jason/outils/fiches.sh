set -e
free -m|head -2; df -m /dev/shm|tail -1
D=/dev/shm/tenue; mkdir -p $D/x; cd $D
O=/mnt/c/ps5-autoloader/krims-menu/vimod/bin/openrage-cli; X=/mnt/c/ps5-autoloader/krims-menu/vimod/game/eboot.self.bin
B=ftp://${PS5_HOST:?adresse PS5}:${FTP_PORT:-2121}/mnt/sandbox/PPSA38500_000/app0/packs_concat.rpf
get(){ s=$1; n=$2; : > $3; a=0; while [ $a -lt $n ]; do k=$((n-a)); [ $k -gt 16777216 ] && k=16777216; curl -s -m 25 -r $((s+a))-$((s+a+k-1)) $B >> $3; a=$((a+k)); [ $(stat -c%s $3) -eq $a ] || { echo arret $a; exit 1; }; done; }
get 718363216 185378656 kits.rpf; get 912288608 221840 listes.rpf; ls -l


