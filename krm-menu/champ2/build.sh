#!/bin/sh
# compile le blob CHAMPION (clang + lld suffisent, pas de SDK)
set -e
cd "$(dirname "$0")"
F="--target=x86_64-unknown-elf -ffreestanding -fPIC -fvisibility=hidden -fno-stack-protector -mno-red-zone -O2 -march=znver2 -fno-asynchronous-unwind-tables -Wno-gnu-folding-constant -Wall"
clang $F -c champ2.c -o champ2.o; clang --target=x86_64-unknown-elf -c entry_ch.S -o entry_ch.o
ld.lld -T ch2.ld -pie --apply-dynamic-relocs --no-dynamic-linker --hash-style=sysv -o champ2.elf entry_ch.o champ2.o
llvm-objcopy -O binary champ2.elf champ2.bin
python3 gen_champ2.py champ2.elf champ2.bin krm_champ2_blob.h
