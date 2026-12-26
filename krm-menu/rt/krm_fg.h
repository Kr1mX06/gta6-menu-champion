/* krm_fg.h - menu sous FGNG (ps5-fgng 1.0.0) : l'image du menu (memes lignes que l'overlay LPZ, 1200x1464) est posee sur
 * l'image du jeu par la puce graphique, juste avant le flip. Le flip du jeu part toujours tel quel vers FGNG.
 * L'ancien chemin (flip avale puis sceVideoOutSubmitFlip) figeait le jeu avec FGNG. Mots GPU : comme gpu/ng_gpu_words.c. */
#include "krm_ovl.h"
#define FG_L 0xebc7800ull      /* struct ng_launch */
#define FG_BYTES 0x1200000ull
#define FG_CODE 0x700000u      /* apres l'image (0x6b3a00) */
#define FG_TAB 0x701000u       /* 4 tables de 64 octets */
#define FG_FENCE 0x702000u
#define FG_FTAB 0x703000u      /* tables du film : 8 images x 8 tampons (4 du jeu, 4 de FGNG) */
#define FG_FILM 0x800000u      /* 8 images du film : 4 paires (image ajoutee, image du jeu), lignes de LZ_OW */
#define FG_FSZ 0x110000u
#define FG_UI2 FG_FILM         /* 2e image de la page Homestead, preparee cachee : place du film, qui ne sert que menu ouvert */
#define FG_TITR(im) (0x1080000u + ((uint32_t)(im) >> 1) * (KT_H * LZ_OW * 4u) + ((uint32_t)(im) & 1u) * (KT_W * 4u))   /* 8 titres, apres les films : 2 par rangee, finit a 0x11f7000 */
#define FG_TTAB 0x705000u      /* leurs tables, 8 x 8 */
#define FG_ST 0x704000u        /* faux etat LPZ, processeur seul */
#define FG_W (76u)
typedef int32_t (*fg_alloc_t)(int64_t, int64_t, uint64_t, uint64_t, int32_t, int64_t *);
typedef int32_t (*fg_map_t)(void **, uint64_t, int32_t, int32_t, int64_t, uint64_t);
typedef uint32_t *(*fg_nop_t)(void *, uint32_t);
typedef struct { uint32_t *bottom, *top, *up, *down; } fg_cb;
static uint64_t g_fgm, g_fghandle, g_fgbuf[4];
static uint32_t g_fgcnt, g_fgkind, g_fgval;
static void fg_flush(uint64_t a, uint64_t n)
{
    for (uint64_t p = a & ~63ull; p < a + n; p += 64) __asm__ volatile("clflushopt %0" :: "m"(*(const char *)(uintptr_t)p));
    __asm__ volatile("sfence" ::: "memory");
}
static void fg_init(void)      /* une seule fois ; echec : menu jamais dessine, jeu intact */
{
    static const struct { uint32_t align; int32_t type; } ask[4] = { { 0x200000, 0 }, { 0x10000, 0 }, { 0x200000, 12 }, { 0x10000, 12 } };
    int64_t phys = 0; int32_t rc = -1; int k = 0; void *at = 0;
    for (; k < 4; k++) if (!(rc = ((fg_alloc_t)IMP.fg_alloc)(0, (int64_t)IMP.fg_end, FG_BYTES, ask[k].align, ask[k].type, &phys))) break;
    if (rc) { IMP.fg_rc = rc; IMP.fg_state = 2; return; }
    rc = ((fg_map_t)IMP.fg_map)(&at, FG_BYTES, 0x33, 0, phys, ask[k].align);
    if (rc || !at) { IMP.fg_rc = rc; IMP.fg_state = 3; return; }
    uint64_t m = (uint64_t)(uintptr_t)at;
    memset(at, 0, FG_BYTES); memcpy((void *)(uintptr_t)(m + FG_CODE), KRM_OVL, sizeof KRM_OVL); fg_flush(m, FG_BYTES);
    uint64_t st = m + FG_ST;
    *(uint64_t *)(uintptr_t)(st + LZ_VA) = m; *(int32_t *)(uintptr_t)(st + LZ_STAGE) = 5;
    *(uint32_t *)(uintptr_t)(st + LZ_KIND) = 9; *(int32_t *)(uintptr_t)(st + LZ_FMT) = 28;
    IMP.lzui = LZ_UI; IMP.lzkoff = 0; IMP.lzimg_off = 0; IMP.lzimg_ex = 0; IMP.lz1080 = 0;
    g_fgm = m; IMP.lpzst = st; IMP.fg_state = 1;
}
static uint32_t *fg_reg(uint32_t *p, uint32_t reg, uint32_t n, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    const uint32_t v[4] = { a, b, c, d };
    *p++ = 0xc0007600u | n << 16; *p++ = (reg - 0xb000u) / 4u;
    for (uint32_t i = 0; i < n; i++) *p++ = v[i];
    return p;
}
static uint32_t *fg_release(uint32_t *p, uint32_t ev, uint64_t at, uint32_t v)
{
    p[0] = 0xc0064900u; p[1] = ev; p[2] = 0x20000000u; p[3] = (uint32_t)at; p[4] = (uint32_t)(at >> 32); p[5] = v; p[6] = p[7] = 0;
    return p + 8;
}
static uint32_t fg_words(uint32_t *w, uint64_t tab, uint32_t val, int hdr, uint32_t xy, uint32_t gx, uint32_t gy)
{
    uint32_t *p = w; uint64_t f = g_fgm + FG_FENCE, c = g_fgm + FG_CODE;
    p = fg_release(p, 0x0000c52du, f, val);                    /* image du jeu finie avant lecture */
    p[0] = 0xc0079300u; p[1] = 0x06000115u; p[2] = (uint32_t)f; p[3] = (uint32_t)(f >> 32); p[4] = val; p[5] = 0; p[6] = p[7] = ~0u; p[8] = 0x40u; p += 9;
    p = fg_reg(p, 0xb810u, 3, 0, 0, 0, 0);
    p = fg_reg(p, 0xb81cu, 3, 8, 8, 1, 0);
    p = fg_reg(p, 0xb830u, 2, (uint32_t)(c >> 8), (uint32_t)(c >> 40), 0, 0);
    p = fg_reg(p, 0xb848u, 2, 0x602c0001u, 0x988u, 0, 0);      /* 16 VGPR ; 4 SGPR utilisateur, groupe x y, local x y */
    p = fg_reg(p, 0xb854u, 1, 0, 0, 0, 0);
    p = fg_reg(p, 0xb8a0u, 1, 0, 0, 0, 0);
    p = fg_reg(p, 0xb900u, 4, (uint32_t)tab, (uint32_t)(tab >> 32), xy, hdr ? 0x3f26a6a7u : 0x3f800000u);
    p = fg_reg(p, 0xb858u, 2, ~0u, ~0u, 0, 0);
    p = fg_reg(p, 0xb864u, 2, 0, 0, 0, 0);
    p = fg_reg(p, 0xb890u, 4, 0, 0, 0, 0);
    p[0] = 0xc0031500u; p[1] = gx; p[2] = gy; p[3] = 1; p[4] = 0x8041u; p += 5;
    p[0] = 0xc0004600u; p[1] = 0x407u; p += 2;
    p = fg_release(p, 0x0030c528u, f + 64, val);               /* image ecrite en memoire, caches GPU vides pour la suivante */
    return (uint32_t)(p - w);
}
static void fg_table(uint32_t *t, uint64_t src, uint32_t bytes, uint64_t buf, int hdr)
{
    t[0] = (uint32_t)src; t[1] = (uint32_t)(src >> 32); t[2] = bytes; t[3] = 0x31016facu;
    t[4] = t[5] = t[6] = t[7] = 0;
    t[8] = (uint32_t)(buf >> 8); t[9] = (hdr ? 50u : 56u) << 20 | (3839u & 3u) << 30 | (uint32_t)(buf >> 40);
    t[10] = 3839u >> 2 | 2159u << 14 | 0x80000000u; t[11] = 0x91b00facu; t[12] = 0; t[13] = 0x00400000u; t[14] = t[15] = 0;
}
#define FG_R64(o) (*(volatile uint64_t *)(uintptr_t)(IMP.fg_launch + (o)))
#define FG_R32(o) (*(volatile uint32_t *)(uintptr_t)(IMP.fg_launch + (o)))
static void fg_look(void)      /* avant lpz_step : il lit le format */
{
    if (FG_R64(0) == 0x32484e55414c474eull) {                  /* bloc vide apres arret de FGNG : dernieres valeurs gardees */
        g_fghandle = FG_R64(0xf0); g_fgcnt = FG_R32(0xec);
        for (int i = 0; i < 4; i++) g_fgbuf[i] = FG_R64(0x108 + 8 * i);
        g_fgkind = FG_R64(0x150) >> 32 == 3840 && (uint32_t)FG_R64(0x158) == 2160 ? (uint32_t)(FG_R64(0x168) >> 56) : 0;
        /* 0x81 = 10 bits annonces ; contenu parfois 8 bits : avis de FGNG (struct ng_shared hdr_on, hdr_test) */
        if (g_fgkind == 0x81 && FG_R64(-0x800) == 0x314e49474e354650ull && !FG_R32(0x4ac - 0x800) && !FG_R32(0x4c0 - 0x800)) g_fgkind = 0x80;
        *(volatile int32_t *)(uintptr_t)(IMP.lpzst + LZ_FMT) = g_fgkind == 0x81 ? 24 : 28;
    }
}
static int fg_put(fg_cb *cb, uint64_t tab, uint64_t src, uint32_t bytes, uint64_t buf, uint32_t xy, uint32_t gx, uint32_t gy)
{
    int hdr = g_fgkind == 0x81; uint32_t t[16], *T = (uint32_t *)(uintptr_t)tab, d = 0;
    if (!cb || cb->bottom > cb->up || cb->up > cb->down) { IMP.fg_skip++; return 0; }
    fg_table(t, src, bytes, buf, hdr);
    for (int i = 0; i < 16; i++) d |= t[i] ^ T[i];
    if (d) { memcpy(T, t, 64); fg_flush(tab, 64); }
    uint32_t w[FG_W], n = fg_words(w, tab, g_fgval + 1, hdr, xy, gx, gy);
    uint32_t *at = ((fg_nop_t)IMP.fg_nop)(cb, n);
    int64_t moved = at ? cb->up - at : -1;
    if (moved != n && moved != n + 1) { IMP.fg_skip++; return 0; }            /* place reservee = NOP, sans effet */
    memcpy(at, w, n * 4); if (moved == n + 1) at[n] = 0xffff1000u;
    g_fgval++; return 1;
}
/* ---- en-tete a la cadence de l'ecran : FGNG ajoute une image entre deux images du jeu. Un fil calcule 2 images du film par
 * image du jeu : la premiere va sur l'image ajoutee, la seconde sur celle du jeu. */
static struct { volatile int busy, ready; int want, th, pair, used, cat, sel, open; float dt; } g_ff = { 0, -1, 0, 0, 0, -1 };
static int g_ffgen = -1;                                       /* image du film pour les images ajoutees de ce flip, -1 = aucune */
static uint64_t g_fgorig;
/* menu net camera en mouvement : pose APRES la generation, au moment des flips, sur l'image du jeu et sur l'image ajoutee. FGNG copie
 * l'image du jeu avant son compteur (core/text.c, bloc 2) et lit cette copie ensuite : il ne voit jamais le menu, donc ne le deforme pas.
 * Sans compteur (fps_counter=0) pas de copie : ancien chemin, menu pose avant. */
#define FG_COUNTER (0x420 - 0x800)                            /* struct ng_shared fps[3] : compteur dessine */
#define FG_EXTRA (0x3f8 - 0x800)                              /* struct ng_shared extra_flips : images ajoutees envoyees */
static int g_fgpl = -1, g_ffcur = -1; static uint32_t g_fgmask, g_fgex;
static int fg_menu(fg_cb *cb, uint64_t buf, uint32_t slot)
{
#ifdef KRM_HSUI
    const uint64_t src = g_fgm + (ui_vis && g_uf ? FG_UI2 : 0u);
#else
    const uint64_t src = g_fgm;
#endif
    return fg_put(cb, g_fgm + FG_TAB + slot * 64u, src, LZ_OW * LZ_OH * 4, buf, 2570u | 340u << 16, LZ_OW / 8, LZ_OH / 8);
}
static int fg_hookable(void)
{
    return FG_R64(-0x800) == 0x314e49474e354650ull && FG_R64(0) == 0x32484e55414c474eull && *(volatile uint64_t *)(uintptr_t)(IMP.fg_launch - 0x800 + 0x28);
}
static int fg_film(fg_cb *cb, int im, uint64_t buf, uint32_t slot)
{
    int ok = fg_put(cb, g_fgm + FG_FTAB + ((uint32_t)im * 8u + slot) * 64u, g_fgm + FG_FILM + (uint64_t)im * FG_FSZ, LZ_OW * ((KV_OH + 7) / 8 * 8) * 4, buf,
                  (uint32_t)((int)OX + KV_IX) | (uint32_t)((int)OY + KV_IY) << 16, (KV_OW + 7) / 8, (KV_OH + 7) / 8);
    if (ok) fg_put(cb, g_fgm + FG_TTAB + ((uint32_t)im * 8u + slot) * 64u, g_fgm + FG_TITR(im), KT_H * LZ_OW * 4 - ((uint32_t)im & 1u) * (KT_W * 4u), buf,   /* titre, meme image */
                   (uint32_t)((int)OX + KT_X) | (uint32_t)((int)OY + KT_Y) << 16, KT_W / 8, KT_H / 8);
    return ok;
}
/* a la place de la fonction flip que FGNG appelle, seulement pendant son passage : pose le film sur son image avant qu'elle parte */
static uint64_t fg_flip(uint64_t dcb, uint64_t handle, uint64_t index, uint64_t mode, uint64_t arg, uint64_t f)
{
    uint64_t j = index - FG_R32(0xe8);
    if (g_fgpl >= 0 && handle == g_fghandle) {
        fg_cb *cb = (fg_cb *)(uintptr_t)dcb; static int ok;
        if (!(g_fgmask & 16)) { g_fgmask |= 16; if ((ok = fg_menu(cb, g_fgbuf[g_fgpl], (uint32_t)g_fgpl))) { IMP.fg_n++; if (g_ffcur >= 0) fg_film(cb, g_ffcur, g_fgbuf[g_fgpl], (uint32_t)g_fgpl); } }
        /* ecran VRR (core/pace.c) : FGNG compte ses 2 images ajoutees avant ce flip, la 2e part de son fil sans repasser ici : posee maintenant */
        int two = ok && index >= g_fgcnt && FG_R32(FG_EXTRA) - g_fgex == 2 && !(g_fgmask & 15);
        for (; ok && index >= g_fgcnt && j < 4 && !(g_fgmask >> j & 1); j = (j + 1) & 3) {
            uint64_t b = FG_R64(0x78 + 8 * (j < 2 ? j : j + 2)); g_fgmask |= 1u << j;
            if (b && fg_menu(cb, b, 4 + (uint32_t)j) && g_ffgen >= 0 && fg_film(cb, g_ffgen, b, 4 + (uint32_t)j)) IMP.fg_gen++;
            if (!two--) break;
        }
    } else if (g_ffgen >= 0 && handle == g_fghandle && index >= g_fgcnt && j < 4) {
        uint64_t b = FG_R64(0x78 + 8 * (j < 2 ? j : j + 2));   /* ng_launch_shown */
        if (b && fg_film((fg_cb *)(uintptr_t)dcb, g_ffgen, b, 4 + (uint32_t)j)) IMP.fg_gen++;
    }
    return ((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t))(uintptr_t)g_fgorig)(dcb, handle, index, mode, arg, f);
}
static void fg_draw(fg_cb *cb, uint64_t handle, uint64_t index, int film)
{
    static int prev; int was = prev; prev = 0; g_ffgen = g_ffcur = g_fgpl = -1; g_fgmask = 0;
    if (!*(volatile uint32_t *)(uintptr_t)(IMP.lpzst + IMP.lzui)) return;     /* menu et page fermes */
    g_fgm = IMP.lpzst - FG_ST;                                               /* gel 25/12 : faute GPU a 0x800702000, g_fgm ecrase pendant que le menu etait ferme ; lpzst, qui sert au dessin, est sain */
    if ((g_fgkind != 0x80 && g_fgkind != 0x81) || handle != g_fghandle || index >= g_fgcnt || index > 3 || !g_fgbuf[index]) { IMP.fg_skip++; return; }
    int late = fg_hookable() && FG_R32(FG_COUNTER);
    if (late) g_fgpl = (int)index;
    else { if (!fg_menu(cb, g_fgbuf[index], (uint32_t)index)) return; IMP.fg_n++; }
    int r = __atomic_load_n(&g_ff.ready, __ATOMIC_ACQUIRE); if (!film || r < 0) return;
    int fresh = r != g_ff.used; g_ff.used = r; if (!fresh) IMP.fg_late++;     /* fil en retard : derniere image gardee */
    if (late) { g_ffcur = r * 2 + 1; g_ffgen = r * 2 + !fresh; return; }
    if (!fg_film(cb, r * 2 + 1, g_fgbuf[index], (uint32_t)index)) return;
    prev = 1; if (was) g_ffgen = r * 2 + !fresh;                              /* 1re image du menu : l'image ajoutee est encore a moitie sans menu */
}
static uint64_t fg_chain(uint64_t dcb, uint64_t handle, uint64_t index, uint64_t mode, uint64_t arg, uint64_t f)
{
    volatile uint64_t *fn = (volatile uint64_t *)(uintptr_t)(IMP.fg_launch - 0x800 + 0x28); int on = 0;   /* ng_shared fn_flip */
    if ((g_ffgen >= 0 || g_fgpl >= 0) && fg_hookable()) { g_fgorig = *fn; g_fgex = FG_R32(FG_EXTRA); *fn = (uint64_t)(uintptr_t)fg_flip; on = 1; }
    uint64_t r = IMP.orig_setflip(dcb, handle, index, mode, arg, f);
    if (on && *fn == (uint64_t)(uintptr_t)fg_flip) *fn = g_fgorig;
    g_ffgen = g_fgpl = -1; return r;
}
