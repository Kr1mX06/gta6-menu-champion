D=/dev/shm/tenue; cd $D; V=/mnt/c/ps5-autoloader/krims-menu/vimod; O=$V/bin/openrage-cli; X=$V/game/eboot.self.bin
timeout 40 $O rpf9 extract kits.rpf x --entry 0xa3b79e575a544784 --exe $X 2>&1 | tail -4 | cut -c1-300; ls -l x | head; f=$(ls x/* 2>/dev/null | head -1); [ -n "$f" ] && xxd -l 128 "$f"
xxd -s 14636192 -l 96 kits.rpf
echo; timeout 40 $O rpf9 extract listes.rpf x --entry 0xb0484e0a964c4eef --exe $X 2>&1 | tail -2 | cut -c1-300; ls -l x|tail -3
ls -d $V/third_party/openrage/target ~/.cargo/registry /root/openrage* 2>/dev/null; cargo --version; ls /root | head; df -h / | tail -1
