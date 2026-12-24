# genere test/t_blob.c : le banc d'essai t_champ.c joue sur le vrai blob, pose par le vrai champ2_install du chargeur
import os, sys
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
rd = lambda p: open(p, encoding='utf-8-sig', newline='').read().replace('\r\n', '\n')
t, ld, old = rd('test/t_champ.c'), rd(sys.argv[1] if len(sys.argv) > 1 else 'krm_load_champion_v41.c'), rd('test/blob_head.inc')
i = ld.index('static int champ2_install('); inst = ld[i:ld.index('\n}\n', i) + 3]
a = '#include "../champ2/champ2.c"\n#undef memset\n#undef memcpy\n#undef memcmp\n'
assert t.count(a) == 1
t = t.replace(a, a + old.replace('@INSTALL@', inst))
w = 'world(); static int nf, ns = 1; S.now = fake_now; S.real_pad = fpad;'
assert t.count(w) == 1
t = t.replace(w, 'world(); static int nf, ns = 1; for (int i = 0; i < 4; i++) memcpy((void *)FPS[i].addr, FPS[i].a, 8);\n'
  '    BB = mmap(0, 0x100000, 3, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); { int e = champ2_install((uint64_t)(uintptr_t)BB, 0x100000, (uint64_t)(uintptr_t)fpad); if (e || !S.fps60) { printf("INSTALL %d fps %u\\n", e, S.fps60); return 9; } }\n    S.now = fake_now;')
k = t.index('    { S.open = 0; fuzz = 0; no_player = 0;'); t = t[:k] + t[t.index('\n', k) + 1:]   # essai d'eau : variables internes
open('test/t_blob.c', 'w', encoding='utf-8', newline='\n').write('/* genere par champ2/outils/gen_blobtest.py */\n#define _GNU_SOURCE\n#include <sys/stat.h>\n#include <time.h>\n#include <stdarg.h>\n' + t)
