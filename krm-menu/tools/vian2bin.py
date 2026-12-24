# vian2bin.py : 118 poses VI-Emotes v3 (.vian, ordre roue vi_emotes_rdr.luau) -> emotes.bin (copie dans GTA par krm_load5)
#               + rt/krm_emo_list.h (types pclip_t + noms roue). Quats int16, clips 30 ips -> 15 ips.
# Format blob : 'KEMO' u32 n, u32 off[n] ; clip = f32 fps, u16 frames, loop_start, nb, flags, loop, pad, f32 body[9],
#               nb x 28 o (u32 tag, alt, i16 parent, child, u32 flags, f32 dir[3]), i16 q[frames*nb*4] (+pad 4), f32 off[frames*3]
import struct, sys, os, re
ROOT = r'C:\ps5-autoloader\krims-menu'
SRC = ROOT + r'\vi-emotes-release\extrait\scripts\vi_emotes\poses'
LST = ROOT + r'\vi-emotes\scripts\lib\vi_emotes_rdr.luau'
OUT_BIN = sys.argv[1] if len(sys.argv) > 1 else ROOT + r'\krm-console\emotes.bin'
OUT_H = sys.argv[2] if len(sys.argv) > 2 else ROOT + r'\krm-console\rt\krm_emo_list.h'
items = re.findall(r'\{ id = "([^"]+)", label = "([^"]+)"', open(LST, encoding='utf-8').read())
def clean(s):  # police runtime : ASCII majuscules / chiffres / ponctuation simple
    s = s.replace('\u2019', "'").replace('\u00e9', 'e').replace('\u00e8', 'e')
    return ''.join(c for c in s if 32 <= ord(c) < 127).replace('"', "'").replace('\\', '/')
blobs = []
names = []
for cid, label in items:
    b = open(os.path.join(SRC, cid + '.vian'), 'rb').read()
    mg, v, fps, fr, nb, lp = struct.unpack_from('<4sIfIII', b, 0)
    assert mg == b'VIAN' and v == 3, cid
    ls, fl = struct.unpack_from('<II', b, 24); o = 32
    body = struct.unpack_from('<9f', b, o); o += 36
    ents = []
    for i in range(nb):
        tag, alt, pe, ce, f = struct.unpack_from('<IIiiI', b, o); d = struct.unpack_from('<3f', b, o + 20); o += 32
        ents.append(struct.pack('<IIhhI3f', tag, alt, pe, ce, f, *d))
    st = 3 + 4 * nb
    data = struct.unpack_from('<%df' % (st * fr), b, o)
    step = 2 if fps > 20 and fr > 8 else 1
    idx = list(range(0, fr, step)); nfr = len(idx)
    q = []; off = []
    for f in idx:
        p = data[f * st:(f + 1) * st]; off += p[:3]
        for k in range(nb):
            q += [max(-32767, min(32767, int(round(c * 32767)))) for c in p[3 + 4 * k:7 + 4 * k]]
    c = struct.pack('<fHHHHHH9f', fps / step, nfr, ls // step, nb, fl, lp, 0, *body) + b''.join(ents)
    c += struct.pack('<%dh' % len(q), *q)
    c += b'\0' * (-len(c) % 4)
    c += struct.pack('<%df' % len(off), *off)
    blobs.append(c)
    full = clean(label)
    names.append((full.upper()[:10].rstrip(), full[:28]))
n = len(blobs)
hdr = struct.pack('<4sI', b'KEMO', n)
pos = len(hdr) + 4 * n
offs = []
for c in blobs: offs.append(pos); pos += len(c) + (-len(c) % 16)
out = hdr + struct.pack('<%dI' % n, *offs) + b''.join(c + b'\0' * (-len(c) % 16) for c in blobs)
open(OUT_BIN, 'wb').write(out)
h = ['/* genere par tools/vian2bin.py depuis VI-Emotes v1.1 (MIT) - ne pas editer. Clips : emotes.bin (IMP.emo) */',
     'typedef struct { uint32_t tag, alt; int16_t parent, child; uint32_t flags; float dir[3]; } pent_t;',
     'typedef struct { float fps; uint16_t frames, loop_start, nb, flags, loop; float body[9]; const pent_t *e; const int16_t *q; const float *off; } pclip_t;',
     '#define EMO_N %d' % n,
     'typedef struct { const char *name, *full; } emote_t;',
     'static const emote_t EMOTES[EMO_N] = {   /* ordre roue (8 par page, horaire depuis haut) */']
h += ['    { "%s", "%s" },' % nm for nm in names]
h.append('};')
open(OUT_H, 'w', newline='\n').write('\n'.join(h) + '\n')
print(n, 'clips', len(out), 'octets')
