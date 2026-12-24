#!/bin/sh
# Compile ChampionMenu.asi (MinGW-w64, Linux ou MSYS2). Aucun SDK a telecharger. Le dossier champion-gta6-pc doit etre a cote.
set -e
cd "$(dirname "$0")"
x86_64-w64-mingw32-dlltool -d shv.def -l libshv.a
x86_64-w64-mingw32-gcc -O2 -fno-strict-aliasing -Wall -Wextra -Wno-missing-field-initializers -Wno-misleading-indentation -shared -static -s -o ChampionMenu.asi champion5.c libshv.a -luser32
rm -f libshv.a
