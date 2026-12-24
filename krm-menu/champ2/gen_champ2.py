#!/usr/bin/env python3
"""gen_champ2.py elf bin sortie.h : meme format que gen_rt2.py, noms KRM_CH2."""
import os, subprocess, sys
here = os.path.dirname(os.path.abspath(__file__))
elf, binf, out = sys.argv[1:4]
r = subprocess.run([sys.executable, os.path.join(here, "..", "rt", "gen_rt2.py"), elf, binf, out])
if r.returncode: sys.exit(r.returncode)
s = open(out).read().replace("KRM_RT2", "KRM_CH2").replace("rt/krm_rt2.c (link -pie) par gen_rt2.py", "champ2/champ2.c par gen_champ2.py")
open(out, "w", newline="\n").write(s)
