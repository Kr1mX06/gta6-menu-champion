#!/usr/bin/env python3
"""gen_rt2.py - krm_rt2.elf (ld.lld -pie --apply-dynamic-relocs) + krm_rt2.bin -> krm_rt2_blob.h
KRM_RT2 = image plate, KRM_RT2_REL = offsets R_X86_64_RELATIVE (loader ajoute base), KRM_RT2_TOTAL = __bss_end."""
import struct, sys

elf, binf, out = sys.argv[1:4]
d = open(elf, "rb").read()
shoff, = struct.unpack_from("<Q", d, 0x28)
shentsize, shnum, shstrndx = struct.unpack_from("<HHH", d, 0x3A)
secs = [struct.unpack_from("<IIQQQQIIQQ", d, shoff + i * shentsize) for i in range(shnum)]
rel, total, cloth, fgm = [], None, None, 0
for name, typ, flags, addr, off, size, link, info, align, entsize in secs:
    if typ == 4:  # SHT_RELA
        for k in range(0, size, 24):
            r_off, r_info, _ = struct.unpack_from("<QQq", d, off + k)
            if r_info & 0xffffffff != 8:
                sys.exit("reloc non RELATIVE type %d @%#x" % (r_info & 0xffffffff, r_off))
            rel.append(r_off)
    if typ == 2:  # SHT_SYMTAB
        stroff = secs[link][4]
        for k in range(0, size, 24):
            st_name, _, _, _, st_value, _ = struct.unpack_from("<IBBHQQ", d, off + k)
            n = d[stroff + st_name:d.index(b"\0", stroff + st_name)]
            if n == b"__bss_end":
                total = st_value
            if n == b"g_fgm":
                fgm = st_value
            if n == b"krm_cloth":
                cloth = st_value
if total is None:
    sys.exit("__bss_end absent")
b = open(binf, "rb").read()
L = ["/* genere depuis rt/krm_rt2.c (link -pie) par gen_rt2.py */", "#define KRM_RT2_TOTAL %#xu" % total, "#define KRM_RT2_CLOTH %#xu" % (cloth or 0), "#define KRM_RT2_FGM %#xu" % fgm,
     "static const unsigned char KRM_RT2[%d] = {" % len(b)]
for i in range(0, len(b), 32):
    L.append("  " + ",".join("0x%02x" % x for x in b[i:i + 32]) + ",")
L.append("};")
L.append("static const uint32_t KRM_RT2_REL[%d] = { %s };" % (len(rel), ", ".join("%#x" % r for r in rel)))
open(out, "w", newline="\n").write("\n".join(L) + "\n")
print("bin %d o, total %#x (%.2f Mo), %d relocs" % (len(b), total, total / 1048576, len(rel)))
