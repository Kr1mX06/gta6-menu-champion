# build runtime v2 compact -> rt\krm_rt2_blob.h puis loader krm_load5.elf
$ErrorActionPreference = "Stop"
cd $PSScriptRoot
$env:PATH = "$env:USERPROFILE\scoop\apps\llvm\current\bin;$env:PATH"
$cf = '--target=x86_64-unknown-elf','-ffreestanding','-fPIC','-fvisibility=hidden','-fno-stack-protector','-O2','-march=znver2','-fno-asynchronous-unwind-tables','-Wno-gnu-folding-constant'
clang @cf -c krm_rt2.c -o krm_rt2.o
clang --target=x86_64-unknown-elf -c entry2.S -o entry2.o
clang --target=x86_64-unknown-elf -c noclip2_rt.S -o noclip2_rt.o
ld.lld -T rt2.ld -pie --apply-dynamic-relocs --no-dynamic-linker entry2.o krm_rt2.o noclip2_rt.o -o krm_rt2.elf
llvm-objcopy -O binary krm_rt2.elf krm_rt2.bin
python gen_rt2.py krm_rt2.elf krm_rt2.bin krm_rt2_blob.h
cd ..
& ..\build.ps1 -Out krm_load5.elf krm_load5.c -O2
