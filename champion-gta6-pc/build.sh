#!/bin/sh
# Compile ApercuChampion.exe (MinGW-w64, Linux ou MSYS2). Processeur AVX2 demande.
# -muse-unaligned-vector-move : evite un plantage connu de GCC avec AVX sous Windows (pile alignee sur 16).
set -e
cd "$(dirname "$0")"
x86_64-w64-mingw32-gcc -O2 -march=x86-64-v3 -Wa,-muse-unaligned-vector-move -fno-strict-aliasing -w -municode -mwindows -static -s -o ApercuChampion.exe apercu_win.c dessin.c menu/champ2.c jeu_vide.c -lgdi32 -luser32
