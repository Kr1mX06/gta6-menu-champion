/* t_rel.c - page Homestead sous FGNG, relais (tire de t_fg.c, genere). menu sous FGNG : vrai krm_hook, faux FGNG. Le flip du jeu doit partir a chaque image ; mots GPU = ceux de gpu/ng_gpu_words.c.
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
static int even, nowait; static uint32_t turn, ngn; static uint64_t blk[6], ngb;
static uint64_t real(uint64_t d, uint64_t h, uint64_t i, uint64_t m, uint64_t a, uint64_t f) { if (d != (uint64_t)&cb || h != 77) DIE("flip modifie"); if (i >= 2) { ngn++; ngb = blk[i - 2 < 2 ? i - 2 : i]; } else lastidx = i; return 0x1234; }
typedef uint64_t (*ff)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
static uint64_t sf(uint64_t d, uint64_t h, uint64_t i, uint64_t m, uint64_t a, uint64_t f)
{
    flips++; ff fn = *(ff *)(shr + 0x28); if (!fn) { uint64_t r = real(d, h, i, m, a, f); lastidx = i; return r; }
    if (*(uint32_t *)(shr + 0x420) && cb.up != dcbm) DIE("mots poses avant la generation"); lastidx = i; uint64_t g = 2 + (turn++ & 3); if (even) return fn(d, h, g, m, a, f); fn(d, h, g, m, a, f); return fn(d, h, i, m, a, f);
}
static int32_t thr(uint64_t *t, void *at, void *(*fn)(void *), void *a, const char *n) { return pthread_create((pthread_t *)t, 0, fn, a); }
static int32_t al(int64_t s, int64_t e, uint64_t n, uint64_t al, int32_t t, int64_t *p) { *p = 0x10000; return failalloc || (vrefus && n > FG_BYTES) ? 0x80020023 : 0; }
static int32_t mp(void **a, uint64_t n, int32_t p, int32_t f, int64_t ph, uint64_t al) { *a = mmap(0, n, 3, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); return 0; }
static uint32_t *nop(void *c, uint32_t n) { fg_cb *b = c; if (b->up + n > b->down) return 0; uint32_t *r = b->up; b->up += n + 0; return r; }
static uint32_t flipn(int i) { for (int k = 0; !nowait && g_ff.busy && k < 20000; k++) usleep(100); clk += 33333; cb.up = cb.bottom = dcbm; cb.top = cb.down = dcbm + 8192; uint64_t f0 = flips, r = krm_hook((uint64_t)&cb, 77, i, 1, 5, 0); if (r != 0x1234 || flips != f0 + 1 || lastidx != i) DIE("flip avale"); if (*(uint64_t *)(shr + 0x28) && *(ff *)(shr + 0x28) != real) DIE("crochet FGNG reste pose"); return cb.up - dcbm; }
static uint8_t *vf; static int vlent = 300;   /* faux chargeur : livre les morceaux */
static void *vload(void *a) { uint32_t h = 0; while (IMP.enabled) { uint32_t q = IMP.vid_req; if (!q || q == h) { usleep(50); continue; } usleep(vlent); uint32_t o = (q - 1) * VID_CH, n = IMP.vid_size - o < VID_CH ? IMP.vid_size - o : VID_CH; memcpy((void *)IMP.vid_buf, vf + o, n); __atomic_store_n(&IMP.vid_have, h = q, __ATOMIC_RELEASE); } return 0; }

static volatile int stopld, late_; static uint32_t nimg;
static int t_wr(uint64_t a, const void *s, uint32_t n)
{
    uint64_t b = (uint64_t)&ui_b; if (g_fgm && a >= g_fgm && a < g_fgm + FG_BYTES) DIE("le chargeur touche la memoire graphique");
    if (a < b + HUI_LD || a + n > b + offsetof(hui_blk, q)) DIE("ecriture hors zone"); memcpy((void *)a, s, n); __sync_synchronize(); return 0;
}
static int t_ws(uint64_t a, const void *s, uint32_t n)
{
    uint64_t w = ((uint64_t)g_wk[0].bc + 31) & ~31ull; if (a != w || n > HUI_PK) DIE("relais : mauvaise adresse");
    if (!ui_b.st_go || !g_vdirty) DIE("relais : tampon pas a nous"); if (0) DIE("film en meme temps");
    memcpy((void *)a, s, n / 2); if (late_) usleep(late_); memcpy((char *)a + n / 2, (char *)s + n / 2, n - n / 2); if (!ui_b.st_go) DIE("relais repris pendant ecriture"); __sync_synchronize(); nimg++; return 0;
}
static const char *BIN;
#define HUI_TEST
#define HUI_RD(a, d, n) (memcpy((d), (void *)(uintptr_t)(a), (n)), 0)
#define HUI_WR(a, s, n) t_wr((a), (s), (n))
#define HUI_WS(a, s, n) t_ws((a), (s), (n))
#define HUI_BIN BIN
#define HUI_LOG(...) (void)0
static uint64_t hui_now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000ull + t.tv_nsec / 1000; }
#include "../krm_hsui_ld.h"
static void *ldr(void *a) { while (!stopld) usleep(hsui_step((uint64_t)&ui_b)); return 0; }
static uint32_t ep;
static void go(int n) { nowait = 1; while (n--) { if (ui_on && !open_) { ui_list(); ui_put(ui_page, HUI_W / PGW, 0, 0); if (!ui_b.on) ui_b.on = ++ep; } else { ui_on = 0; ui_b.on = 0; } flipn(n & 1); usleep(2000); } nowait = 0; }
#define FG_SHOW (ui_vis && g_uf ? FG_UI2 : 0u)
static uint64_t sumpg(void) { const uint64_t *p = (void *)(g_fgm + FG_SHOW); uint64_t h = 1; for (size_t i = 0; i < (size_t)HUI_W * HUI_H / 2; i++) h = (h ^ p[i]) * 1099511628211ull; return h; }
/* image montree : ne doit changer que par bascule */
static void whole(void) { static uint32_t sw; static uint64_t h; static int v; if (!ui_vis) { v = 0; return; } uint64_t n = sumpg(); if (v && sw == g_uswap && n != h) DIE("page montree modifiee sans bascule"); v = 1; sw = g_uswap; h = n; }
static int nsw; static void nav(void) { for (int i = 0; i < 24; i++) { ui_nav(i & 1 ? 0x20 : i % 4 ? 0x40 : 0x80); uint32_t s0 = g_uswap; for (int j = 0; j < 40; j++) { go(1); whole(); } nsw += s0 != g_uswap; } printf("navigation : %d bascules, page toujours entiere\n", nsw); if (nsw < 15) DIE("page pas mise a jour"); }
static void isPage(const char *n) { uint64_t t = hui_now(); for (int i = 0; i < 1500 && !(ui_vis && hd_fb && !ui_b.busy && ui_b.fl_ack == ui_b.fl_seq && !memcmp((void *)(g_fgm + FG_SHOW), hd_fb, HUI_W * HUI_H * 4)); i++) go(1); if (!ui_vis || memcmp((void *)(g_fgm + FG_SHOW), hd_fb, HUI_W * HUI_H * 4)) DIE("%s : page differente (vis %d err %u)", n, ui_vis, ui_b.err); if (!*(uint32_t *)(IMP.lpzst + IMP.lzui)) DIE("%s : pas affichee", n); printf("%s : page exacte, %u ms, %u bandes\n", n, (unsigned)(hui_now() - t) / 1000, nimg); nimg = 0; char f[64]; static int nf; snprintf(f, 64, "page%d.rgba", nf++); FILE *o = fopen(f, "wb"); fwrite((void *)(g_fgm + FG_SHOW), 4, HUI_W * HUI_H, o); fclose(o); }
static void isMenu(const char *n) { go(120); uint32_t *a = (uint32_t *)g_fgm; long px = 0; if (!g_lzshown || ui_vis) DIE("%s : menu %d page %d", n, g_lzshown, ui_vis); for (int y = 0; y < LZ_OH; y++) for (int x = 0; x < LZ_OW; x++) { int mx = x - LZ_DX, my = y - LZ_DY; if (a[y * LZ_OW + x]) { px++; if (mx < 0 || my < 0 || mx >= KG_W || my >= KG_H) DIE("%s : reste de page en %d,%d", n, x, y); } } if (px < 100000) DIE("%s : menu vide", n); printf("%s : menu propre\n", n); }
static void vide(void) { if (g_uidirty) DIE("place du film pas rendue"); const uint32_t *p = (void *)(g_fgm + FG_FILM); for (int im = 0; im < 8; im++) for (int y = 0; y < (int)(FG_FSZ / 4 / LZ_OW); y++) for (int x = KV_OW; x < LZ_OW; x++) if (p[im * (FG_FSZ / 4) + y * LZ_OW + x]) DIE("reste de page dans le film : %d %d %d", im, x, y); }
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
    BIN = av[1]; ui_b.magic = HUI_MAGIC; IMP.hui_buf = (uint64_t)&ui_b;
    if (ac > 2) { FILE *f = fopen(av[2], "rb"); fseek(f, 0, 2); long z = ftell(f); rewind(f); vf = malloc(z); fread(vf, 1, z, f); fclose(f); IMP.vid_size = z; vlent = 300; pthread_t t; pthread_create(&t, 0, vload, 0); }
    pthread_t l; pthread_create(&l, 0, ldr, 0); go(10);
    open_ = 0; ui_on = 1; isPage("ouverture"); nav(); go(60); isPage("apres navigation"); ui_nav(0x20); go(60); isPage("deplacement"); ui_nav(0x4000); go(60); isPage("fiche");
    open_ = 1; isMenu("menu par-dessus"); late_ = 3000; open_ = 0; ui_on = 1; ui_view = UV_GRID; go(12); open_ = 1; isMenu("menu ouvert pendant le dessin de la page"); late_ = 0;
    srand(4); for (int i = 0; i < 120; i++) { int r = rand() % 5; if (r < 2) open_ = 1; else if (r < 4) { open_ = 0; ui_on = 1; ui_view = UV_GRID; ui_sel = rand() % 12; } else open_ = ui_on = 0; late_ = rand() % 4 ? 0 : 500; go(1 + rand() % 25); } late_ = 0;
    open_ = 1; isMenu("menu apres 120 bascules"); vide(); open_ = 0; ui_on = 1; ui_view = UV_GRID; isPage("page apres 120 bascules");
    ui_on = 0; go(30); if (ui_vis || *(uint32_t *)(IMP.lpzst + IMP.lzui)) DIE("fermeture : encore affiche");
    if (vf) { for (int i = 0; g_vst < 2 && i < 12000; i++) go(1); if (g_vst != 2 || memcmp(g_vid, vf, IMP.vid_size)) DIE("video abimee par la page : etat %d", g_vst); puts("video chargee en meme temps : intacte"); }
    stopld = 1; pthread_join(l, 0); IMP.enabled = 0; usleep(20000); puts("OK"); return 0;
}
