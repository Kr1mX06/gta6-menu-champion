/* krm_hsui.h - interface Homestead (grand panneau a droite, comme le menu) et app du telephone (krm_hsph.h).
 * Inclus par krm_feat.h APRES krm_leo.h. Versions 9 et 10 : photos creees comme images du jeu = plantages. Ici le jeu ne recoit
 * AUCUNE image : la page est une liste de rectangles (krm_hsui_blk.h), le chargeur la dessine et la pose dans l'image LPZ. */
#include "krm_hsui_data.h"
#include "krm_hsui_blk.h"
_Static_assert(HI_CARD == HUI_CARD0 && HI_BIG - HI_CARD == HUI_CARDS, "photos des maisons");
static hui_blk ui_b;                    /* lu et complete par le chargeur, adresse dans IMP.hui_buf */
static volatile int ui_vis;             /* la page est affichee */
static volatile uint32_t g_uf, g_uswap; /* FGNG : image de la page montree (0 = celle du menu, 1 = FG_UI2), image du jeu de la derniere bascule */
static volatile int g_uidirty;          /* FG_UI2 = memoire du film : a effacer apres la page, avant que le menu revienne */
static uint32_t ui_diag;                /* etape atteinte / erreur, pour le journal */

/* ---- dessin : liste de rectangles, repere de la page (ui_c.k pixels par unite) ---- */
static struct { uint32_t n; int w; uint64_t h; float k, ox, oy; } ui_c;
static void ui_begin(float k, float ox, float oy) { ui_c.n = 0; ui_c.h = 1469598103934665603ull; ui_c.k = k; ui_c.ox = ox; ui_c.oy = oy; }
static void ui_put(void (*page)(void), float k, float ox, float oy)   /* 1er passage : empreinte seule ; 2e seulement si quelque chose a change */
{
    static uint64_t last;
    ui_begin(k, ox, oy); ui_c.w = 0; page();
    if (ui_c.h == last) return;
    last = ui_c.h;
    __atomic_fetch_add(&ui_b.seq, 1, __ATOMIC_SEQ_CST);
    ui_begin(k, ox, oy); ui_c.w = 1; page(); ui_b.n = ui_c.n;
    __atomic_fetch_add(&ui_b.seq, 1, __ATOMIC_SEQ_CST);
}
static int16_t ui_px(float v) { v = v * 16.f; v = v < -32000.f ? -32000.f : v > 32000.f ? 32000.f : v; return (int16_t)(v < 0.f ? v - .5f : v + .5f); }
static void ui_quad(int i, float x, float y, float w, float h, float u1, float v1, float u2, float v2, uint32_t rgba, int r)
{
    if (ui_c.n >= HUI_Q || w <= 0.f || h <= 0.f || !(rgba >> 24)) return;
    hui_q one, *q = &one; memset(q, 0, sizeof *q); const float k = ui_c.k; x += ui_c.ox; y += ui_c.oy;
    q->p[0] = ui_px(x * k); q->p[1] = ui_px(y * k); q->p[2] = ui_px((x + w) * k); q->p[3] = ui_px((y + h) * k);
    float tw = HSUI[i].w * 16.f, th = HSUI[i].h * 16.f;
    q->uv[0] = (uint16_t)(u1 * tw + .5f); q->uv[1] = (uint16_t)(v1 * th + .5f); q->uv[2] = (uint16_t)(u2 * tw + .5f); q->uv[3] = (uint16_t)(v2 * th + .5f);
    q->c = rgba; q->img = (uint8_t)i; q->r = (uint8_t)r;
    uint64_t v[3]; memcpy(v, q, 24); for (int j = 0; j < 3; j++) { ui_c.h = (ui_c.h ^ v[j]) * 1099511628211ull; ui_c.h ^= ui_c.h >> 29; }
    if (ui_c.w) ui_b.q[ui_c.n] = one;
    ui_c.n++;
}

#define RGBA(hex, a) (((hex) >> 16 & 255u) | ((hex) & 0xff00u) | ((hex) & 255u) << 16 | (uint32_t)(a) << 24)
#define C_CREAM 0xfff2d8u
#define C_SUB 0xcbbccbu
#define C_MINT 0x84e5c5u
#define C_CORAL 0xff7882u
#define C_DARK 0x221629u
#define C_ROW 0x1f1528u
static void ui_at(const ui_sp *s, float x, float y, float w, float h, float a, float b, float c, float d, uint32_t col)   /* a..d : part de l'image (0..1) */
{
    ui_quad(HI_ATLAS + s->pg, x, y, w, h, (s->x + s->w * a) / HSUI_AW, (s->y + s->h * b) / HSUI_AH, (s->x + s->w * c) / HSUI_AW, (s->y + s->h * d) / HSUI_AH, col, 0);
}
static void ui_sh(int i, float x, float y, float w, float h, uint32_t col) { ui_at(&UI_SH[i], x, y, w, h, 0, 0, 1, 1, col); }
static void ui_rect(float x, float y, float w, float h, uint32_t col) { ui_at(&UI_SH[SH_WHITE], x, y, w, h, .25f, .25f, .75f, .75f, col); }
static void ui_rr(float x, float y, float w, float h, float r, uint32_t col)   /* rectangle arrondi plein */
{
    const ui_sp *s = &UI_SH[SH_DISC];
    if (r * 2.f >= h - .01f) { r = h * .5f; ui_at(s, x, y, r, h, 0, 0, .5f, 1, col); ui_at(s, x + w - r, y, r, h, .5f, 0, 1, 1, col); ui_rect(x + r, y, w - 2 * r, h, col); return; }
    ui_at(s, x, y, r, r, 0, 0, .5f, .5f, col); ui_at(s, x + w - r, y, r, r, .5f, 0, 1, .5f, col);
    ui_at(s, x, y + h - r, r, r, 0, .5f, .5f, 1, col); ui_at(s, x + w - r, y + h - r, r, r, .5f, .5f, 1, 1, col);
    ui_rect(x + r, y, w - 2 * r, r, col); ui_rect(x, y + r, w, h - 2 * r, col); ui_rect(x + r, y + h - r, w - 2 * r, r, col);
}
static void ui_ring(int sh, float x, float y, float w, float h, float r, float t, uint32_t col)   /* contour arrondi */
{
    const ui_sp *s = &UI_SH[sh];
    ui_at(s, x, y, r, r, 0, 0, .5f, .5f, col); ui_at(s, x + w - r, y, r, r, .5f, 0, 1, .5f, col);
    ui_at(s, x, y + h - r, r, r, 0, .5f, .5f, 1, col); ui_at(s, x + w - r, y + h - r, r, r, .5f, .5f, 1, 1, col);
    ui_rect(x + r, y, w - 2 * r, t, col); ui_rect(x + r, y + h - t, w - 2 * r, t, col);
    ui_rect(x, y + r, t, h - 2 * r, col); ui_rect(x + w - t, y + r, t, h - 2 * r, col);
}
static float ui_sw(int id) { return UI_STR[id].adv / (16.f * HSUI_K); }
static void ui_s(int id, float x, float y, int al, uint32_t col)   /* texte pret ; y = milieu des capitales ; al 0 gauche, 1 centre, 2 droite */
{
    const ui_sp *s = &UI_STR[id]; float w = ui_sw(id);
    ui_at(s, x - (al == 1 ? w * .5f : al == 2 ? w : 0.f), y + s->oy / HSUI_K, s->w / HSUI_K, s->h / HSUI_K, 0, 0, 1, 1, col);
}
static float ui_num(int f, const char *t, float x, float y, int al, uint32_t col)
{
    float w = 0.f; const ui_sp *g[24]; int n = 0;
    for (; *t && n < 24; t++) { int k = 0; while (UI_DIG[k] && UI_DIG[k] != *t) k++; if (!UI_DIG[k]) continue; g[n] = &UI_GL[f][k]; w += g[n++]->adv / (16.f * HSUI_K); }
    x -= al == 1 ? w * .5f : al == 2 ? w : 0.f;
    for (int i = 0; i < n; i++) { if (g[i]->w) ui_at(g[i], x, y + g[i]->oy / HSUI_K, g[i]->w / HSUI_K, g[i]->h / HSUI_K, 0, 0, 1, 1, col); x += g[i]->adv / (16.f * HSUI_K); }
    return w;
}
static void ui_money(char *d, int v)    /* 1 000 000 $ */
{
    char t[16]; int n = 0, k = 0, neg = v < 0; if (neg) v = -v;
    do { if (n % 4 == 3) t[n++] = ' '; t[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 14);
    if (neg) d[k++] = '-';
    while (n) d[k++] = t[--n];
    d[k++] = ' '; d[k++] = '$'; d[k] = 0;
}
static void ui_dist(char *d, float m)
{
    int k = 0; if (m < 1000.f) { hs_num(d, &k, (int)(m / 10.f + .5f) * 10, 16); hs_cat(d, &k, " m", 16); return; }
    int h = (int)(m / 100.f + .5f); hs_num(d, &k, h / 10, 16); d[k++] = ','; d[k++] = (char)('0' + h % 10); d[k] = 0; hs_cat(d, &k, " km", 16);
}

/* ---- etat et navigation ---- */
enum { UV_GRID, UV_HOME, UV_BUY, UV_SELL, UV_KEYS };
static volatile int ui_on, ui_ready;    /* page demandee ; page ou app affichee */
static volatile int sp_on;              /* app telephone ouverte (carte a droite) */
static volatile uint32_t ui_ev;         /* appuis (crochet manette -> thread script) */
static int ui_tab, ui_view, ui_zone, ui_sel, ui_btn, ui_filt, ui_sort, ui_home, ui_buying, ui_msg, ui_warpall, ui_stick = 1, ui_fresh;
static uint32_t ui_pins; static uint64_t ui_msgt, ui_poll;
static int ui_ls[HS_N], ui_n, ui_cash; static float ui_d[HS_N];
#ifndef HSUI_WARP                       /* teleport du menu CHAMPION (attend le sol) si le fil du menu le fournit */
#define HSUI_WARP(i) hs_do(i, 2)
#endif
static volatile uint32_t ui_btns_raw;   /* manette lue par la page : CHS->btn est vide pour les autres pendant ce temps */
#define N_NEW_WAYPOINT 0x71165a0ull     /* _SET_NEW_WAYPOINT_AT_COORD (x, y, z, int) argc 4 */
static int ui_price(int i) { return f_hs_free ? 0 : HS[i].price; }
static int ui_owned(int i) { return (int)(hs_own >> i & 1); }
static void ui_say(int id) { ui_msg = id + 1; ui_msgt = IMP.proc_time() + 3500000; }
static void ui_list(void)
{
    int fi = sp_on ? 0 : ui_filt, so = sp_on ? 4 : ui_sort;   /* telephone : la plus proche d'abord, comme le mod */
    ui_n = 0;
    for (int i = 0; i < HS_N; i++) {
        if (ui_tab == 1 ? !ui_owned(i) : ui_owned(i)) continue;
        if (fi == 1 && !(ui_pins >> i & 1)) continue;
        if (fi == 2 && ui_tab == 0 && ui_price(i) > ui_cash) continue;
        int k = ui_n++;
        for (; k > 0; k--) {
            int j = ui_ls[k - 1];
            int gt = so == 1 ? HS[j].price > HS[i].price : so == 2 ? HS[j].price < HS[i].price : so == 3 ? UI_RANK[j] > UI_RANK[i] : so == 4 ? ui_d[j] > ui_d[i] : 0;
            if (!gt) break;
            ui_ls[k] = j;
        }
        ui_ls[k] = i;
    }
    if (ui_sel >= ui_n) ui_sel = ui_n ? ui_n - 1 : 0;
}
enum { UB_BUY, UB_WARP, UB_MAP, UB_PIN, UB_SELL };
static int ui_btns(int *b)              /* boutons de la fiche */
{
    int n = 0, o = ui_owned(ui_home);
    if (!o) b[n++] = UB_BUY;
    if (o || ui_warpall) b[n++] = UB_WARP;
    b[n++] = UB_MAP; b[n++] = UB_PIN;
    if (o) b[n++] = UB_SELL;
    return n;
}
static void ui_close(void) { ui_on = 0; sp_on = 0; }
static void ui_reset(int tab) { ui_tab = tab; ui_view = UV_GRID; ui_zone = 2; ui_sel = ui_btn = 0; ui_ready = 0; ui_ev = 0; ui_poll = 0; ui_msg = 0; ui_fresh = 1; }
static void ui_open(int tab) { if (ui_on) return; sp_on = 0; ui_reset(tab); ui_on = 1; }
static int ui_setv(int k) { return k == 0 ? f_hs_free : k == 1 ? ui_warpall : ui_stick; }
static void ui_toggle(int k) { if (k == 0) f_hs_free ^= 1; else if (k == 1) ui_warpall ^= 1; else ui_stick ^= 1; }
static void ui_back(void)
{
    if (ui_view == UV_BUY || ui_view == UV_SELL) { ui_view = UV_HOME; ui_btn = 0; }
    else if (ui_view == UV_KEYS) { ui_view = UV_HOME; ui_btn = 0; }
    else if (ui_view == UV_HOME) { ui_view = UV_GRID; ui_zone = 2; }
    else ui_close();
}
static void ui_settab(int t) { ui_tab = (t + 3) % 3; ui_view = UV_GRID; ui_sel = 0; if (ui_tab == 2 && ui_zone == 1) ui_zone = 2; }
static void ui_nav(uint32_t e)
{
    if (e & 0x2000) { ui_back(); return; }
    if (ui_view == UV_GRID) {
        if (e & 0x400) ui_settab(ui_tab - 1);
        if (e & 0x8800) ui_settab(ui_tab + 1);     /* R1 ou carre, comme X sur PC */
        int lr = e & 0x20 ? 1 : e & 0x80 ? -1 : 0;
        ui_list();
        if (ui_tab == 2) {                          /* reglages */
            if (ui_zone == 0) { if (lr) ui_settab(ui_tab + lr); if (e & 0x4040) ui_zone = 2; return; }
            if (e & 0x10) { if (ui_sel) ui_sel--; else ui_zone = 0; }
            if ((e & 0x40) && ui_sel < 2) ui_sel++;
            if (lr || (e & 0x4000)) ui_toggle(ui_sel);
            return;
        }
        if (ui_zone == 0) { if (lr) ui_settab(ui_tab + lr); if (e & 0x4040) ui_zone = ui_n ? 2 : 1; return; }
        if (ui_zone == 1) {
            if (lr) ui_btn = ui_btn ? 0 : 1;
            if (e & 0x4000) { if (!ui_btn) ui_filt = (ui_filt + 1) % 3; else ui_sort = (ui_sort + 1) % 5; ui_sel = 0; ui_list(); }
            if (e & 0x10) ui_zone = 0;
            if ((e & 0x40) && ui_n) ui_zone = 2;
            return;
        }
        if (lr && ui_n) ui_sel = (ui_sel + lr + ui_n) % ui_n;
        if (e & 0x10) { if (ui_sel >= 2) ui_sel -= 2; else { ui_zone = 1; ui_btn = 0; } }   /* grille de 2 */
        if ((e & 0x40) && ui_sel + 2 < ui_n) ui_sel += 2;
        if ((e & 0x4000) && ui_n) { ui_home = ui_ls[ui_sel]; ui_view = UV_HOME; ui_btn = 0; }
        return;
    }
    if (ui_view == UV_KEYS) { if (e & 0x4000) ui_back(); return; }
    if (ui_view != UV_HOME) {                       /* achat / vente : Annuler choisi au depart, comme sur PC */
        if (ui_buying) return;
        if (e & 0xf0) ui_btn ^= 1;
        if (!(e & 0x4000)) return;
        if (!ui_btn) { ui_back(); return; }
        if (ui_view == UV_SELL) { hs_do(ui_home, 3); ui_view = UV_GRID; ui_zone = 2; return; }
        if (ui_cash < ui_price(ui_home)) { ui_say(S_NOFUND); return; }
        hs_do(ui_home, 1); ui_buying = 1;
        return;
    }
    int b[5], n = ui_btns(b);
    if (e & 0xc0) ui_btn = (ui_btn + 1) % n;
    if (e & 0x30) ui_btn = (ui_btn + n - 1) % n;
    if (!(e & 0x4000)) return;
    switch (b[ui_btn < n ? ui_btn : 0]) {
    case UB_BUY: ui_view = UV_BUY; ui_btn = 0; break;
    case UB_SELL: ui_view = UV_SELL; ui_btn = 0; break;
    case UB_PIN: ui_pins ^= 1u << ui_home; break;
    case UB_WARP: { int h = ui_home; ui_close(); HSUI_WARP(h); break; }
    case UB_MAP: { memset(g_na, 0, sizeof g_na); memset(g_nr, 0, sizeof g_nr); memcpy(g_na, &HS[ui_home].x, 4); memcpy(g_na + 8, &HS[ui_home].y, 4); memcpy(g_na + 16, &HS[ui_home].z, 4); ncall(N_NEW_WAYPOINT, 4); ui_say(S_MAPOK); break; }
    }
}

/* ---- pages (800 x 976 unites = 1200 x 1464 pixels) ---- */
#define PGW 800.f
#define PGH 976.f
static void ui_key(int sh, float x, float y, int label, uint32_t c)   /* touche + libelle */
{
    ui_ring(SH_RING6, x, y - 13, 26, 26, 6, 1, RGBA(C_SUB, 150)); ui_sh(sh, x + 6, y - 7, 14, 14, RGBA(c, 255)); ui_s(label, x + 34, y, 0, RGBA(C_SUB, 255));
}
static void ui_button(float x, float y, float w, float h, int id, int on, int main)
{
    if (on) ui_rr(x, y, w, h, 6, RGBA(C_CORAL, 255)); else { ui_rr(x, y, w, h, 6, RGBA(C_ROW, main ? 230 : 190)); ui_ring(SH_RING6, x, y, w, h, 6, 1, RGBA(C_CREAM, main ? 120 : 60)); }
    ui_s(id, x + w * .5f, y + h * .5f, 1, on ? RGBA(C_DARK, 255) : RGBA(C_CREAM, 255));
}
static void ui_kv(float x, float y, float w, int k, const char *v, uint32_t c) { ui_s(k, x, y, 0, RGBA(C_SUB, 255)); ui_num(UF_B, v, x + w, y, 2, RGBA(c, 255)); }
static void ui_img(int i, float x, float y, float w, float h, float a) { ui_quad(i, x, y, w, h, 0, 0, 1, 1, RGBA(0xffffff, (int)(a * 255.f)), 0); }
static void ui_card(int i, float x, float y, int on)
{
    const float w = 354, h = 310; char t[24];
    ui_rr(x, y, w, h, 8, RGBA(on ? 0x372338 : C_ROW, 255));   /* pleins : sinon chaque pixel de la photo change avec la selection (300 ms d'envoi) */
    ui_img(HI_CARD + i, x + 6, y + 6, 342, 195.6f, 1.f);
    ui_s(S_N0 + i, x + 18, y + 223, 0, RGBA(C_CREAM, 255));
    if (ui_pins >> i & 1) ui_sh(SH_STAR, x + w - 34, y + 215, 16, 16, RGBA(C_CORAL, 255));
    if (ui_owned(i)) ui_s(S_OWNED, x + 18, y + 249, 0, RGBA(C_MINT, 255));
    else if (!ui_price(i)) ui_s(S_FREE, x + 18, y + 249, 0, RGBA(C_MINT, 255));
    else { ui_money(t, ui_price(i)); ui_num(UF_B, t, x + 18, y + 249, 0, RGBA(C_MINT, 255)); }
    ui_dist(t, ui_d[i]); ui_num(UF_R, t, x + w - 18, y + 249, 2, RGBA(C_SUB, 255));
    if (on) { ui_rr(x + 12, y + 266, w - 24, 33, 6, RGBA(C_CORAL, 255)); ui_s(S_VIEW, x + w * .5f, y + 282, 1, RGBA(C_DARK, 255)); ui_ring(SH_RINGS8, x, y, w, h, 8, 2, RGBA(C_CORAL, 255)); }
    else ui_s(S_VIEW, x + w * .5f, y + 282, 1, RGBA(C_SUB, 170));
}
static void ui_set(float y, int k, int on)
{
    ui_rr(40, y, 720, 62, 8, RGBA(on ? 0x372338 : C_ROW, 255));
    if (on) ui_ring(SH_RINGS8, 40, y, 720, 62, 8, 2, RGBA(C_CORAL, 255));
    static const uint8_t L[3][2] = { { S_S_FREE, S_S_FREE2 }, { S_S_WARP, S_S_WARP2 }, { S_S_STICK, S_S_STICK2 } };
    int v = ui_setv(k);
    ui_s(L[k][0], 62, y + 18, 0, RGBA(C_CREAM, 255)); ui_s(L[k][1], 62, y + 44, 0, RGBA(C_SUB, 255));
    if (v) ui_rr(582, y + 11, 156, 40, 20, RGBA(C_MINT, 255)); else ui_ring(SH_RING20, 582, y + 11, 156, 40, 20, 1, RGBA(C_CREAM, 200));
    ui_s(v ? S_ON : S_OFF, 660, y + 31, 1, v ? RGBA(C_DARK, 255) : RGBA(C_CREAM, 255));
}
static void ui_page(void)
{
    char t[24];
    ui_quad(HI_BG, 0, 0, PGW, PGH, .27f, 0, .73f, 1, RGBA(0xffffff, 255), 36);   /* milieu du fond : la maison */
    ui_s(S_LOGO, 40, 48, 0, RGBA(C_CREAM, 255));
    ui_money(t, ui_cash); ui_num(UF_B, t, 760, 48, 2, RGBA(C_CREAM, 255));
    static const uint8_t TB[3] = { S_T_LIST, S_T_MINE, S_T_SET }; float x = 58;
    for (int i = 0; i < 3; i++) {
        float w = ui_sw(TB[i]); ui_s(TB[i], x, 100, 0, RGBA(i == ui_tab ? C_CREAM : C_SUB, 255));
        if (i == ui_tab) { ui_rect(x - 18, 121, w + 36, 3, RGBA(C_CORAL, 255)); if (ui_view == UV_GRID && ui_zone == 0) ui_ring(SH_RINGS8, x - 18, 79, w + 36, 44, 8, 2, RGBA(C_CORAL, 255)); }
        x += w + 56;
    }
    ui_ring(SH_RING6, 652, 87, 26, 26, 6, 1, RGBA(C_SUB, 200)); ui_sh(SH_CIRC, 658, 93, 14, 14, RGBA(C_CORAL, 255)); ui_s(S_RESUME, 760, 100, 2, RGBA(C_SUB, 255));

    if (ui_view == UV_GRID && ui_tab == 2) {
        ui_s(S_H_SET, 40, 172, 0, RGBA(C_CREAM, 255)); ui_s(S_H_PROP, 40, 232, 0, RGBA(C_CORAL, 255));
        for (int k = 0; k < 3; k++) ui_set(258 + 72.f * k, k, ui_zone == 2 && ui_sel == k);
    } else if (ui_view == UV_GRID) {
        ui_s(ui_tab ? S_H_MINE : S_H_LIST, 40, 168, 0, RGBA(C_CREAM, 255));
        int f = S_F_ALL + ui_filt, o = S_O_CAT + ui_sort; float wo = ui_sw(o) + 36, wf = ui_sw(f) + 36, xo = 760 - wo, xf = xo - 12 - wf;
        for (int k = 0; k < 2; k++) {
            float bx = k ? xo : xf, bw = k ? wo : wf; int on = ui_zone == 1 && ui_btn == k;
            ui_rr(bx, 150, bw, 36, 6, RGBA(on ? 0x4a2a40 : C_ROW, 255)); ui_ring(SH_RING6, bx, 150, bw, 36, 6, on ? 2 : 1, on ? RGBA(C_CORAL, 255) : RGBA(C_CREAM, 60)); ui_s(k ? o : f, bx + 18, 168, 0, RGBA(C_CREAM, 255));
        }
        if (!ui_n) { ui_sh(SH_HOUSE, 365, 420, 70, 60, RGBA(C_SUB, 90)); ui_s(ui_filt ? S_E_FILT : ui_tab ? S_E_MINE : S_E_SALE, 400, 516, 1, RGBA(C_CREAM, 255)); }
        int p = ui_sel / 4 * 4;
        for (int k = 0; k < 4 && p + k < ui_n; k++) ui_card(ui_ls[p + k], 40 + 366.f * (k & 1), 206 + 322.f * (k >> 1), ui_zone == 2 && ui_sel == p + k);
        if (ui_n > 4) {
            int k = 0; hs_num(t, &k, ui_sel + 1, 24); hs_cat(t, &k, " / ", 24); hs_num(t, &k, ui_n, 24);
            ui_sh(SH_CHEVL, 344, 858, 12, 16, RGBA(C_SUB, 255)); ui_num(UF_M, t, 400, 866, 1, RGBA(C_CREAM, 255)); ui_sh(SH_CHEVR, 444, 858, 12, 16, RGBA(C_SUB, 255));
        }
    } else {
        int i = ui_home, b[5], n = ui_btns(b);
        if (ui_view == UV_KEYS) {
            ui_img(HI_KEYS, 210, 160, 380, 380, 1.f);
            ui_s(S_H_KEYS, 400, 596, 1, RGBA(C_CREAM, 255)); ui_s(S_D0 + i, 400, 656, 1, RGBA(C_CORAL, 255)); ui_s(S_KEYNOTE, 400, 702, 1, RGBA(C_SUB, 255));
            ui_button(250, 746, 300, 48, S_OK, 1, 1);
        } else {
            ui_img(HI_BIG + i, 40, 142, 720, 405, 1.f);
            ui_s(ui_view == UV_BUY ? S_H_REV : ui_view == UV_SELL ? S_H_SELL : S_D0 + i, 40, 582, 0, RGBA(C_CREAM, 255));
            float y = 620;
            if (ui_view != UV_HOME) { ui_s(S_N0 + i, 40, 626, 0, RGBA(C_CORAL, 255)); y = 658; }
            if (ui_view == UV_HOME) {
                ui_s(S_STATE, 40, y, 0, RGBA(C_SUB, 255)); ui_s(ui_owned(i) ? S_OWNED : S_SALE, 760, y, 2, RGBA(C_MINT, 255)); y += 28;
                ui_dist(t, ui_d[i]); ui_kv(40, y, 720, S_DISTL, t, C_CREAM); y += 28;
            }
            if (ui_view != UV_SELL) {
                int pr = ui_price(i); ui_money(t, pr); ui_kv(40, y, 720, S_PRICE, t, C_CREAM); y += 28;
                if (ui_view == UV_BUY) {
                    ui_money(t, ui_cash); ui_kv(40, y, 720, S_HAVE, t, C_CREAM); y += 18; ui_rect(40, y, 720, 1, RGBA(C_CREAM, 50)); y += 20;
                    int l = ui_cash - pr; ui_money(t, l < 0 ? -l : l); ui_kv(40, y, 720, l < 0 ? S_NEED : S_LEFT, t, l < 0 ? C_CORAL : C_MINT); y += 28;
                    ui_s(S_PAYNOTE, 40, y, 0, RGBA(C_SUB, 200)); y += 22;
                }
            } else { ui_s(S_SELLNOTE, 40, y, 0, RGBA(C_SUB, 255)); y += 34; }
            if (ui_view == UV_HOME) {
                static const uint8_t L[5] = { S_BUY, S_WARP, S_MAP, S_PIN, S_SELL };
                y -= 4; for (int k = 0; k < n; k++, y += 47) ui_button(40, y, 720, 41, b[k] == UB_PIN && (ui_pins >> i & 1) ? S_UNPIN : L[b[k]], ui_btn == k, b[k] == UB_BUY);
            } else { ui_button(40, y, 720, 44, S_CANCEL, !ui_btn, 0); ui_button(40, y + 52, 720, 44, ui_view == UV_SELL ? S_CONFSELL : S_CONFIRM, ui_btn, 1); }
        }
    }
    if (ui_buying) ui_s(S_WAIT, 400, 896, 1, RGBA(C_MINT, 255));
    else if (ui_msg) ui_s(ui_msg - 1, 400, 896, 1, RGBA(ui_msg - 1 == S_NOFUND || ui_msg - 1 == S_REFUSED ? C_CORAL : C_MINT, 255));
    ui_ring(SH_RINGS8, 40, 912, 137, 44, 8, 1, RGBA(C_CREAM, 90)); ui_sh(SH_CHEVL, 53, 926, 12, 16, RGBA(C_CREAM, 255)); ui_s(S_BACK, 73, 934, 0, RGBA(C_CREAM, 255)); ui_sh(SH_CIRC, 145, 924, 20, 20, RGBA(C_CORAL, 255));
    ui_key(SH_DPAD, 262, 934, S_K_NAV, C_CREAM); ui_key(SH_CROSS, 392, 934, S_K_OK, 0x8fb4ffu);
    ui_ring(SH_RING6, 620, 921, 34, 26, 6, 1, RGBA(C_SUB, 150)); ui_s(S_L1, 637, 934, 1, RGBA(C_CREAM, 255)); ui_ring(SH_RING6, 660, 921, 34, 26, 6, 1, RGBA(C_SUB, 150)); ui_s(S_R1, 677, 934, 1, RGBA(C_CREAM, 255)); ui_s(S_K_TAB, 760, 934, 2, RGBA(C_SUB, 255));
}

#include "krm_hsph.h"

/* ---- branchements ---- */
static void hsui_tick(void)             /* dans feat_tick, apres home_tick */
{
    static uint64_t rep, t_on; static uint32_t ep; uint64_t now = IMP.proc_time();
    if (!IMP.hui_buf) { ui_b.magic = HUI_MAGIC; IMP.hui_size = sizeof ui_b; __atomic_store_n(&IMP.hui_buf, (uint64_t)(uintptr_t)&ui_b, __ATOMIC_RELEASE); }
    IMP.hui_pad = (uint32_t)(ui_on != 0) | (uint32_t)(sp_on & 3) << 1 | (uint32_t)(ui_vis != 0) << 3 | (uint32_t)(ui_view & 15) << 4 | (ui_b.fl_seq & 255) << 8 | (ui_diag & 255) << 16 | (uint32_t)(ui_b.busy != 0) << 24 | (uint32_t)(sp_hand != 0) << 25;   /* suivi, lu par le chargeur */
    if (CHS->open && (ui_on || sp_on)) ui_close();   /* menu CHAMPION ouvert par-dessus (L1 + Droite) : il prend la place */
    sp_tick();
    if (!ui_on && !sp_on) { ui_ready = 0; ui_buying = 0; ui_b.on = 0; return; }
    if (now - ui_poll > 400000) {
        ui_poll = now; ui_cash = hs_cash(hs_inventory()); if (ui_cash < 0) ui_cash = 0;
        if (ui_fresh) { ent_t ped = player_ped(); float p[3];   /* distances prises a l'ouverture : rien ne bouge sous le doigt */
            if (ent_ok(&ped)) { ui_fresh = 0; ent_coords(&ped, p); for (int i = 0; i < HS_N; i++) { float x = HS[i].x - p[0], y = HS[i].y - p[1]; ui_d[i] = k_sqrtf(x * x + y * y); } } }
    }
    if (ui_msg && now > ui_msgt) ui_msg = 0;
    if (ui_buying && !f_hs_buy) { ui_buying = 0; if (ui_owned(ui_home)) { ui_view = UV_KEYS; ui_poll = 0; } else ui_say(S_REFUSED); }
    if (ui_ready) {
        uint32_t e = __atomic_exchange_n(&ui_ev, 0, __ATOMIC_ACQ_REL), h = ui_btns_raw & 0xf0u;   /* fleches tenues : repetition */
        if (e & 0xf0) rep = now + 380000; else if (h && now > rep) { e |= h; rep = now + 130000; }
        if (e) { if (ui_on) ui_nav(e); else sp_nav(e); }
        if (!ui_on && !sp_on) { ui_ready = 0; ui_b.on = 0; return; }
    }
    ui_list();
    if (ui_on) ui_put(ui_page, HUI_W / PGW, 0, 0); else ui_put(sp_page, SP_K, HUI_W / SP_K - PW - 12, 12);
    if (!ui_b.on) { if (!++ep) ep = 1; ui_b.err = 0; t_on = now; ui_diag = 1; __atomic_store_n(&ui_b.on, ep, __ATOMIC_RELEASE); }
    if (!ui_ready) {
        if (ui_vis) { ui_ev = 0; ui_ready = 1; ui_diag = 3; }
        else if (!IMP.lpzst || ui_b.err || now - t_on > 5000000) {   /* le perso reste libre pendant ce temps */
            ui_diag = 0xe0 | (ui_b.err & 15); ui_close(); ui_b.on = 0;
            hs_msg(!IMP.lpzst ? "interface : il faut LPZ Framegen" : ui_b.err == 1 ? "interface absente : /data/krm/hsui_fr.bin" : "interface : pas de reponse", -1);
        }
    }
}
/* Dans le crochet image (lpz_step), apres ui_update. menu = panneau CHAMPION affiche ; k = image LPZ en cours (0 MihawkGen, 1 XRS).
 * 2 = page a montrer ; 1 = image encore a la page, le menu attend ; 0 = le menu fait comme avant. */
static int hsui_lz(int menu, int ok, uint64_t img, int k)
{
    static uint32_t cur, vis[2]; static uint64_t t_off; static int own;
    uint32_t on = menu ? 0 : ui_b.on;
    if (!on) {
        if (own) { own = 0; t_off = IMP.proc_time(); }
        ui_vis = 0; g_uf = 0; cur = 0; ui_b.img[0] = ui_b.img[1] = 0; vis[0] = vis[1] = 0;
        if (t_off && ui_b.busy && IMP.proc_time() - t_off < 300000) return 1;   /* le chargeur finit sa bande */
        t_off = 0; return menu && g_uidirty;
    }
    if (cur != on) { cur = on; own = 1; ui_vis = 0; g_uf = 0; g_uswap = (uint32_t)IMP.done; ui_b.img[0] = ui_b.img[1] = 0; vis[0] = vis[1] = 0; }
    if (!ok) return ui_vis ? 2 : 1;      /* LPZ change de mode un instant */
    if (ui_b.img[k] != img) { ui_b.img[k] = img; vis[k] = 0; }
    uint32_t f = __atomic_load_n(&ui_b.fl_seq, __ATOMIC_ACQUIRE);
    if (f != ui_b.fl_ack) {              /* lignes ecrites par le chargeur : rendues visibles au GPU */
        uint32_t j = ui_b.fl_k & 1; uint64_t a = ui_b.img[j];
        if (a) {
            if (IMP.fg_launch) { g_uf ^= 1; g_uswap = (uint32_t)IMP.done; }   /* page complete : montree d'un coup (deja visible au GPU, ui_relay) */
            else for (int b = 0; b < HUI_NB; b++) if (ui_b.fl[b >> 3] >> (b & 7) & 1)
                for (const char *p = (const char *)(uintptr_t)(a + (uint64_t)b * 8 * HUI_W * 4), *e = p + 8 * HUI_W * 4; p < e; p += 64) __asm__ volatile("clflushopt %0" :: "m"(*p));
            __asm__ volatile("sfence" ::: "memory");
            if (ui_b.done_on[j] == on) vis[j] = 1;
        }
        __atomic_store_n(&ui_b.fl_ack, f, __ATOMIC_RELEASE);
    }
    if (vis[k]) ui_vis = 1;
    return ui_vis ? 2 : 1;
}
static void hsui_menu(int kind)         /* lignes du menu CHAMPION (ch_state.ui_open) : 0 = page, 1 = app telephone ; menu ferme par l'appelant */
{
    if (kind) sp_open(); else ui_open(0);
}
static int hsui_pad(uint8_t *d)         /* debut de wheel_pad ; 1 = manette prise par la page, ne rien faire d'autre */
{
    static uint32_t prev, eat; static uint64_t t; static int done;
    uint32_t b = CHS->btn, pr = b & ~prev; prev = ui_btns_raw = b;
    if (CHS->open) { t = 0; return 0; }
    if (ui_stick && (b & 6u) == 6u) {   /* les deux sticks 0,8 s, comme sur PC */
        uint64_t now = IMP.proc_time(); if (!t) t = now;
        else if (!done && now - t > 800000) { done = 1; if (ui_on || sp_on) ui_close(); else ui_open(0); }
    } else { t = 0; if (!(b & 6u)) done = 0; }
    if (!ui_on && !sp_on && sp_hand && (pr & PAD_TOUCH)) { sp_open(); eat |= PAD_TOUCH; pr = 0; }
    if ((ui_on || sp_on) && !ui_ready) { eat = (eat | 6u) & b; *(uint32_t *)d &= ~eat; CHS->btn = b & ~6u; return 0; }   /* page en route : le perso reste libre */
    if (ui_on || sp_on) { __atomic_or_fetch(&ui_ev, pr, __ATOMIC_ACQ_REL); eat = b | 6u; }
    else { eat &= b; if (!eat) return 0; *(uint32_t *)d &= ~eat; return 0; }   /* apres fermeture : touches cachees jusqu'au relachement */
    *(uint32_t *)d = 0; d[8] = d[9] = 0; CHS->btn = 0; IMP.pad_held = 0;   /* noclip, nitro, rembobinage, double : rien ne part pendant la page */
    if (ui_on) d[4] = d[5] = d[6] = d[7] = 0x80;   /* telephone : on peut marcher en le tenant */
    return 1;
}
