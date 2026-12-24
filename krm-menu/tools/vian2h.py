# vian2h.py : poses VI-Emotes v3 (.vian) -> rt/krm_emo_data.h (blob runtime sans lib). Quats int16, clips > 120 images a 15 ips.
import struct, sys, os
SRC = r'C:\ps5-autoloader\krims-menu\vi-emotes-release\extrait\scripts\vi_emotes\poses'
NAMES = sys.argv[2:] or ['defaultdance','floss','orangejustice','takethel','electroshuffle','getgriddy','laidbackshuffle','therobot']
out = [ '/* genere par tools/vian2h.py depuis VI-Emotes v1.1 (MIT) - ne pas editer */',
        'typedef struct { uint32_t tag, alt; int16_t parent, child; uint32_t flags; float dir[3]; } pent_t;',
        'typedef struct { float fps; uint16_t frames, loop_start, nb, flags, loop; float body[9]; const pent_t *e; const int16_t *q; const float *off; } pclip_t;' ]
def F(x, p=7):
    t = '%.*g' % (p, x)
    if not any(ch in t for ch in '.en'): t += '.0'
    return t + 'f'
tot = 0; clips = []
for nm in NAMES:
    b = open(os.path.join(SRC, nm + '.vian'), 'rb').read()
    mg, v, fps, fr, nb, lp = struct.unpack_from('<4sIfIII', b, 0)
    assert mg == b'VIAN' and v == 3
    ls, fl = struct.unpack_from('<II', b, 24); o = 32
    body = struct.unpack_from('<9f', b, o); o += 36
    ents = []
    for i in range(nb):
        tag, alt, pe, ce, f = struct.unpack_from('<IIiiI', b, o); d = struct.unpack_from('<3f', b, o + 20); o += 32
        ents.append((tag, alt, pe, ce, f, d))
    st = 3 + 4 * nb
    data = struct.unpack_from('<%df' % (st * fr), b, o)
    step = 2 if fr > 120 else 1
    idx = list(range(0, fr, step)); nfr = len(idx)
    q = []; off = []
    for f in idx:
        p = data[f * st:(f + 1) * st]; off += p[:3]
        for k in range(nb):
            qq = p[3 + 4 * k:7 + 4 * k]
            q += [max(-32767, min(32767, int(round(c * 32767)))) for c in qq]
    c = nm.upper()
    out.append('static const pent_t E_%s[%d] = {' % (c, nb))
    out += ['  { 0x%08xu, 0x%08xu, %d, %d, %uu, { %s, %s, %s } },' % (t, a, pe, ce, f, *[F(x) for x in d]) for t, a, pe, ce, f, d in ents]
    out.append('};')
    out.append('static const int16_t Q_%s[%d] = {' % (c, len(q)))
    for i in range(0, len(q), 24): out.append('  ' + ','.join(str(x) for x in q[i:i + 24]) + ',')
    out.append('};')
    out.append('static const float O_%s[%d] = {' % (c, len(off)))
    for i in range(0, len(off), 12): out.append('  ' + ','.join(F(x, 5) for x in off[i:i + 12]) + ',')
    out.append('};')
    clips.append('  { %s, %d, %d, %d, %u, %d, { %s }, E_%s, Q_%s, O_%s },' % (F(fps / step), nfr, ls // step, nb, fl, lp, ', '.join(F(x) for x in body), c, c, c))
    tot += len(q) * 2 + len(off) * 4 + nb * 32
    print(nm, 'frames', fr, '->', nfr, 'ls', ls, 'flags ents', sorted(set(e[4] for e in ents)))
out.append('static const pclip_t PCLIPS[%d] = {' % len(NAMES)); out += clips; out.append('};')
open(sys.argv[1], 'w', newline='\n').write('\n'.join(out) + '\n')
print('octets donnees', tot)
