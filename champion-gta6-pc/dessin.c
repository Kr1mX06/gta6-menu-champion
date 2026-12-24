/* dessin.c - relie le menu (menu/champ2.c) et son dessin (ui/krm_glass2.h), comme krm_rt2.c sur PS5 mais sans console. */
#include <string.h>
#include <stdlib.h>
#define KRM_FONT_FILE "krm_font2.h"
#define KRM_VISIBLE 10
#include "ui/krm_glass2.h"
#include "menu/ch_api.h"
#include "dessin.h"
extern volatile ch_state S;
void ch_script(void *c); int ch_pad(int h, void *data); const ch_viewd *ch_view(void);
_Static_assert(sizeof(krm_item) == 80, "krm_item != ch_item (menu/ch_menu.h)");
int menu_w, menu_h;
static uint32_t g_btn; static uint64_t g_us;
static krm_menu g_m; static krm_page g_cp[1]; static kg_anim g_an; static kg_ws g_ws; static void *g_film;
static uint64_t maintenant(void) { return g_us; }
static int manette(int h, void *d) { (void)h; uint8_t *p = d; memcpy(p, &g_btn, 4); p[4] = p[5] = p[6] = p[7] = 128; p[8] = p[9] = 0; return 0; }
void menu_init(void)
{
    menu_w = KG_W; menu_h = KG_H; g_film = (void *)(((uintptr_t)calloc(1, KV_BUFSZ + 64) + 63) & ~(uintptr_t)63);
    g_kfilm = 1; S.real_pad = manette; S.now = maintenant;
}
static uint32_t lire(void *c, int X, int Y) { uint32_t p = ((const uint32_t *)c)[Y * KG_W + X]; return kg_c10(p >> 16 & 255) | kg_c10(p >> 8 & 255) << 10 | kg_c10(p & 255) << 20; }
static void ecrire(void *c, int X, int Y, int n, const uint16_t *px)
{
    if (Y < 0 || Y >= KG_H) return;
    uint32_t *d = (uint32_t *)c + Y * KG_W + X;
    for (int i = 0; i < n; i++, px += 4) {
        uint32_t a = px[3] > 1024 ? 1024 : px[3], v[3];
        for (int k = 0; k < 3; k++) { v[k] = (uint32_t)(px[k] >> 2) + (((d[i] >> (16 - 8 * k) & 255) * (1024 - a)) >> 10); if (v[k] > 255) v[k] = 255; }
        d[i] = v[0] << 16 | v[1] << 8 | v[2];
    }
}
static void ecrire_film(void *c, int X, int Y, int n, const uint16_t *px)   /* bandeau : opaque */
{
    if (Y < 0 || Y >= KG_H) return;
    uint32_t *d = (uint32_t *)c + Y * KG_W + X;
    for (int i = 0; i < n; i++, px += 4) { uint32_t v[3]; for (int k = 0; k < 3; k++) v[k] = px[k] > 1023 ? 255 : px[k] >> 2; d[i] = v[0] << 16 | v[1] << 8 | v[2]; }
}
int menu_tour(uint32_t boutons, uint64_t us, const uint32_t *fond, uint32_t *img)
{
    static int key = -1; static uint64_t avant; uint8_t pad[128] = { 0 };
    float dt = avant ? (float)(us - avant) * 1e-6f : 0.f; if (dt > .1f) dt = .1f; avant = us;
    g_us = us; g_btn = boutons; ch_pad(0, pad); ch_script(0);
    const ch_viewd *v = ch_view(); g_m.open = v->open;
    if (!v->open) { g_an.init = 0; key = -1; return 0; }
    int k = v->cat << 16 ^ (int)((uintptr_t)v->crumb & 0xffff), neuf = !g_an.init;
    if (k != key) { key = k; if (g_an.init) g_an.sel_y = -1e6f; }
    g_cp[0].title = v->crumb ? v->crumb : v->cat_name; g_cp[0].it = (const krm_item *)v->it; g_cp[0].n = v->n;
    g_m.pages = g_cp; g_m.npages = g_m.ntabs = 1; g_m.page = 0; g_m.sp = 1; g_m.sel[0] = v->sel; g_m.top[0] = v->top; g_m.note = v->note;
    g_kx = (kg_ext){ v->ncat, v->cat, v->icons, v->cat_name, v->crumb, v->help, v->status, v->theme, v->hour, v->stars, v->rain };
    g_an.dt = neuf ? 0.f : dt; g_kfilm = !S.film_off;
    if (!kg_prepare(&g_m, &g_an, (float)(us % 600000000ull) * 1e-6f, lire, (void *)(uintptr_t)fond)) return 1;
    memcpy(img, fond, (size_t)KG_W * KG_H * 4);
    kg_rows(&g_ws, 0, 1, 0, ecrire, img);
    if (g_kfilm) { kv_tick(g_film, neuf ? 0.f : dt, neuf, g_kx.cat, g_m.sel[0]); kv_draw(&g_ws, g_film, ecrire_film, img); }
    return 1;
}
