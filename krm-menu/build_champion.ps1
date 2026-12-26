# menu CHAMPION en C -> krm_champion_toile.elf (l'ancien krm_load5.elf n'est pas touche)
$ErrorActionPreference = "Stop"
cd $PSScriptRoot
$env:PATH = "$env:USERPROFILE\scoop\apps\llvm\current\bin;$env:PATH"
$cf = '--target=x86_64-unknown-elf','-ffreestanding','-fPIC','-fvisibility=hidden','-fno-stack-protector','-O2','-march=znver2','-fno-asynchronous-unwind-tables','-Wno-gnu-folding-constant'
function ok($n) { if ($LASTEXITCODE) { throw "echec : $n" } }
# 1 menu (champ2)
cd champ2
clang @cf -DKRM_LUA -DKRM_HSUI -mno-red-zone -c champ2.c -o champ2.o; ok "champ2.c"
clang --target=x86_64-unknown-elf -c entry_ch.S -o entry_ch.o; ok "entry_ch.S"
ld.lld -T ch2.ld -pie --apply-dynamic-relocs --no-dynamic-linker --hash-style=sysv -o champ2.elf entry_ch.o champ2.o; ok "lien menu"
llvm-objcopy -O binary -R .rela.dyn champ2.elf champ2.bin; ok "objcopy menu"
python gen_champ2.py champ2.elf champ2.bin krm_champ2_blob.h; ok "gen_champ2"
# 2 runtime (dessin, noclip, emotes, Homestead, Rent Mod) : objets a part
cd ..\rt
clang @cf -DKRM_CHAMPC -DKRM_HSUI -c krm_rt2.c -o krm_rt2c.o; ok "krm_rt2.c"
clang --target=x86_64-unknown-elf -c entry2.S -o entry2c.o; ok "entry2.S"
clang --target=x86_64-unknown-elf -c noclip2_rt.S -o noclip2_rtc.o; ok "noclip2_rt.S"
ld.lld -T rt2.ld -pie --apply-dynamic-relocs --no-dynamic-linker --hash-style=sysv entry2c.o krm_rt2c.o noclip2_rtc.o -o krm_rt2c.elf; ok "lien runtime"
llvm-objcopy -O binary krm_rt2c.elf krm_rt2c.bin; ok "objcopy runtime"
python gen_rt2.py krm_rt2c.elf krm_rt2c.bin krm_rt2c_blob.h; ok "gen_rt2"
# 3 chargeur + machine Lua des plugins
cd ..
python lua\gen_pre.py; ok "gen_pre"
& ..\build.ps1 -Out krm_champion_toile.elf krm_load_champion_v130.c lua\krm_lua.c -O2 -DKRM_CHAMPC -DKRM_LUA -DKRM_HSUI; ok "chargeur"
Get-FileHash krm_champion_toile.elf | Format-List
