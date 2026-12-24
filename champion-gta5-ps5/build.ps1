# blob champ5v -> champ5v_blob.h puis loader champ5v_load.elf
$ErrorActionPreference = "Stop"
cd $PSScriptRoot
$env:PATH = "$env:USERPROFILE\scoop\apps\llvm\current\bin;$env:PATH"
$cf = '--target=x86_64-unknown-elf','-ffreestanding','-fno-builtin','-fPIC','-fvisibility=hidden','-fno-stack-protector','-O2','-march=znver2','-fno-asynchronous-unwind-tables'
clang @cf -c champ5v.c -o champ5v.o
clang --target=x86_64-unknown-elf -c entry5v.S -o entry5v.o
ld.lld -T champ5v.ld -pie --apply-dynamic-relocs --no-dynamic-linker entry5v.o champ5v.o -o champ5v.elf
llvm-objcopy -O binary champ5v.elf champ5v.bin
python -I gen_blob.py champ5v.elf champ5v.bin champ5v_blob.h
(Get-Content champ5v_blob.h) -replace 'KRM_RT2','CHAMP5V' | Set-Content -Encoding ascii champ5v_blob.h
& ..\build.ps1 -Out champ5v_load.elf champ5v_load.c -O2
