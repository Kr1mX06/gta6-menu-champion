/* krm_glass.h - rendu menu KRM "glass" vectoriel, recalcule CHAQUE image, net a resolution sortie.
 * Pas de canevas : liste de formes (pilules, contours, halos) + texte, composees ligne par ligne.
 *  - verre depoli : image jeu derriere panneau echantillonnee (grille GS px) + flou, teintee marine
 *  - LED : contour + halo, couleur tournante rouge/bleu/cyan + 2 cometes
 *  - selection / onglet : pilule degradee qui glisse (anim), reflet balaye
 * Sortie : emit(ctx, X, Y, n, px) ligne px = uint16 x4 (R,G,B 10 bits premultiplies, A 0..1024).
 * Entree fond : fetch(ctx, X, Y) -> pixel A2R10G10B10 (R bits 0-9) image jeu courante.
 * Echelle = KF_SCALE (police generee a cette echelle, px sortie). Inclure apres definitions KRM_* voulues. */
#pragma once
#include "krm_ui.h"

#define KG KF_SCALE
#define KG_M (4 * KG)                        /* marge : rien hors panneau (lecture ecran lente) */
#define KG_PW (600 * KG)
#define KG_W ((int)(KG_PW + 2 * KG_M))
#define KG_H ((int)(1080 * KG))             /* menu + radar dessous */
#define KG_GS 12                             /* pas grille verre */
#define KG_GW (KG_W / KG_GS + 2)
#define KG_GH (KG_H / KG_GS + 2)

typedef void (*kg_emit_fn)(void *ctx, int X, int Y, int n, const uint16_t *px);
typedef uint32_t (*kg_fetch_fn)(void *ctx, int X, int Y);

#ifndef KG_EASE_SEL
#define KG_EASE_SEL .5f    /* glissement barre selection (1 = saut direct) */
#define KG_EASE_TAB .35f
#endif
typedef struct { float sel_y, tab_x, init; } kg_anim;

enum { KG_FILL, KG_RING, KG_GLOW, KG_IGLOW };
enum { KP_SOL, KP_HGRAD, KP_FADE, KP_GLASS, KP_LED, KP_SHEEN, KP_SWEEP };
typedef struct {
    uint8_t kind, paint;
    float x, y, w, h, r, t, a, shift;
    kc c0, c1;
    int ry0, ry1, rx0, rx1;
} kg_it;
#define KG_MAX 640
static kg_it g_it[KG_MAX];
static int g_nit;

#define KG_TMAX 96
#define KG_TGLY 40
typedef struct {
    const kf_glyph *g[KG_TGLY];
    int16_t gx[KG_TGLY];
    int n, f, X, Y, ty0, ty1, tx0, tx1;
    kc c;
    uint32_t A;
} kg_tx;
static kg_tx g_tx[KG_TMAX];
static int g_ntx;

/* radar : points relatifs joueur, deja orientes camera, normalises (1 = portee) ; rempli par appelant */
typedef struct { float x, y; int kind; } kg_blip;   /* kind 0 loin, 1 proche, 2 police */
static kg_blip g_kblip[256];
static int g_nkblip, g_kradar;

static float g_kgauss[257];                  /* exp(-z^2), z in [0,4] */
static inline float kg_gauss(float z) { z = fabsf(z) * 64.f; return z >= 256.f ? 0.f : g_kgauss[(int)z]; }
static inline float kg_frac(float x) { return x - floorf(x); }
static inline uint32_t kg_c10(uint32_t c) { return c << 2 | c >> 6; }
static inline uint32_t kg_mix10(uint8_t a, uint8_t b, float t) { return kg_c10((uint32_t)(a + (b - a) * t)); }

static void kg_add(int kind, int paint, float x, float y, float w, float h, float r, float t, kc c0, kc c1, float a, float shift)
{
    if (g_nit >= KG_MAX || a <= 0.f || w <= 0.f || h <= 0.f) return;
    kg_it *it = &g_it[g_nit++];
    it->kind = (uint8_t)kind; it->paint = (uint8_t)paint;
    if (r > w * .5f) r = w * .5f;
    if (r > h * .5f) r = h * .5f;
    it->x = x; it->y = y; it->w = w; it->h = h; it->r = r; it->t = t; it->a = a; it->shift = shift;
    it->c0 = c0; it->c1 = c1;
    float e = kind == KG_GLOW ? 3.f * t : 1.f;   /* KG_IGLOW : interieur seulement */
    it->ry0 = (int)floorf(y - e); it->ry1 = (int)ceilf(y + h + e);
    it->rx0 = (int)floorf(x - e); it->rx1 = (int)ceilf(x + w + e);
}
#define KG_FILLS(x, y, w, h, r, c, a) kg_add(KG_FILL, KP_SOL, x, y, w, h, r, 0, c, c, a, 0)

static float kg_text(int f, float x, float y, const char *s, kc c, float alpha, float sp)
{
    kg_tx tmp, *t = g_ntx < KG_TMAX ? &g_tx[g_ntx++] : &tmp;
    t->n = 0; t->f = f; t->c = c; t->A = (uint32_t)(alpha * 255.f + .5f);
    t->X = (int)(x + .5f); t->Y = (int)(y + .5f);
    t->tx0 = t->ty0 = 1 << 30; t->tx1 = t->ty1 = -(1 << 30);
    float X = 0.f;
    while (*s) {
        const kf_glyph *g = k_glyph(f, k_utf8(&s));
        if (!g) continue;
        if (t->n < KG_TGLY && g->w) {
            int gx = (int)(X + .5f), ax = t->X + gx + g->ox, ay = t->Y + g->oy;
            t->g[t->n] = g; t->gx[t->n] = (int16_t)gx; t->n++;
            if (ax < t->tx0) t->tx0 = ax;
            if (ax + g->w > t->tx1) t->tx1 = ax + g->w;
            if (ay < t->ty0) t->ty0 = ay;
            if (ay + g->h > t->ty1) t->ty1 = ay + g->h;
        }
        X += g->adv + sp;
    }
    return x + X;
}
static float kg_stext(int f, float x, float y, const char *s, kc c, float alpha, float sp, float sh)
{
    kg_text(f, x + sh, y + sh, s, K_INK, alpha * .6f, sp);
    return kg_text(f, x, y, s, c, alpha, sp);
}

/* ------------------------------------------------------------------ construction liste (chaque image) */
static void kg_build(krm_menu *m, kg_anim *an, float tsec)
{
    g_nit = 0; g_ntx = 0;
#ifdef KG_OVERLAY
    if (KG_OVERLAY(tsec)) return;   /* calque autre que menu (roue emotes krm_rt2) */
#endif
    if (!m->open) return;
    const float S = KG;
    const krm_page *P = &m->pages[m->page];
    int tab = k_tab_of(m);
    float led = kg_frac(tsec * .18f);                    /* rotation LED */
    float sw = kg_frac(tsec * .35f);                     /* balayage reflet */
    float gp = kg_frac(tsec * .12f);                     /* glissement degrades */
    const float PAD = 18 * S, HDR = 110 * S, TABS = 42 * S, ROW = 50 * S, GAP = 8 * S, SEC = 30 * S, FOOT = 40 * S;

    int top = m->top[m->page], nvis = P->n - top;
    if (nvis > KRM_VISIBLE) nvis = KRM_VISIBLE;
    float rows_h = 0.f;
    for (int i = 0; i < nvis; i++) rows_h += P->it[top + i].type == KI_SECTION ? SEC : ROW + GAP;
    float px = KG_M, py = KG_M, pw = KG_PW;
    float ph = PAD + HDR + 12 * S + TABS + 12 * S + rows_h + FOOT + PAD, R = 30 * S;

    /* panneau : ombre, verre, reflet haut, LED */
    kg_add(KG_FILL, KP_GLASS, px, py, pw, ph, R, 0, K_PANEL, K_NAVY, 1.f, 0);
    kg_add(KG_FILL, KP_SOL, px + 2 * S, py + 2 * S, pw - 4 * S, ph * .35f, R, 0, K_WHITE, K_WHITE, .035f, 0);
    kg_add(KG_IGLOW, KP_LED, px, py, pw, ph, R, 9 * S, K_WHITE, K_WHITE, .75f, led);
    kg_add(KG_RING, KP_LED, px, py, pw, ph, R, 2.5f * S, K_WHITE, K_WHITE, 1.f, led);

    /* entete pilule */
    float hx = px + PAD, hy = py + PAD, hw = pw - 2 * PAD;
    kg_add(KG_FILL, KP_HGRAD, hx, hy, hw, HDR, 24 * S, 0, K_NAVY, K_RED, .95f, gp);
    kg_add(KG_FILL, KP_SOL, hx, hy, hw, HDR * .48f, 24 * S, 0, K_WHITE, K_WHITE, .08f, 0);
    kg_add(KG_FILL, KP_SHEEN, hx, hy, hw, HDR, 24 * S, 46 * S, K_WHITE, K_WHITE, .28f, sw);
    kg_add(KG_RING, KP_SOL, hx, hy, hw, HDR, 24 * S, 1.f * S, K_WHITE, K_WHITE, .22f, 0);
    kg_stext(KF_TITLE, hx + 26 * S, hy + 14 * S, "CHAMPIONS MENU", K_WHITE, 1.f, 3 * S, 2.5f * S);
    kg_text(KF_SMALL, hx + 28 * S, hy + HDR - 32 * S, "GTA VI · PS5", K_WHITE, .85f, 5 * S);
    {
        float rs = 62 * S, rx = hx + hw - rs - 22 * S, ry = hy + (HDR - rs) * .5f;
        kg_add(KG_GLOW, KP_LED, rx, ry, rs, rs, rs * .5f, 5 * S, K_WHITE, K_WHITE, .5f, -led * 2.f);
        kg_add(KG_FILL, KP_SOL, rx, ry, rs, rs, rs * .5f, 0, K_INK, K_INK, .35f, 0);
        kg_add(KG_RING, KP_LED, rx, ry, rs, rs, rs * .5f, 2.f * S, K_WHITE, K_WHITE, 1.f, -led * 2.f);
        float tw = k_text_w(KF_SMALL, "v1.4", 1 * S);
        kg_text(KF_SMALL, rx + (rs - tw) * .5f, ry + (rs - KF[KF_SMALL].line) * .5f, "v1.4", K_WHITE, .95f, 1 * S);
    }

    /* onglets : barre pilule + pilule active qui glisse */
    float ty = hy + HDR + 12 * S;
    kg_add(KG_FILL, KP_SOL, hx, ty, hw, TABS, TABS * .5f, 0, K_INK, K_INK, .45f, 0);
    kg_add(KG_RING, KP_SOL, hx, ty, hw, TABS, TABS * .5f, 1.f * S, K_WHITE, K_WHITE, .08f, 0);
    if (!m->sp) {
        float tw = (hw - 8 * S) / m->ntabs, tgt = hx + 4 * S + tw * tab;
        if (!an->init) { an->tab_x = tgt; }
        an->tab_x += (tgt - an->tab_x) * KG_EASE_TAB;
        float tx = an->tab_x, th = TABS - 8 * S;
        kg_add(KG_GLOW, KP_SOL, tx, ty + 4 * S, tw, th, th * .5f, 6 * S, K_RED, K_RED, .45f, 0);
        kg_add(KG_FILL, KP_HGRAD, tx, ty + 4 * S, tw, th, th * .5f, 0, K_RED, K_BLUE, 1.f, gp);
        kg_add(KG_FILL, KP_SHEEN, tx, ty + 4 * S, tw, th, th * .5f, 30 * S, K_WHITE, K_WHITE, .25f, sw);
        for (int t = 0; t < m->ntabs; t++) {
            const char *s = m->pages[t].tab;
            float w = k_text_w(KF_SMALL, s, 3 * S);
            kg_text(KF_SMALL, hx + 4 * S + tw * t + (tw - w) * .5f, ty + (TABS - KF[KF_SMALL].line) * .5f, s,
                    t == tab ? K_WHITE : K_SUB, t == tab ? 1.f : .7f, 3 * S);
        }
    } else {
        kg_text(KF_SMALL, hx + 20 * S, ty + (TABS - KF[KF_SMALL].line) * .5f, "‹  RETOUR", K_SUB, .8f, 3 * S);
        const char *s = P->title ? P->title : "";
        float w = k_text_w(KF_SMALL, s, 4 * S);
        kg_text(KF_SMALL, hx + (hw - w) * .5f, ty + (TABS - KF[KF_SMALL].line) * .5f, s, K_WHITE, 1.f, 4 * S);
    }

    /* lignes : tuiles pilule verre, puis selection glissante, puis contenu */
    float y0 = ty + TABS + 12 * S, y = y0, sel_tgt = -1.f;
    for (int i = 0; i < nvis; i++) {
        const krm_item *it = &P->it[top + i];
        if (it->type == KI_SECTION) { y += SEC; continue; }
        kg_add(KG_FILL, KP_SOL, hx, y, hw, ROW, ROW * .5f, 0, K_WHITE, K_WHITE, .055f, 0);
        kg_add(KG_RING, KP_SOL, hx, y, hw, ROW, ROW * .5f, 1.f * S, K_WHITE, K_WHITE, .10f, 0);
        if (top + i == m->sel[m->page]) sel_tgt = y;
        y += ROW + GAP;
    }
    if (sel_tgt >= 0.f) {
        if (!an->init || an->sel_y < y0 - ROW || an->sel_y > y) an->sel_y = sel_tgt;
        an->sel_y += (sel_tgt - an->sel_y) * KG_EASE_SEL;
        float sy = an->sel_y;
        kg_add(KG_GLOW, KP_HGRAD, hx, sy, hw, ROW, ROW * .5f, 8 * S, K_RED, K_BLUE, .5f, gp);
        kg_add(KG_FILL, KP_HGRAD, hx, sy, hw, ROW, ROW * .5f, 0, K_RED, K_BLUE, .85f, gp);
        kg_add(KG_FILL, KP_SOL, hx, sy, hw, ROW * .5f, ROW * .5f, 0, K_WHITE, K_WHITE, .10f, 0);
        kg_add(KG_FILL, KP_SHEEN, hx, sy, hw, ROW, ROW * .5f, 60 * S, K_WHITE, K_WHITE, .22f, sw);
        kg_add(KG_RING, KP_SOL, hx, sy, hw, ROW, ROW * .5f, 1.f * S, K_WHITE, K_WHITE, .35f, 0);
    }
    an->init = 1;
    y = y0;
    char val[64];
    for (int i = 0; i < nvis; i++) {
        int idx = top + i;
        const krm_item *it = &P->it[idx];
        if (it->type == KI_SECTION) {
            float tx = kg_text(KF_SMALL, hx + 14 * S, y + 9 * S, it->label, K_CYAN, 1.f, 5 * S);
            kg_add(KG_FILL, KP_FADE, tx + 8 * S, y + 17 * S, hx + hw - tx - 20 * S, 1.5f * S, 0, 0, K_CYAN, K_CYAN, .6f, 0);
            y += SEC;
            continue;
        }
        int sel = idx == m->sel[m->page];
        float is = 32 * S, ix = hx + 10 * S, iy = y + (ROW - is) * .5f;
        kg_add(KG_FILL, KP_SOL, ix, iy, is, is, is * .5f, 0, K_WHITE, K_WHITE, sel ? .22f : .08f, 0);
        kg_add(KG_RING, KP_SOL, ix, iy, is, is, is * .5f, 1.f * S, K_WHITE, K_WHITE, sel ? .5f : .2f, 0);
        const char *ic = it->icon ? it->icon : "·";
        float iw = k_text_w(KF_SMALL, ic, 0);
        kg_text(KF_SMALL, ix + (is - iw) * .5f, iy + (is - KF[KF_SMALL].line) * .5f, ic, sel ? K_WHITE : K_CYAN, 1.f, 0);
        float ly = y + (ROW - KF[KF_ROW].line) * .5f;
        kg_stext(KF_ROW, hx + 54 * S, ly, it->label, K_WHITE, 1.f, .5f * S, 1.5f * S);
        float rx = hx + hw - 14 * S;
        switch (it->type) {
        case KI_TOGGLE: {
            int on = it->val && *it->val;
            float w = 54 * S, h = 28 * S, sx = rx - w, sy2 = y + (ROW - h) * .5f, k = h - 6 * S;
            if (on) {
                kg_add(KG_GLOW, KP_SOL, sx, sy2, w, h, h * .5f, 5 * S, K_RED, K_RED, .45f, 0);
                kg_add(KG_FILL, KP_HGRAD, sx, sy2, w, h, h * .5f, 0, K_RED, K_BLUE, 1.f, 0);
            } else {
                kg_add(KG_FILL, KP_SOL, sx, sy2, w, h, h * .5f, 0, K_INK, K_INK, .6f, 0);
                kg_add(KG_RING, KP_SOL, sx, sy2, w, h, h * .5f, 1.f * S, K_WHITE, K_WHITE, .18f, 0);
            }
            float kx = on ? sx + w - k - 3 * S : sx + 3 * S;
            kg_add(KG_GLOW, KP_SOL, kx, sy2 + 3 * S, k, k, k * .5f, 3 * S, K_INK, K_INK, .5f, 0);
            kg_add(KG_FILL, KP_SOL, kx, sy2 + 3 * S, k, k, k * .5f, 0, K_WHITE, K_WHITE, 1.f, 0);
            break;
        }
        case KI_SLIDER: {
            float t = it->max > it->min ? (float)(*it->val - it->min) / (float)(it->max - it->min) : 0.f;
            k_value_text(val, sizeof val, it);
            float w = k_text_w(KF_SMALL, val, 1 * S);
            kg_text(KF_SMALL, rx - w, y + (ROW - KF[KF_SMALL].line) * .5f, val, sel ? K_WHITE : K_SUB, 1.f, 1 * S);
            float tw = 170 * S, th = 6 * S, tx = rx - w - 16 * S - tw, tyy = y + (ROW - th) * .5f;
            kg_add(KG_FILL, KP_SOL, tx, tyy, tw, th, th * .5f, 0, K_INK, K_INK, .55f, 0);
            kg_add(KG_GLOW, KP_SOL, tx, tyy, tw * t, th, th * .5f, 4 * S, K_CYAN, K_CYAN, .5f, 0);
            kg_add(KG_FILL, KP_HGRAD, tx, tyy, tw * t, th, th * .5f, 0, K_CYAN, K_BLUE, 1.f, 0);
            float k = 20 * S, kx = tx + tw * t - k * .5f, ky = tyy + th * .5f - k * .5f;
            kg_add(KG_GLOW, KP_SOL, kx, ky, k, k, k * .5f, 5 * S, K_CYAN, K_CYAN, .6f, 0);
            kg_add(KG_FILL, KP_SOL, kx, ky, k, k, k * .5f, 0, K_WHITE, K_WHITE, 1.f, 0);
            break;
        }
        case KI_PAGE: kg_text(KF_ROW, rx - k_text_w(KF_ROW, "›", 0), ly, "›", sel ? K_WHITE : K_SUB, 1.f, 0); break;
        default:
            k_value_text(val, sizeof val, it);
            if (val[0]) {
                float w = k_text_w(KF_SMALL, val, 2 * S);
                kg_text(KF_SMALL, rx - w, y + (ROW - KF[KF_SMALL].line) * .5f, val, sel ? K_WHITE : K_SUB, 1.f, 2 * S);
            }
        }
        y += ROW + GAP;
    }

    /* barre defilement */
    if (P->n > KRM_VISIBLE) {
        float sh = rows_h, th = sh * KRM_VISIBLE / P->n, tp = y0 + (sh - th) * top / (P->n - KRM_VISIBLE);
        kg_add(KG_FILL, KP_SOL, px + pw - 9 * S, y0, 3 * S, sh, 1.5f * S, 0, K_WHITE, K_WHITE, .1f, 0);
        kg_add(KG_FILL, KP_HGRAD, px + pw - 9 * S, tp, 3 * S, th, 1.5f * S, 0, K_RED, K_CYAN, .95f, gp);
    }

    /* pied */
    float fy = y + 10 * S, b = 24 * S;
    kg_text(KF_SMALL, hx + 14 * S, fy + 2 * S, m->note ? m->note : "BY RIMKA06510", K_SUB, .75f, 3 * S);
    {
        const char *l1 = "OK", *l2 = "RETOUR";
        float w = k_text_w(KF_SMALL, l1, 3 * S) + k_text_w(KF_SMALL, l2, 3 * S) + 2 * (b + 8 * S) + 20 * S;
        float x = hx + hw - w - 6 * S;
        kg_add(KG_FILL, KP_SOL, x, fy - 2 * S, b, b, b * .5f, 0, K_WHITE, K_WHITE, .12f, 0);
        float xw = k_text_w(KF_SMALL, "×", 0);
        kg_text(KF_SMALL, x + (b - xw) * .5f, fy - 2 * S + (b - KF[KF_SMALL].line) * .5f, "×", K_WHITE, 1.f, 0);
        x = kg_text(KF_SMALL, x + b + 8 * S, fy + 2 * S, l1, K_SUB, .8f, 3 * S) + 20 * S;
        kg_add(KG_FILL, KP_SOL, x, fy - 2 * S, b, b, b * .5f, 0, K_WHITE, K_WHITE, .12f, 0);
        kg_add(KG_RING, KP_SOL, x + 6 * S, fy + 4 * S, 12 * S, 12 * S, 6 * S, 1.5f * S, K_WHITE, K_WHITE, 1.f, 0);
        kg_text(KF_SMALL, x + b + 8 * S, fy + 2 * S, l2, K_SUB, .8f, 3 * S);
    }

    /* radar sous panneau */
    if (g_kradar) {
        float rr = 118 * S, d = 2 * rr, cxr = px + pw * .5f, cyr = py + ph + 22 * S + rr, rx0 = cxr - rr, ry0 = cyr - rr;
        if (ry0 + d < KG_H - 2) {
            float swp = kg_frac(tsec * .5f);
            kg_add(KG_FILL, KP_GLASS, rx0, ry0, d, d, rr, 0, K_PANEL, K_NAVY, 1.f, 0);
            kg_add(KG_FILL, KP_SWEEP, rx0, ry0, d, d, rr, 0, K_CYAN, K_CYAN, .38f, swp);
            for (int k = 1; k <= 2; k++) {
                float q = rr * k / 3.f;
                kg_add(KG_RING, KP_SOL, cxr - q, cyr - q, 2 * q, 2 * q, q, 1.f * S, K_WHITE, K_WHITE, .13f, 0);
            }
            KG_FILLS(rx0 + 12 * S, cyr - .5f * S, d - 24 * S, 1.f * S, 0, K_WHITE, .09f);
            KG_FILLS(cxr - .5f * S, ry0 + 12 * S, 1.f * S, d - 24 * S, 0, K_WHITE, .09f);
            int ncop = 0;
            for (int i = 0; i < g_nkblip && g_nit < KG_MAX - 12; i++) {
                float bx = g_kblip[i].x, by = g_kblip[i].y, l2 = bx * bx + by * by;
                if (l2 > .85f) { float k = .92f / sqrtf(l2); bx *= k; by *= k; }
                int kd = g_kblip[i].kind;
                float bs = (kd == 2 ? 13.f : kd ? 9.f : 7.f) * S, X = cxr + bx * rr - bs * .5f, Y = cyr + by * rr - bs * .5f;
                kc c = kd == 2 ? (kg_frac(tsec * 2.f) < .5f ? K_RED : K_BLUE) : kd ? K_RED : K_CYAN;
                if (kd == 2) ncop++;
                kg_add(KG_GLOW, KP_SOL, X, Y, bs, bs, bs * .5f, (kd == 2 ? 6.f : 3.f) * S, c, c, kd == 2 ? .9f : .7f, 0);
                kg_add(KG_FILL, KP_SOL, X, Y, bs, bs, bs * .5f, 0, c, c, 1.f, 0);
            }
            float ps = 12 * S;
            kg_add(KG_GLOW, KP_SOL, cxr - ps * .5f, cyr - ps * .5f, ps, ps, ps * .5f, 5 * S, K_WHITE, K_WHITE, .6f, 0);
            kg_add(KG_FILL, KP_SOL, cxr - ps * .5f, cyr - ps * .5f, ps, ps, ps * .5f, 0, K_WHITE, K_WHITE, 1.f, 0);
            KG_FILLS(cxr - 1.5f * S, cyr - ps - 8 * S, 3 * S, 9 * S, 1.5f * S, K_WHITE, .9f);
            kg_add(KG_IGLOW, KP_LED, rx0, ry0, d, d, rr, 7 * S, K_WHITE, K_WHITE, .7f, led);
            kg_add(KG_RING, KP_LED, rx0, ry0, d, d, rr, 2.5f * S, K_WHITE, K_WHITE, 1.f, led);
            char nb[24]; int n = g_nkblip, k = 0; char t[8]; int tk = 0;
            do { t[tk++] = (char)('0' + n % 10); n /= 10; } while (n && tk < 7);
            while (tk) nb[k++] = t[--tk];
            const char *sf = " PNJ · 60 M"; while (*sf && k < 23) nb[k++] = *sf++;
            if (ncop) { const char *pf = "POLICE "; char cb[32]; int q = 0; while (*pf) cb[q++] = *pf++; cb[q++] = (char)('0' + (ncop > 9 ? 9 : ncop)); cb[q] = 0;
                float cw = k_text_w(KF_SMALL, cb, 3 * S);
                kg_text(KF_SMALL, cxr - cw * .5f, cyr - rr * .55f - KF[KF_SMALL].line, cb, kg_frac(tsec * 2.f) < .5f ? K_RED : K_CYAN, 1.f, 3 * S); }
            nb[k] = 0;
            float tw = k_text_w(KF_SMALL, nb, 3 * S);
            kg_text(KF_SMALL, cxr - tw * .5f, cyr + rr * .55f, nb, K_SUB, .85f, 3 * S);
        }
    }
}

typedef struct { uint16_t row[KG_W * 4]; uint16_t brow[KG_W * 3]; int brow_y; uint32_t col[KG_GW][3]; } kg_ws;   /* par thread */

/* ------------------------------------------------------------------ verre : fond jeu floute */
static uint16_t g_kbg[KG_GH][KG_GW][3], g_kbt[KG_GH][KG_GW][3];
static int16_t g_kbi[KG_W];
static uint16_t g_kbf[KG_W];
static uint8_t g_kbm[KG_GH][KG_GW];   /* cellules utiles (sous verre + marge flou) */
static void kg_capture(kg_fetch_fn fetch, void *ctx, const kg_it *gl)
{
    memset(g_kbm, 0, sizeof g_kbm);
    for (int k = 0; k < g_nit; k++) {
        const kg_it *it = &g_it[k];
        if (it->paint != KP_GLASS) continue;
        int i0 = (int)(it->x / KG_GS) - 2, i1 = (int)((it->x + it->w) / KG_GS) + 4, j0 = (int)(it->y / KG_GS) - 2, j1 = (int)((it->y + it->h) / KG_GS) + 4;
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
            g_kbg[j][i][0] = (uint16_t)(p & 1023); g_kbg[j][i][1] = (uint16_t)(p >> 10 & 1023); g_kbg[j][i][2] = (uint16_t)(p >> 20 & 1023);
        }
    for (int pass = 0; pass < 2; pass++) {   /* flou boite 3x3 separable, 2 passes */
        for (int j = 0; j < KG_GH; j++)
            for (int i = 0; i < KG_GW; i++)
                for (int c = 0; c < 3; c++) {
                    int a = i > 0 ? i - 1 : i, b = i < KG_GW - 1 ? i + 1 : i;
                    g_kbt[j][i][c] = (uint16_t)((g_kbg[j][a][c] + g_kbg[j][i][c] + g_kbg[j][b][c]) / 3);
                }
        for (int j = 0; j < KG_GH; j++)
            for (int i = 0; i < KG_GW; i++)
                for (int c = 0; c < 3; c++) {
                    int a = j > 0 ? j - 1 : j, b = j < KG_GH - 1 ? j + 1 : j;
                    g_kbg[j][i][c] = (uint16_t)((g_kbt[a][i][c] + g_kbt[j][i][c] + g_kbt[b][i][c]) / 3);
                }
    }
    /* verre final = fond floute 35 % + teinte degradee diagonale 65 % (plie dans grille) */
    for (int j = 0; j < KG_GH; j++)
        for (int i = 0; i < KG_GW; i++) {
            float X = i * KG_GS - KG_GS * .5f, Y = j * KG_GS - KG_GS * .5f;
            float t = k_clamp01(((X - gl->x) / gl->w + (Y - gl->y) / gl->h) * .5f);
            uint32_t tc[3] = { kg_mix10(gl->c0.r, gl->c1.r, t), kg_mix10(gl->c0.g, gl->c1.g, t), kg_mix10(gl->c0.b, gl->c1.b, t) };
            for (int c = 0; c < 3; c++) g_kbg[j][i][c] = (uint16_t)((g_kbg[j][i][c] * 90 + tc[c] * 166) >> 8);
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
    uint32_t (*col)[3] = W->col;
    for (int i = 0; i < KG_GW; i++)
        for (int c = 0; c < 3; c++) col[i][c] = g_kbg[j][i][c] * (256 - fy) + g_kbg[j + 1][i][c] * fy;
    for (int X = 0; X < KG_W; X++) {
        int i = g_kbi[X];
        uint32_t fx = g_kbf[X];
        for (int c = 0; c < 3; c++) W->brow[X * 3 + c] = (uint16_t)((col[i][c] * (256 - fx) + col[i + 1][c] * fx) >> 16);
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


/* couleur 10 bits + facteur alpha (0..1, sans couverture ni it->a) */
static void kg_paint(kg_ws *W, const kg_it *it, int X, float py, uint32_t *pr, uint32_t *pg, uint32_t *pb, float *paf)
{
    float px = X + .5f, af = 1.f;
    uint32_t r, g, b;
    switch (it->paint) {
    default: r = kg_c10(it->c0.r); g = kg_c10(it->c0.g); b = kg_c10(it->c0.b); break;
    case KP_HGRAD: case KP_FADE: {
        float t = (px - it->x) / it->w;
        if (it->paint == KP_FADE) { af *= 1.f - k_clamp01(t); r = kg_c10(it->c0.r); g = kg_c10(it->c0.g); b = kg_c10(it->c0.b); break; }
        t = t * .5f + it->shift;
        t = kg_frac(t); t = t < .5f ? t * 2.f : (1.f - t) * 2.f;
        r = kg_mix10(it->c0.r, it->c1.r, t); g = kg_mix10(it->c0.g, it->c1.g, t); b = kg_mix10(it->c0.b, it->c1.b, t);
        break;
    }
    case KP_GLASS: {   /* fond floute assombri + teinte marine degradee diagonale */
        const uint16_t *bg = W->brow + X * 3;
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
        kc c0 = k < 1.f ? K_RED : k < 2.f ? K_BLUE : K_CYAN, c1 = k < 1.f ? K_BLUE : k < 2.f ? K_CYAN : K_RED;
        float f = k - floorf(k);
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
            for (int X = a; X < b; X++) {
                uint16_t *d = W->row + X * 4; const uint16_t *bg = W->brow + X * 3;
                d[0] = bg[0]; d[1] = bg[1]; d[2] = bg[2]; d[3] = 1024;
            }
            return;
        }
        uint32_t A = (uint32_t)(vc * it->a * 1024.f), r = kg_c10(it->c0.r), g = kg_c10(it->c0.g), bb = kg_c10(it->c0.b);
        if (A > 1024) A = 1024;
        if (!A) return;
        uint32_t ia = 1024 - A, rA = r * A, gA = g * A, bA = bb * A;
        for (int X = a; X < b; X++) {
            uint16_t *d = W->row + X * 4;
            d[0] = (uint16_t)((rA + d[0] * ia) >> 10); d[1] = (uint16_t)((gA + d[1] * ia) >> 10);
            d[2] = (uint16_t)((bA + d[2] * ia) >> 10); d[3] = (uint16_t)(A + ((d[3] * ia) >> 10));
        }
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
    for (int X = a; X < b; X++) kg_px(W, it, X, py, vc);
}

static void kg_fill_row(kg_ws *W, const kg_it *it, int Y, int xa, int xb)
{
    float py = Y + .5f, x = it->x, y = it->y, w = it->w, h = it->h, r = it->r;
    float vcov = k_clamp01(py - y + .5f) * k_clamp01(y + h - py + .5f);
    if (vcov <= 0.f) return;
    float yt = y + r, yb = y + h - r;
    int corner = r >= 1.f && (py < yt || py > yb);
    /* bornes interieures pleines : hors coins = x+1..x+w-1, coins = corde a py */
    float in0 = x, in1 = x + w;
    if (corner) {
        float dy = py < yt ? yt - py : py - yb, ch = r * r - (dy + .5f) * (dy + .5f);
        float c = ch > 0.f ? sqrtf(ch) : 0.f;
        in0 = x + r - c; in1 = x + w - r + c;
    }
    int f0 = (int)ceilf(in0 + 1.f), f1 = (int)floorf(in1 - 1.f);   /* colonnes surement pleines */
    int x0 = (int)floorf(x), x1 = (int)ceilf(x + w);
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
/* 1 thread : liste + capture verre ; retourne 0 si rien a dessiner */
static int kg_prepare(krm_menu *m, kg_anim *an, float tsec, kg_fetch_fn fetch, void *fctx)
{
    if (!g_kgauss[0]) for (int i = 0; i <= 256; i++) { float z = i / 64.f; g_kgauss[i] = expf(-z * z); }
    kg_build(m, an, tsec);
    if (!g_nit) return 0;
    for (int k = 0; k < g_nit; k++) if (g_it[k].paint == KP_GLASS) { kg_capture(fetch, fctx, &g_it[k]); break; }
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
            uint32_t cr = kg_c10(t->c.r), cg = kg_c10(t->c.g), cb = kg_c10(t->c.b);
            for (int j = 0; j < t->n; j++) {
                const kf_glyph *g = t->g[j];
                int gy = Y - (t->Y + g->oy);
                if (gy < 0 || gy >= g->h) continue;
                int gx = t->X + t->gx[j] + g->ox;
                const uint8_t *src = bits + g->off + (size_t)gy * g->w;
                for (int i = 0; i < g->w; i++) {
                    int px = gx + i;
                    if (px < x0 || px >= x1 || !src[i]) continue;
                    kg_over(W->row + px * 4, cr, cg, cb, (src[i] * t->A * 1024u) / 65025u);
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
