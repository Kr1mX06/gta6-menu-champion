/* krm_hsph.h - app Homestead du telephone (inclus par krm_hsui.h, rien d'autre a brancher). Pages et ordre : app de Homestead 0.3.0.
 * Affichee en carte a droite de l'ecran, dans l'image LPZ. La pose sur l'ecran du telephone demandait des images du jeu : retiree. */
#define N_PHONE_MODEL 0x7014de0ull      /* _GET_MOBILE_PHONE_MODEL_FOR_PED (ped) -> u32 */
#define N_PHONE_ACTIVE 0x7016b70ull     /* _IS_PED_MOBILE_PHONE_ACTIVE (ped) -> bool */
#define N_HAND_R 0x6f6ec10ull           /* _GET_ENTITY_ATTACHED_TO_PED_RIGHT_HAND (ped) -> ent */
#define N_HAND_L 0x6f6e390ull
#define N_ENT_MODEL 0x6f5c1a0ull        /* GET_ENTITY_MODEL (ent) -> u32 */
#define PW 460.f
#define PH 804.f
#define SP_K (HUI_H / (PH + 24.f))      /* carte en pleine hauteur */
#define PAD_TOUCH 0x100000u
static volatile int sp_hand;            /* telephone tenu en main */

static uint32_t sp_u32(uint64_t fn, uint32_t argc) { memset(g_nr, 0, sizeof g_nr); ncall(fn, argc); uint32_t r; memcpy(&r, g_nr, 4); return r; }
static int sp_valid(const ent_t *e) { return ent_ok(e) && leo_ent(e) != 0; }
static void sp_find(void)               /* telephone tenu en main ? */
{
    ent_t ped = player_ped(); sp_hand = 0;
    if (!ent_ok(&ped)) return;
    arg_ent(&ped); if (!(sp_u32(N_PHONE_ACTIVE, 2) & 0xff)) return;
    arg_ent(&ped); uint32_t m = sp_u32(N_PHONE_MODEL, 2); if (!m) return;
    for (int k = 0; k < 2; k++) {
        ent_t e; arg_ent(&ped); ncall(k ? N_HAND_L : N_HAND_R, 2); memcpy(&e, g_nr, 16);
        if (!sp_valid(&e)) continue;
        arg_ent(&e); if (sp_u32(N_ENT_MODEL, 2) == m) { sp_hand = 1; return; }
    }
}
static void sp_tick(void)               /* 4 fois par seconde : telephone en main ? range = l'app se ferme */
{
    static uint64_t t; static int byhand; uint64_t now = IMP.proc_time();
    if (now - t < 250000) return;
    t = now; sp_find();
    if (!sp_on) byhand = 0; else if (sp_hand) byhand = 1; else if (byhand) sp_on = byhand = 0;
}
static void sp_open(void)               /* pave tactile, ou menu CHAMPION */
{
    if (sp_on || ui_on) return;
    ui_reset(1); sp_on = 1;
}
static const uint8_t SP_TAB[3] = { 1, 0, 2 };   /* Mes maisons, Annonces, Reglages (ordre du mod) */
static void sp_nav(uint32_t e)
{
    if (ui_view != UV_GRID) { ui_nav(e); if (ui_view == UV_GRID && ui_sel < 0) ui_sel = 0; return; }
    if (e & 0x2000) { sp_on = 0; return; }
    int p = ui_tab == 1 ? 0 : ui_tab == 0 ? 1 : 2, d = e & (0x20 | 0x800) ? 1 : e & (0x80 | 0x400) ? -1 : 0;
    if (d) { p += d; if (p >= 0 && p < 3) { ui_tab = SP_TAB[p]; ui_sel = 0; } return; }
    if (ui_tab == 2) {
        if ((e & 0x10) && ui_sel) ui_sel--;
        if ((e & 0x40) && ui_sel < 2) ui_sel++;
        if (e & 0x4000) ui_toggle(ui_sel);
        return;
    }
    ui_list(); if (!ui_n) return;
    if (e & 0x10) ui_sel = (ui_sel + ui_n - 1) % ui_n;
    if (e & 0x40) ui_sel = (ui_sel + 1) % ui_n;
    if (e & 0x4000) { ui_home = ui_ls[ui_sel]; ui_view = UV_HOME; ui_btn = 0; }
}
static void sp_icon(float x, float y, float s) { ui_rr(x, y, s, s, s * .23f, RGBA(0x6b2f8f, 255)); ui_sh(SH_GRAD, x, y, s, s, RGBA(0xff8a3c, 255)); ui_s(S_APPH, x + s * .5f, y + s * .5f, 1, RGBA(C_CREAM, 255)); }
static void sp_price(int i, float x, float y, int al)
{
    char t[24]; if (ui_owned(i)) ui_s(S_OWNED, x, y, al, RGBA(C_MINT, 255)); else if (!ui_price(i)) ui_s(S_FREE, x, y, al, RGBA(C_MINT, 255));
    else { ui_money(t, ui_price(i)); ui_num(UF_B, t, x, y, al, RGBA(C_MINT, 255)); }
}
static void sp_page(void)
{
    char t[24]; const float X = 24, W = PW - 48;
    ui_rr(-8, -8, PW + 16, PH + 16, 30, RGBA(0x0d0911, 255)); ui_rr(0, 0, PW, PH, 24, RGBA(0x27192d, 255));
    sp_icon(X, 52, 44); ui_s(S_LOGO, X + 58, 74, 0, RGBA(C_CREAM, 255)); ui_money(t, ui_cash); ui_num(UF_B, t, X + W, 74, 2, RGBA(C_CREAM, 255));
    float y = 116;
    if (ui_view == UV_GRID) {
        static const uint8_t I[3] = { SH_HOUSE, SH_TAG, SH_GEAR }, N[3] = { S_T_MINE, S_T_LIST, S_T_SET };
        for (int k = 0; k < 3; k++) {
            int on = SP_TAB[k] == ui_tab; float x = X + k * (W + 8) / 3.f, w = (W - 16) / 3.f;
            ui_rr(x, y, w, 46, 10, on ? RGBA(C_CORAL, 255) : RGBA(C_ROW, 255)); ui_sh(I[k], x + w * .5f - 13, y + 11, k ? 24 : 27, k ? 24 : 23, on ? RGBA(C_DARK, 255) : RGBA(C_SUB, 255));
        }
        y = 190; ui_s(N[ui_tab == 1 ? 0 : ui_tab == 0 ? 1 : 2], X, y, 0, RGBA(C_CREAM, 255));
        if (ui_tab == 2) {
            static const uint8_t L[3][2] = { { S_S_FREE, S_S_FREE2 }, { S_S_WARP, S_S_WARP2 }, { S_S_STICK, S_S_STICK2 } };
            y = 216;
            for (int k = 0; k < 3; k++, y += 84) {
                int on = ui_sel == k, v = ui_setv(k); ui_rr(X, y, W, 74, 10, RGBA(on ? 0x372338 : C_ROW, 255)); if (on) ui_ring(SH_RINGS8, X, y, W, 74, 8, 2, RGBA(C_CORAL, 255));
                ui_s(L[k][0], X + 16, y + 24, 0, RGBA(C_CREAM, 255)); ui_s(L[k][1], X + 16, y + 52, 0, RGBA(C_SUB, 255));
                if (v) ui_rr(X + W - 82, y + 12, 68, 28, 14, RGBA(C_MINT, 255)); else ui_rr(X + W - 82, y + 12, 68, 28, 14, RGBA(0x4a3a50, 255));
                ui_s(v ? S_ON : S_OFF, X + W - 48, y + 26, 1, v ? RGBA(C_DARK, 255) : RGBA(C_CREAM, 255));
            }
        } else if (!ui_n) { ui_sh(SH_HOUSE, PW * .5f - 35, 350, 70, 60, RGBA(C_SUB, 90)); ui_s(ui_tab ? S_E_MINE : S_E_SALE, PW * .5f, 446, 1, RGBA(C_CREAM, 255)); }
        else {                              /* maison choisie en grand, les suivantes dessous */
            int i = ui_ls[ui_sel], k = 0; hs_num(t, &k, ui_sel + 1, 24); hs_cat(t, &k, " / ", 24); hs_num(t, &k, ui_n, 24); ui_num(UF_M, t, X + W, y, 2, RGBA(C_SUB, 255));
            y = 212; ui_rr(X, y, W, 340, 10, RGBA(0x372338, 255)); ui_img(HI_CARD + i, X + 6, y + 6, W - 12, 228.8f, 1.f);
            ui_s(S_N0 + i, X + 18, y + 258, 0, RGBA(C_CREAM, 255)); if (ui_pins >> i & 1) ui_sh(SH_STAR, X + W - 34, y + 250, 16, 16, RGBA(C_CORAL, 255));
            sp_price(i, X + 18, y + 284, 0); ui_dist(t, ui_d[i]); ui_num(UF_R, t, X + W - 18, y + 284, 2, RGBA(C_SUB, 255));
            ui_rr(X + 12, y + 300, W - 24, 32, 6, RGBA(C_CORAL, 255)); ui_s(S_VIEW, PW * .5f, y + 316, 1, RGBA(C_DARK, 255)); ui_ring(SH_RINGS8, X, y, W, 340, 8, 2, RGBA(C_CORAL, 255));
            y = 562;
            for (int q = 1; q < 4 && q < ui_n; q++, y += 54) {
                int j = ui_ls[(ui_sel + q) % ui_n]; ui_rr(X, y, W, 48, 8, RGBA(C_ROW, 255)); ui_s(S_N0 + j, X + 16, y + 24, 0, RGBA(C_SUB, 255)); sp_price(j, X + W - 16, y + 24, 2);
            }
        }
    } else {
        int i = ui_home, b[5], n = ui_btns(b);
        if (ui_view == UV_KEYS) {
            ui_img(HI_KEYS, 80, 130, 300, 300, 1.f); ui_s(S_H_KEYS, PW * .5f, 474, 1, RGBA(C_CREAM, 255)); ui_s(S_D0 + i, PW * .5f, 524, 1, RGBA(C_CORAL, 255));
            ui_s(S_KEYNOTE, PW * .5f, 566, 1, RGBA(C_SUB, 255)); ui_button(X, 600, W, 48, S_OK, 1, 1);
        } else {
            ui_img(HI_CARD + i, X, y, W, 235.6f, 1.f); y += 266;
            ui_s(ui_view == UV_BUY ? S_H_REV : ui_view == UV_SELL ? S_H_SELL : S_D0 + i, X, y + 4, 0, RGBA(C_CREAM, 255)); y += 44;
            if (ui_view == UV_HOME) {
                ui_s(S_STATE, X, y, 0, RGBA(C_SUB, 255)); ui_s(ui_owned(i) ? S_OWNED : S_SALE, X + W, y, 2, RGBA(C_MINT, 255)); y += 28;
                ui_dist(t, ui_d[i]); ui_kv(X, y, W, S_DISTL, t, C_CREAM); y += 28;
            } else { ui_s(S_N0 + i, X, y, 0, RGBA(C_CORAL, 255)); y += 32; }
            if (ui_view != UV_SELL) {
                int pr = ui_price(i); ui_money(t, pr); ui_kv(X, y, W, S_PRICE, t, C_CREAM); y += 28;
                if (ui_view == UV_BUY) {
                    ui_money(t, ui_cash); ui_kv(X, y, W, S_HAVE, t, C_CREAM); y += 18; ui_rect(X, y, W, 1, RGBA(C_CREAM, 50)); y += 20;
                    int l = ui_cash - pr; ui_money(t, l < 0 ? -l : l); ui_kv(X, y, W, l < 0 ? S_NEED : S_LEFT, t, l < 0 ? C_CORAL : C_MINT); y += 30;
                }
            } else { ui_s(S_SELLNOTE, X, y, 0, RGBA(C_SUB, 255)); y += 30; }
            y += 2;
            if (ui_view == UV_HOME) {
                static const uint8_t L[5] = { S_BUY, S_WARP, S_MAP, S_PIN, S_SELL };
                for (int k = 0; k < n; k++, y += 50) ui_button(X, y, W, 43, b[k] == UB_PIN && (ui_pins >> i & 1) ? S_UNPIN : L[b[k]], ui_btn == k, b[k] == UB_BUY);
            } else { ui_button(X, y, W, 43, S_CANCEL, !ui_btn, 0); ui_button(X, y + 50, W, 43, ui_view == UV_SELL ? S_CONFSELL : S_CONFIRM, ui_btn, 1); }
        }
    }
    if (ui_buying) ui_s(S_WAIT, PW * .5f, 738, 1, RGBA(C_MINT, 255));
    else if (ui_msg) ui_s(ui_msg - 1, PW * .5f, 738, 1, RGBA(ui_msg - 1 == S_NOFUND || ui_msg - 1 == S_REFUSED ? C_CORAL : C_MINT, 255));
    ui_sh(SH_CROSS, X, 762, 14, 14, RGBA(0x8fb4ff, 255)); ui_s(S_K_OK, X + 20, 769, 0, RGBA(C_SUB, 255));
    ui_sh(SH_CIRC, X + 100, 762, 14, 14, RGBA(C_CORAL, 255)); ui_s(S_K_BACK, X + 120, 769, 0, RGBA(C_SUB, 255));
    if (ui_view == UV_GRID) { ui_sh(SH_CHEVL, X + W - 82, 761, 12, 16, RGBA(C_SUB, 255)); ui_sh(SH_CHEVR, X + W - 66, 761, 12, 16, RGBA(C_SUB, 255)); ui_s(S_K_TAB, X + W, 769, 2, RGBA(C_SUB, 255)); }
}
