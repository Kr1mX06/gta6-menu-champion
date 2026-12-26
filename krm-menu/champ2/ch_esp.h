/* ch_esp.h - traits et cadres sur les passants, page d'essais (notifications, sons, polices, icones, textures).
 * Meme calcul et memes adresses que l'ancien menu de Krimo (esp_world, esp_project, esp_line, g_nfReq) ; le code est a nous.
 * Tout ce qui se dessine avec le jeu passe par draw_pass, une fois par image du jeu (0xeab6fe8 = tampon en cours) : sinon ca clignote. */
#include "ch_tdata.h"
#define DR_CNT(ix) (0xc74abe0ull + (u64)(ix) * 0x7d08)   /* liste de dessin des scripts : 400 fiches de 0x50 octets, puis le compte */
#define DR_LST(ix) (0xc742ee0ull + (u64)(ix) * 0x7d08)
#define DR_ORG(ix) (0xc7528f0ull + (u64)(ix) * 0x410)    /* points d'accroche dans le monde : 32 fiches de 0x20, compte a +0x400 */
static int dr_ix, dr_org, dr_left; static float dr_ox, dr_oy;
static void dr_solid(float x, float y, float w, float h, float an, u32 rgb, int a)     /* rectangle uni : DRAW_BINK_MOVIE sans film, angle en radians */
{
    u32 n0 = G32(DR_CNT(dr_ix)); if (dr_left <= 0 || n0 >= 372) return; dr_left--;
    if (dr_org >= 0) { x -= dr_ox; y -= dr_oy; }
    NC(0x6f7f960ull, ~0ull, x, y, w, h, an, (int)(rgb >> 16 & 255), (int)(rgb >> 8 & 255), (int)(rgb & 255), a);
    if (dr_org >= 0 && G32(DR_CNT(dr_ix)) == n0 + 1) G32(DR_LST(dr_ix) + n0 * 0x50ull + 0x30) = (u32)dr_org;
}

/* ---- traits et cadres ---- */
static int f_esp, f_espl = 1, f_espb = 1, f_esph, f_espa, f_espd, c_espc, c_espo, c_espr = 100, c_espn = 25, c_espw = 2, esp_n;
static const char *const O_ESPC[] = { "Rouge", "Bleu", "Blanc", "Rouge près, bleu loin" }, *const O_ESPO[] = { "Bas de l'écran", "Milieu", "Haut" };
typedef struct { V3 r, u, f, p; float sx, sy; } esp_cam;
static int esp_view(esp_cam *c)                          /* camera de l'image affichee : l'autre tampon */
{
    const float *m = (const float *)(0xe0c8350ull + (u64)(dr_ix ^ 1) * 0x730); V3 *o[3] = { &c->r, &c->u, &c->f };
    for (int i = 0; i < 3; i++) { const float *q = m + 0x30 + i * 4; *o[i] = (V3){ q[0], q[1], q[2] }; float l = vlen(*o[i]); if (!(l > .5f && l < 2.f)) return 0; *o[i] = vmul(*o[i], 1.f / l); }
    c->p = (V3){ m[0x3c], m[0x3d], m[0x3e] }; c->sx = m[0x20]; c->sy = m[0x25]; return c->sx > .05f && c->sx < 50.f && c->sy > .05f && c->sy < 50.f;
}
static int esp_proj(const esp_cam *c, V3 q, float *x, float *y)
{
    V3 d = vsub(q, c->p); float z = vdot(d, c->f); if (!(z < -.2f)) return 0;
    *x = .5f - .5f * vdot(d, c->r) * c->sx / z; *y = .5f + .5f * vdot(d, c->u) * c->sy / z; return *x > -3.f && *x < 3.f && *y > -3.f && *y < 3.f;
}
static V3 esp_up(const u8 *e, float z) { V3 p = epos(e); const float *u = (const float *)(e + 0x60); float k = z * (1.f + u[3]); return (V3){ p.x + u[0] * k, p.y + u[1] * k, p.z + u[2] * k }; }
static void esp_line(float x0, float y0, float x1, float y1, u32 rgb, int a)
{
    float dx = x1 - x0, dy = y1 - y0, l = f_sqrt(dx * dx + dy * dy); if (!(l > .0005f && l < 4.f)) return; float ux = dx / l, uy = dy / l * .5625f;
    dr_solid((x0 + x1) * .5f, (y0 + y1) * .5f, l, (float)c_espw / 2160.f * f_sqrt(ux * ux + uy * uy), f_atan2(-dy, dx), rgb, a);
}
static void esp_draw(void)
{
    static u8 *l[40]; static float ld[40]; static const u32 RGB[3] = { 0xe22038, 0x3c78ff, 0xffffff }; esp_cam cam; esp_n = 0; if (!esp_view(&cam)) return;
    float R2 = (float)c_espr * (float)c_espr; int n = 0, mx = c_espn; const u8 *dead = GP(0xb4f6398ull); u32 i = 0;
    POOL(G_PEDP, e, i) {
        if (e == MEe) continue; u8 *m = *(u8 **)(e + 0x20); if (!m || (!f_espa && *(u32 *)(m + 0x264) != 0xf6a70676u)) continue;      /* 0xf6a70676 : humain */
        if (!f_espd && dead && (u8)(dead[*(u32 *)(e + 0x9c) & 0x1ffff] - 5) < 2) continue;
        V3 d = vsub(epos(e), MP); float q = vdot(d, d); if (!(q <= R2) || (n == mx && q >= ld[n - 1])) continue;
        int k = n < mx ? n++ : n - 1; for (; k > 0 && ld[k - 1] > q; k--) { ld[k] = ld[k - 1]; l[k] = l[k - 1]; } ld[k] = q; l[k] = e;
    }
    for (int k = 0; k < n; k++) {
        u8 *e = l[k]; float fx, fy, hx, hy, ox, oy; dr_org = -1; if (!esp_proj(&cam, esp_up(e, -1.f), &fx, &fy) || !esp_proj(&cam, esp_up(e, .9f), &hx, &hy)) continue;
        float y0 = fy < hy ? fy : hy, y1 = fy < hy ? hy : fy, w = (y1 - y0) * .22f * .5625f, xm = (fx + hx) * .5f; if (!(y1 - y0 > .001f)) continue; if (w < .0012f) w = .0012f; float x0 = xm - w, x1 = xm + w; if (x0 > 1.f || x1 < 0.f || y0 > 1.f || y1 < 0.f) continue;
        V3 p = epos(e); u32 no = G32(DR_ORG(dr_ix) + 0x400);  /* accroche au monde : le jeu replace le dessin avec la camera de l'image affichee */
        if (no < 26 && esp_proj(&cam, p, &ox, &oy)) { float *q = (float *)(DR_ORG(dr_ix) + no * 0x20ull); q[0] = p.x; q[1] = p.y; q[2] = p.z; q[3] = q[4] = q[5] = q[6] = q[7] = 0; G32(DR_ORG(dr_ix) + 0x400) = no + 1; dr_org = (int)no; dr_ox = ox; dr_oy = oy; }
        u32 c = c_espc < 3 ? RGB[c_espc] : ld[k] < 625.f ? RGB[0] : RGB[1]; float tx = (float)c_espw / 3840.f, ty = (float)c_espw / 2160.f; esp_n++;
        if (f_espl) esp_line(.5f, c_espo == 0 ? 1.f : c_espo == 1 ? .5f : 0.f, xm, c_espo == 2 ? y0 : y1, c, 170);
        if (f_espb) { float yc = (y0 + y1) * .5f; dr_solid(xm, y0, w * 2.f + tx, ty, 0.f, c, 255); dr_solid(xm, y1, w * 2.f + tx, ty, 0.f, c, 255); dr_solid(x0, yc, tx, y1 - y0, 0.f, c, 255); dr_solid(x1, yc, tx, y1 - y0, 0.f, c, 255); }
        if (f_esph) { H h = eh(e); int hp = NI(N_HP, h), mh = NI(N_MAXHP, h); if (mh > 0) { float v = f_clamp((float)hp / (float)mh, 0.f, 1.f), H_ = y1 - y0, bx = x0 - tx * 4.f; dr_solid(bx, (y0 + y1) * .5f, tx * 4.f, H_ + ty * 2.f, 0.f, 0x050d28, 200); if (v > .01f) dr_solid(bx, y1 - H_ * v * .5f, tx * 2.f, H_ * v, 0.f, v < .35f ? 0xe22038 : 0xffffff, 235); } }
    }
    dr_org = -1;
}

/* ---- notifications du jeu, avec notre texte ---- */
#define NF_UI 0xb3b1b18ull
static const char NF_T[] = "CHAMPION";
static void nf_do(int k)
{
    static u8 b[0xc0] __attribute__((aligned(32))); u8 *ui = GP(NF_UI); memset(b, 0, sizeof b); int no = 0;
#define NFP(o, v) (*(u64 *)(b + (o)) = (u64)(uintptr_t)(v))
#define NFG(kind, fn, hh, sec) (*(u32 *)(b + 0x2c) = (hh), *(u32 *)(b + 0x40) = (kind), *(float *)(b + 0x44) = (sec), FC(void, fn, u8 *, u8 *)(ui, b))
    if (k < 8 && (!ui || !G8(0xb3a9500ull))) { bad("Le jeu n'est pas prêt pour ça"); return; }
    switch (k) {
    case 0: FC(void, 0x5712040ull, u8 *, const char *)(ui, "Aide du menu CHAMPION ~BLIP_EMOJI_THUMBS_UP~~n~Touche ~INPUT_FRONTEND_ACCEPT~ ~b~bleu~s~, ~r~rouge~s~"); break;
    case 1: NFP(0x50, "Aide CHAMPION, 10 secondes ~BLIP_EMOJI_FIRE~"); NFG(4, 0x5712480ull, 0xede11bcfu, 10.f); break;
    case 2: FC(void, 0x5712b80ull, u8 *, const char *)(ui, "CHAMPION : un message dans le fil du jeu"); break;
    case 3: case 4: case 5: NFP(0, 0xa4fb3d0ull); NFP(0x10, 0xa4e36d0ull); b[0x7d] = 1; NFP(0x80, 0xfffffffull); NFP(0x90, NF_T); NFP(0xa0, "Deuxième ligne ~INPUT_FRONTEND_ACCEPT~ ~BLIP_EMOJI_FIRE~"); NFG(12, 0x5712bc0ull, k == 3 ? 0x33104e7cu : k == 4 ? 0xfdeccf42u : 0x9840eeb7u, 9.f); break;
    case 6: NFP(0x58, NF_T); NFP(0x60, "Message au milieu, avec notre texte"); NFG(1, 0x5711c60ull, 0u, 6.f); break;
    case 7: NFP(0x50, "Bannière CHAMPION"); *(u32 *)(b + 0x58) = 0x6ed20db5u; NFG(3, 0x5711eb0ull, 0u, 6.f); break;
    case 8: { u8 *q = GP(0xc71fce0ull); if (!q) { no = 1; break; } FC(void, 0x367a5c0ull, u8 *, const char *)(q, "Objectif CHAMPION : ~b~notre texte~s~ en bas"); NC(0x7162260ull, 0); break; }
    default: NC(0x7152620ull, 4); NC(0x7162180ull); break;
    }
    if (no) bad("Le jeu n'est pas prêt pour ça"); else snd(3);
}
static void nf_font(int i)
{
    static char t[128]; u8 *ui = GP(NF_UI); if (!ui || !G8(0xb3a9500ull)) { bad("Le jeu n'est pas prêt pour ça"); return; }
    t[0] = 0; scat(t, 128, "<font face=\"$font"); snum(t, 128, i); scat(t, 128, "\">Police "); snum(t, 128, i); scat(t, 128, " : CHAMPION 0123456789 éèàç</font>"); FC(void, 0x5712040ull, u8 *, const char *)(ui, t); snd(3);
}
static void snd_try(int i) { if (i >= 0 && i < NEL(D_TSND)) FC(void, 0x2312970ull, u64, u32, u32, u64, u64, float)(0xd12ad40ull, D_TSND[i].h, 0xc39b8368u, 0, 0, -100.f); }

/* ---- planches : icones de la carte et textures du jeu, a gauche de l'ecran, seulement quand leur page est ouverte ---- */
#define ICO_PP 40
#define TEX_PP 20
static int c_ico = 1, c_tdir, c_tsh = 1, sh_on; static u64 sh_dir; static u32 sh_fr;
static int tex_pages(int d) { return (D_TRNG[d][1] + TEX_PP - 1) / TEX_PP; }
static void sh_img(u64 d, u32 t, float x, float y, float w, float h) { if (dr_left <= 0 || G32(DR_CNT(dr_ix)) >= 372) return; dr_left--; NC(0x6f7f5f0ull, d, (u64)t, x, y, w, h, 0.f, 255, 255, 255, 255, 0.f, 0.f, 1.f, 1.f); }
static void sh_draw(void)
{
    if (sh_on == 1) {
        dr_solid(.335f, .5f, .62f, .84f, 0.f, 0x081436, 225); int s = (c_ico - 1) * ICO_PP;
        for (int k = 0; k < ICO_PP && s + k < NEL(D_TICO); k++) { float x = .067f + (float)(k % 8) * .0765f, y = .165f + (float)(k / 8) * .1675f; if (D_TICO[s + k][1]) sh_img(SPR_DICT, D_TICO[s + k][1], x, y, .045f, .08f); if (D_TICO[s + k][0]) sh_img(SPR_DICT, D_TICO[s + k][0], x, y, .045f, .08f); }
    } else if (sh_on == 2) {
        u64 d = D_TDIR[c_tdir]; if (sh_dir != d) { if (sh_dir) NC(0x71195b0ull, sh_dir); sh_dir = d; NC(0x71193b0ull, d); }
        dr_solid(.335f, .5f, .62f, .84f, 0.f, 0x081436, 225); sh_fr = g_fr; if (!NB(0x71194b0ull, d)) return; int s = D_TRNG[c_tdir][0] + (c_tsh - 1) * TEX_PP, e = D_TRNG[c_tdir][0] + D_TRNG[c_tdir][1];
        for (int k = 0; k < TEX_PP && s + k < e; k++) {
            float x = .092f + (float)(k % 5) * .1215f, y = .185f + (float)(k / 5) * .21f, w = D_TTEX[s + k].w, h = D_TTEX[s + k].t; if (w < 1.f || h < 1.f) w = h = 1.f; float q = w * .5625f > h * .5625f ? .1f / w : .1f / h; sh_img(d, D_TTEX[s + k].h, x, y, w * q, h * q * 1.7778f);
        }
    }
}
static void sh_tick(int pg_ico, int pg_tex)             /* la texture choisie est rendue au jeu 3 s apres la fermeture de la page */
{
    int pg = S.open ? g_st[g_sp].pg : -1; sh_on = pg == pg_ico ? 1 : pg == pg_tex ? 2 : 0;
    if (sh_dir && sh_on != 2 && g_fr - sh_fr > 180) { NC(0x71195b0ull, sh_dir); sh_dir = 0; }
}

#include "ch_fil.h"

/* ---- une fois par image du jeu ---- */
static int lua_hud;                                      /* un plugin Lua affiche quelque chose */
static u32 dr_seen = ~0u, dr_end; static u64 dr_t;
static int dr_want(void) { return rp_st || hk_see || f_esp || sh_on || (f_hung && f_hbars) || lua_hud; }
/* deja dessine dans cette image ? meme tampon et nos fiches toujours dans la liste (le jeu la vide a chaque image) */
static int dr_need(u32 ix, u64 t) { return dr_want() && ix < 2 && (ix != dr_seen || G32(DR_CNT(ix)) < dr_end || t - dr_t > 30000); }
static void lua_draw(void);
static void draw_pass(u32 ix, u64 t)
{
    dr_seen = ix; dr_t = t; dr_ix = (int)ix; dr_org = -1; dr_left = 300;
    hk_draw(); rp_draw(); hung_draw(); lua_draw(); if (sh_on) sh_draw(); else if (f_esp) esp_draw();
    dr_end = G32(DR_CNT(ix));
}
