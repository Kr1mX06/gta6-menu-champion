#!/usr/bin/env python3
"""gen_font2.py - polices + icones du nouveau menu (krm_glass2.h) -> krm_font2.h
usage : python gen_font2.py <InterDisplay.ttc|dossier Inter> krm_font2.h
Police Inter (Rasmus Andersson, licence SIL OFL 1.1). Icones et palmier : dessines ici, code original."""
import sys, math, random
from PIL import Image, ImageDraw, ImageFont
SC = 1.5
D, OUT = sys.argv[1], sys.argv[2]
CH = [chr(c) for c in range(32, 127)] + list("àâäçéèêëîïôöùûüœÀÂÇÉÈÊËÎÏÔÙÛ·‹›°×€’–…")
def font(file, px): return ImageFont.truetype(D + "/" + file, px)
FONTS = [("title", font("InterDisplay-BlackItalic.otf", round(46 * SC)), sorted(set("CHAMPIONS"))),
         ("row", font("InterDisplay-Medium.otf", round(19 * SC)), CH),
         ("small", font("InterDisplay-SemiBold.otf", round(13.5 * SC)), CH),
         ("head", font("InterDisplay-Bold.otf", round(22 * SC)), CH)]

# ---------------------------------------------------------------- icones (grille 24, trait 2, x8 puis reduit)
K = 8
class Pen:
    def __init__(s, px, py=None, gx=24.0, gy=None):
        s.w, s.h = px, py or px
        s.im = Image.new("L", (s.w * K, s.h * K), 0); s.d = ImageDraw.Draw(s.im)
        s.k = px * K / gx
    def P(s, *p): return [(x * s.k, y * s.k) for x, y in p]
    def line(s, pts, w=1.9, c=255):
        q = s.P(*pts); W = w * s.k
        s.d.line(q, fill=c, width=max(1, round(W)), joint="curve")
        for x, y in q: s.d.ellipse((x - W / 2, y - W / 2, x + W / 2, y + W / 2), fill=c)
    def poly(s, pts, c=255): s.d.polygon(s.P(*pts), fill=c)
    def disc(s, x, y, r, c=255): s.d.ellipse([v * s.k for v in (x - r, y - r, x + r, y + r)], fill=c)
    def ring(s, x, y, r, w=1.9): s.disc(x, y, r + w / 2); s.disc(x, y, r - w / 2, 0)
    def rr(s, x0, y0, x1, y1, r, w=None, c=255):
        b = [v * s.k for v in (x0, y0, x1, y1)]
        s.d.rounded_rectangle(b, r * s.k, fill=c if w is None else None, outline=c, width=round((w or 1) * s.k))
    def arc(s, x, y, r, a0, a1, w=1.9): s.line([(x + r * math.cos(math.radians(a0 + (a1 - a0) * i / 40)), y + r * math.sin(math.radians(a0 + (a1 - a0) * i / 40))) for i in range(41)], w)
    def out(s): return s.im.resize((s.w, s.h), Image.LANCZOS)

def star(p, cx, cy, R, r, rot=-90, c=255):
    p.poly([(cx + (R if i % 2 == 0 else r) * math.cos(math.radians(rot + 36 * i)), cy + (R if i % 2 == 0 else r) * math.sin(math.radians(rot + 36 * i))) for i in range(10)], c)
def ic_self(p): p.ring(12, 7.6, 3.7); p.arc(12, 21, 7.4, 180, 360); p.line([(4.6, 21), (19.4, 21)])
def ic_star(p): star(p, 12, 12.6, 10.6, 4.6); star(p, 12, 12.6, 6.6, 2.9, c=0)
def ic_car(p):
    p.line([(3.6, 12.2), (5.9, 6.6), (7.2, 5.6), (16.8, 5.6), (18.1, 6.6), (20.4, 12.2)]); p.rr(2.6, 11.2, 21.4, 18.2, 2.2, 1.9)
    p.disc(7, 14.7, 1.35); p.disc(17, 14.7, 1.35); p.line([(5.2, 18.6), (5.2, 20)], 2.6); p.line([(18.8, 18.6), (18.8, 20)], 2.6)
def ic_gun(p):
    p.ring(12, 12, 7.4)
    for a in range(4):
        c, s = [(1, 0), (0, 1), (-1, 0), (0, -1)][a]; p.line([(12 + 4.4 * c, 12 + 4.4 * s), (12 + 10.2 * c, 12 + 10.2 * s)])
    p.disc(12, 12, 1.4)
def ic_pin(p):
    p.poly([(4.6, 11.6), (19.4, 11.6), (12, 22.6)]); p.disc(12, 9.6, 7.7); p.disc(12, 9.6, 5.8, 0); p.poly([(7.0, 12.6), (17.0, 12.6), (12, 19.4)], 0); p.disc(12, 9.6, 2.5)
def ic_world(p):
    p.ring(12, 12, 9.2); p.line([(3, 12), (21, 12)], 1.7)
    for sx in (-1, 1): p.line([(12 + sx * 4.4 * math.sin(math.radians(a)), 12 - 9 * math.cos(math.radians(a))) for a in range(0, 181, 9)], 1.7)
def ic_shirt(p):
    p.line([(8.4, 3.6), (3, 6.6), (5, 11.4), (7.4, 10.4), (7.4, 20.4), (16.6, 20.4), (16.6, 10.4), (19, 11.4), (21, 6.6), (15.6, 3.6)]); p.arc(12, 3.4, 3.4, 5, 175)
def ic_bolt(p): p.poly([(13.6, 1.6), (4.4, 13.6), (11, 13.6), (9.8, 22.4), (19.6, 9.8), (12.8, 9.8)])
def ic_shop(p):
    p.line([(4, 9.4), (5.6, 3.8), (18.4, 3.8), (20, 9.4)]); p.line([(3.6, 9.6), (20.4, 9.6)])
    for x in (6.4, 12, 17.6): p.arc(x, 9.6, 2.75, 0, 180)
    p.line([(5, 13.4), (5, 20.4), (19, 20.4), (19, 13.4)]); p.rr(9.6, 14.6, 14.4, 20.4, .8, 1.7)
def ic_home(p):   # maison : toit, murs, porte, cheminee
    p.line([(2.8, 11.8), (12, 3.6), (21.2, 11.8)]); p.line([(5.4, 10.4), (5.4, 20.4), (18.6, 20.4), (18.6, 10.4)]); p.line([(17.2, 4.4), (17.2, 7.4)]); p.poly([(9.7, 20.8), (9.7, 14.2), (14.3, 14.2), (14.3, 20.8)])
def ic_gear(p):
    for a in range(8):
        c, s = math.cos(math.radians(45 * a + 22.5)), math.sin(math.radians(45 * a + 22.5)); p.line([(12 + 7 * c, 12 + 7 * s), (12 + 9.4 * c, 12 + 9.4 * s)], 3.4)
    p.ring(12, 12, 6.6, 2.0); p.ring(12, 12, 2.5, 1.7)
def ic_eye(p):
    p.line([(1.8, 12), (5.4, 7.6), (9.2, 5.7), (12, 5.4), (14.8, 5.7), (18.6, 7.6), (22.2, 12), (18.6, 16.4), (14.8, 18.3), (12, 18.6), (9.2, 18.3), (5.4, 16.4), (1.8, 12)]); p.ring(12, 12, 3)
def ic_cross(p): p.line([(6, 6), (18, 18)], 2.6); p.line([(18, 6), (6, 18)], 2.6)
def ic_circle(p): p.ring(12, 12, 7, 2.6)
def ic_info(p): p.disc(12, 12, 10); p.disc(12, 7.2, 1.5, 0); p.line([(12, 11), (12, 17)], 2.4, 0)
def ic_chev(p): p.line([(9, 5.4), (15.6, 12), (9, 18.6)], 2.5)
def ic_chevl(p): p.line([(15, 5.4), (8.4, 12), (15, 18.6)], 2.5)
def ic_star2(p): star(p, 12, 12.8, 11, 4.8)
ICONS = [("self", ic_self), ("star", ic_star), ("car", ic_car), ("gun", ic_gun), ("pin", ic_pin), ("world", ic_world), ("shirt", ic_shirt), ("bolt", ic_bolt), ("home", ic_home), ("gear", ic_gear), ("eye", ic_eye)]
SMALL = [("cross", ic_cross), ("circle", ic_circle), ("info", ic_info), ("chev", ic_chev), ("chevl", ic_chevl), ("star", ic_star2)]

def palm(w, h, lean, seed):
    rnd = random.Random(seed); p = Pen(w, h, 100.0); H = 100.0 * h / w
    top = (50 + lean, 38); base = (50 - lean * .9, H)
    n = 46; pts = []
    for i in range(n + 1):
        t = i / n; x = base[0] + (top[0] - base[0]) * (t ** 1.7); y = base[1] + (top[1] - base[1]) * t; pts.append((x, y, 2.9 - 1.5 * t))
    for i in range(n): p.line([pts[i][:2], pts[i + 1][:2]], pts[i][2] * 1.5)
    for a, L in ((-172, 46), (-150, 50), (-122, 44), (-94, 40), (-62, 44), (-34, 50), (-10, 46), (18, 38), (162, 38)):   # palmes : nervure + folioles tombantes
        a = math.radians(a + rnd.uniform(-5, 5)); prev = top
        for j in range(1, 27):
            t = j / 26; x = top[0] + math.cos(a) * L * t; y = top[1] + math.sin(a) * L * t * .72 + 30 * t * t
            p.line([prev, (x, y)], 1.5 * (1 - t) + .5)
            fl = 14 * math.sin(math.pi * min(1, t * .9 + .12))
            for sx in (-1, 1): p.line([(x, y), (x + sx * fl * .34 + math.cos(a) * fl * .35, y + fl * .85)], .95)
            prev = (x, y)
    p.disc(top[0] - 2, top[1] + 2.4, 2.4); p.disc(top[0] + 2.4, top[1] + 2.8, 2.2)
    return p.out()

L = ["/* krm_font2.h - genere par gen_font2.py, ne pas editer. Police Inter (SIL OFL 1.1), icones originales. Alpha 4 bits. Echelle %.2f */" % SC, "#pragma once", "#include <stdint.h>",
     "#define KF_SCALE %.4ff" % SC, "#define KF_BPP4 1", "typedef struct { uint16_t cp; uint8_t w, h; int8_t ox, oy; uint8_t adv; uint32_t off; } kf_glyph;",
     "typedef struct { const kf_glyph *g; int n; int asc, line; const uint8_t *bits; } kf_font;"]
meta, tot = [], 0
def dump(name, gl, asc, line):
    global tot
    bits = b"".join(g[-1] for g in gl); off = 0; tot += len(bits) + 16 * len(gl)
    L.append("static const uint8_t kf2_%s_bits[%d] = {" % (name, len(bits)))
    L.extend("  " + ",".join(map(str, bits[i:i + 48])) + "," for i in range(0, len(bits), 48)); L.append("};")
    L.append("static const kf_glyph kf2_%s[%d] = {" % (name, len(gl)))
    for cp, w, h, ox, oy, adv, bt in gl:
        assert w < 256 and h < 256 and -129 < ox < 128 and -129 < oy < 128 and adv < 256, (name, cp, w, h, ox, oy, adv)
        L.append("  { %d,%d,%d,%d,%d,%d,%d }," % (cp, w, h, ox, oy, adv, off)); off += len(bt)
    L.append("};"); meta.append((name, len(gl), asc, line))
def pack4(im):   # 4 bits / pixel, ligne alignee octet (poids faible = pixel pair) : moitie memoire
    w, h, d = im.width, im.height, im.tobytes(); o = bytearray()
    q = lambda v: (v * 15 + 127) // 255
    for y in range(h):
        r = [q(v) for v in d[y * w:(y + 1) * w]] + [0]
        o += bytes(r[i] | r[i + 1] << 4 for i in range(0, w, 2))
    return bytes(o)
def crop(cp, im, ox, oy, adv):
    b = im.getbbox()
    if not b: return (cp, 0, 0, 0, 0, adv, b"")
    c = im.crop(b); return (cp, c.width, c.height, ox + b[0], oy + b[1], adv, pack4(c))
for name, f, chars in FONTS:
    asc, desc = f.getmetrics(); gl = []
    for c in sorted(set(chars), key=ord):
        w = round(f.getlength(c)); im = Image.new("L", (w + 60, asc + desc + 20), 0)
        ImageDraw.Draw(im).text((20, 0), c, font=f, fill=255); gl.append(crop(ord(c), im, -20, 0, w))
    dump(name, gl, asc, asc + desc)
px = round(23 * SC); gl = []
for i, (n, fn) in enumerate(ICONS): p = Pen(px); fn(p); gl.append(crop(65 + i, p.out(), 0, 0, px))
dump("icon", gl, px, px)
ps = round(14 * SC); gl = []
for i, (n, fn) in enumerate(SMALL): p = Pen(ps); fn(p); gl.append(crop(65 + i, p.out(), 0, 0, ps))
dump("ico2", gl, ps, ps)
dump("palm", [crop(65, palm(150, 168, 9, 3), 0, 0, 150), crop(66, palm(104, 128, -8, 8), 0, 0, 104)], 1, 1)
L.append("enum { KF_TITLE, KF_ROW, KF_SMALL, KF_HEAD, KF_ICON, KF_ICO2, KF_PALM, KF_COUNT };")
L.append("static const kf_font KF[KF_COUNT] = {"); L += ["  { kf2_%s, %d, %d, %d, kf2_%s_bits }," % (n, c, a, l, n) for n, c, a, l in meta]; L.append("};")
L.append("enum { " + ", ".join("KI2_%s = %d" % (n.upper(), 65 + i) for i, (n, _) in enumerate(ICONS)) + " };")
L.append("enum { " + ", ".join("KI3_%s = %d" % (n.upper(), 65 + i) for i, (n, _) in enumerate(SMALL)) + " };")
open(OUT, "w", encoding="utf-8", newline="\n").write("\n".join(L) + "\n"); print("krm_font2.h", tot, "octets")
