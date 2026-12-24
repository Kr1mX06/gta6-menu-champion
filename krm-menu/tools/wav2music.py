# wav2music.py : sons VI-Emotes (zip release, scripts/vi_emotes/rdr/<id>/intro.wav + loop.wav) -> music.bin
# Ordre = roue vi_emotes_rdr.luau (meme ordre que emotes.bin / krm_emo_list.h). PCM s16 mono 24 kHz (loader double -> 48 kHz stereo).
# Format : 'KMUS' u32 n, n x { u32 intro_off, intro_len, loop_off, loop_len } (octets depuis debut, longueurs en echantillons), puis PCM.
import sys, zipfile, wave, io, re, struct
import numpy as np
ROOT = r'C:\ps5-autoloader\krims-menu'
ZIP = ROOT + r'\vi-emotes-release\VI-Emotes-v1.1.zip'
LST = ROOT + r'\vi-emotes\scripts\lib\vi_emotes_rdr.luau'
OUT = sys.argv[1] if len(sys.argv) > 1 else ROOT + r'\krm-console\music.bin'
RATE = 24000
items = re.findall(r'\{ id = "([^"]+)", label = "([^"]+)"', open(LST, encoding='utf-8').read())
z = zipfile.ZipFile(ZIP)
names = set(z.namelist())

def pcm(path):
    if path not in names: return np.zeros(0, np.int16)
    w = wave.open(io.BytesIO(z.read(path)))
    sr, ch, sw = w.getframerate(), w.getnchannels(), w.getsampwidth()
    a = np.frombuffer(w.readframes(w.getnframes()), dtype={1: np.uint8, 2: np.int16}[sw]).astype(np.float32)
    if sw == 1: a = (a - 128) * 256
    a = a.reshape(-1, ch).mean(axis=1)
    if sr != RATE:
        n = int(len(a) * RATE / sr)
        a = np.interp(np.arange(n) * (sr / RATE), np.arange(len(a)), a)
    return np.clip(a * 0.8, -32768, 32767).astype(np.int16)

hdr = 8 + 16 * len(items)
body, tab, off = [], [], hdr
for cid, _ in items:
    base = 'scripts/vi_emotes/rdr/%s/' % cid
    it, lp = pcm(base + 'intro.wav'), pcm(base + 'loop.wav')
    tab.append((off, len(it), off + it.nbytes, len(lp)))
    body += [it.tobytes(), lp.tobytes()]; off += it.nbytes + lp.nbytes
with open(OUT, 'wb') as f:
    f.write(b'KMUS' + struct.pack('<I', len(items)))
    for t in tab: f.write(struct.pack('<4I', *t))
    for b in body: f.write(b)
print(OUT, len(items), 'sons', off // 1048576, 'Mo')
