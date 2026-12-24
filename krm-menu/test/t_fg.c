/* t_fg.c - menu sous FGNG : vrai krm_hook, faux FGNG. Le flip du jeu doit partir a chaque image ; mots GPU = ceux de gpu/ng_gpu_words.c.
 * clang -O2 -march=znver2 -w -DKRM_CHAMPC -DKRM_HSUI -I.. -I<fgng>/gpu -I<fgng>/common t_fg.c shots_a.o <fgng>/gpu/ng_gpu_words.c ../rt/noclip2_rt.S */
#include "../rt/krm_rt2.c"
#include "ng_gpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <time.h>
#include <pthread.h>
int usleep(unsigned);
int memcmp(const void *, const void *, size_t);
const void *shot(int k);
#define DIE(...) do { printf("ECHEC : " __VA_ARGS__); puts(""); exit(1); } while (0)
static int vrefus, page, open_, failalloc; static uint64_t clk = 50000000, flips, lastidx; static uint32_t dcbm[8192]; static fg_cb cb; static uint8_t shr[0x800 + 512];
static const void *view(void) { ch_viewd *v = (ch_viewd *)shot(page); if (v) { v->stars = 0; v->open = open_; } return v; }
static uint64_t ptime(void) { return clk; }
/* faux FGNG : comme core/stub.c + core/show.c, image ajoutee puis image du jeu, ou (cadence VRR) image ajoutee seule, l'autre partira du fil de FGNG */
static int even, nowait, added = 1; static uint64_t nb[2]; static uint32_t turn, ngn; static uint64_t blk[6], ngb;
static uint64_t real(uint64_t d, uint64_t h, uint64_t i, uint64_t m, uint64_t a, uint64_t f) { if (d != (uint64_t)&cb || h != 77) DIE("flip modifie"); if (i >= 2) { ngn++; ngb = blk[i - 2 < 2 ? i - 2 : i]; } else lastidx = i; return 0x1234; }
typedef uint64_t (*ff)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
static uint64_t sf(uint64_t d, uint64_t h, uint64_t i, uint64_t m, uint64_t a, uint64_t f)
{
    flips++; ff fn = *(ff *)(shr + 0x28); if (!fn) { uint64_t r = real(d, h, i, m, a, f); lastidx = i; return r; }
    if (*(uint32_t *)(shr + 0x420) && cb.up != dcbm) DIE("mots poses avant la generation"); lastidx = i; uint32_t *ex = (uint32_t *)(shr + 0x3f8); uint64_t g = 2 + (turn & 3); for (int k = 0; k < added; k++) nb[k] = blk[((turn + k) & 3) < 2 ? (turn + k) & 3 : ((turn + k) & 3) + 2]; if (even) { *ex += added; turn += added; return fn(d, h, g, m, a, f); } for (int k = 0; k < added; k++) { fn(d, h, 2 + (turn & 3), m, a, f); ++*ex; turn++; } return fn(d, h, i, m, a, f);
}
static int combos[4]; static int32_t thr(uint64_t *t, void *at, void *(*fn)(void *), void *a, const char *n) { return pthread_create((pthread_t *)t, 0, fn, a); }
static int32_t al(int64_t s, int64_t e, uint64_t n, uint64_t al, int32_t t, int64_t *p) { *p = 0x10000; return failalloc || (vrefus == 1 && n > FG_BYTES) || (vrefus == 2 && n > (60u << 20)) ? 0x80020023 : 0; }
static int32_t mp(void **a, uint64_t n, int32_t p, int32_t f, int64_t ph, uint64_t al) { *a = mmap(0, n, 3, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); return 0; }
static uint32_t *nop(void *c, uint32_t n) { fg_cb *b = c; if (b->up + n > b->down) return 0; uint32_t *r = b->up; b->up += n + 0; return r; }
static uint32_t flipn(int i) { for (int k = 0; !nowait && g_ff.busy && k < 20000; k++) usleep(100); clk += 33333; cb.up = cb.bottom = dcbm; cb.top = cb.down = dcbm + 8192; uint64_t f0 = flips, r = krm_hook((uint64_t)&cb, 77, i, 1, 5, 0); if (r != 0x1234 || flips != f0 + 1 || lastidx != i) DIE("flip avale"); if (*(uint64_t *)(shr + 0x28) && *(ff *)(shr + 0x28) != real) DIE("crochet FGNG reste pose"); return cb.up - dcbm; }
static uint8_t *vf; static int vlent = 300;   /* faux chargeur : livre les morceaux */
static void *vload(void *a) { uint32_t h = 0; while (IMP.enabled) { uint32_t q = IMP.vid_req; if (!q || q == h) { usleep(50); continue; } usleep(vlent); uint32_t o = (q - 1) * VID_CH, n = IMP.vid_size - o < VID_CH ? IMP.vid_size - o : VID_CH; memcpy((void *)IMP.vid_buf, vf + o, n); __atomic_store_n(&IMP.vid_have, h = q, __ATOMIC_RELEASE); } return 0; }
int main(int ac, char **av)
{
    uint8_t *const launch = shr + 0x800;
    uint8_t *gb = mmap(0, 80u << 20, 3, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); uint64_t b0 = ((uint64_t)gb + 0xffff) & ~0xffffull, b1 = b0 + (36u << 20);
    *(uint64_t *)launch = 0x32484e55414c474eull; *(uint64_t *)(launch + 0xf0) = 77; *(uint32_t *)(launch + 0xec) = 2; *(uint64_t *)(launch + 0x108) = b0; *(uint64_t *)(launch + 0x110) = b1;
    *(uint64_t *)(launch + 0x150) = 3840ull << 32; *(uint64_t *)(launch + 0x158) = 2160; *(uint64_t *)(launch + 0x168) = 0x8000000022000000ull;
    *(uint64_t *)shr = 0x314e49474e354650ull; *(ff *)(shr + 0x28) = real; *(uint32_t *)(shr + 0x420) = 1; *(uint32_t *)(launch + 0xe8) = 2; for (int k = 0; k < 6; k++) *(uint64_t *)(launch + 0x78 + 8 * k) = blk[k] = 0x2000000000ull + k * 0x2000000ull;
    IMP.pthread_create = (void *)thr; IMP.usleep = (void *)usleep;
    IMP.buf[0] = b0; IMP.buf[1] = b1; IMP.orig_setflip = sf; IMP.proc_time = ptime; IMP.enabled = 1; IMP.fg_launch = (uint64_t)launch; IMP.fg_alloc = (uint64_t)al; IMP.fg_map = (uint64_t)mp; IMP.fg_nop = (uint64_t)nop; IMP.fg_end = 1ull << 34;
    uint8_t *c = mmap(0, 1 << 20, 7, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); c[0x10] = 0x48; c[0x11] = 0xb8; *(uint64_t *)(c + 0x12) = (uint64_t)view; c[0x1a] = 0xff; c[0x1b] = 0xe0; IMP.champ = (uint64_t)c; CHS->magic = CH2_MAGIC;
    failalloc = 1; if (flipn(0) || IMP.fg_state != 2) DIE("refus memoire"); IMP.fg_state = 0; failalloc = 0;
    if (ac > 1) { FILE *f = fopen(av[1], "rb"); fseek(f, 0, 2); long z = ftell(f); rewind(f); vf = malloc(z); fread(vf, 1, z, f); fclose(f); IMP.vid_size = z; vrefus = ac > 2 ? atoi(av[2]) : 0; pthread_t t; pthread_create(&t, 0, vload, 0); }
    uint32_t n = 0; for (int i = 0; i < 60; i++) n += flipn(i & 1); if (n || IMP.fg_state != 1) DIE("menu ferme : mots %u etat %u", n, IMP.fg_state);
    if (ac > 3) {   /* chargeur 23/12 19:50 : menu ouvrable des 1263 morceaux ; jamais de film 3D ensuite */
        const uint32_t clip = VID_CLIP * KV_VSZ, veut = (clip + VID_CH - 1) / VID_CH + 1; int w = 0; while (IMP.vid_have < veut) { flipn(w++ & 1); usleep(200); if (w > 60000) DIE("video jamais arrivee %u", IMP.vid_have); }
        if (g_vc < 1) DIE("1re video pas prete a %u morceaux", IMP.vid_have); int f0 = g_ff.ready, montre = 0, d3 = 0, h0 = IMP.vid_have;
        for (int o = 0; o < 12; o++) { open_ = 1; for (int i = 0; i < 90; i++) { n = flipn(i & 1); if (g_ff.ready != f0) { montre++; if (!g_kvid || g_kvid < g_vid || (size_t)(g_kvid - g_vid) >= (size_t)g_vc * clip) d3++; } } open_ = 0; for (int i = 0; i < 40; i++) flipn(i & 1); }
        printf("ouverture des %d morceaux : %d images avec film, %d en 3D ou hors video ; %u morceaux ensuite, %u videos\n", h0, montre, d3, IMP.vid_have, g_vc); if (d3 || montre < 900) DIE("ancien film vu");
        for (w = 0; g_vst < 2 && w < 60000; w++) { flipn(w & 1); usleep(200); } if (g_vst != 2 || g_vc != 3 || memcmp(g_vid, vf, g_vsz)) DIE("3 videos : etat %d", g_vst); puts("3 videos completes et identiques");
        open_ = 1; for (int h = 0; h < 4; h++) { CHS->film_off = (uint32_t)h << 8; int bon = 0, tot = 0; for (int i = 0; i < 120; i++) { flipn(i & 1); if (i > 6) { tot++; bon += (size_t)(g_kvid - g_vid) / clip == (size_t)(h ? h - 1 : g_vq % 3); } } printf("reglage %d : %d / %d images de la bonne video, fige %d\n", h, bon, tot, g_fmfix); if (bon != tot || g_fmfix) DIE("reglage en-tete"); } return 0;
    }
    for (int r = 0; r < 40; r++) {
        open_ = 1; page = r % 6; int seen = 0; for (int i = 0; i < 60; i++) { n = flipn(i & 1); if (n && n != 76 && n != 152 && n != 228 && n != 304 && n != 456) DIE("mots %u", n); seen += n == 152 * (added + 1); }
        if (seen < 40) DIE("ouvert : %d images", seen);
        if (IMP.fg_late) DIE("film en retard %u", IMP.fg_late);
        static uint32_t cp[LZ_OW * LZ_OH]; memcpy(cp, (void *)g_fgm, sizeof cp); uint32_t *im = cp, *F0 = (uint32_t *)(g_fgm + FG_FILM + (uint64_t)g_ff.used * 2 * FG_FSZ), *F1 = (uint32_t *)((char *)F0 + FG_FSZ);
        long df = 0; for (int y = 0; y < KV_OH; y++) for (int x = 0; x < KV_OW; x++) { df += F0[y * LZ_OW + x] != F1[y * LZ_OW + x]; uint32_t v = F1[y * LZ_OW + x]; if (v) im[(y + LZ_DY + KV_IX) * LZ_OW + LZ_DX + KV_IX + x] = v; }
        if (r < 2) printf("film : %ld px differents entre image ajoutee et image du jeu\n", df); if (df < 1000) DIE("film fige");
        {   /* 4 poses, toutes apres la generation : menu puis film B sur jeu, menu puis film A sur image FGNG */
            uint64_t want[6][2] = { { g_fgm, b0 + 0 }, { (uint64_t)F1, 0 }, { g_fgm, nb[0] }, { (uint64_t)F0, nb[0] }, { g_fgm, nb[1] }, { (uint64_t)F0, nb[1] } }; want[0][1] = want[1][1] = lastidx ? b1 : b0;
            for (int k = 0; k < 2 + 2 * added; k++) { uint32_t *w = dcbm + 76 * k; uint64_t tb = w[43] | (uint64_t)w[44] << 32; uint32_t *t = (uint32_t *)tb; if ((t[0] | (uint64_t)t[1] << 32) != want[k][0] || ((uint64_t)t[8] << 8 | (uint64_t)(t[9] & 255) << 40) != want[k][1]) DIE("pose %d : source ou cible", k); }
            if (r < 1) printf("film pose en %u,%u, %u x %u groupes\n", dcbm[76 + 45] & 65535, dcbm[76 + 45] >> 16, dcbm[76 + 62], dcbm[76 + 63]); }
        long px = 0; for (int i = 0; i < LZ_OW * LZ_OH; i++) px += im[i] != 0; if (r < 2) printf("ouverture %d : %d images avec menu, %ld px\n", r, seen, px); if (px < 100000) DIE("image vide");
        if (r < 2) { char fn[32]; sprintf(fn, "/tmp/m%d.ppm", r); FILE *f = fopen(fn, "wb"); fprintf(f, "P6 %d %d 255\n", LZ_OW, LZ_OH); for (int i = 0; i < LZ_OW * LZ_OH; i++) { uint32_t p = im[i], a = 255 - (p >> 24); for (int k = 0; k < 3; k++) { int v = (p >> 8 * k & 255) + 60 * a / 255; fputc(v > 255 ? 255 : v, f); } } fclose(f);
            }
        if (!r) {   /* comparaison avec les mots de FGNG */
            uint32_t ref[128]; struct ng_words w = { ref, ref + 128, 0 }; struct ngs_header h = { 0 }; h.workgroup[0] = h.workgroup[1] = 8; h.workgroup[2] = 1; h.wave_size = 32; h.rsrc1 = 0x602c0001; h.rsrc2 = 0x988; h.user_words = 4; h.table_user_word = NGS_NO_SLOT;
            n = flipn(1); if (n != 304) DIE("mots %u", n); n = 76; ng_emit_barrier(&w, g_fgm + FG_FENCE, g_fgval - 3); ng_emit_dispatch(&w, &h, g_fgm + FG_CODE, 0, 150, 183); ng_emit_done(&w, g_fgm + FG_FENCE + 64, g_fgval - 3);
            int d = 0; if (w.at - ref != n) DIE("taille %ld", (long)(w.at - ref)); for (uint32_t i = 0; i < n; i++) if (ref[i] != dcbm[i]) { d++; printf("  mot %u : %#x (FGNG %#x)\n", i, dcbm[i], ref[i]); } if (d > 4) DIE("mots differents");
            struct ng_image g; uint32_t t[8], s[4], *T = (uint32_t *)(g_fgm + FG_TAB + 64); ng_image_tiled(&g, NG_FMT_RGBA8, 3840, 2160); g.address = b1; ng_desc_storage_image(t, &g); ng_desc_storage_buffer(s, g_fgm, LZ_OW * LZ_OH * 4);
            if (memcmp(t, T + 8, 32) || memcmp(s, T, 16)) DIE("descripteurs"); puts("mots et descripteurs = FGNG (hors 4 mots utilisateur)");
        }
        combos[even * 2 + added - 1]++; even = (r + 1) & 1; added = 1 + ((r + 1) >> 1 & 1); open_ = 0; for (int i = 0; i < 30; i++) n = flipn(i & 1); if (vf && g_vst == 1) usleep(1500); if (n) DIE("ferme : encore %u mots", n);
    }
    printf("poses justes : 1 image %d, 2 images %d, fil separe 1 image %d, fil separe 2 images %d\n", combos[0], combos[1], combos[2], combos[3]); even = 0; added = 1;
    {   /* passage en HDR en cours de partie, puis contenu 8 bits annonce 10 bits */
        *(uint64_t *)shr = 0x314e49474e354650ull; *(uint64_t *)(launch + 0x168) = 0x8100070422000000ull; *(uint32_t *)(shr + 0x4ac) = 1; *(uint32_t *)(shr + 0x4c0) = 1;
        open_ = 1; for (int i = 0; i < 60; i++) n = flipn(1); struct ng_image g; uint32_t t[8], *T = (uint32_t *)(g_fgm + FG_TAB + 64); ng_image_tiled(&g, NG_FMT_RGB10A2, 3840, 2160); g.address = b1; ng_desc_storage_image(t, &g);
        if (n != 304 || memcmp(t, T + 8, 32) || g_lzsdr || dcbm[46 + 152] != 0x3f26a6a7 || dcbm[46] != 0x3f26a6a7) DIE("HDR"); puts("HDR 10 bits OK");
        *(uint32_t *)(shr + 0x4ac) = 0; *(uint32_t *)(shr + 0x4c0) = 0; flipn(1); if (T[9] >> 20 % 512 && (T[9] >> 20 & 511) != 56) DIE("8 bits annonce 10"); puts("8 bits annonce 10 bits OK"); open_ = 0; for (int i = 0; i < 30; i++) n = flipn(0); if (n) DIE("ferme HDR");
    }
    if (vf) {
        printf("video : etat %d, %u morceaux apres 40 ouvertures\n", g_vst, g_vk); if (vrefus == 1) { if (g_vst != 3 || g_kvid) DIE("refus video"); puts("memoire refusee : film calcule garde OK"); }
        else {
            vlent = 0; for (int i = 0; g_vst < 2 && i < 2000; i++) usleep(10000); if (g_vst != 2 || g_vsz != (vrefus ? VID_CLIP * KV_VSZ : IMP.vid_size) || memcmp(g_vid, vf, g_vsz)) DIE("video abimee : etat %d", g_vst); printf("video entiere et identique : %u videos de %u images\n", g_vc, g_vn); { int seen = 0; for (int o = 0; o < 9; o++) { open_ = 1; for (int i = 0; i < 40; i++) flipn(i & 1); uint32_t q = (uint32_t)((g_kvid - g_vid) / KV_VSZ / g_vn), at = (uint32_t)((g_kvid - g_vid) / KV_VSZ % g_vn); printf("%s%u", o ? ", " : "ouvertures : video ", q); if (q >= g_vc || at > 90) DIE("mauvaise video %u image %u", q, at); seen |= 1 << q; open_ = 0; for (int i = 0; i < 30; i++) flipn(0); } puts(""); if (seen != (1 << g_vc) - 1) DIE("videos pas toutes vues"); }
            open_ = 1; const uint8_t *v0 = 0; int ch = 0, sa = 0; for (int i = 0; i < 600; i++) { flipn(i & 1); if (g_kvid < g_vid || (size_t)(g_kvid - g_vid) > IMP.vid_size - KV_VSZ) { if (i > 3) DIE("image video hors du fichier"); } if (g_kvid == v0) sa++; else ch++; v0 = g_kvid; } printf("video joue : %d changements, %d repetitions sur 600 images du jeu, retard %u\n", ch, sa, IMP.fg_late);
            FILE *f = fopen("/tmp/vf.rgba", "wb"); fwrite((void *)(g_fgm + FG_FILM + (uint64_t)(g_ff.used * 2 + 1) * FG_FSZ), 4, LZ_OW * KV_OH, f); fclose(f); printf("bandeau %d x %d\n", LZ_OW, KV_OH); open_ = 0; for (int i = 0; i < 30; i++) flipn(0);
        }
    }
    open_ = 1; for (int i = 0; i < 40; i++) flipn(0); 
    nowait = 1; { uint32_t l0 = IMP.fg_late; for (int i = 0; i < 400; i++) { if (i == 200) open_ = 0; if (i == 230) open_ = 1; flipn(i & 1); usleep(i % 7 * 300); } printf("fil lent : %u images gardees, pas de plantage\n", IMP.fg_late - l0); } nowait = 0; for (int i = 0; i < 5; i++) flipn(0);
    *(uint32_t *)(shr + 0x420) = 0; flipn(0); if (flipn(0) != 228) DIE("compteur coupe : ancien chemin"); puts("compteur coupe : ancien chemin OK");
    memset(shr, 0, sizeof shr); if (flipn(0) != 152) DIE("FGNG arrete : menu perdu"); if (flipn(3)) DIE("tampon inconnu");
    printf("flips %lu, images posees %u, sautees %u, film sur images ajoutees %u / %u\n", (unsigned long)flips, IMP.fg_n, IMP.fg_skip, IMP.fg_gen, ngn); IMP.enabled = 0; usleep(50000); puts("OK"); return 0;
}
