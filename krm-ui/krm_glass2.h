/* krm_glass2.h - dessin du menu CHAMPION, version "pilules de verre" (Krimo 2026-12-22 : garder la disposition, tout en verre,
 * en pilules, des arrondis au lieu des carres ; rien qui ressemble a Leonida). Meme moteur ligne par ligne et meme API que
 * krm_glass.h (kg_prepare / kg_rows / kg_frame) :
 *  - plus de grand panneau : bandeau, rail, titre, chaque ligne, aide et boutons sont des pilules de verre posees sur le jeu
 *  - verre = jeu floute + teinte, reflet en haut, lumiere en bas, lisere clair (KP_GLOSS, KP_RIM)
 *  - pilule rouge de selection : elle glisse vers la nouvelle ligne (kg_anim.sel_t)
 *  - reglage = capsule qui se remplit ; 4 themes (g_kx.theme)
 *  - bandeau VIVANT : baie de Vice City a l'heure du jeu (aube, jour, couchant, nuit, feu d'artifice a minuit), soleil ou lune
 *    avec son reflet sur la mer, jet qui trace rouge, bleu, rouge ; et le verre de tout le menu prend cette lumiere (KG_L)
 * Sortie : emit(ctx, X, Y, n, px) px = uint16 x4 (R,G,B 10 bits premultiplies, A 0..1024). Entree fond : fetch(). */
#pragma once
#include "krm_ui.h"
#include <immintrin.h>

#define KG KF_SCALE
#define KG_M (12 * KG)                       /* marge : place du halo de la selection */
#define KG_PW (584 * KG)
#define KG_W ((int)(KG_PW + 2 * KG_M))
#define KG_GY (80 * KG)                       /* bande du titre CHAMPION, au-dessus de la video (Krimo 25/12) */
#define KG_H ((int)(880 * KG + KG_GY))       /* tient dans l'overlay LPZ : 1464 - LZ_DY */
#define KG_GS 13                             /* 12 -> 13 : le verre, tres flou, garde la meme place memoire malgre la bande du titre */
#define KG_GW (KG_W / KG_GS + 2)
#define KG_GH (KG_H / KG_GS + 2)

/* mesures (unites x KG) */
#define KU_ART 158.f                         /* bandeau */
#define KU_SP 9.f                            /* espace entre blocs */
#define KU_CRUMB 46.f
#define KU_ROW 50.f                          /* pas des lignes ; pilule = KU_ROW - KU_RGAP */
#define KU_RGAP 5.f
#define KU_HELP 56.f
#define KU_FOOT 46.f
#define KU_RAIL 70.f
#define KU_BODY (KU_CRUMB + KU_SP + KU_ROW * KRM_VISIBLE - KU_RGAP + KU_SP + KU_HELP)
#define KG_PANEL_H ((KU_ART + KU_SP + KU_BODY + KU_SP + KU_FOOT) * KG)

typedef void (*kg_emit_fn)(void *ctx, int X, int Y, int n, const uint16_t *px);
typedef uint32_t (*kg_fetch_fn)(void *ctx, int X, int Y);
#ifndef KG_EASE_SEL
#define KG_EASE_SEL .5f
#define KG_EASE_TAB .35f
#endif
#define KG_GLIDE 26.f                         /* vitesse de la tuile rouge : 58 % du chemin par image a 30 images/s */
typedef struct { float sel_y, tab_x, init, sel_t, dt; } kg_anim;   /* tab_x : bille du rail ; sel_y : ligne choisie ; sel_t : tuile rouge en route ; dt : secondes depuis la derniere image, 0 = pose directe, < 0 = attendre */

/* complement du menu (rempli par l'appelant ; ncat 0 = pas de rail) */
typedef struct {
    int ncat, cat;
    const uint8_t *icons;                    /* KI2_* par categorie */
    const char *cat_name, *crumb;            /* crumb NULL = racine de la categorie */
    const char *help, *status;               /* aide ligne choisie ; texte court en haut a droite */
    int theme;
    float hour;                              /* heure du jeu 0..24 (< 0 = inconnue : couchant fixe) */
    int stars, rain;                         /* recherche 0..6 ; pluie 0..2 (2 = orage) */
} kg_ext;
static kg_ext g_kx;

/* ---- themes ---- */
typedef struct { kc a, b, hi, sub, tint0, tint1, sky0, sky1, sky2, sun0, sun1, city, t0, t1, band, edge; } kg_theme;   /* band, edge : bande du maillot sur la vitre et son bord */
static const kg_theme KG_THEMES[6] = {         /* 2026-12-23, Krimo : tout Paris Saint-Germain */
    /* Paris domicile */ { KC(0xe0182c), KC(0x0d4a94), KC(0xe9f0fb), KC(0xa9bddb), KC(0x03112a), KC(0x072a58), KC(0x020b20), KC(0x05234d), KC(0x0a3a78), KC(0xffffff), KC(0xda1a2c), KC(0x010816), KC(0xffffff), KC(0xffffff), KC(0xc8102e), KC(0xffffff) },
    /* Paris rouge    */ { KC(0x14479c), KC(0x061f56), KC(0xffe9ea), KC(0xf0c0c6), KC(0x4a0410), KC(0x8c0e22), KC(0x020b20), KC(0x05234d), KC(0x0a3a78), KC(0xffffff), KC(0xda1a2c), KC(0x010816), KC(0xffffff), KC(0xffffff), KC(0x0a2f72), KC(0xffffff) },
    /* Nuit au Parc   */ { KC(0xe0182c), KC(0x8c0a1e), KC(0xdfe8fb), KC(0x9fb0d0), KC(0x02060f), KC(0x07142e), KC(0x020b20), KC(0x05234d), KC(0x0a3a78), KC(0xffffff), KC(0xda1a2c), KC(0x010816), KC(0xffffff), KC(0xffffff), KC(0x9c0e26), KC(0x9fb6e0) },
    /* Paris etoile   */ { KC(0xd8a636), KC(0x80560e), KC(0xffe7a8), KC(0xd6cba8), KC(0x03102c), KC(0x082654), KC(0x020b20), KC(0x05234d), KC(0x0a3a78), KC(0xffffff), KC(0xda1a2c), KC(0x010816), KC(0xffffff), KC(0xffffff), KC(0xc8102e), KC(0xf0c04a) },
    /* Paris exterieur (maillot 2026-27) */ { KC(0xd3123a), KC(0x471650), KC(0x14296a), KC(0x46557f), KC(0xf6f8fd), KC(0xdfe6f4), KC(0x020b20), KC(0x05234d), KC(0x0a3a78), KC(0xffffff), KC(0xda1a2c), KC(0x010816), KC(0xffffff), KC(0xffffff), KC(0xcc1a46), KC(0x1b2a6e) },
    /* Paris third (Jordan 2026-27)     */ { KC(0xc8142e), KC(0x3a1450), KC(0xffe27a), KC(0xb4c8b4), KC(0x050a08), KC(0x12301f), KC(0x020b20), KC(0x05234d), KC(0x0a3a78), KC(0xffffff), KC(0xda1a2c), KC(0x010816), KC(0xffffff), KC(0xffffff), KC(0x2f9a4e), KC(0x7a3cc0) },
};
static int g_kbl;   /* 1 = vitre blanche (theme exterieur, menu seulement) : textes marine ; la roue garde le theme domicile */
static inline const kg_theme *kg_th(void) { return &KG_THEMES[(unsigned)g_kx.theme < 4 ? g_kx.theme : g_kx.theme == 4 && g_kbl ? 4 : g_kx.theme == 5 ? 5 : 0]; }

/* ------------------------------------------------------------------ liste de formes */
enum { KG_FILL, KG_RING, KG_GLOW, KG_IGLOW };
enum { KP_SOL, KP_HGRAD, KP_FADE, KP_GLASS, KP_LED, KP_SHEEN, KP_SWEEP, KP_VGRAD, KP_LR, KP_SKY, KP_TRAIL, KP_GLOSS, KP_RIM, KP_BAND, KP_ETOILE, KP_MOTIF };   /* VGRAD haut -> bas, LR gauche -> droite simple, SKY ciel + mer, TRAIL fumee du jet, GLOSS reflet du verre, RIM lisere cote lumiere */
typedef struct {
    uint8_t kind, paint;
    float x, y, w, h, r, t, a, shift;
    kc c0, c1;
    int16_t ry0, ry1, rx0, rx1;
} kg_it;
#define KG_MAX 260                            /* pire cas mesure hors console : voir test/film.c */
static kg_it g_it[KG_MAX];
static int g_nit;

#define KG_TMAX 112
#define KG_TPOOL 1600                        /* glyphes, tous textes confondus */
typedef struct { const kf_glyph *g; int16_t x; } kg_tg;
static kg_tg g_tg[KG_TPOOL];
static int g_ntg;
typedef struct {
    int g0, n, f, X, Y, ty0, ty1, tx0, tx1;
    kc c, c2;                                /* c2 : bas du degrade vertical */
    uint8_t grad;
    uint32_t A;
} kg_tx;
static kg_tx g_tx[KG_TMAX];
static int g_ntx;

static float g_kgauss[257];
static inline float kg_gauss(float z) { z = fabsf(z) * 64.f; return z >= 256.f ? 0.f : g_kgauss[(int)z]; }
static inline float kg_frac(float x) { return x - floorf(x); }
static inline float kg_tri(float x) { x = kg_frac(x); x = x < .5f ? x * 2.f : 2.f - 2.f * x; return x * x * (3.f - 2.f * x); }   /* 0..1..0 doux */
static inline uint32_t kg_c10(uint32_t c) { return c << 2 | c >> 6; }
static inline uint32_t kg_mix10(uint8_t a, uint8_t b, float t) { return kg_c10((uint32_t)(a + (b - a) * t)); }

static __attribute__((noinline)) void kg_add(int kind, int paint, float x, float y, float w, float h, float r, float t, kc c0, kc c1, float a, float shift)
{
    if (g_nit >= KG_MAX || a <= 0.f || w <= 0.f || h <= 0.f) return;
    kg_it *it = &g_it[g_nit++];
    it->kind = (uint8_t)kind; it->paint = (uint8_t)paint;
    if (r > w * .5f) r = w * .5f;
    if (r > h * .5f) r = h * .5f;
    it->x = x; it->y = y; it->w = w; it->h = h; it->r = r; it->t = t; it->a = a; it->shift = shift;
    it->c0 = c0; it->c1 = c1;
    float e = kind == KG_GLOW ? 3.f * t : 1.f;
    it->ry0 = (int16_t)floorf(y - e); it->ry1 = (int16_t)ceilf(y + h + e);
    it->rx0 = (int16_t)floorf(x - e); it->rx1 = (int16_t)ceilf(x + w + e);
}
#define KG_FILLS(x, y, w, h, r, c, a) kg_add(KG_FILL, KP_SOL, x, y, w, h, r, 0, c, c, a, 0)

static __attribute__((noinline)) float kg_text2(int f, float x, float y, const char *s, kc c, kc c2, int grad, float alpha, float sp, float xmax)
{
    kg_tx tmp, *t = g_ntx < KG_TMAX ? &g_tx[g_ntx++] : &tmp;
    t->n = 0; t->g0 = g_ntg; t->f = f; t->c = c; t->c2 = c2; t->grad = (uint8_t)grad; t->A = (uint32_t)(alpha * 255.f + .5f);
    t->X = (int)(x + .5f); t->Y = (int)(y + .5f);
    t->tx0 = t->ty0 = 1 << 30; t->tx1 = t->ty1 = -(1 << 30);
    float X = 0.f;
    while (*s) {
        const kf_glyph *g = k_glyph(f, k_utf8(&s));
        if (!g) continue;
        if (xmax > 0.f && x + X + g->adv > xmax && *s) {   /* trop long : points de suite */
            const kf_glyph *e = k_glyph(f, 0x2026);
            if (e) { g = e; s = ""; }
        }
        if (g_ntg < KG_TPOOL && g->w) {
            int gx = (int)(X + .5f), ax = t->X + gx + g->ox, ay = t->Y + g->oy;
            g_tg[g_ntg].g = g; g_tg[g_ntg++].x = (int16_t)gx; t->n++;
            if (ax < t->tx0) t->tx0 = ax;
            if (ax + g->w > t->tx1) t->tx1 = ax + g->w;
            if (ay < t->ty0) t->ty0 = ay;
            if (ay + g->h > t->ty1) t->ty1 = ay + g->h;
        }
        X += g->adv + sp;
    }
    return x + X;
}
static __attribute__((noinline)) float kg_text(int f, float x, float y, const char *s, kc c, float alpha, float sp) { return kg_text2(f, x, y, s, c, c, 0, alpha, sp, 0); }
static __attribute__((noinline)) float kg_stext(int f, float x, float y, const char *s, kc c, float alpha, float sp, float sh)
{
    kg_text(f, x + sh, y + sh, s, K_INK, alpha * .6f, sp);
    return kg_text(f, x, y, s, c, alpha, sp);
}
static void kg_glyph(int f, int code, float x, float y, kc c, float alpha) { char s[2] = { (char)code, 0 }; kg_text(f, x, y, s, c, alpha, 0); }

/* ------------------------------------------------------------------ lumiere du moment */
typedef struct { kc sky[3], sun, lt, sea; float day, night, gold, sx, sy, glow, side, hor; int isun; } kg_light;   /* side : 0 = lumiere a gauche, 1 = a droite */
static kg_light KG_L;
static float kg_bump(float x, float a, float b, float c, float d) { return x <= a || x >= d ? 0.f : x < b ? (x - a) / (b - a) : x > c ? (d - x) / (d - c) : 1.f; }
static __attribute__((noinline, minsize)) void kg_lightset(float px, float py)
{
    const float S = KG;
    const kg_theme *T = kg_th();
    static const struct { float h; kc c[3], lt; } SKY[9] = {   /* heure -> haut, milieu, horizon, couleur de la lumiere */
        { 0.f,  { KC(0x030618), KC(0x0a1440), KC(0x1d2f74) }, KC(0xa9c4ff) }, { 4.8f,  { KC(0x0a1038), KC(0x2c2a78), KC(0x8a4a86) }, KC(0xc8b4f0) },
        { 6.6f, { KC(0x2b4a9c), KC(0xc07aa4), KC(0xffb48a) }, KC(0xffd2b8) }, { 8.6f,  { KC(0x1a66cc), KC(0x58acee), KC(0xc4e8fb) }, KC(0xf2f8ff) },
        { 16.5f,{ KC(0x155cc0), KC(0x4c9ee6), KC(0xd4e8f4) }, KC(0xf6faff) }, { 18.4f, { KC(0x1a3f98), KC(0xc0648c), KC(0xffa05a) }, KC(0xffcf9e) },
        { 19.6f,{ KC(0x0a1450), KC(0x7a1a68), KC(0xff4a40) }, KC(0xffa890) }, { 21.f,  { KC(0x050a30), KC(0x1e1660), KC(0x7c2a78) }, KC(0xc0b4ff) },
        { 24.f, { KC(0x030618), KC(0x0a1440), KC(0x1d2f74) }, KC(0xa9c4ff) } };
    kg_light *L = &KG_L;
    float hr = g_kx.hour < 0.f || g_kx.hour > 24.f ? 19.f : g_kx.hour, wet = g_kx.rain > 0 ? .55f : 0.f;
    int k = 0; while (k < 7 && hr > SKY[k + 1].h) k++;
    float t = k_clamp01((hr - SKY[k].h) / (SKY[k + 1].h - SKY[k].h));
    for (int j = 0; j < 3; j++) {
        L->sky[j] = k_mix(SKY[k].c[j], SKY[k + 1].c[j], t);
        L->sky[j] = k_mix(L->sky[j], j == 0 ? T->sky0 : j == 1 ? T->sky1 : T->sky2, j == 2 ? .06f : .22f);
        if (wet > 0.f) L->sky[j] = k_mix(L->sky[j], KC(0x2a3242), wet);
    }
    L->lt = k_mix(k_mix(SKY[k].lt, SKY[k + 1].lt, t), KC(0xb8c4d6), wet);
    L->night = hr < 5.f || hr > 20.6f ? 1.f : hr < 6.6f ? (6.6f - hr) / 1.6f : hr > 19.f ? (hr - 19.f) / 1.6f : 0.f; L->day = 1.f - L->night;
    L->gold = kg_bump(hr, 5.6f, 6.3f, 7.f, 8.6f) + kg_bump(hr, 16.8f, 18.6f, 19.8f, 20.6f);
    L->isun = hr >= 5.8f && hr < 20.3f;
    float u = L->isun ? (hr - 5.8f) / 14.5f : kg_frac((hr < 12.f ? hr + 24.f - 20.3f : hr - 20.3f) / 9.5f), q = 2 * u - 1;
    L->side = u; L->hor = 122 * S;
    L->sx = px + (326 + 190 * u) * S; L->sy = py + (42 + (L->isun ? 66 : 20) * q * q) * S;
    L->sun = L->isun ? k_mix(KC(0xfff4c8), KC(0xff7a48), k_clamp01(L->gold)) : KC(0xdfe8ff);
    L->glow = (L->isun ? .62f + .30f * k_clamp01(L->gold) : .30f) * (1.f - wet);
    L->sea = k_mix(k_mix(L->sky[0], g_kbl ? KC(0x072a58) : T->tint0, .45f), L->sky[2], .16f);
}

/* ------------------------------------------------------------------ verre */
#define KG_PILLC k_mix(KG_L.lt, KC(0xa9c8ff), .6f)
/* pilule de verre : jeu floute, reflet, lisere */
static void kg_glass(float x, float y, float w, float h, float r, float lum)
{
    const float S = KG;
    const kg_theme *T = kg_th();
    float g = h < 90 * S ? h : 90 * S;       /* grande piece : reflet limite aux bords */
    kg_add(KG_FILL, KP_GLASS, x, y, w, h, r, 0, T->tint0, T->tint1, 1.f, 0);
    kg_add(KG_FILL, KP_GLOSS, x, y, w, h, r, g, KG_L.lt, KG_L.lt, lum, 0);
    kg_add(KG_RING, KP_RIM, x, y, w, h, r, 1.6f * S, KG_L.lt, KG_L.lt, .38f + .5f * lum, g * .5f);
}
/* grande vitre derriere tout le menu (Krimo 2026-12-22 : "on dirait qu'il n'y a pas de vitre") : opaque, tranche claire, lisere sombre dehors */
#ifndef KG_MA
#define KG_MA .20f                           /* opacite des logos du fond */
#endif
#define KU_SLAB 8.f
static void kg_slab(float x, float y, float w, float h, float r)
{
    const float S = KG;
    const kg_theme *T = kg_th();
    kg_add(KG_FILL, KP_GLASS, x, y, w, h, r, 0, T->tint0, T->tint1, 1.f, 0);
    kg_add(KG_RING, KP_SOL, x, y, w, h, r, 1.2f * S, K_INK, K_INK, .55f, 0);
    kg_add(KG_RING, KP_RIM, x + 1.2f * S, y + 1.2f * S, w - 2.4f * S, h - 2.4f * S, r - 1.2f * S, 2.6f * S, k_mix(KG_L.lt, K_WHITE, .5f), KG_L.lt, 1.f, 60 * S);
    kg_add(KG_RING, KP_SOL, x + 4 * S, y + 4 * S, w - 8 * S, h - 8 * S, r - 4 * S, 1.f * S, KG_L.lt, KG_L.lt, .16f, 0);
}
/* pilule posee sur la vitre : verre plus clair (lum > 0) ou creux sombre (dark > 0) */
static __attribute__((noinline, minsize)) void kg_pill(float x, float y, float w, float h, float r, float lum, float dark)
{
    const float S = KG;
    float g = h < 90 * S ? h : 90 * S;
    if (g_kbl) { KG_FILLS(x, y, w, h, r, K_WHITE, .80f); kg_add(KG_RING, KP_SOL, x, y, w, h, r, 1.5f * S, KC(0x1b2a6e), KC(0x1b2a6e), .34f, 0); return; }
    if (dark > 0.f) kg_add(KG_FILL, KP_SOL, x, y, w, h, r, 0, K_INK, K_INK, dark, 0);
    else kg_add(KG_FILL, KP_SOL, x, y, w, h, r, 0, KG_PILLC, KG_PILLC, .10f + .06f * lum, 0);
    kg_add(KG_FILL, KP_GLOSS, x, y, w, h, r, g, KG_L.lt, KG_L.lt, lum, 0);
    kg_add(KG_RING, KP_RIM, x, y, w, h, r, 1.6f * S, KG_L.lt, KG_L.lt, .42f + .5f * lum, g * .5f);
}
/* pilule de couleur (selection, bille du rail) */
static __attribute__((noinline, minsize)) void kg_gem(float x, float y, float w, float h, float r, kc a, kc b, float glow)
{
    const float S = KG;
    if (glow > 0.f) kg_add(KG_GLOW, KP_SOL, x, y, w, h, r, 5.5f * S, a, a, glow, 0);
    kg_add(KG_FILL, KP_VGRAD, x, y, w, h, r, 0, a, b, 1.f, 0);
    kg_add(KG_FILL, KP_GLOSS, x, y, w, h, r, h, K_WHITE, K_WHITE, 1.25f, 0);
    kg_add(KG_RING, KP_RIM, x, y, w, h, r, 2.f * S, K_WHITE, K_WHITE, 1.f, h * .5f);
}

/* ------------------------------------------------------------------ bandeau : film (krm_film.h) ; l'ancien bandeau (baie, palmiers) est retire le 2026-12-23 (place) */
static void kg_dot(float x, float y, float r, kc c, float a) { KG_FILLS(x - r, y - r, 2 * r, 2 * r, r, c, a); }
/* en-tete vivant (krm_film.h) : ici seulement le fond, le lisere et les textes ; le film se pose dessus a chaque image */
static int g_kfilm;                          /* 1 = film (pose par l'appelant), 0 = fond et titre seulement (sans LPZ) */
static int g_ktit;                           /* 1 = titre anime pose par la puce graphique (kv_title), 0 = titre fixe */
static int g_kvi0, g_kvi1, g_kvt0, g_kvt1;
#define KV_LBL "PARIS SAINT-GERMAIN"
/* titre dans sa bande : boite de 600 x 80 (deux par ligne de 1200 en memoire graphique), bas de la boite = bas de la pilule */
#define KT_W 600
#define KT_H 80
#define KT_SP 28.f                           /* entre lettres */
#define KT_TX 4                              /* C dans la boite */
#define KT_TOP (-12)                         /* haut de ligne du titre pose, dans la boite */
#define KT_X ((int)KG_M + ((int)KG_PW - 581) / 2 - KT_TX)   /* 581 = largeur du mot */
#define KT_Y ((int)(KG_M + KG_GY - 9 * KG) - 3 - KT_H)
static __attribute__((noinline, minsize)) void kv_items(float px, float py, float pw, float led)
{
    const float S = KG; const kg_light *L = &KG_L;
    float ah = KU_ART * S, R = 46 * S, tx = px + 34 * S;
    kg_add(KG_FILL, KP_VGRAD, px, py, pw, ah, R, 0, L->sky[1], L->sea, 1.f, 0);
    kg_add(KG_RING, KP_LED, px, py, pw, ah, R, 2.2f * S, K_WHITE, K_WHITE, .95f, led);
    g_kvi0 = g_nit; g_kvt0 = g_ntx;
    const float lw = k_text_w(KF_SMALL, KV_LBL, 3.5f * S), lx = px + (pw - lw) * .5f;   /* centre, une etoile de chaque cote (Krimo 25/12) */
    kg_text(KF_SMALL, lx + 1.2f * S, py + 21.2f * S, KV_LBL, K_INK, .55f, 3.5f * S); kg_text(KF_SMALL, lx, py + 20 * S, KV_LBL, K_WHITE, .95f, 3.5f * S);
    if (g_kx.status && g_kx.status[0]) {
        float w = k_text_w(KF_SMALL, g_kx.status, 1 * S) + 28 * S, h = 30 * S, x = px + pw - w - 26 * S, y = py + 17 * S;
        KG_FILLS(x, y, w, h, h * .5f, K_INK, .50f);
        kg_add(KG_FILL, KP_GLOSS, x, y, w, h, h * .5f, h, K_WHITE, K_WHITE, .8f, 0);
        kg_add(KG_RING, KP_RIM, x, y, w, h, h * .5f, 1.4f * S, K_WHITE, K_WHITE, .8f, h * .5f);
        kg_text(KF_SMALL, x + 14 * S, y + (h - KF[KF_SMALL].line) * .5f, g_kx.status, K_WHITE, 1.f, 1 * S);
    }
    for (int i = 0; i < 2; i++) {   /* 2 etoiles tour Eiffel : Ligue des champions 2025 et 2026 */
        float w = 31 * S, x = i ? lx + lw + 8 * S : lx - 41 * S, y = py + 13.f * S;
        kg_add(KG_FILL, KP_ETOILE, x + 1.2f * S, y + 1.4f * S, w, w, 0, 0, K_INK, K_INK, .60f, 0);
        kg_add(KG_FILL, KP_ETOILE, x, y, w, w, 0, 0, KC(0xffe08a), KC(0xb07f24), 1.f, 0);
    }
    for (int i = 0; i < g_kx.stars && i < 6; i++) kg_glyph(KF_ICO2, KI3_STAR, tx + i * 17 * S, py + 17 * S, KC(0xffd24a), 1.f);
    g_kvi1 = g_nit; g_kvt1 = g_ntx;
    if (!g_ktit) { kg_text2(KF_TITLE, KT_X + KT_TX + 4, KT_Y + KT_TOP + 4, "CHAMPION", K_INK, K_INK, 0, .75f, KT_SP, 0); kg_text2(KF_TITLE, KT_X + KT_TX, KT_Y + KT_TOP, "CHAMPION", K_WHITE, K_WHITE, 0, 1.f, KT_SP, 0); }
}

/* ------------------------------------------------------------------ construction liste (chaque image) */
static void kg_build(krm_menu *m, kg_anim *an, float tsec)
{
    g_nit = 0; g_ntx = 0; g_ntg = 0; g_kbl = 0;
#ifdef KG_OVERLAY
    if (KG_OVERLAY(tsec)) return;
#endif
    if (!m->open) return;
    g_kbl = g_kx.theme == 4;
    const kc TX = g_kbl ? KC(0x0c1a48) : K_WHITE;
    const float S = KG;
    const kg_theme *T = kg_th();
    const krm_page *P = &m->pages[m->page];
    const float ROW = KU_ROW * S;
    float led = kg_frac(tsec * (g_kx.stars > 0 ? .9f : .12f));
    int top = m->top[m->page], nvis = P->n - top;
    if (nvis > KRM_VISIBLE) nvis = KRM_VISIBLE;
    float px = KG_M, py = KG_M + KG_GY, pw = KG_PW;

    kg_lightset(px, py);
    kg_slab(px - KU_SLAB * S, py - KG_GY - KU_SLAB * S, pw + 2 * KU_SLAB * S, KG_PANEL_H + KG_GY + 2 * KU_SLAB * S, 54 * S);
    kg_pill(px, py - KG_GY, pw, KG_GY - 9 * S, 35 * S, .35f, 0); if (g_kbl) KG_FILLS(px, py - KG_GY, pw, KG_GY - 9 * S, 35 * S, KC(0x12226e), .94f);   /* theme blanc : titre blanc sur bleu marine */
    {   /* bande du maillot dans la vitre, sous les pilules */
        float bx = px + pw * .5f, y = py + KU_ART * .5f * S, h = KG_PANEL_H - KU_ART * .5f * S + (KU_SLAB - 5.f) * S;
        if (g_kbl) kg_add(KG_FILL, KP_BAND, bx - 84 * S, y, 168 * S, h, 0, 0, T->band, T->edge, 1.f, 0);
        else if (g_kx.theme == 5) kg_add(KG_FILL, KP_BAND, bx - 74 * S, y, 148 * S, h, 0, 0, T->band, T->edge, .90f, 1.f);
        else { KG_FILLS(bx - 74 * S, y, 148 * S, h, 0, T->edge, .40f); KG_FILLS(bx - 65 * S, y, 130 * S, h, 0, T->band, .78f); }
    }
    { float y = py + (KU_ART + 6.f) * S; kg_add(KG_FILL, KP_MOTIF, px + 2 * S, y, pw - 4 * S, KG_PANEL_H - (KU_ART + 6.f) * S, 40 * S, 0, g_kbl ? KC(0x1b2a6e) : K_WHITE, K_WHITE, KG_MA, 0); }   /* logos parsemes dans la vitre */
    kv_items(px, py, pw, led);
    float by = py + (KU_ART + KU_SP) * S;
    kc gem = k_mix(T->a, KC(0xff4a5c), g_kx.theme ? 0.f : .22f), gem2 = g_kx.theme ? T->b : KC(0xa80f26);

    /* rail : grande pilule, bille rouge sur la categorie */
    float cx = px, cw = pw;
    if (g_kx.ncat > 0) {
        float rw = KU_RAIL * S, rh = KU_BODY * S, st = (rh - 14 * S) / (g_kx.ncat > 10 ? g_kx.ncat : 10), k = st < rw - 12 * S ? st : rw - 12 * S;
        if (k > 56 * S) k = 56 * S;
        kg_pill(px, by, rw, rh, rw * .5f, .5f, .34f);
        float tgt = by + 7 * S + st * g_kx.cat + (st - k) * .5f;
        if (!an->init) an->tab_x = tgt;
        an->tab_x += (tgt - an->tab_x) * KG_EASE_TAB;
        kg_gem(px + (rw - k) * .5f, an->tab_x, k, k, k * .5f, gem, gem2, .5f);
        for (int i = 0; i < g_kx.ncat; i++) {
            float is = (float)KF[KF_ICON].line, iy = by + 7 * S + st * i + (st - is) * .5f;
            kg_glyph(KF_ICON, g_kx.icons ? g_kx.icons[i] : KI2_BOLT, px + (rw - is) * .5f, iy, i == g_kx.cat ? K_WHITE : k_mix(T->sub, TX, .35f), i == g_kx.cat ? 1.f : .82f);
        }
        cx = px + rw + KU_SP * S; cw = px + pw - cx;
    } else if (!an->init) an->tab_x = 0.f;

    /* titre + compteur : deux pilules */
    {
        char nb[16]; int k = 0, cur = 0, tot = 0, sel = m->sel[m->page];
        for (int i = 0; i < P->n; i++) if (P->it[i].type != KI_SECTION) { tot++; if (i <= sel) cur = tot; }
        int v[2] = { cur, tot };
        for (int j = 0; j < 2; j++) { char t[8]; int n = 0, q = v[j]; do { t[n++] = (char)('0' + q % 10); q /= 10; } while (q && n < 6); while (n) nb[k++] = t[--n]; if (!j) nb[k++] = '/'; }
        nb[k] = 0;
        float h = KU_CRUMB * S, hy = by + (h - KF[KF_HEAD].line) * .5f, sy = by + (h - KF[KF_SMALL].line) * .5f;
        float w = k_text_w(KF_SMALL, nb, .5f * S), bw = w + 32 * S, nx = cx + cw - bw;
        if (bw < 70 * S) { bw = 70 * S; nx = cx + cw - bw; }
        kg_pill(nx, by, bw, h, h * .5f, .85f, 0);
        kg_text(KF_SMALL, nx + (bw - w) * .5f, sy, nb, TX, .95f, .5f * S);
        kg_pill(cx, by, nx - 7 * S - cx, h, h * .5f, .85f, 0);
        float x = cx + 22 * S, lim = nx - 26 * S;
        const char *c = g_kx.cat_name ? g_kx.cat_name : "", *t = g_kx.ncat > 0 ? g_kx.crumb : P->title;
        if (t && t[0]) {
            if (c[0]) { x = kg_text(KF_SMALL, x, sy, c, T->hi, .9f, .6f * S); x = kg_text(KF_SMALL, x + 7 * S, sy, "›", T->sub, .8f, 0) + 7 * S; }
            kg_text2(KF_HEAD, x, hy, t, TX, TX, 0, 1.f, 0, lim);
        } else kg_text2(KF_HEAD, x, hy, c, TX, TX, 0, 1.f, 0, lim);
    }

    /* lignes : une pilule chacune, la ligne choisie par-dessus */
    float y0 = by + (KU_CRUMB + KU_SP) * S, ph = ROW - KU_RGAP * S;
    int si = m->sel[m->page], scr = P->n > KRM_VISIBLE, vsel = si >= top && si < top + nvis && P->it[si].type != KI_SECTION;
    if (scr) cw -= 13 * S;
    for (int i = 0; i < nvis; i++) {
        const krm_item *it = &P->it[top + i];
        float y = y0 + ROW * i;
        if (it->type != KI_SECTION) { kg_pill(cx, y, cw, ph, ph * .5f, .55f, 0); continue; }
        if (!it->label || !it->label[0]) continue;
        float w = k_text_w(KF_SMALL, it->label, 1.2f * S) + 44 * S, h = 30 * S, yy = y + ph - h - 1 * S;
        KG_FILLS(cx + 6 * S, yy, w, h, h * .5f, g_kbl ? T->edge : T->tint0, g_kbl ? .92f : .62f);
        kg_add(KG_RING, KP_RIM, cx + 6 * S, yy, w, h, h * .5f, 1.4f * S, KG_L.lt, KG_L.lt, .55f, h * .5f);
        kg_dot(cx + 21 * S, yy + h * .5f, 3.4f * S, gem, 1.f);
        kg_add(KG_FILL, KP_FADE, cx + w + 14 * S, yy + h * .5f - 1 * S, cw - w - 30 * S, 2 * S, 1 * S, 0, g_kbl ? T->edge : KG_L.lt, g_kbl ? T->edge : KG_L.lt, .5f, 0);
        kg_text(KF_SMALL, cx + 33 * S, yy + (h - KF[KF_SMALL].line) * .5f, it->label, K_WHITE, .96f, 1.2f * S);
    }
    if (vsel) {   /* la tuile rouge glisse vers la ligne, sans se deformer ni se dedoubler */
        float tgt = y0 + ROW * (si - top), d = tgt - an->sel_t;
        if (!an->init || an->sel_y < y0 - ROW || an->sel_y > y0 + ROW * KRM_VISIBLE || an->dt == 0.f || fabsf(d) > ROW * 2.5f) an->sel_t = tgt;
        else if (an->dt > 0.f) { an->sel_t += d * (1.f - expf(-KG_GLIDE * an->dt)); if (fabsf(tgt - an->sel_t) < 1.f) an->sel_t = tgt; }
        an->sel_y = tgt;
        kg_gem(cx - 2 * S, an->sel_t - 1 * S, cw + 4 * S, ph + 2 * S, ph * .5f + 1 * S, gem, gem2, .42f);
    } else an->sel_t = an->sel_y;
    an->init = 1;
    char val[64];
    for (int i = 0; i < nvis; i++) {
        const krm_item *it = &P->it[top + i];
        if (it->type == KI_SECTION) continue;
        float y = y0 + ROW * i, cy = y + ph * .5f, smy = cy - KF[KF_SMALL].line * .5f, ly = cy - KF[KF_ROW].line * .5f;
        int sel = top + i == si;
        kc vc = sel ? K_WHITE : k_mix(T->hi, TX, .3f);
        float rx = cx + cw - 9 * S, lim = rx - 12 * S;
        switch (it->type) {
        case KI_TOGGLE: {
            int on = it->val && *it->val;
            float w = 52 * S, h = 28 * S, sx = rx - w, sy = cy - h * .5f, k = h - 7 * S, kx = on ? sx + w - k - 3.5f * S : sx + 3.5f * S;
            if (on) kg_add(KG_FILL, KP_VGRAD, sx, sy, w, h, h * .5f, 0, sel ? KC(0x071a44) : gem, sel ? KC(0x123a80) : gem2, 1.f, 0);   /* ligne choisie : marine, pas de blanc qui clignote */
            else KG_FILLS(sx, sy, w, h, h * .5f, K_INK, sel ? .34f : g_kbl ? .38f : .50f);
            kg_add(KG_RING, KP_RIM, sx, sy, w, h, h * .5f, 1.5f * S, K_WHITE, K_WHITE, on ? .85f : .55f, h * .5f);
            kg_add(KG_FILL, KP_VGRAD, kx, sy + 3.5f * S, k, k, k * .5f, 0, K_WHITE, on ? KC(0xd4def0) : KC(0x9fb0cc), on ? 1.f : .85f, 0);
            lim = sx - 12 * S;
            break;
        }
        case KI_SLIDER: {   /* capsule qui se remplit, valeur dedans */
            float t = it->max > it->min ? k_clamp01((float)(*it->val - it->min) / (float)(it->max - it->min)) : 0.f;
            k_value_text(val, sizeof val, it);
            float w = 164 * S, h = 28 * S, x = rx - w, sy = cy - h * .5f, fw = h + (w - h) * t, tw = k_text_w(KF_SMALL, val, 0);
            KG_FILLS(x, sy, w, h, h * .5f, K_INK, sel ? .40f : .50f);
            if (sel) kg_add(KG_FILL, KP_LR, x, sy, fw, h, h * .5f, 0, KC(0x0c2c68), KC(0x2f78e8), 1.f, 0);
            else kg_add(KG_FILL, KP_LR, x, sy, fw, h, h * .5f, 0, KC(0x123c86), g_kx.theme ? T->a : KC(0x3f8cf4), 1.f, 0);
            kg_dot(x + fw - h * .5f, cy, h * .5f - 4 * S, K_WHITE, 1.f);
            kg_add(KG_RING, KP_RIM, x, sy, w, h, h * .5f, 1.5f * S, K_WHITE, K_WHITE, .7f, h * .5f);
            kg_text(KF_SMALL, t < .5f ? x + w - tw - 13 * S : x + 13 * S, smy, val, K_WHITE, 1.f, 0);
            lim = x - 12 * S;
            break;
        }
        case KI_PAGE: { float is = (float)KF[KF_ICO2].line, k = 28 * S; KG_FILLS(rx - k, cy - k * .5f, k, k, k * .5f, sel ? K_INK : TX, sel ? .30f : .13f); kg_glyph(KF_ICO2, KI3_CHEV, rx - k * .5f - is * .5f + 1 * S, cy - is * .5f, sel ? K_WHITE : TX, sel ? 1.f : .9f); lim = rx - k - 10 * S;
            if (it->hint && it->hint[0]) { float w = k_text_w(KF_SMALL, it->hint, 0); kg_text(KF_SMALL, lim - w, smy, it->hint, vc, 1.f, 0); lim -= w + 10 * S; }
            break; }
        case KI_LIST: {
            k_value_text(val, sizeof val, it);
            char *v = val;   /* sans chevrons texte de k_value_text */
            int n = 0; while (v[n]) n++;
            static const char LA[] = "‹ ", RA[] = " ›";
            int a = 1; for (int j = 0; j < 4; j++) if (v[j] != LA[j]) { a = 0; break; }
            if (a && n > 8) { v += 4; n -= 4; int e = 1; for (int j = 0; j < 4; j++) if (v[n - 4 + j] != RA[j]) e = 0; if (e) v[n - 4] = 0; }
            float w = k_text_w(KF_SMALL, v, 0), is = (float)KF[KF_ICO2].line, bh = 28 * S, bw = sel ? w + 2 * is + 20 * S : w + 24 * S, bx = rx - bw;
            KG_FILLS(bx, cy - bh * .5f, bw, bh, bh * .5f, sel ? K_INK : TX, sel ? .36f : .12f);
            if (sel) {
                kg_add(KG_RING, KP_RIM, bx, cy - bh * .5f, bw, bh, bh * .5f, 1.4f * S, K_WHITE, K_WHITE, .6f, bh * .5f);
                kg_glyph(KF_ICO2, KI3_CHEVL, bx + 4 * S, cy - is * .5f, K_WHITE, 1.f);
                kg_glyph(KF_ICO2, KI3_CHEV, bx + bw - is - 4 * S, cy - is * .5f, K_WHITE, 1.f);
            }
            kg_text(KF_SMALL, bx + (bw - w) * .5f, smy, v, vc, 1.f, 0);
            lim = bx - 10 * S;
            break;
        }
        default:
            k_value_text(val, sizeof val, it);
            if (val[0]) { float w = k_text_w(KF_SMALL, val, 0); kg_text(KF_SMALL, rx - w - 9 * S, smy, val, vc, 1.f, 0); lim = rx - w - 20 * S; }
        }
        kg_text2(KF_ROW, cx + 22 * S, ly + 1.5f * S, it->label, K_INK, K_INK, 0, g_kbl && !sel ? 0.f : .45f, 0, lim);
        kg_text2(KF_ROW, cx + 22 * S, ly, it->label, sel ? K_WHITE : TX, sel ? K_WHITE : TX, 0, 1.f, 0, lim);
    }
    if (scr) {   /* ascenseur : pilule fine a droite des lignes */
        float x = px + pw - 6 * S, sh = ROW * KRM_VISIBLE - KU_RGAP * S, th = sh * KRM_VISIBLE / P->n;
        if (th < 30 * S) th = 30 * S;
        KG_FILLS(x, y0, 6 * S, sh, 3 * S, g_kbl ? T->edge : T->tint0, g_kbl ? .22f : .55f);
        KG_FILLS(x, y0 + (sh - th) * top / (P->n - KRM_VISIBLE), 6 * S, th, 3 * S, g_kbl ? T->a : KG_L.lt, .92f);
        cw += 13 * S;
    }

    /* aide */
    float hy = y0 + ROW * KRM_VISIBLE - KU_RGAP * S + KU_SP * S, hh = KU_HELP * S;
    kg_pill(cx, hy, cw, hh, hh * .5f, .4f, .30f);
    {
        const char *h = m->note && m->note[0] ? m->note : g_kx.help && g_kx.help[0] ? g_kx.help : 0;
        float is = (float)KF[KF_ICO2].line;
        kg_glyph(KF_ICO2, KI3_INFO, cx + 20 * S, hy + (hh - is) * .5f, h ? T->hi : T->sub, h ? 1.f : .5f);
        if (h) {   /* 2 lignes max, coupe au dernier espace */
            float x = cx + 20 * S + is + 10 * S, wmax = cx + cw - 22 * S - x, w = 0.f; int cut = 0, i = 0;
            const char *p = h;
            kc hc = k_mix(T->sub, TX, .45f);
            while (*p) { const char *q = p; const kf_glyph *g = k_glyph(KF_SMALL, k_utf8(&p)); if (*q == ' ') cut = (int)(q - h); w += g ? g->adv : 0; if (w > wmax) break; }
            if (w <= wmax) kg_text(KF_SMALL, x, hy + (hh - KF[KF_SMALL].line) * .5f, h, hc, 1.f, 0);
            else {
                static char l1[96]; float lh = KF[KF_SMALL].line * .92f, t0 = hy + (hh - 2 * lh) * .5f;
                if (!cut) cut = 40;
                for (; i < cut && i < 95; i++) l1[i] = h[i];
                l1[i] = 0;
                kg_text(KF_SMALL, x, t0, l1, hc, 1.f, 0);
                kg_text2(KF_SMALL, x, t0 + lh, h + cut + 1, hc, hc, 0, 1.f, 0, x + wmax);
            }
        }
    }

    /* pied : boutons */
    {
        float fh = KU_FOOT * S, fy = by + (KU_BODY + KU_SP) * S, bs = 28 * S, cy = fy + (fh - bs) * .5f, ty = fy + (fh - KF[KF_SMALL].line) * .5f, is = (float)KF[KF_ICO2].line, x = px + 12 * S;
        kg_pill(px, fy, pw, fh, fh * .5f, .4f, .30f);
        kc lc = k_mix(T->sub, TX, .4f);
        static const char *const LB[2] = { "Choisir", "Retour" };
        for (int i = 0; i < 2; i++) {
            KG_FILLS(x, cy, bs, bs, bs * .5f, TX, .15f);
            kg_glyph(KF_ICO2, i ? KI3_CIRCLE : KI3_CROSS, x + (bs - is) * .5f, cy + (bs - is) * .5f, g_kbl ? (i ? KC(0xc8102e) : KC(0x1f4fc0)) : i ? KC(0xff8a96) : KC(0x9ab4ff), 1.f);
            x = kg_text(KF_SMALL, x + bs + 8 * S, ty, LB[i], lc, 1.f, 0) + 16 * S;
        }
        if (g_kx.ncat > 0) {
            static const char *const LR[2] = { "L1", "R1" };
            for (int i = 0; i < 2; i++) { float w = k_text_w(KF_SMALL, LR[i], 0), b = w + 20 * S; KG_FILLS(x, cy + 1 * S, b, bs - 2 * S, bs * .5f - 1 * S, TX, .15f); kg_text(KF_SMALL, x + 10 * S, ty, LR[i], TX, 1.f, 0); x += b + 5 * S; }
            kg_text(KF_SMALL, x + 4 * S, ty, "Rubriques", lc, 1.f, 0);
        }
        const char *s = "by rimka06510"; float w = k_text_w(KF_SMALL, s, 0);
        kg_text(KF_SMALL, px + pw - w - 22 * S, ty, s, lc, .6f, 0);
    }
}

/* ------------------------------------------------------------------ moteur */
typedef struct { uint16_t row[KG_W * 4]; uint16_t brow[KG_W * 4]; int brow_y; uint32_t col[KG_GW][4]; int rbx; float rby; uint32_t rbc[3]; } kg_ws;   /* par thread */

/* ------------------------------------------------------------------ verre : fond jeu floute */
static uint16_t g_kbg[KG_GH][KG_GW][3];
static int16_t g_kbi[KG_W];
static uint16_t g_kbf[KG_W];
#define KG_BGMAX 460u
static uint8_t g_kbm[KG_GH][KG_GW];   /* cellules utiles (sous verre + marge flou) */
static void kg_capture(kg_fetch_fn fetch, void *ctx, const kg_it *gl, int whole)
{
    kg_it all = *gl;
    if (whole) { all.x = KG_M - KU_SLAB * KG; all.y = KG_M - KU_SLAB * KG; all.w = KG_PW + 2 * KU_SLAB * KG; all.h = KG_PANEL_H + KG_GY + 2 * KU_SLAB * KG; gl = &all; }   /* menu : la grande vitre */
    memset(g_kbm, 0, sizeof g_kbm);
    {
        int i0 = (int)(gl->x / KG_GS) - 2, i1 = (int)((gl->x + gl->w) / KG_GS) + 4, j0 = (int)(gl->y / KG_GS) - 2, j1 = (int)((gl->y + gl->h) / KG_GS) + 4;
        if (i0 < 0) i0 = 0;
        if (j0 < 0) j0 = 0;
        if (i1 > KG_GW) i1 = KG_GW;
        if (j1 > KG_GH) j1 = KG_GH;
        for (int j = j0; j < j1; j++) memset(&g_kbm[j][i0], 1, (size_t)(i1 - i0));
    }
    for (int j = 0; j < KG_GH; j++)
        for (int i = 0; i < KG_GW; i++) {
            if (!g_kbm[j][i]) continue;   /* lecture memoire ecran lente : seulement utile */
            int X = i * KG_GS - KG_GS / 2, Y = j * KG_GS - KG_GS / 2;
            if (X < 0) X = 0;
            if (Y < 0) Y = 0;
            if (X >= KG_W) X = KG_W - 1;
            if (Y >= KG_H) Y = KG_H - 1;
            uint32_t p = fetch(ctx, X, Y);
            for (int c = 0; c < 3; c++) { uint32_t v = p >> (10 * c) & 1023; g_kbg[j][i][c] = (uint16_t)(v > KG_BGMAX ? KG_BGMAX : v); }   /* ciel blanc / eclair : verre jamais blanc */
        }
    for (int pass = 0; pass < (whole ? 5 : 2); pass++) {   /* flou boite 3x3 separable, 5 passes pour la vitre (depoli), 2 pour la roue, sur place (plus de 2e grille 64 Ko) */
        for (int j = 0; j < KG_GH; j++)
            for (int c = 0; c < 3; c++) {
                uint32_t l = g_kbg[j][0][c], v = l;
                for (int i = 0; i < KG_GW; i++) { uint32_t n = g_kbg[j][i < KG_GW - 1 ? i + 1 : i][c]; g_kbg[j][i][c] = (uint16_t)((l + v + n) / 3); l = v; v = n; }
            }
        for (int i = 0; i < KG_GW; i++)
            for (int c = 0; c < 3; c++) {
                uint32_t l = g_kbg[0][i][c], v = l;
                for (int j = 0; j < KG_GH; j++) { uint32_t n = g_kbg[j < KG_GH - 1 ? j + 1 : j][i][c]; g_kbg[j][i][c] = (uint16_t)((l + v + n) / 3); l = v; v = n; }
            }
    }
    /* verre final = fond floute + teinte degradee diagonale (vitre du menu 31 / 69, roue 42 / 58), lumiere du moment et reflets obliques plies dans la grille : rien de plus par image */
    uint32_t kb = whole ? g_kbl ? 26 : 80 : 108; kc lt = k_mix(KG_L.lt, K_WHITE, .45f); uint32_t l10[3] = { kg_c10(lt.r), kg_c10(lt.g), kg_c10(lt.b) };
    kc g0 = gl->c0, g1 = gl->c1;
    if (whole) { g0 = k_mix(k_mix(g0, KC(0x0f3a8c), g_kx.theme ? 0.f : .62f), KG_L.sky[2], .07f); g1 = k_mix(k_mix(g1, KC(0x0a2f7c), g_kx.theme ? 0.f : .55f), KG_L.sky[1], .06f); }
    for (int j = 0; j < KG_GH; j++)
        for (int i = 0; i < KG_GW; i++) {
            float X = i * KG_GS - KG_GS * .5f, Y = j * KG_GS - KG_GS * .5f;
            float t = k_clamp01(((X - gl->x) / gl->w + (Y - gl->y) / gl->h) * .5f);
            uint32_t tc[3] = { kg_mix10(g0.r, g1.r, t), kg_mix10(g0.g, g1.g, t), kg_mix10(g0.b, g1.b, t) };
            for (int c = 0; c < 3; c++) g_kbg[j][i][c] = (uint16_t)((g_kbg[j][i][c] * kb + tc[c] * (256 - kb)) >> 8);
            if (whole) {
                float ty = k_clamp01((Y - gl->y) / gl->h), u = ((X - gl->x) + (Y - gl->y) * .62f) / (gl->w + gl->h * .62f), q = 1.f - ty;
                float s = .17f * kg_gauss((u - .36f) / .070f) + .10f * kg_gauss((u - .475f) / .020f) + .13f * kg_gauss((u - .80f) / .085f) + .10f * q * q * q + .05f * ty * ty;
                uint32_t A = (uint32_t)(s * 1024.f);
                for (int c = 0; c < 3; c++) g_kbg[j][i][c] = (uint16_t)((g_kbg[j][i][c] * (1024 - A) + l10[c] * A) >> 10);
            }
        }
    if (!g_kbf[1]) for (int X = 0; X < KG_W; X++) {
        int u = (X * 256 + 128) / KG_GS + 128;
        g_kbi[X] = (int16_t)(u >> 8); g_kbf[X] = (uint16_t)(u & 255);
    }
}
static void kg_bgrow(kg_ws *W, int Y)   /* ligne verre interpolee bilineaire (entier) */
{
    if (W->brow_y >= 0 && (W->brow_y >> 2) == (Y >> 2)) return;   /* verre tres flou : 1 ligne sur 4 suffit */
    Y |= 2;
    W->brow_y = Y;
    int v = (Y * 256 + 128) / KG_GS + 128, j = v >> 8;
    uint32_t fy = (uint32_t)(v & 255);
    if (j >= KG_GH - 1) { j = KG_GH - 2; fy = 256; }
    uint32_t (*col)[4] = W->col;
    for (int i = 0; i < KG_GW; i++) {
        for (int c = 0; c < 3; c++) col[i][c] = g_kbg[j][i][c] * (256 - fy) + g_kbg[j + 1][i][c] * fy;
        col[i][3] = 1024u << 8;
    }
    for (int X = 0; X < KG_W; X++) {   /* 4 canaux d'un coup, alpha 1024 */
        int i = g_kbi[X]; uint32_t fx = g_kbf[X];
        __m128i v = _mm_add_epi32(_mm_mullo_epi32(_mm_loadu_si128((const __m128i *)col[i]), _mm_set1_epi32((int)(256 - fx))), _mm_mullo_epi32(_mm_loadu_si128((const __m128i *)col[i + 1]), _mm_set1_epi32((int)fx)));
        v = _mm_srli_epi32(v, 16); _mm_storel_epi64((__m128i *)(W->brow + X * 4), _mm_packus_epi32(v, v));
    }
}

/* ------------------------------------------------------------------ rasterisation ligne */

#ifdef KG_PROF
#include <x86intrin.h>
static unsigned long long g_kprof[KG_MAX];
#define KG_PROF0 unsigned long long _t0 = __rdtsc();
#define KG_PROF1(k) g_kprof[g_it[k].kind * 8 + g_it[k].paint] += __rdtsc() - _t0;
#else
#define KG_PROF0
#define KG_PROF1(k)
#endif

static inline void kg_over(uint16_t *d, uint32_t r, uint32_t g, uint32_t b, uint32_t A)   /* r,g,b 10 bits, A 0..1024 */
{
    uint32_t ia = 1024 - A;
    d[0] = (uint16_t)((r * A + d[0] * ia) >> 10);
    d[1] = (uint16_t)((g * A + d[1] * ia) >> 10);
    d[2] = (uint16_t)((b * A + d[2] * ia) >> 10);
    d[3] = (uint16_t)(A + ((d[3] * ia) >> 10));
}


/* aplat : n pixels de la meme couleur, 4 a la fois. d * ia >> 10 = mulhi(d << 5, ia << 1) */
static void kg_solid(uint16_t *d, int n, uint32_t r, uint32_t g, uint32_t b, uint32_t A)
{
    if (n <= 0 || !A) return;
    if (A > 1024) A = 1024;
    uint32_t ia = 1024 - A, c0 = r * A >> 10, c1 = g * A >> 10, c2 = b * A >> 10;
    __m256i c = _mm256_set1_epi64x((long long)((uint64_t)c0 | (uint64_t)c1 << 16 | (uint64_t)c2 << 32 | (uint64_t)A << 48)), k = _mm256_set1_epi16((short)(ia << 1));
    for (; n >= 4; n -= 4, d += 16) _mm256_storeu_si256((__m256i *)d, _mm256_add_epi16(c, _mm256_mulhi_epu16(_mm256_slli_epi16(_mm256_loadu_si256((const __m256i *)d), 5), k)));
    for (; n; n--, d += 4) { d[0] = (uint16_t)(c0 + (d[0] * ia >> 10)); d[1] = (uint16_t)(c1 + (d[1] * ia >> 10)); d[2] = (uint16_t)(c2 + (d[2] * ia >> 10)); d[3] = (uint16_t)(A + (d[3] * ia >> 10)); }
}
/* ligne py d'un contour arrondi : pixels entre les rayons ri et ro (depuis le centre du coin). [a0,a1) bord gauche, [b0,b1) bord droit,
 * et si *mid : [a1,b0) a distance constante (*dy du centre). 0 = ligne vide */
static int kg_shell(const kg_it *it, float py, float ri, float ro, int xa, int xb, int *a0, int *a1, int *b0, int *b1, int *mid, float *dy)
{
    float r = it->r, yt = it->y + r, yb = it->y + it->h - r, d = py < yt ? yt - py : py > yb ? py - yb : 0.f, xl = it->x + r, xr = it->x + it->w - r;
    float o = ro * ro - d * d, n = ri * ri - d * d;
    if (o <= 0.f) return 0;
    o = sqrtf(o); *mid = ri <= 0.f || n <= 0.f; n = *mid ? 0.f : sqrtf(n);
    *a0 = (int)floorf(xl - o - .5f); *a1 = (int)ceilf(xl - n + .5f); *b0 = (int)floorf(xr + n - .5f); *b1 = (int)ceilf(xr + o + .5f);
    if (*b0 < *a1) *b0 = *a1;
    if (*a0 < xa) *a0 = xa;
    if (*a1 < xa) *a1 = xa;
    if (*b0 < xa) *b0 = xa;
    if (*b1 > xb) *b1 = xb;
    if (*b0 > xb) *b0 = xb;
    if (*a1 > xb) *a1 = xb;
    *dy = d;
    return 1;
}
static inline float kg_cdist(const kg_it *it, float px, float dy)   /* distance au contour (> 0 dehors) */
{
    float xl = it->x + it->r, xr = it->x + it->w - it->r, dx = px < xl ? xl - px : px > xr ? px - xr : 0.f;
    return sqrtf(dx * dx + dy * dy) - it->r;
}

/* couleur 10 bits + facteur alpha (0..1, sans couverture ni it->a) */
static void kg_paint(kg_ws *W, const kg_it *it, int X, float py, uint32_t *pr, uint32_t *pg, uint32_t *pb, float *paf)
{
    float px = X + .5f, af = 1.f;
    uint32_t r, g, b;
    switch (it->paint) {
    default: r = kg_c10(it->c0.r); g = kg_c10(it->c0.g); b = kg_c10(it->c0.b); break;
    case KP_VGRAD: { float t = k_clamp01((py - it->y) / it->h); r = kg_mix10(it->c0.r, it->c1.r, t); g = kg_mix10(it->c0.g, it->c1.g, t); b = kg_mix10(it->c0.b, it->c1.b, t); break; }
    case KP_LR: { float t = k_clamp01((px - it->x) / it->w); r = kg_mix10(it->c0.r, it->c1.r, t); g = kg_mix10(it->c0.g, it->c1.g, t); b = kg_mix10(it->c0.b, it->c1.b, t); break; }
    case KP_RIM: {   /* lisere : plus clair du cote de la lumiere */
        float e = py - it->y, f = it->y + it->h - py, m = it->shift, u = k_clamp01((px - it->x) / it->w), sd = 1.f - fabsf(u - KG_L.side) * .55f;
        af = (e < f ? 1.f - .72f * k_clamp01(e / m) : .62f - .34f * k_clamp01(f / m)) * sd;
        r = kg_c10(it->c0.r); g = kg_c10(it->c0.g); b = kg_c10(it->c0.b);
        break;
    }
    case KP_ETOILE: {   /* etoile parisienne du maillot : pointe, bras, pieds de la tour et arche */
        float x = (px - it->x) / it->w - .5f, ax = fabsf(x), cv = 0.f;
        for (int k = 0; k < 4; k++) {
            float y = (py - .375f + k * .25f - it->y) / it->h - .5f, m, n = 0.f;
            if (y < -.49f || y > .46f) continue;
            if (y < -.165f) m = .125f * (y + .49f) / .325f;
            else if (y < -.140f) m = .125f + .375f * (y + .165f) / .025f;
            else if (y < .075f) m = .5f - .295f * (y + .140f) / .215f;
            else { float t = (y - .075f) / .385f; m = .205f + .205f * t * (.40f + .60f * t); }
            if (y > .13f) { float q = (.46f - y) / .33f; n = .235f * sqrtf(1.f - q * q); }
            cv += k_clamp01((m - ax) * it->w + .5f) * (n > 0.f ? k_clamp01((ax - n) * it->w + .5f) : 1.f);
        }
        af = cv * .25f;
        float t = k_clamp01(.18f + (py - it->y) / it->h * .45f + (x > 0.f ? .30f : 0.f));   /* facette droite dans l'ombre */
        r = kg_mix10(it->c0.r, it->c1.r, t); g = kg_mix10(it->c0.g, it->c1.g, t); b = kg_mix10(it->c0.b, it->c1.b, t);
        break;
    }
    case KP_BAND: {   /* bande du maillot exterieur : pleine au centre, fines rayures verticales vers les bords */
        float t = fabsf((px - it->x) / it->w * 2.f - 1.f), p = it->w * (1.f / 27.f), f = fabsf(kg_frac((px - it->x) / p) - .5f) * 2.f, d = t < .42f ? 1.2f : 1.2f - (t - .42f) * 1.55f, m = k_clamp01((t - .12f) * 1.7f);
        if (it->shift > 0.f) {   /* third : rayures egales, vert -> rouge -> violet */
            float v = (px - it->x) / it->w * 2.f; kc a = v < 1.f ? it->c0 : KC(0xc8142e), c = v < 1.f ? KC(0xc8142e) : it->c1;
            if (v >= 1.f) v -= 1.f;
            af *= k_clamp01((.62f - f) * p * .5f + .5f); r = kg_mix10(a.r, c.r, v); g = kg_mix10(a.g, c.g, v); b = kg_mix10(a.b, c.b, v);
            break;
        }
        af = k_clamp01((d - f) * p * .5f + .5f); if (f > .72f) m += (1.f - m) * .22f;
        r = kg_mix10(it->c0.r, it->c1.r, m); g = kg_mix10(it->c0.g, it->c1.g, m); b = kg_mix10(it->c0.b, it->c1.b, m);
        break;
    }
    case KP_HGRAD: case KP_FADE: {
        float t = (px - it->x) / it->w;
        if (it->paint == KP_FADE) { af *= 1.f - k_clamp01(t); r = kg_c10(it->c0.r); g = kg_c10(it->c0.g); b = kg_c10(it->c0.b); break; }
        t = t * .5f + it->shift;
        t = kg_frac(t); t = t < .5f ? t * 2.f : (1.f - t) * 2.f;
        r = kg_mix10(it->c0.r, it->c1.r, t); g = kg_mix10(it->c0.g, it->c1.g, t); b = kg_mix10(it->c0.b, it->c1.b, t);
        break;
    }
    case KP_GLASS: {   /* fond floute assombri + teinte marine degradee diagonale */
        const uint16_t *bg = W->brow + X * 4;
        r = bg[0]; g = bg[1]; b = bg[2];
        break;
    }
    case KP_LED: {     /* couleur tournante + 2 cometes */
        float cx = it->x + it->w * .5f, cy = it->y + it->h * .5f;
        float dx = (px - cx) / it->w, dy = (py - cy) / it->h;
        float ax = fabsf(dx), ay = fabsf(dy), mn = ax < ay ? ax : ay, mx = ax < ay ? ay : ax, q = mn / (mx + 1e-6f), s = q * q;
        float an = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * q + q;
        if (ay > ax) an = 1.57079637f - an;
        if (dx < 0) an = 3.14159274f - an;
        if (dy < 0) an = -an;
        float u = kg_frac(an * 0.159154943f + it->shift);
        float k = u * 3.f;                  /* rouge -> bleu -> cyan -> rouge */
        const kg_theme *T = kg_th(); kc ca = T->a, cb = T->b, ch = T->hi;
        if (g_kx.stars > 0) { ca = K_RED; cb = K_BLUE; ch = K_RED; }   /* recherche : lisere gyrophare */
        kc c0 = k < 1.f ? ca : k < 2.f ? cb : ch, c1 = k < 1.f ? cb : k < 2.f ? ch : ca;
        float f = k - floorf(k);
        if ((!g_kx.theme || g_kbl) && g_kx.stars <= 0) { k = u * 4.f; f = k - floorf(k); int q = (int)k & 3; c0 = q == 0 ? ca : q == 2 ? cb : K_WHITE; c1 = q == 1 ? cb : q == 3 ? ca : K_WHITE; }   /* rouge, blanc, marine, blanc */
        r = kg_mix10(c0.r, c1.r, f); g = kg_mix10(c0.g, c1.g, f); b = kg_mix10(c0.b, c1.b, f);
        float cm = kg_frac(u * 2.f) - .5f;
        float br = .35f + .65f * kg_gauss(cm * 7.f);
        af *= br;
        uint32_t w = (uint32_t)(kg_gauss(cm * 14.f) * 400.f);   /* coeur comete blanchit */
        r += ((1023 - r) * w) >> 10; g += ((1023 - g) * w) >> 10; b += ((1023 - b) * w) >> 10;
        break;
    }
    case KP_SWEEP: {   /* faisceau tournant + trainee */
        float cx = it->x + it->w * .5f, cy = it->y + it->h * .5f, dx = px - cx, dy = py - cy;
        float ax = fabsf(dx), ay = fabsf(dy), mn = ax < ay ? ax : ay, mx = ax < ay ? ay : ax, q = mn / (mx + 1e-6f), s2 = q * q;
        float an = ((-0.0464964749f * s2 + 0.15931422f) * s2 - 0.327622764f) * s2 * q + q;
        if (ay > ax) an = 1.57079637f - an;
        if (dx < 0) an = 3.14159274f - an;
        if (dy < 0) an = -an;
        float df = kg_frac(it->shift - (an * 0.159154943f + .5f));   /* 0 = sur faisceau */
        af *= df < .22f ? (1.f - df / .22f) * (1.f - df / .22f) : 0.f;
        r = kg_c10(it->c0.r); g = kg_c10(it->c0.g); b = kg_c10(it->c0.b);
        break;
    }
    case KP_SHEEN: {
        float bw = it->t, cxs = it->x - bw + (it->w + 2 * bw) * it->shift;
        af *= kg_gauss((px + (py - it->y) * .45f - cxs) / bw);
        r = g = b = 1023;
        break;
    }
    }
    *pr = r; *pg = g; *pb = b; *paf = af;
}

static inline void kg_px(kg_ws *W, const kg_it *it, int X, float py, float cov)
{
    uint32_t r, g, b;
    float af;
    if (it->paint == KP_SOL) { r = kg_c10(it->c0.r); g = kg_c10(it->c0.g); b = kg_c10(it->c0.b); af = 1.f; }
    else kg_paint(W, it, X, py, &r, &g, &b, &af);
    uint32_t A = (uint32_t)(af * cov * it->a * 1024.f);
    if (A > 1024) A = 1024;
    if (A) kg_over(W->row + X * 4, r, g, b, A);
}

/* span plein [a,b) couverture verticale vc : chemins rapides uni / verre */
static void kg_span(kg_ws *W, const kg_it *it, int a, int b, float py, float vc)
{
    if (a >= b) return;
    if (it->paint == KP_SOL || (it->paint == KP_GLASS && vc >= 1.f && it->a >= 1.f)) {
        if (it->paint == KP_GLASS) {
            memcpy(W->row + a * 4, W->brow + a * 4, (size_t)(b - a) * 8);
            return;
        }
        uint32_t A = (uint32_t)(vc * it->a * 1024.f), r = kg_c10(it->c0.r), g = kg_c10(it->c0.g), bb = kg_c10(it->c0.b);
        kg_solid(W->row + a * 4, b - a, r, g, bb, A);
        return;
    }
    float base = vc * it->a * 1024.f;
    if (it->paint == KP_HGRAD || it->paint == KP_FADE) {
        float t = (a + .5f - it->x) / it->w, dt = 1.f / it->w;
        int r0 = it->c0.r, g0 = it->c0.g, b0 = it->c0.b, dr = it->c1.r - r0, dg = it->c1.g - g0, db = it->c1.b - b0;
        for (int X = a; X < b; X++, t += dt) {
            float u, A = base;
            if (it->paint == KP_FADE) { u = 0.f; A *= 1.f - (t > 1.f ? 1.f : t); }
            else { u = t * .5f + it->shift; u -= (float)(int)u; u = u < .5f ? u * 2.f : (1.f - u) * 2.f; }
            kg_over(W->row + X * 4, kg_c10((uint32_t)(r0 + dr * u)), kg_c10((uint32_t)(g0 + dg * u)), kg_c10((uint32_t)(b0 + db * u)), (uint32_t)A);
        }
        return;
    }
    if (it->paint == KP_SHEEN) {
        float bw = it->t, cxs = it->x - bw + (it->w + 2 * bw) * it->shift, ib = 1.f / bw;
        float z = (a + .5f + (py - it->y) * .45f - cxs) * ib;
        for (int X = a; X < b; X++, z += ib) {
            uint32_t A = (uint32_t)(base * kg_gauss(z));
            if (A) kg_over(W->row + X * 4, 1023, 1023, 1023, A);
        }
        return;
    }
    if (it->paint == KP_RIM) {   /* couleur fixe, alpha lent : 1 calcul pour 4 pixels */
        uint32_t r, g, bb; float af;
        for (int X = a; X < b; X += 4) { int n = b - X < 4 ? b - X : 4; kg_paint(W, it, X + 1, py, &r, &g, &bb, &af); kg_solid(W->row + X * 4, n, r, g, bb, (uint32_t)(af * base)); }
        return;
    }
    for (int X = a; X < b; X++) kg_px(W, it, X, py, vc);
}

#include "krm_motif.h"
#ifndef KG_MPX
#define KG_MPX 66                             /* pas du motif, en pixels */
#define KG_MPY 58
#endif
static void kg_motif_row(kg_ws *W, const kg_it *it, int Y, int xa, int xb)   /* petits logos en quinconce, seulement ceux qui tiennent entiers dans la forme */
{
    const int x0 = (int)it->x, y0 = (int)it->y, w = (int)it->w, h = (int)it->h, R = (int)it->r, v = Y - y0, l = v / KG_MPY, gy = v - l * KG_MPY;
    if (v < 0 || gy >= KG_MOT || l * KG_MPY + KG_MOT > h) return;
    const uint32_t r = kg_c10(it->c0.r), g = kg_c10(it->c0.g), b = kg_c10(it->c0.b), A = (uint32_t)(it->a * 1024.f);
    for (int c = 0, x = l & 1 ? KG_MPX / 2 : 0; x + KG_MOT <= w; c++, x += KG_MPX) {
        if (x0 + x >= xb || x0 + x + KG_MOT <= xa) continue;
        if (l * KG_MPY + KG_MOT > h - R && (x < R / 2 || x + KG_MOT > w - R / 2)) continue;   /* coins arrondis du bas */
        const uint8_t *m = KG_MOTIF[(c + l * 2) % 3][gy];
        for (int i = 0; i < KG_MOT; i++) { const uint32_t a = (m[i >> 1] >> ((i & 1) * 4)) & 15u; if (a && x0 + x + i >= xa && x0 + x + i < xb) kg_over(W->row + (x0 + x + i) * 4, r, g, b, a * A / 15u); }
    }
}
static void kg_fill_row(kg_ws *W, const kg_it *it, int Y, int xa, int xb)
{
    if (it->paint == KP_MOTIF) { kg_motif_row(W, it, Y, xa, xb); return; }
    float py = Y + .5f, x = it->x, y = it->y, w = it->w, h = it->h, r = it->r;
    float vcov = k_clamp01(py - y + .5f) * k_clamp01(y + h - py + .5f);
    if (vcov <= 0.f) return;
    kg_it vg;
    if (it->paint == KP_VGRAD) {   /* couleur constante sur la ligne : chemin rapide uni */
        vg = *it; vg.paint = KP_SOL; vg.c0 = k_mix(it->c0, it->c1, k_clamp01((py - y) / h)); it = &vg;
    } else if (it->paint == KP_GLOSS) {   /* reflet du verre : fort en haut, rien au milieu, retour de lumiere en bas */
        float e = (py - y) / it->t, f = (y + h - py) / it->t, a = e < .34f ? .27f - .60f * e : e < .52f ? .066f * (.52f - e) / .18f : f < .24f ? .13f * (.24f - f) / .24f : 0.f;
        if (a <= 0.f) return;
        vg = *it; vg.paint = KP_SOL; vg.a = it->a * a; it = &vg;
    }
    float yt = y + r, yb = y + h - r;
    int corner = r >= 1.f && (py < yt || py > yb);
    /* bornes interieures pleines : hors coins = x+1..x+w-1, coins = corde a py */
    float in0 = x, in1 = x + w, ox0 = x, ox1 = x + w;
    if (corner) {
        float dy = py < yt ? yt - py : py - yb, ch = r * r - (dy + .5f) * (dy + .5f);
        float c = ch > 0.f ? sqrtf(ch) : 0.f;
        in0 = x + r - c; in1 = x + w - r + c;
        ch = r * r - (dy - 1.f) * (dy - 1.f); c = dy > 1.f && ch > 0.f ? sqrtf(ch) : r;   /* dehors : couverture nulle a coup sur */
        ox0 = x + r - c - 1.5f; ox1 = x + w - r + c + 1.5f;
    }
    int f0 = (int)ceilf(in0 + 1.f), f1 = (int)floorf(in1 - 1.f);   /* colonnes surement pleines */
    int x0 = (int)floorf(ox0 > x ? ox0 : x), x1 = (int)ceilf(ox1 < x + w ? ox1 : x + w);
    if (x0 < xa) x0 = xa;
    if (x1 > xb) x1 = xb;
    if (f0 < x0) f0 = x0;
    if (f1 > x1) f1 = x1;
    if (f1 < f0) f1 = f0;
    float xl = x + r, xr = x + w - r, ccy = py < yt ? yt : yb;
    for (int pass = 0; pass < 2; pass++) {   /* bords gauche [x0,f0) et droit [f1,x1) */
        int a = pass ? f1 : x0, b = pass ? x1 : f0;
        for (int ix = a; ix < b; ix++) {
            float c, pxx = ix + .5f;
            if (corner && pxx < xl) c = k_corner_cov(pxx, py, xl, ccy, r);
            else if (corner && pxx > xr) c = k_corner_cov(pxx, py, xr, ccy, r);
            else c = vcov * k_clamp01(pxx - x + .5f) * k_clamp01(x + w - pxx + .5f);
            if (c > 0.f) kg_px(W, it, ix, py, c);
        }
    }
    kg_span(W, it, f0, f1, py, vcov);
}

static void kg_ring_row(kg_ws *W, const kg_it *it, int Y, int xa, int xb)
{
    float py = Y + .5f, x = it->x, y = it->y, w = it->w, h = it->h, r = it->r, t = it->t;
    if (py < y - 1.f || py > y + h + 1.f) return;
    if (r >= t + 2.f) {   /* coins ronds : seulement les pixels du trait */
        int a0, a1, b0, b1, mid; float dy;
        if (!kg_shell(it, py, r - t - .5f, r + .5f, xa, xb, &a0, &a1, &b0, &b1, &mid, &dy)) return;
        for (int s = 0; s < 2; s++) for (int ix = s ? b0 : a0, e = s ? b1 : a1; ix < e; ix++) {
            float d = kg_cdist(it, ix + .5f, dy), c = k_clamp01(.5f - d) - k_clamp01(.5f - (d + t));
            if (c > 0.f) kg_px(W, it, ix, py, c);
        }
        if (mid) { float d = dy - r, c = k_clamp01(.5f - d) - k_clamp01(.5f - (d + t)); if (c > 0.f) kg_span(W, it, a1, b0, py, c); }
        return;
    }
    float cx = x + w * .5f, cy = y + h * .5f;
    float yt = y + r, yb = y + h - r;
    int corner = py < yt || py > yb;
    int edge = py < y + t + 1.f || py > y + h - t - 1.f;    /* bord haut/bas : toute largeur */
    int band = (int)ceilf((corner ? (r > t ? r : t) : t) + 1.5f);
    int x0 = (int)floorf(x) - 1, x1 = (int)ceilf(x + w) + 1;
    if (x0 < xa) x0 = xa;
    if (x1 > xb) x1 = xb;
    int m0 = (int)floorf(x) + band, m1 = (int)ceilf(x + w) - band;
    for (int ix = x0; ix < x1; ix++) {
        if (!edge && ix >= m0 && ix < m1) { ix = m1 - 1; continue; }
        float d = k_sdf(ix + .5f, py, cx, cy, w * .5f, h * .5f, r);
        float c = k_clamp01(.5f - d) - k_clamp01(.5f - (d + t));
        if (c > 0.f) kg_px(W, it, ix, py, c);
    }
}

/* halo hors zone droite : peinture recalculee tous 6 px seulement (couleur lente) */
static inline void kg_gpx(kg_ws *W, const kg_it *it, int X, float py, float cov, int *lx, uint32_t *c3, float *af)
{
    if (it->paint == KP_SOL) { kg_px(W, it, X, py, cov); return; }
    if (X - *lx >= 6 || X < *lx) { kg_paint(W, it, X, py, &c3[0], &c3[1], &c3[2], af); *lx = X; }
    uint32_t A = (uint32_t)(*af * cov * it->a * 1024.f);
    if (A) kg_over(W->row + X * 4, c3[0], c3[1], c3[2], A > 1024 ? 1024 : A);
}

static void kg_glow_row(kg_ws *W, const kg_it *it, int Y, int xa, int xb)
{
    int lx = -(1 << 20); uint32_t c3[3]; float caf = 0.f;
    float py = Y + .5f, x = it->x, y = it->y, w = it->w, h = it->h, r = it->r, s = it->t, e = 3.f * s, is = 1.f / s;
    if (it->paint == KP_SOL && r >= 2.f) {   /* halo uni : seulement la couronne */
        int a0, a1, b0, b1, mid; float dy; uint32_t R = kg_c10(it->c0.r), G = kg_c10(it->c0.g), B = kg_c10(it->c0.b);
        if (!kg_shell(it, py, r, r + e, xa, xb, &a0, &a1, &b0, &b1, &mid, &dy)) return;
        for (int q = 0; q < 2; q++) for (int ix = q ? b0 : a0, z = q ? b1 : a1; ix < z; ix++) {
            float d = kg_cdist(it, ix + .5f, dy); if (d <= 0.f || d >= e) continue;
            uint32_t A = (uint32_t)(kg_gauss(d * is) * it->a * 1024.f); if (A) kg_over(W->row + ix * 4, R, G, B, A > 1024 ? 1024 : A);
        }
        if (mid && dy > r) kg_solid(W->row + a1 * 4, b0 - a1, R, G, B, (uint32_t)(kg_gauss((dy - r) * is) * it->a * 1024.f));
        return;
    }
    float cx = x + w * .5f, cy = y + h * .5f;
    int x0 = (int)floorf(x - e), x1 = (int)ceilf(x + w + e);
    if (x0 < xa) x0 = xa;
    if (x1 > xb) x1 = xb;
    if (py > y + r && py < y + h - r) {   /* zone droite : distance horizontale, 2 bandes */
        int a1 = (int)ceilf(x), b0 = (int)floorf(x + w);
        for (int side = 0; side < 2; side++) {
            int a = side ? (b0 > x0 ? b0 : x0) : x0, b = side ? x1 : (a1 < x1 ? a1 : x1);
            if (a >= b) continue;
            uint32_t r, g, bb; float af;
            kg_paint(W, it, side ? (int)(x + w + s) : (int)(x - s), py, &r, &g, &bb, &af);
            float k = af * it->a * 1024.f;
            for (int ix = a; ix < b; ix++) {
                float d = side ? ix + .5f - (x + w) : x - (ix + .5f);
                if (d <= 0.f) continue;
                uint32_t A = (uint32_t)(k * kg_gauss(d * is));
                if (A) kg_over(W->row + ix * 4, r, g, bb, A > 1024 ? 1024 : A);
            }
        }
        return;
    }
    if (py < y || py > y + h) {   /* au-dessus / dessous : milieu distance verticale constante */
        float dv = py < y ? y - py : py - (y + h);
        if (dv >= e) return;
        int m0 = (int)ceilf(x + r), m1 = (int)floorf(x + w - r);
        float g = kg_gauss(dv * is);
        for (int ix = x0; ix < x1; ix++) {
            if (ix >= m0 && ix < m1) {
                if (it->paint == KP_SOL) { kg_span(W, it, ix, m1 < x1 ? m1 : x1, py, g); ix = m1 - 1; continue; }
                kg_gpx(W, it, ix, py, g, &lx, c3, &caf); continue;
            }
            float d = k_sdf(ix + .5f, py, cx, cy, w * .5f, h * .5f, r);
            if (d > 0.f && d < e) kg_gpx(W, it, ix, py, kg_gauss(d * is), &lx, c3, &caf);
        }
        return;
    }
    for (int ix = x0; ix < x1; ix++) {   /* zone coins interieure */
        if (ix > (int)(x + r) && ix < (int)(x + w - r)) { ix = (int)(x + w - r); continue; }
        float d = k_sdf(ix + .5f, py, cx, cy, w * .5f, h * .5f, r);
        if (d > 0.f && d < e) kg_gpx(W, it, ix, py, kg_gauss(d * is), &lx, c3, &caf);
    }
}

/* halo interieur (LED) : bande e = 3s le long bord, dedans */
static void kg_iglow_row(kg_ws *W, const kg_it *it, int Y, int xa, int xb)
{
    float py = Y + .5f, x = it->x, y = it->y, w = it->w, h = it->h, r = it->r, s = it->t, e = 3.f * s, is = 1.f / s;
    if (py <= y || py >= y + h) return;
    float cx = x + w * .5f, cy = y + h * .5f;
    int x0 = (int)floorf(x), x1 = (int)ceilf(x + w);
    if (x0 < xa) x0 = xa;
    if (x1 > xb) x1 = xb;
    int lx = -(1 << 20); uint32_t c3[3]; float caf = 0.f;
    float dv = py - y < y + h - py ? py - y : y + h - py;
    if (py > y + r && py < y + h - r && dv >= e) {   /* zone droite : 2 bandes */
        for (int side = 0; side < 2; side++) {
            int a = side ? (int)floorf(x + w - e) : x0, b = side ? x1 : (int)ceilf(x + e);
            if (a < x0) a = x0;
            if (b > x1) b = x1;
            if (a >= b) continue;
            uint32_t rr, g, bb; float af;
            kg_paint(W, it, side ? (int)(x + w - s) : (int)(x + s), py, &rr, &g, &bb, &af);
            float k = af * it->a * 1024.f;
            for (int ix = a; ix < b; ix++) {
                float d = side ? x + w - (ix + .5f) : ix + .5f - x;
                if (d <= 0.f || d >= e) continue;
                uint32_t A = (uint32_t)(k * kg_gauss(d * is));
                if (A) kg_over(W->row + ix * 4, rr, g, bb, A > 1024 ? 1024 : A);
            }
        }
        return;
    }
    for (int ix = x0; ix < x1; ix++) {
        float d = -k_sdf(ix + .5f, py, cx, cy, w * .5f, h * .5f, r);
        if (d > 0.f && d < e) kg_gpx(W, it, ix, py, kg_gauss(d * is), &lx, c3, &caf);
        else if (d >= e && dv >= e) {   /* milieu ligne coin : sauter interieur */
            int m = (int)(x + w - (r > e ? r : e)) - 1;
            if (m > ix) ix = m;
        }
    }
}

/* ------------------------------------------------------------------ image complete */
/* signature par bande de 8 lignes : bande identique a la derniere dessinee = rien a refaire (dessin LPZ) */
#define KG_NB ((KG_H + 7) / 8)
static uint64_t g_kh[KG_NB];
static int g_khold;                          /* 1 = garder le verre deja capture (menu reste ouvert) */
static uint64_t kg_hash(uint64_t h, const void *p, size_t n)
{
    const uint8_t *b = p;
    for (; n >= 8; n -= 8, b += 8) { uint64_t v; memcpy(&v, b, 8); h = (h ^ v) * 0x9e3779b97f4a7c15ull; h ^= h >> 29; }
    for (; n; n--, b++) h = (h ^ *b) * 0x100000001b3ull;
    return h;
}
static void kg_mark(int y0, int y1, uint64_t h)
{
    int b0 = y0 < 0 ? 0 : y0 >> 3, b1 = (y1 + 7) >> 3;
    if (b1 > KG_NB) b1 = KG_NB;
    for (int b = b0; b < b1; b++) { g_kh[b] = (g_kh[b] ^ h) * 0x9e3779b97f4a7c15ull; g_kh[b] ^= g_kh[b] >> 31; }
}
static void kg_sign(uint64_t seed)           /* apres kg_prepare */
{
    for (int b = 0; b < KG_NB; b++) g_kh[b] = seed;
    for (int k = 0; k < g_nit; k++) kg_mark(g_it[k].ry0, g_it[k].ry1, kg_hash(1, &g_it[k], sizeof g_it[k]));
    for (int k = 0; k < g_ntx; k++) {
        const kg_tx *t = &g_tx[k];
        if (!t->n) continue;
        int v[5] = { t->f, t->X, t->Y, t->grad, (int)t->A };
        uint64_t h = kg_hash(2, v, sizeof v);
        h = kg_hash(h, &t->c, sizeof t->c); h = kg_hash(h, &t->c2, sizeof t->c2);
        for (int j = 0; j < t->n; j++) { h = kg_hash(h, &g_tg[t->g0 + j].g, sizeof(void *)); h = kg_hash(h, &g_tg[t->g0 + j].x, 2); }
        kg_mark(t->ty0, t->ty1, h);
    }
}
/* 1 thread : liste + capture verre ; retourne 0 si rien a dessiner */
static int kg_prepare(krm_menu *m, kg_anim *an, float tsec, kg_fetch_fn fetch, void *fctx)
{
    if (!g_kgauss[0]) for (int i = 0; i <= 256; i++) { float z = i / 64.f; g_kgauss[i] = expf(-z * z); }
    kg_build(m, an, tsec);
    if (!g_nit) return 0;
    if (!g_khold) for (int k = 0; k < g_nit; k++) if (g_it[k].paint == KP_GLASS) { kg_capture(fetch, fctx, &g_it[k], m->open); break; }
    return 1;
}

/* lignes : bandes 8 lignes (Y + yoff) >> 3 dont index % n == k (plusieurs threads, W distinct chacun) */
static void kg_rows(kg_ws *W, int k_, int n_, int yoff, kg_emit_fn emit, void *ectx)
{
    W->brow_y = -1;
    for (int Y = 0; Y < KG_H; Y++) {
        if ((((Y + yoff) >> 3) % n_) != k_) { Y = ((Y + yoff) | 7) - yoff; continue; }   /* fin bande */
        int x0 = KG_W, x1 = 0;
        for (int k = 0; k < g_nit; k++) {
            const kg_it *it = &g_it[k];
            if (Y < it->ry0 || Y >= it->ry1) continue;
            if (it->rx0 < x0) x0 = it->rx0;
            if (it->rx1 > x1) x1 = it->rx1;
        }
        for (int k = 0; k < g_ntx; k++) {
            const kg_tx *t = &g_tx[k];
            if (Y < t->ty0 || Y >= t->ty1) continue;
            if (t->tx0 < x0) x0 = t->tx0;
            if (t->tx1 > x1) x1 = t->tx1;
        }
        if (x0 < 0) x0 = 0;
        if (x1 > KG_W) x1 = KG_W;
        if (x0 >= x1) continue;
        memset(W->row + x0 * 4, 0, (size_t)(x1 - x0) * 8);
        for (int k = 0; k < g_nit; k++) {
            const kg_it *it = &g_it[k];
            if (Y < it->ry0 || Y >= it->ry1) continue;
            KG_PROF0
            if (it->paint == KP_GLASS) kg_bgrow(W, Y);
            if (it->kind == KG_FILL) kg_fill_row(W, it, Y, x0, x1);
            else if (it->kind == KG_RING) kg_ring_row(W, it, Y, x0, x1);
            else if (it->kind == KG_IGLOW) kg_iglow_row(W, it, Y, x0, x1);
            else kg_glow_row(W, it, Y, x0, x1);
            KG_PROF1(k)
        }
        KG_PROF0
        for (int k = 0; k < g_ntx; k++) {
            const kg_tx *t = &g_tx[k];
            if (Y < t->ty0 || Y >= t->ty1) continue;
            const uint8_t *bits = KF[t->f].bits;
            kc tc = t->grad ? k_mix(t->c, t->c2, k_clamp01((float)(Y - t->ty0) / (float)(t->ty1 - t->ty0))) : t->c;
            uint32_t cr = kg_c10(tc.r), cg = kg_c10(tc.g), cb = kg_c10(tc.b);
            uint32_t at[16];
            for (int i = 0; i < 16; i++) at[i] = ((uint32_t)i * 17u * t->A * 1024u) / 65025u;
            for (int j = 0; j < t->n; j++) {
                const kf_glyph *g = g_tg[t->g0 + j].g;
                int gy = Y - (t->Y + g->oy);
                if (gy < 0 || gy >= g->h) continue;
                int gx = t->X + g_tg[t->g0 + j].x + g->ox;
                const uint8_t *src = bits + g->off + (size_t)gy * ((g->w + 1u) >> 1);
                for (int i = 0; i < g->w; i++) {
                    uint32_t v = (src[i >> 1] >> ((i & 1) * 4)) & 15u;
                    int px = gx + i;
                    if (!v || px < x0 || px >= x1) continue;
                    kg_over(W->row + px * 4, cr, cg, cb, at[v]);
                }
            }
        }
#ifdef KG_PROF
        g_kprof[30] += __rdtsc() - _t0; _t0 = __rdtsc();
#endif
        emit(ectx, x0, Y, x1 - x0, W->row + x0 * 4);
#ifdef KG_PROF
        g_kprof[31] += __rdtsc() - _t0;
#endif
    }
}

static void kg_frame(krm_menu *m, kg_anim *an, float tsec, kg_fetch_fn fetch, void *fctx, kg_emit_fn emit, void *ectx)
{
    static kg_ws ws;
    if (kg_prepare(m, an, tsec, fetch, fctx)) kg_rows(&ws, 0, 1, 0, emit, ectx);
}
#include "krm_film.h"
