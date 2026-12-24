/* krm_ui.h - moteur menu KRM (style glass futuriste PSG), C pur, aucune dependance console.
 *
 * Meme role que menu_draw.h de ps5-mvfg (dessin CPU d'un calque menu melange dans l'image), code original :
 *  - calque RGBA8 premultiplie (octets R,G,B,A) : moitie memoire d'un canevas 16 bits
 *  - rects arrondis : SDF seulement dans 4 coins, interieur = span plein (pas de calcul par pixel)
 *  - degrades : table par colonne calculee 1 fois par primitive
 *  - halo : table exp 64 entrees, zone interieure sautee
 *  - clip global : redessin partiel (entete anime seul) sans toucher reste
 *  - redessin seulement sur changement (krm_ui_dirty)
 * Usage :
 *   krm_menu m; krm_menu_init(&m, pages, npages);
 *   krm_menu_input(&m, boutons_appuyes)  -> 1 si etat change
 *   krm_ui_render(&cv, &m, clip)         -> dessine (clip NULL = tout)
 *   krm_blend_over(dst, dst_stride, &cv, x, y) -> melange calque sur image RGBA8 lineaire
 */
#pragma once
#include <stdint.h>
#ifndef KRM_NO_MATH_H   /* runtime console : shims fournis par appelant */
#include <math.h>
#include <string.h>
#endif

#ifndef KRM_FONT_FILE
#define KRM_FONT_FILE "krm_font.h"
#endif
#include KRM_FONT_FILE

/* KRM_UP > 1 : canevas fond a echelle KF_SCALE/KRM_UP (memoire / UP^2), agrandi bilineaire par krm_compose ;
 * texte PAS dessine dans canevas mais enregistre puis compose net a echelle police (KF_SCALE). */
#ifndef KRM_UP
#define KRM_UP 1
#endif
#define K_LINE(f) ((float)KF[f].line / KRM_UP)

/* ------------------------------------------------------------------ couleurs / theme */
typedef struct { uint8_t r, g, b; } kc;
#define KC(hex) ((kc){ (uint8_t)((hex) >> 16), (uint8_t)((hex) >> 8), (uint8_t)(hex) })
static const kc K_NAVY = { 0x0b, 0x23, 0x70 }, K_BLUE = { 0x1f, 0x4f, 0xe0 }, K_RED = { 0xe8, 0x14, 0x2a },
                K_CYAN = { 0x5a, 0xc8, 0xff }, K_WHITE = { 255, 255, 255 }, K_SUB = { 0xb8, 0xc2, 0xe6 },
                K_PANEL = { 0x10, 0x18, 0x3c }, K_INK = { 0x05, 0x0a, 0x20 };

/* ------------------------------------------------------------------ calque */
typedef struct {
    uint8_t *px;          /* w*h*4, premultiplie */
    int w, h;             /* pixels */
    int cx0, cy0, cx1, cy1; /* clip courant [x0,x1) */
} krm_canvas;

static inline uint32_t k_div255(uint32_t x) { return (x + 1 + (x >> 8)) >> 8; }

/* melange couleur c, couverture a (0..255) sur pixel premultiplie */
static inline void k_over(uint8_t *d, kc c, uint32_t a)
{
    if (!a) return;
    uint32_t ia = 255 - a;
    d[0] = (uint8_t)k_div255(c.r * a + d[0] * ia);
    d[1] = (uint8_t)k_div255(c.g * a + d[1] * ia);
    d[2] = (uint8_t)k_div255(c.b * a + d[2] * ia);
    d[3] = (uint8_t)(a + k_div255(d[3] * ia));
}

static inline void k_clip_reset(krm_canvas *cv) { cv->cx0 = 0; cv->cy0 = 0; cv->cx1 = cv->w; cv->cy1 = cv->h; }

static inline void k_clear(krm_canvas *cv)
{
    for (int y = cv->cy0; y < cv->cy1; y++)
        memset(cv->px + ((size_t)y * cv->w + cv->cx0) * 4, 0, (size_t)(cv->cx1 - cv->cx0) * 4);
}

/* boite entiere intersectee clip ; 0 si vide */
static inline int k_box(const krm_canvas *cv, float x, float y, float w, float h, int *x0, int *y0, int *x1, int *y1)
{
    *x0 = (int)floorf(x); *y0 = (int)floorf(y); *x1 = (int)ceilf(x + w); *y1 = (int)ceilf(y + h);
    if (*x0 < cv->cx0) *x0 = cv->cx0;
    if (*y0 < cv->cy0) *y0 = cv->cy0;
    if (*x1 > cv->cx1) *x1 = cv->cx1;
    if (*y1 > cv->cy1) *y1 = cv->cy1;
    return *x0 < *x1 && *y0 < *y1;
}

static inline float k_clamp01(float v) { return v < 0.f ? 0.f : v > 1.f ? 1.f : v; }
static inline kc k_mix(kc a, kc b, float t)
{
    return (kc){ (uint8_t)(a.r + (b.r - a.r) * t), (uint8_t)(a.g + (b.g - a.g) * t), (uint8_t)(a.b + (b.b - a.b) * t) };
}

/* ------------------------------------------------------------------ peinture : uni ou degrade horizontal */
typedef struct { kc c0, c1; float shift; uint8_t grad; } kpaint; /* shift 0..1 = balayage anime */
#define KP_SOLID(c) ((kpaint){ (c), (c), 0.f, 0 })
#define KP_GRAD(a, b, s) ((kpaint){ (a), (b), (s), 1 })

#define K_LUT_MAX 4096
static kc g_klut[K_LUT_MAX];
/* table couleur par colonne [x0,x1) d'une primitive de largeur w commencant a px0 */
static const kc *k_paint_lut(kpaint p, float px0, float w, int x0, int x1)
{
    int n = x1 - x0;
    if (n > K_LUT_MAX) n = K_LUT_MAX;
    for (int i = 0; i < n; i++) {
        if (!p.grad) { g_klut[i] = p.c0; continue; }
        float t = (x0 + i + 0.5f - px0) / (w > 1.f ? w : 1.f);
        t = t * 0.5f + p.shift * 0.5f;        /* degrade 2x plus large que forme, glisse avec shift */
        t = t < 0.5f ? t * 2.f : (1.f - t) * 2.f; /* aller-retour : boucle sans saut */
        g_klut[i] = k_mix(p.c0, p.c1, k_clamp01(t));
    }
    return g_klut;
}

/* ------------------------------------------------------------------ rect arrondi plein (SDF coins seulement) */
static inline float k_corner_cov(float px, float py, float ccx, float ccy, float r)
{
    float dx = px - ccx, dy = py - ccy;
    return k_clamp01(r - sqrtf(dx * dx + dy * dy) + 0.5f);
}

static void k_rrect(krm_canvas *cv, float x, float y, float w, float h, float r, kpaint p, float alpha)
{
    int x0, y0, x1, y1;
    if (alpha <= 0.f || !k_box(cv, x, y, w, h, &x0, &y0, &x1, &y1)) return;
    if (r > w * .5f) r = w * .5f;
    if (r > h * .5f) r = h * .5f;
    const kc *lut = k_paint_lut(p, x, w, x0, x1);
    uint32_t A = (uint32_t)(alpha * 255.f + .5f);
    float xl = x + r, xr = x + w - r, yt = y + r, yb = y + h - r;
    for (int iy = y0; iy < y1; iy++) {
        float py = iy + .5f;
        float vcov = k_clamp01(py - y + .5f) * k_clamp01(y + h - py + .5f); /* bords haut/bas fractionnaires */
        int corner = py < yt || py > yb;
        uint8_t *row = cv->px + ((size_t)iy * cv->w) * 4;
        int a0 = corner ? x0 : x0, a1 = x1;
        /* colonnes coins : SDF ; milieu : plein */
        int cl = (int)ceilf(xl), cr = (int)floorf(xr);
        for (int ix = a0; ix < a1; ix++) {
            float c;
            if (corner && ix < cl) c = k_corner_cov(ix + .5f, py, xl, py < yt ? yt : yb, r);
            else if (corner && ix >= cr) c = k_corner_cov(ix + .5f, py, xr, py < yt ? yt : yb, r);
            else {
                float px = ix + .5f;
                c = vcov * k_clamp01(px - x + .5f) * k_clamp01(x + w - px + .5f);
            }
            if (c > 0.f) k_over(row + ix * 4, lut[ix - x0], (uint32_t)(c * A));
        }
    }
}

/* distance signee rect arrondi (negatif dedans) */
static inline float k_sdf(float px, float py, float cx, float cy, float hw, float hh, float r)
{
    float qx = fabsf(px - cx) - hw + r, qy = fabsf(py - cy) - hh + r;
    float ox = qx > 0.f ? qx : 0.f, oy = qy > 0.f ? qy : 0.f;
    float in = qx > qy ? qx : qy;
    return sqrtf(ox * ox + oy * oy) + (in < 0.f ? in : 0.f) - r;
}

/* contour epaisseur t : seuls bords parcourus */
static void k_ring(krm_canvas *cv, float x, float y, float w, float h, float r, float t, kpaint p, float alpha)
{
    int x0, y0, x1, y1;
    if (!k_box(cv, x, y, w, h, &x0, &y0, &x1, &y1)) return;
    const kc *lut = k_paint_lut(p, x, w, x0, x1);
    float cx = x + w * .5f, cy = y + h * .5f, hw = w * .5f, hh = h * .5f;
    uint32_t A = (uint32_t)(alpha * 255.f + .5f);
    int band = (int)ceilf((r > t ? r : t) + 1.f);
    for (int iy = y0; iy < y1; iy++) {
        float py = iy + .5f;
        int full = py < y + band || py > y + h - band;
        uint8_t *row = cv->px + ((size_t)iy * cv->w) * 4;
        for (int ix = x0; ix < x1; ix++) {
            if (!full && ix >= (int)(x + band) && ix < (int)(x + w - band)) { ix = (int)(x + w - band) - 1; continue; }
            float d = k_sdf(ix + .5f, py, cx, cy, hw, hh, r);
            float c = k_clamp01(.5f - d) - k_clamp01(.5f - (d + t));
            if (c > 0.f) k_over(row + ix * 4, lut[ix - x0], (uint32_t)(c * A));
        }
    }
}

/* halo exterieur (gaussien approx) autour rect arrondi */
static float g_kexp[65];
static void k_glow(krm_canvas *cv, float x, float y, float w, float h, float r, float s, kpaint p, float alpha)
{
    if (!g_kexp[0]) for (int i = 0; i <= 64; i++) g_kexp[i] = expf(-(i / 64.f * 3.f) * (i / 64.f * 3.f));
    float e = s * 3.f;
    int x0, y0, x1, y1;
    if (!k_box(cv, x - e, y - e, w + 2 * e, h + 2 * e, &x0, &y0, &x1, &y1)) return;
    const kc *lut = k_paint_lut(p, x - e, w + 2 * e, x0, x1);
    float cx = x + w * .5f, cy = y + h * .5f;
    for (int iy = y0; iy < y1; iy++) {
        float py = iy + .5f;
        int inside_rows = py > y + r && py < y + h - r;
        uint8_t *row = cv->px + ((size_t)iy * cv->w) * 4;
        for (int ix = x0; ix < x1; ix++) {
            if (inside_rows && ix > (int)(x + r) && ix < (int)(x + w - r)) { ix = (int)(x + w - r); continue; }
            float d = k_sdf(ix + .5f, py, cx, cy, w * .5f, h * .5f, r);
            if (d <= 0.f || d >= e) continue;
            float g = g_kexp[(int)(d / e * 64.f)] * alpha;
            k_over(row + ix * 4, lut[ix - x0], (uint32_t)(g * 255.f));
        }
    }
}

/* ------------------------------------------------------------------ texte */
static uint32_t k_utf8(const char **s)
{
    const uint8_t *p = (const uint8_t *)*s;
    uint32_t c = *p++;
    if (c >= 0xf0) { c = (c & 7) << 18 | (p[0] & 63) << 12 | (p[1] & 63) << 6 | (p[2] & 63); p += 3; }
    else if (c >= 0xe0) { c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63); p += 2; }
    else if (c >= 0xc0) { c = (c & 31) << 6 | (p[0] & 63); p += 1; }
    *s = (const char *)p;
    return c;
}

static const kf_glyph *k_glyph(int f, uint32_t cp)
{
    const kf_font *F = &KF[f];
    int lo = 0, hi = F->n - 1;
    while (lo <= hi) { /* glyphes tries par point de code */
        int m = (lo + hi) >> 1;
        if (F->g[m].cp == cp) return &F->g[m];
        if (F->g[m].cp < cp) lo = m + 1; else hi = m - 1;
    }
#ifdef KRM_CHAMPC
    {   /* lettre absente de la police : la plus proche, au lieu d'un point d'interrogation */
        static const uint16_t A[][2] = { { 0xab, 0x2039 }, { 0xbb, 0x203a }, { 0xa0, ' ' }, { 0x202f, ' ' }, { 0x2018, 0x2019 }, { 0x201c, '"' }, { 0x201d, '"' }, { 0x2014, 0x2013 }, { 0xa1, '!' }, { 0xbf, '?' }, { 0xe1, 'a' }, { 0xe3, 'a' }, { 0xe5, 'a' }, { 0xec, 'i' }, { 0xed, 'i' },
            { 0xf1, 'n' }, { 0xf2, 'o' }, { 0xf3, 'o' }, { 0xf5, 'o' }, { 0xfa, 'u' }, { 0xfd, 'y' }, { 0xc1, 'A' }, { 0xc3, 'A' }, { 0xc4, 'A' }, { 0xcd, 'I' }, { 0xd1, 'N' }, { 0xd3, 'O' }, { 0xd6, 'O' }, { 0xda, 'U' }, { 0xdc, 'U' }, { 0x152, 'O' } };
        for (unsigned i = 0; i < sizeof A / sizeof A[0]; i++) if (A[i][0] == cp) return k_glyph(f, A[i][1]);
    }
#endif
    return cp == '?' ? 0 : k_glyph(f, '?');
}

/* sp = espacement lettres en px */
static float k_text_w(int f, const char *s, float sp)
{
    float w = 0.f;
    while (*s) { const kf_glyph *g = k_glyph(f, k_utf8(&s)); if (g) w += (float)g->adv / KRM_UP + sp; }
    return w > sp ? w - sp : w;
}

#if KRM_UP > 1
/* texte differe : glyphes + positions en px sortie (canevas x KRM_UP) */
#define KT_MAX 96
#define KT_GLY 40
typedef struct {
    const kf_glyph *g[KT_GLY];
    int16_t gx[KT_GLY];
    int n, f, X, Y, tx0, tx1, ty0, ty1;   /* origine + boite sortie */
    int cx0, cy0, cx1, cy1;               /* clip sortie */
    kc c;
    uint32_t A;
} k_trec;
static k_trec g_kt[KT_MAX];
static int g_nkt;
#endif

/* y = haut ligne ; retourne x fin */
static float k_text(krm_canvas *cv, int f, float x, float y, const char *s, kc c, float alpha, float sp)
{
    uint32_t A = (uint32_t)(alpha * 255.f + .5f);
#if KRM_UP > 1
    k_trec tmp, *t = g_nkt < KT_MAX ? &g_kt[g_nkt++] : &tmp;
    t->n = 0; t->f = f; t->c = c; t->A = A;
    t->X = (int)(x * KRM_UP + .5f); t->Y = (int)(y * KRM_UP + .5f);
    t->cx0 = cv->cx0 * KRM_UP; t->cy0 = cv->cy0 * KRM_UP; t->cx1 = cv->cx1 * KRM_UP; t->cy1 = cv->cy1 * KRM_UP;
    t->tx0 = t->ty0 = 1 << 30; t->tx1 = t->ty1 = -(1 << 30);
    float X = 0.f;
    while (*s) {
        const kf_glyph *g = k_glyph(f, k_utf8(&s));
        if (!g) continue;
        if (t->n < KT_GLY && g->w) {
            int gx = (int)(X + .5f), ax = t->X + gx + g->ox, ay = t->Y + g->oy;
            t->g[t->n] = g; t->gx[t->n] = (int16_t)gx; t->n++;
            if (ax < t->tx0) t->tx0 = ax;
            if (ax + g->w > t->tx1) t->tx1 = ax + g->w;
            if (ay < t->ty0) t->ty0 = ay;
            if (ay + g->h > t->ty1) t->ty1 = ay + g->h;
        }
        X += g->adv + sp * KRM_UP;
    }
    return x + X / KRM_UP;
#endif
    const uint8_t *bits = KF[f].bits;
    while (*s) {
        const kf_glyph *g = k_glyph(f, k_utf8(&s));
        if (!g) continue;
        int gx = (int)(x + .5f) + g->ox, gy = (int)(y + .5f) + g->oy;
        for (int j = 0; j < g->h; j++) {
            int py = gy + j;
            if (py < cv->cy0 || py >= cv->cy1) continue;
            const uint8_t *src = bits + g->off + (size_t)j * g->w;
            uint8_t *row = cv->px + ((size_t)py * cv->w) * 4;
            for (int i = 0; i < g->w; i++) {
                int px = gx + i;
                if (px < cv->cx0 || px >= cv->cx1 || !src[i]) continue;
                k_over(row + px * 4, c, k_div255(src[i] * A));
            }
        }
        x += g->adv + sp;
    }
    return x;
}

/* texte + ombre douce */
static float k_stext(krm_canvas *cv, int f, float x, float y, const char *s, kc c, float alpha, float sp, float sh)
{
    k_text(cv, f, x + sh, y + sh, s, K_INK, alpha * .55f, sp);
    return k_text(cv, f, x, y, s, c, alpha, sp);
}

/* ------------------------------------------------------------------ modele menu */
enum { KI_ACTION, KI_TOGGLE, KI_SLIDER, KI_LIST, KI_PAGE, KI_SECTION };

typedef struct krm_item {
    uint8_t type;
    const char *label;
    const char *icon;             /* 1-2 caracteres */
    int *val;                     /* toggle 0/1, slider, index liste */
    int min, max;                 /* slider / liste (max = n-1) */
    const char *const *opts;      /* noms liste, ou NULL */
    const char *hint;             /* texte droite (action) */
    int page;                     /* KI_PAGE : page cible */
    void (*act)(int id);          /* action / changement */
    int id;
} krm_item;

typedef struct { const char *tab; const char *title; const krm_item *it; int n; } krm_page;

#define KRM_STACK 4
#ifndef KRM_VISIBLE
#define KRM_VISIBLE 9
#endif
typedef struct {
    const krm_page *pages; int npages, ntabs;  /* pages [0,ntabs) = onglets, suivantes = sous-pages */
    int open, page, sel[16], top[16];
    int stack[KRM_STACK], sp;
    float phase;                  /* animation 0..1 */
    uint32_t prev;                /* boutons image precedente */
    int dirty;                    /* 1 = tout redessiner */
    const char *note;             /* message bas */
} krm_menu;

/* boutons (masque ScePadData.buttons) */
#define KB_L3 0x2u
#define KB_R3 0x4u
#define KB_OPTIONS 0x8u
#define KB_UP 0x10u
#define KB_RIGHT 0x20u
#define KB_DOWN 0x40u
#define KB_LEFT 0x80u
#define KB_L2 0x100u
#define KB_R2 0x200u
#define KB_L1 0x400u
#define KB_R1 0x800u
#define KB_TRIANGLE 0x1000u
#define KB_CIRCLE 0x2000u
#define KB_CROSS 0x4000u
#define KB_SQUARE 0x8000u
#define KRM_COMBO (KB_L1 | KB_RIGHT)

static int k_selectable(const krm_item *it) { return it->type != KI_SECTION; }

static void k_fix_sel(krm_menu *m, int dir)
{
    const krm_page *P = &m->pages[m->page];
    int s = m->sel[m->page];
    if (P->n <= 0) return;
    for (int k = 0; k < P->n && !k_selectable(&P->it[s]); k++) s = (s + dir + P->n) % P->n;
    m->sel[m->page] = s;
    int *t = &m->top[m->page];
    if (s < *t) *t = s;
    if (s >= *t + KRM_VISIBLE) *t = s - KRM_VISIBLE + 1;
    if (*t > 0 && P->it[*t - 1].type == KI_SECTION && s - (*t - 1) < KRM_VISIBLE) (*t)--; /* garder titre section */
}

static void krm_menu_init(krm_menu *m, const krm_page *pages, int npages, int ntabs)
{
    memset(m, 0, sizeof *m);
    m->pages = pages; m->npages = npages; m->ntabs = ntabs; m->dirty = 1;
    for (int p = 0; p < npages; p++) { m->page = p; k_fix_sel(m, 1); }
    m->page = 0;
}

static int k_tab_of(const krm_menu *m) { return m->sp ? m->stack[0] : m->page; }

/* boutons = etat courant ; retourne 1 si quelque chose change (redessin) */
static int krm_menu_input(krm_menu *m, uint32_t b)
{
    uint32_t pr = b & ~m->prev; /* fronts montants */
    m->prev = b;
    if ((b & KRM_COMBO) == KRM_COMBO && (pr & KRM_COMBO)) { m->open = !m->open; m->dirty = 1; return 1; }
    if (!m->open || !pr) return 0;
    const krm_page *P = &m->pages[m->page];
    int *s = &m->sel[m->page];
    const krm_item *it = P->n ? &P->it[*s] : 0;
    if (pr & KB_DOWN) { *s = (*s + 1) % P->n; k_fix_sel(m, 1); }
    else if (pr & KB_UP) { *s = (*s - 1 + P->n) % P->n; k_fix_sel(m, -1); }
    else if (pr & (KB_L1 | KB_R1) && !m->sp) { /* onglets */
        int t = (m->page + ((pr & KB_R1) ? 1 : m->ntabs - 1)) % m->ntabs;
        m->page = t;
    } else if (pr & KB_CIRCLE) {
        if (m->sp) m->page = m->stack[--m->sp]; else m->open = 0;
    } else if (it && (pr & (KB_LEFT | KB_RIGHT | KB_CROSS))) {
        int d = (pr & KB_LEFT) ? -1 : 1;
        switch (it->type) {
        case KI_TOGGLE: if (it->val) *it->val = !*it->val; break;
        case KI_SLIDER:
        case KI_LIST:
            if (it->val) {
                int v = *it->val + d;
                if (it->type == KI_LIST) v = v > it->max ? it->min : v < it->min ? it->max : v; /* liste boucle */
                else v = v > it->max ? it->max : v < it->min ? it->min : v;
                *it->val = v;
            }
            break;
        case KI_PAGE:
            if ((pr & (KB_CROSS | KB_RIGHT)) && m->sp < KRM_STACK) { m->stack[m->sp++] = m->page; m->page = it->page; }
            break;
        case KI_ACTION: if (!(pr & KB_CROSS)) return 0; break;
        }
        if (it->act && it->type != KI_PAGE) it->act(it->id);
    } else return 0;
    m->dirty = 1;
    return 1;
}

/* ------------------------------------------------------------------ disposition (px echelle 1, x KF_SCALE) */
#define KS (KF_SCALE / KRM_UP)
#ifndef KRM_MARGIN
#define KRM_MARGIN 40           /* marge calque (halo), px echelle 1 */
#endif
#ifndef KRM_CANVAS_H1
#define KRM_CANVAS_H1 1000      /* hauteur canevas px echelle 1 */
#endif
#define KL_M (KRM_MARGIN * KS)
#define KL_W (620 * KS)
#define KL_PAD (22 * KS)
#define KL_HDR (132 * KS)
#define KL_TABS (46 * KS)
#define KL_ROW (58 * KS)
#define KL_GAP (6 * KS)
#define KL_SEC (34 * KS)
#define KL_FOOT (44 * KS)
#define KRM_CANVAS_W ((int)(620 * KS + 2 * KRM_MARGIN * KS))
#define KRM_CANVAS_H ((int)(KRM_CANVAS_H1 * KS))

static void k_icon_box(krm_canvas *cv, float x, float y, const char *icon, int on)
{
    float s = 34 * KS;
    k_rrect(cv, x, y, s, s, 11 * KS, KP_SOLID(K_WHITE), on ? .25f : .08f);
    k_ring(cv, x, y, s, s, 11 * KS, 1.f * KS, KP_SOLID(K_WHITE), on ? .5f : .18f);
    float tw = k_text_w(KF_SMALL, icon, 0);
    k_text(cv, KF_SMALL, x + (s - tw) * .5f, y + (s - K_LINE(KF_SMALL)) * .5f, icon, on ? K_WHITE : K_CYAN, 1.f, 0);
}

static void k_switch(krm_canvas *cv, float x, float y, int on)
{
    float w = 58 * KS, h = 32 * KS;
    if (on) {
        k_glow(cv, x, y, w, h, h * .5f, 6 * KS, KP_SOLID(K_RED), .45f);
        k_rrect(cv, x, y, w, h, h * .5f, KP_GRAD(K_RED, K_BLUE, 0.f), 1.f);
    } else k_rrect(cv, x, y, w, h, h * .5f, KP_SOLID(K_INK), .55f);
    float k = 26 * KS, kx = on ? x + w - k - 3 * KS : x + 3 * KS;
    k_glow(cv, kx, y + 3 * KS, k, k, k * .5f, 3 * KS, KP_SOLID(K_INK), .5f);
    k_rrect(cv, kx, y + 3 * KS, k, k, k * .5f, KP_SOLID(K_WHITE), 1.f);
}

static void k_slider(krm_canvas *cv, float x, float y, float t)
{
    float w = 180 * KS, h = 6 * KS;
    k_rrect(cv, x, y, w, h, h * .5f, KP_SOLID(K_INK), .5f);
    k_glow(cv, x, y, w * t, h, h * .5f, 5 * KS, KP_SOLID(K_CYAN), .5f);
    k_rrect(cv, x, y, w * t, h, h * .5f, KP_GRAD(K_CYAN, K_BLUE, 0.f), 1.f);
    float k = 22 * KS, kx = x + w * t - k * .5f, ky = y + h * .5f - k * .5f;
    k_glow(cv, kx, ky, k, k, k * .5f, 6 * KS, KP_SOLID(K_CYAN), .6f);
    k_rrect(cv, kx, ky, k, k, k * .5f, KP_SOLID(K_WHITE), 1.f);
}

static void k_value_text(char *o, int n, const krm_item *it)
{
    int v = it->val ? *it->val : 0;
    if (it->type == KI_LIST && it->opts) {
        const char *a = it->opts[v - it->min], *p = a;
        int i = 0;
        const char *pre = "‹ ", *suf = " ›";
        while (*pre && i < n - 1) o[i++] = *pre++;
        while (*p && i < n - 1) o[i++] = *p++;
        while (*suf && i < n - 1) o[i++] = *suf++;
        o[i] = 0;
    } else if (it->type == KI_SLIDER) {
        int i = 0, x = v < 0 ? -v : v;
        char t[12]; int k = 0;
        do { t[k++] = (char)('0' + x % 10); x /= 10; } while (x && k < 11);
        if (v < 0 && i < n - 1) o[i++] = '-';
        while (k && i < n - 1) o[i++] = t[--k];
        o[i] = 0;
    } else {
        const char *h = it->hint ? it->hint : "";
        int i = 0;
        while (h[i] && i < n - 1) { o[i] = h[i]; i++; }
        o[i] = 0;
    }
}

/* ------------------------------------------------------------------ rendu complet ou partiel (clip) */
typedef struct { int x0, y0, x1, y1; } krm_rect;

/* zone entete (pour redessin anime seul) */
static krm_rect krm_ui_header_rect(void)
{
    return (krm_rect){ (int)(KL_M + KL_PAD), (int)(KL_M + KL_PAD), (int)(KL_M + KL_W - KL_PAD), (int)(KL_M + KL_PAD + KL_HDR) };
}

#if KRM_UP > 1
static uint16_t g_kspan[KRM_CANVAS_H][2];   /* plage x non transparente par ligne canevas (x1 = 0 : vide) */
static void k_spans(const krm_canvas *cv)
{
    for (int y = 0; y < cv->h; y++) {
        const uint8_t *c = cv->px + (size_t)y * cv->w * 4;
        int x0 = cv->w, x1 = 0;
        for (int x = 0; x < cv->w; x++)
            if (c[x * 4 + 3]) { if (x < x0) x0 = x; x1 = x + 1; }
        g_kspan[y][0] = (uint16_t)(x1 ? x0 : 0); g_kspan[y][1] = (uint16_t)x1;
    }
}
#define K_SPANS(cv) k_spans(cv)
#else
#define K_SPANS(cv) ((void)0)
#endif

static void krm_ui_render(krm_canvas *cv, krm_menu *m, const krm_rect *clip)
{
    k_clip_reset(cv);
    if (clip) { cv->cx0 = clip->x0; cv->cy0 = clip->y0; cv->cx1 = clip->x1; cv->cy1 = clip->y1; }
    k_clear(cv);
#if KRM_UP > 1
    if (!clip) g_nkt = 0;
    else {   /* redessin partiel : retirer textes dont origine dans clip */
        int k = 0;
        for (int i = 0; i < g_nkt; i++)
            if (g_kt[i].Y < clip->y0 * KRM_UP || g_kt[i].Y >= clip->y1 * KRM_UP) { if (k != i) g_kt[k] = g_kt[i]; k++; }
        g_nkt = k;
    }
#endif
    if (!m->open) { k_clip_reset(cv); K_SPANS(cv); m->dirty = 0; return; }

    const krm_page *P = &m->pages[m->page];
    int tab = k_tab_of(m);
    /* hauteur panneau selon lignes visibles */
    int nvis = P->n - m->top[m->page];
    if (nvis > KRM_VISIBLE) nvis = KRM_VISIBLE;
    float rows_h = 0.f;
    for (int i = 0; i < nvis; i++) rows_h += P->it[m->top[m->page] + i].type == KI_SECTION ? KL_SEC : KL_ROW + KL_GAP;
    float px = KL_M, py = KL_M, pw = KL_W;
    float ph = KL_PAD + KL_HDR + 18 * KS + KL_TABS + 8 * KS + rows_h + KL_FOOT + KL_PAD;
    float R = 30 * KS;

    /* panneau verre : ombre, fond teinte, reflet, bord holo anime */
    k_glow(cv, px, py, pw, ph, R, (KRM_MARGIN < 72 ? KRM_MARGIN / 3.f : 24.f) * KS, KP_SOLID(K_INK), .5f); /* halo borne a marge */
    k_rrect(cv, px, py, pw, ph, R, KP_GRAD(K_PANEL, K_NAVY, .2f), .80f);
    k_rrect(cv, px, py, pw, ph * .45f, R, KP_SOLID(K_WHITE), .045f);
    k_ring(cv, px, py, pw, ph, R, 1.5f * KS, KP_GRAD(K_RED, K_CYAN, m->phase), .9f);

    /* entete : degrade balaye + reflet + titre */
    float hx = px + KL_PAD, hy = py + KL_PAD, hw = pw - 2 * KL_PAD;
    k_rrect(cv, hx, hy, hw, KL_HDR, 20 * KS, KP_GRAD(K_NAVY, K_RED, m->phase), .92f);
    k_rrect(cv, hx, hy, hw, KL_HDR * .5f, 20 * KS, KP_SOLID(K_WHITE), .07f);
    {   /* bande brillante oblique simplifiee : rect vertical fin qui glisse */
        float sx = hx - 120 * KS + (hw + 240 * KS) * m->phase;
        int sc0 = cv->cx0, sc1 = cv->cx1, sy0 = cv->cy0, sy1 = cv->cy1;
        if (cv->cx0 < (int)hx) cv->cx0 = (int)hx;
        if (cv->cx1 > (int)(hx + hw)) cv->cx1 = (int)(hx + hw);
        if (cv->cy0 < (int)hy) cv->cy0 = (int)hy;
        if (cv->cy1 > (int)(hy + KL_HDR)) cv->cy1 = (int)(hy + KL_HDR);
        k_glow(cv, sx, hy, 2 * KS, KL_HDR, 1 * KS, 26 * KS, KP_SOLID(K_WHITE), .22f);
        k_rrect(cv, sx, hy, 2 * KS, KL_HDR, 0, KP_SOLID(K_WHITE), .22f);
        cv->cx0 = sc0; cv->cx1 = sc1; cv->cy0 = sy0; cv->cy1 = sy1;
    }
    k_stext(cv, KF_TITLE, hx + 30 * KS, hy + 18 * KS, "KRM", K_WHITE, 1.f, 8 * KS, 3 * KS);
    k_text(cv, KF_SMALL, hx + 32 * KS, hy + 94 * KS, "PARIS · GTA VI · PS5", K_WHITE, .8f, 6 * KS);
    {   /* anneau version */
        float rs = 80 * KS, rx = hx + hw - rs - 26 * KS, ry = hy + 26 * KS;
        k_glow(cv, rx, ry, rs, rs, rs * .5f, 8 * KS, KP_SOLID(K_CYAN), .35f);
        k_ring(cv, rx, ry, rs, rs, rs * .5f, 2 * KS, KP_SOLID(K_WHITE), .4f);
        k_ring(cv, rx - 7 * KS, ry - 7 * KS, rs + 14 * KS, rs + 14 * KS, rs * .5f + 7 * KS, 2 * KS, KP_GRAD(K_CYAN, K_RED, m->phase), .9f);
        float tw = k_text_w(KF_SMALL, "v1.0", 2 * KS);
        k_text(cv, KF_SMALL, rx + (rs - tw) * .5f, ry + (rs - K_LINE(KF_SMALL)) * .5f, "v1.0", K_WHITE, .9f, 2 * KS);
    }

    /* onglets ou titre sous-page */
    float ty = hy + KL_HDR + 18 * KS;
    k_rrect(cv, hx, ty, hw, KL_TABS, 16 * KS, KP_SOLID(K_INK), .35f);
    if (!m->sp) {
        float tw = (hw - 10 * KS) / m->ntabs;
        float pxl = hx + 5 * KS + tw * tab;
        k_glow(cv, pxl, ty + 5 * KS, tw, KL_TABS - 10 * KS, 12 * KS, 10 * KS, KP_SOLID(K_RED), .45f);
        k_rrect(cv, pxl, ty + 5 * KS, tw, KL_TABS - 10 * KS, 12 * KS, KP_GRAD(K_RED, K_BLUE, 0.f), .9f);
        for (int t = 0; t < m->ntabs; t++) {
            const char *s = m->pages[t].tab;
            float w = k_text_w(KF_SMALL, s, 3 * KS);
            k_text(cv, KF_SMALL, hx + 5 * KS + tw * t + (tw - w) * .5f, ty + (KL_TABS - K_LINE(KF_SMALL)) * .5f, s,
                   t == tab ? K_WHITE : K_SUB, t == tab ? 1.f : .7f, 3 * KS);
        }
    } else {
        k_text(cv, KF_SMALL, hx + 18 * KS, ty + (KL_TABS - K_LINE(KF_SMALL)) * .5f, "‹  RETOUR", K_SUB, .8f, 3 * KS);
        const char *s = P->title ? P->title : "";
        float w = k_text_w(KF_SMALL, s, 4 * KS);
        k_text(cv, KF_SMALL, hx + (hw - w) * .5f, ty + (KL_TABS - K_LINE(KF_SMALL)) * .5f, s, K_WHITE, 1.f, 4 * KS);
    }

    /* lignes */
    float y = ty + KL_TABS + 8 * KS;
    char val[64];
    for (int i = 0; i < nvis; i++) {
        int idx = m->top[m->page] + i;
        const krm_item *it = &P->it[idx];
        if (it->type == KI_SECTION) {
            float tx = k_text(cv, KF_SMALL, hx + 10 * KS, y + 12 * KS, it->label, K_CYAN, 1.f, 5 * KS);
            k_rrect(cv, tx + 10 * KS, y + 20 * KS, hx + hw - tx - 20 * KS, 1 * KS, 0, KP_GRAD(K_CYAN, K_INK, 0.f), .5f);
            y += KL_SEC;
            continue;
        }
        int sel = idx == m->sel[m->page];
        if (sel) {
            k_glow(cv, hx, y, hw, KL_ROW, 16 * KS, 14 * KS, KP_GRAD(K_RED, K_BLUE, 0.f), .55f);
            k_rrect(cv, hx, y, hw, KL_ROW, 16 * KS, KP_GRAD(K_RED, K_BLUE, 0.f), .62f);
            k_ring(cv, hx, y, hw, KL_ROW, 16 * KS, 1 * KS, KP_SOLID(K_WHITE), .35f);
            k_glow(cv, hx - 10 * KS, y + 14 * KS, 4 * KS, KL_ROW - 28 * KS, 2 * KS, 6 * KS, KP_SOLID(K_WHITE), .7f);
            k_rrect(cv, hx - 10 * KS, y + 14 * KS, 4 * KS, KL_ROW - 28 * KS, 2 * KS, KP_SOLID(K_WHITE), 1.f);
        } else
            k_rrect(cv, hx, y, hw, KL_ROW, 16 * KS, KP_SOLID(K_WHITE), .05f);
        k_icon_box(cv, hx + 16 * KS, y + 12 * KS, it->icon ? it->icon : "·", sel);
        float ly = y + (KL_ROW - K_LINE(KF_ROW)) * .5f;
        k_stext(cv, KF_ROW, hx + 66 * KS, ly, it->label, K_WHITE, 1.f, 1 * KS, 1.5f * KS);
        float rx = hx + hw - 16 * KS;
        switch (it->type) {
        case KI_TOGGLE: k_switch(cv, rx - 58 * KS, y + 13 * KS, it->val && *it->val); break;
        case KI_SLIDER: {
            float t = it->max > it->min ? (float)(*it->val - it->min) / (float)(it->max - it->min) : 0.f;
            k_value_text(val, sizeof val, it);
            float w = k_text_w(KF_SMALL, val, 1 * KS);
            k_text(cv, KF_SMALL, rx - w, y + (KL_ROW - K_LINE(KF_SMALL)) * .5f, val, sel ? K_WHITE : K_SUB, 1.f, 1 * KS);
            k_slider(cv, rx - w - 200 * KS, y + KL_ROW * .5f - 3 * KS, t);
            break;
        }
        case KI_PAGE: k_text(cv, KF_ROW, rx - k_text_w(KF_ROW, "›", 0), ly, "›", sel ? K_WHITE : K_SUB, 1.f, 0); break;
        default:
            k_value_text(val, sizeof val, it);
            if (val[0]) {
                float w = k_text_w(KF_SMALL, val, 2 * KS);
                k_text(cv, KF_SMALL, rx - w, y + (KL_ROW - K_LINE(KF_SMALL)) * .5f, val, sel ? K_WHITE : K_SUB, 1.f, 2 * KS);
            }
        }
        y += KL_ROW + KL_GAP;
    }

    /* barre defilement */
    if (P->n > KRM_VISIBLE) {
        float sy = ty + KL_TABS + 8 * KS, sh = rows_h;
        float th = sh * KRM_VISIBLE / P->n, tp = sy + (sh - th) * m->top[m->page] / (P->n - KRM_VISIBLE);
        k_rrect(cv, px + pw - 9 * KS, sy, 3 * KS, sh, 1.5f * KS, KP_SOLID(K_WHITE), .1f);
        k_rrect(cv, px + pw - 9 * KS, tp, 3 * KS, th, 1.5f * KS, KP_SOLID(K_RED), .9f);
    }

    /* pied */
    float fy = y + 12 * KS;
    k_text(cv, KF_SMALL, hx + 14 * KS, fy, m->note ? m->note : "BY RIMKA06510", K_SUB, .8f, 3 * KS);
    {
        const char *k1 = "×", *l1 = "OK", *l2 = "RETOUR";
        float w = k_text_w(KF_SMALL, l1, 3 * KS) + k_text_w(KF_SMALL, l2, 3 * KS) + 2 * 34 * KS + 22 * KS;
        float x = hx + hw - w;
        float b = 26 * KS;
        k_rrect(cv, x, fy - 4 * KS, b, b, 8 * KS, KP_SOLID(K_WHITE), .12f);
        k_text(cv, KF_SMALL, x + (b - k_text_w(KF_SMALL, k1, 0)) * .5f, fy - 4 * KS + (b - K_LINE(KF_SMALL)) * .5f, k1, K_WHITE, 1.f, 0);
        x = k_text(cv, KF_SMALL, x + b + 8 * KS, fy, l1, K_SUB, .8f, 3 * KS) + 22 * KS;
        k_rrect(cv, x, fy - 4 * KS, b, b, 8 * KS, KP_SOLID(K_WHITE), .12f);
        k_ring(cv, x + 7 * KS, fy + 3 * KS, 12 * KS, 12 * KS, 6 * KS, 1.5f * KS, KP_SOLID(K_WHITE), 1.f);
        k_text(cv, KF_SMALL, x + b + 8 * KS, fy, l2, K_SUB, .8f, 3 * KS);
    }
    k_clip_reset(cv);
    K_SPANS(cv);
    m->dirty = 0;
}

#if KRM_UP > 1
/* ------------------------------------------------------------------ composition sortie : fond bilineaire xUP + texte net
 * emit(ctx, X, Y, n, px) recoit ligne sortie premultipliee RGBA8 [X, X+n) a ligne Y (coords sortie relatives calque). */
#ifdef __SSE2__
#include <emmintrin.h>
#endif
typedef void (*krm_emit_fn)(void *ctx, int X, int Y, int n, const uint8_t *px);
#define KO_W (KRM_CANVAS_W * KRM_UP)
#define KO_H (KRM_CANVAS_H * KRM_UP)
static void krm_compose(const krm_canvas *cv, krm_emit_fn emit, void *ctx)
{
    static uint8_t row[KO_W * 4];
    static int16_t cix[KO_W];
    static uint16_t cfx[KO_W];
    static int init;
    static uint8_t prow[(KRM_CANVAS_W + 2) * 4];   /* bords restent 0 */
    static uint16_t hb0[KO_W * 4], hb1[KO_W * 4];
    uint16_t *hb[2] = { hb0, hb1 };
    int hrow[2] = { -(1 << 20), -(1 << 20) };
    if (!init) {
        for (int X = 0; X < KO_W; X++) {
            float u = (X + .5f) / KRM_UP - .5f;
            int i = (int)floorf(u);
            cix[X] = (int16_t)i; cfx[X] = (uint16_t)((u - i) * 256.f + .5f);
        }
        init = 1;
    }
    const int W = cv->w, H = cv->h;
    for (int Y = 0; Y < KO_H; Y++) {
        float v = (Y + .5f) / KRM_UP - .5f;
        int iy = (int)floorf(v);
        uint32_t fy = (uint32_t)((v - iy) * 256.f + .5f);
        int x0 = KO_W, x1 = 0;
        for (int r = iy; r <= iy + 1; r++)
            if (r >= 0 && r < H && g_kspan[r][1]) {
                int a = g_kspan[r][0] * KRM_UP - KRM_UP, b = g_kspan[r][1] * KRM_UP + KRM_UP;
                if (a < x0) x0 = a;
                if (b > x1) x1 = b;
            }
        for (int k = 0; k < g_nkt; k++) {
            const k_trec *t = &g_kt[k];
            if (Y < t->ty0 || Y >= t->ty1 || Y < t->cy0 || Y >= t->cy1) continue;
            if (t->tx0 < x0) x0 = t->tx0;
            if (t->tx1 > x1) x1 = t->tx1;
        }
        if (x0 < 0) x0 = 0;
        if (x1 > KO_W) x1 = KO_W;
        if (x0 >= x1) continue;
        /* passe horizontale par ligne canevas, gardee pour lignes sortie suivantes (separable) */
        for (int s = 0; s < 2; s++) {
            int r = iy + s;
            if (hrow[s] == r) continue;
            if (hrow[s ^ 1] == r) {   /* ligne deja calculee dans autre tampon : echange */
                uint16_t *tp = hb[s]; hb[s] = hb[s ^ 1]; hb[s ^ 1] = tp;
                int tr = hrow[s]; hrow[s] = hrow[s ^ 1]; hrow[s ^ 1] = tr;
                continue;
            }
            hrow[s] = r;
            uint16_t *h = hb[s];
            memset(h, 0, sizeof hb0);
            if (r < 0 || r >= H || !g_kspan[r][1]) continue;
            /* ligne paddee 1 px transparent chaque cote : taps toujours valides, pas de branche */
            memcpy(prow + 4, cv->px + (size_t)r * W * 4, (size_t)W * 4);
            int a = g_kspan[r][0] * KRM_UP - KRM_UP, b = g_kspan[r][1] * KRM_UP + KRM_UP;
            if (a < 0) a = 0;
            if (b > KO_W) b = KO_W;
            for (int X = a; X < b; X++) {
                const uint8_t *p = prow + (cix[X] + 1) * 4;   /* p0 = p, p1 = p + 4 */
                uint32_t fx = cfx[X];
#ifdef __SSE2__
                uint64_t q; memcpy(&q, p, 8);
                __m128i v = _mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *)&q), _mm_setzero_si128());
                v = _mm_mullo_epi16(v, _mm_set_epi16((short)fx, (short)fx, (short)fx, (short)fx,
                                                     (short)(256 - fx), (short)(256 - fx), (short)(256 - fx), (short)(256 - fx)));
                v = _mm_add_epi16(v, _mm_srli_si128(v, 8));
                _mm_storel_epi64((__m128i *)(h + X * 4), v);
#else
                uint16_t *d = h + X * 4;
                for (int c = 0; c < 4; c++) d[c] = (uint16_t)(p[c] * (256 - fx) + p[4 + c] * fx);
#endif
            }
        }
        {
            const uint16_t *h0 = hb[0] + x0 * 4, *h1 = hb[1] + x0 * 4;
            uint8_t *o = row + x0 * 4;
            uint32_t wy0 = 256 - fy;
            int n = (x1 - x0) * 4, i = 0;
#ifdef __SSE2__
            __m128i W0 = _mm_set1_epi16((short)wy0), W1 = _mm_set1_epi16((short)fy);
            for (; i + 16 <= n; i += 16) {
                __m128i a0 = _mm_loadu_si128((const __m128i *)(h0 + i)), a1 = _mm_loadu_si128((const __m128i *)(h0 + i + 8));
                __m128i b0 = _mm_loadu_si128((const __m128i *)(h1 + i)), b1 = _mm_loadu_si128((const __m128i *)(h1 + i + 8));
                __m128i r0 = _mm_add_epi16(_mm_mulhi_epu16(a0, W0), _mm_mulhi_epu16(b0, W1));
                __m128i r1 = _mm_add_epi16(_mm_mulhi_epu16(a1, W0), _mm_mulhi_epu16(b1, W1));
                _mm_storeu_si128((__m128i *)(o + i), _mm_packus_epi16(r0, r1));
            }
#endif
            for (; i < n; i++) o[i] = (uint8_t)((h0[i] * wy0 + h1[i] * fy + 32768) >> 16);
        }
        for (int k = 0; k < g_nkt; k++) {
            const k_trec *t = &g_kt[k];
            if (Y < t->ty0 || Y >= t->ty1 || Y < t->cy0 || Y >= t->cy1) continue;
            int cx0 = t->cx0 > x0 ? t->cx0 : x0, cx1 = t->cx1 < x1 ? t->cx1 : x1;
            const uint8_t *bits = KF[t->f].bits;
            for (int j = 0; j < t->n; j++) {
                const kf_glyph *g = t->g[j];
                int gy = Y - (t->Y + g->oy);
                if (gy < 0 || gy >= g->h) continue;
                int gx = t->X + t->gx[j] + g->ox;
                const uint8_t *src = bits + g->off + (size_t)gy * g->w;
                for (int i = 0; i < g->w; i++) {
                    int px = gx + i;
                    if (px < cx0 || px >= cx1 || !src[i]) continue;
                    k_over(row + px * 4, t->c, k_div255(src[i] * t->A));
                }
            }
        }
        emit(ctx, x0, Y, x1 - x0, row + x0 * 4);
    }
}
#endif

/* ------------------------------------------------------------------ composition : calque -> image RGBA8 lineaire */
static void krm_blend_over(uint8_t *dst, int dst_w, int dst_h, const krm_canvas *cv, int ox, int oy)
{
    for (int y = 0; y < cv->h; y++) {
        int dy = oy + y;
        if (dy < 0 || dy >= dst_h) continue;
        const uint8_t *s = cv->px + (size_t)y * cv->w * 4;
        uint8_t *d = dst + ((size_t)dy * dst_w) * 4;
        for (int x = 0; x < cv->w; x++, s += 4) {
            uint32_t a = s[3];
            int dx = ox + x;
            if (!a || dx < 0 || dx >= dst_w) continue;
            uint8_t *p = d + dx * 4;
            uint32_t ia = 255 - a;
            p[0] = (uint8_t)(s[0] + k_div255(p[0] * ia));
            p[1] = (uint8_t)(s[1] + k_div255(p[1] * ia));
            p[2] = (uint8_t)(s[2] + k_div255(p[2] * ia));
        }
    }
}
