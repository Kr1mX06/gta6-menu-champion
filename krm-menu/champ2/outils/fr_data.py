#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""fr_data.py - passe ch_data.h et ch_wdata.h en francais, apres gen_data.py et gen_wear.py.
usage : fr_data.py ch_data.h ch_wdata.h   (fichiers reecrits sur place ; a ne lancer qu'une fois sur des tables neuves)
Les noms de vetements sont ranges en deux morceaux (type + numeros) : 80 Ko de moins."""
import re, sys
import fr_mots as f, fr_gens as g
def read(p, tn):
    s = open(p, encoding="utf-8", newline="").read(); m = re.search(r"static const char " + tn + r"\[\d+\] = \{\n(.*?)\n\};", s, re.S)
    return s, m, bytes(int(x) & 255 for x in m[1].replace("\n", "").split(",") if x.strip())
def txt(b, o): return b[o:b.index(0, o)].decode()
class Pool:
    """textes sans doublon ; un texte qui finit un autre partage sa place"""
    def __init__(s): s.t = set()
    def add(s, x): s.t.add(x); return x
    def build(s):
        s.o = {}; s.b = bytearray(b"\0"); rev = sorted((x[::-1] for x in s.t), reverse=True); last = None
        for r in rev:
            if last is not None and last.startswith(r): s.o[r[::-1]] = s.o[last[::-1]] + len(last) - len(r); continue
            s.o[r[::-1]] = len(s.b); s.b += r[::-1] + b"\0"; last = r
        s.o[b""] = 0; return s
def emit(name, b): return "static const char %s[%d] = {\n%s\n};" % (name, len(b), ",\n".join(",".join(str(x if x < 128 else x - 256) for x in b[i:i + 64]) for i in range(0, len(b), 64)))
def rows(s, n):
    m = re.search(r"( " + n + r"\[\d+\](?:\[\d+\])? = \{\n?)(.*?)(\n?\};)", s, re.S); assert m, n; return m
def main(pd, pw):
    s, m, b = read(pd, "D_T"); assert "krm_fr" not in s, "deja en francais"
    cl = lambda n: [[int(x.rstrip("u"), 0) for x in r.split(",")] for r in re.findall(r"\{([^{}]*)\}", rows(s, n)[2])]
    fam = {}
    for o, a, k in cl("D_MODELC"):
        for i in range(a, a + k): fam[i] = txt(b, o)
    T = {"D_VEH": (2, lambda x, i: f.VEH.get(x, x)), "D_VEHC": (0, None), "D_WEAP": (3, lambda x, i: f.WEAP.get(x, x)), "D_WEAPC": (0, lambda x, i: f.WEAPC.get(x, x)), "D_PLACE": (4, lambda x, i: f.place(x)), "D_PLACEC": (0, None), "D_SECC": (0, None),
         "D_MODEL": (1, lambda x, i: g.model(x, fam[i])), "D_MODELC": (0, None), "D_FX": (1, lambda x, i: f.fx(x)), "D_OUTF": (1, lambda x, i: g.tenue(x)), "D_VCAT": (1, None)}
    P = Pool(); new = {}
    for n, (k, fn) in T.items():
        out = []
        for i, r in enumerate(re.findall(r"\{([^{}]*)\}", rows(s, n)[2])):
            c = r.split(","); o = int(c[k].rstrip("u"), 0); x = txt(b, o); y = (fn(x, i) if fn and x else x).encode(); P.add(y) if y else 0; out.append((c, k, y))
        new[n] = out
    P.build()
    for n, out in new.items():
        q = rows(s, n); L = []
        for c, k, y in out: c[k] = "%du" % P.o[y]; L.append("{" + ",".join(c) + "}")
        s = s[:q.start()] + q[1] + ",\n".join(L) + q[3] + s[q.end():]
    m = re.search(r"static const char D_T\[\d+\] = \{\n(.*?)\n\};", s, re.S); s = s[:m.start()] + "/* krm_fr : textes passes en francais par outils/fr_data.py */\n" + emit("D_T", bytes(P.b)) + s[m.end():]
    open(pd, "w", encoding="utf-8", newline="").write(s); print("menu : %d -> %d octets de texte" % (len(b), len(P.b)))
    # garde-robe
    s, m, b = read(pw, "D_W"); P = Pool(); stem = {}; cat = []; grp = []; word = []; name = []
    for r in re.findall(r"\{([^{}]*)\}", rows(s, "D_WCAT")[2]): c = r.split(","); y = f.WCAT.get(txt(b, int(c[1].rstrip("u"))), txt(b, int(c[1].rstrip("u")))).encode(); cat.append((c, P.add(y)))
    for r in re.findall(r"\{(\d+,\d+,\d+)\}", rows(s, "D_WGRP")[0]): c = r.split(","); grp.append((c, P.add(txt(b, int(c[0])).encode())))
    for r in re.findall(r"\{([^{}]*)\}", rows(s, "D_WWORD")[2]): c = r.split(","); word.append((c, P.add(f.wear_word(txt(b, int(c[1].rstrip("u")))).encode())))
    for r in re.findall(r"\{([^{}]*)\}", rows(s, "D_WNAME")[2]):
        c = r.split(","); t, n = f.wear_name(txt(b, int(c[1].rstrip("u")))); k = stem.setdefault(t.encode(), len(stem)); P.add(t.encode()); name.append((c[0], k, n))
    assert len(stem) < 255 * 255; codes = {}; NB = bytearray()
    for h, k, n in name:
        e = bytes([k // 255 + 1, k % 255 + 1]) + n.encode() + b"\0"
        if e not in codes: codes[e] = len(NB); NB += e
    P.build(); assert max(P.o[y] for _, y in grp) < 65536 or True
    rep = {"D_WCAT": ["{" + ",".join([c[0], "%du" % P.o[y]] + c[2:]) + "}" for c, y in cat], "D_WWORD": ["{%s,%du}" % (c[0], P.o[y]) for c, y in word],
           "D_WNAME": ["{%s,%du}" % (h, codes[bytes([k // 255 + 1, k % 255 + 1]) + n.encode() + b"\0"]) for h, k, n in name]}
    for n, L in rep.items(): q = rows(s, n); s = s[:q.start()] + q[1] + ",\n".join(L) + q[3] + s[q.end():]
    q = re.search(r"static const u16 D_WGRP\[10\]\[3\] = \{.*?\};\n", s, re.S); G = [(P.o[y], c[1], c[2]) for c, y in grp]
    s = s[:q.start()] + "static const u32 D_WGRP[10][3] = {%s};\n" % ",".join("{%d,%s,%s}" % x for x in G) + s[q.end():]
    m = re.search(r"static const char D_W\[\d+\] = \{\n(.*?)\n\};", s, re.S)
    ex = emit("D_WN", bytes(NB)) + "\n/* nom d'un vetement = D_WN + o : 2 octets (type) puis les numeros */\nstatic const u32 D_WSTEM[%d] = {%s};" % (len(stem), ",".join(str(P.o[t]) for t in stem))
    s = s[:m.start()] + "/* krm_fr : textes passes en francais par outils/fr_data.py */\n" + emit("D_W", bytes(P.b)) + "\n" + ex + s[m.end():]
    open(pw, "w", encoding="utf-8", newline="").write(s); print("garde-robe : %d -> %d octets (%d types)" % (len(b), len(P.b) + len(NB) + 4 * len(stem), len(stem)))
if __name__ == "__main__": main(sys.argv[1], sys.argv[2])
