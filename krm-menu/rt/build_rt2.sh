#!/bin/sh
# compile le runtime sans SDK (verification) : ./build_rt2.sh [-DKRM_CHAMPC]
set -e; cd "$(dirname "$0")"; O=${OUT:-/tmp/rt}; mkdir -p $O
CF="--target=x86_64-unknown-elf -ffreestanding -fPIC -fvisibility=hidden -fno-stack-protector -O2 -march=znver2 -fno-asynchronous-unwind-tables -Wno-gnu-folding-constant $*"
clang $CF -c krm_rt2.c -o $O/a.o; clang --target=x86_64-unknown-elf -c entry2.S -o $O/b.o; clang --target=x86_64-unknown-elf -c noclip2_rt.S -o $O/c.o
ld.lld -T rt2.ld -pie --apply-dynamic-relocs --no-dynamic-linker $O/b.o $O/a.o $O/c.o -o $O/krm_rt2.elf
llvm-objcopy -O binary $O/krm_rt2.elf $O/krm_rt2.bin; python3 gen_rt2.py $O/krm_rt2.elf $O/krm_rt2.bin $O/krm_rt2_blob.h
