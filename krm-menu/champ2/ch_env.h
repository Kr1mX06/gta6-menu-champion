/* ch_env.h - monde : meteo, heure, eau, effets image, foule, chaos */
static int f_wxhold = 1, c_wind, c_cloud, f_tsync, f_tfreeze, c_th, c_tm, c_tz = 1, c_clk, c_flood, c_water, c_wave, c_chaos, f_storm, c_dens = 100, c_pdens = 100, f_ghost, f_tstop, f_hole, f_nograv, f_bounce, f_meteor, f_disco, f_quake, f_tfreezeveh, f_emp;
static const char *const O_WIND[] = { "Jeu", "Calme", "Léger", "Moyen", "Fort", "Tempête", "Ouragan" }, *const O_CLD[] = { "Jeu", "Sans nuages", "Dégagé", "Épars", "Couche fine", "Couche épaisse", "Ouragan", "Mixte", "Mixte dense", "Tempête tropicale" };
static const char *const O_WATER[] = { "Jeu", "Cristalline", "Boueuse", "Rouge sang", "Turquoise", "Bleu profond", "Trouble", "Vert marais", "Vert toxique", "Pétrole", "Blanc lait" };
static const char *const O_CHAOS[] = { "Non", "Émeute", "Agressif", "Purge" }, *const O_CLK[] = { "Jeu", "Temps réel", "Lent x0.5", "Rapide x2", "Très rapide x10" };
static void a_wx(int i) { NC(N_WXSET, D_WX[i], 1, f_wxhold, 0, 0, 0, 1); good("La météo change"); }
static void a_wxnat(int a) { (void)a; NC(N_WXNAT); good("Météo du jeu"); }
static void clk(int h, int m, int s) { NC(N_CLOCK, h, m, s, 0); }
static int tm_h = -1, tm_m, tm_s;
static void a_time(int hm) { f_tsync = 0; tm_h = -1; clk(hm / 100, hm % 100, 0); snd(3); }
static void a_hour(int d) { f_tsync = 0; tm_h = -1; clk((int)((G32(0xe0ec6e0ull) + 24 + (u32)d) % 24), (int)G32(0xe0ec6e4ull) % 60, (int)G32(0xe0ec6e8ull) % 60); snd(3); }
static void a_tmset(int v) { (void)v; f_tsync = 0; tm_h = -1; clk(c_th, c_tm, 0); }
static void a_clk(int v) { static const int MS[5] = { 2000, 60000, 4000, 1000, 200 }; NC(0x6f16370ull, MS[v]); }
static void a_fx(int i) { NC(0x6f87970ull, D_FX[i].h); NC(0x6f88150ull, 1.f); good("Effet appliqué"); }
static void a_fxoff(int a) { (void)a; NC(0x6f84040ull); NC(0x6f88150ull, 1.f); good("Image normale"); }
static void a_bolt(int a) { (void)a; V3 h; if (!aim(&h, 0) || dist(h, MP) < 10.f) { bad("Vise plus loin (10 m au moins)"); return; } bolt_at(h); }
static void a_strike(int a) { (void)a; V3 h; if (aim(&h, 0) && dist(h, MP) > 12.f) { strike_add(h, 9); good("Frappe en route"); } else bad("Vise plus loin"); }
static int g_nuke; static V3 g_nukep; static void a_nuke(int a) { (void)a; V3 h; if (!aim(&h, 0) || dist(h, MP) < 60.f) { bad("Vise à 60 m au moins"); return; } g_nukep = h; g_nuke = 1; good("Décollage..."); }
static void cb_launch(H v, u8 *e, float d) { (void)e; (void)d; V3 k = vel_of(v); k.z = rndf(14.f, 26.f); k.x += rndf(-5, 5); k.y += rndf(-5, 5); vel_set(v, k); }
static void a_launch(int a) { (void)a; u32 i = 0; POOL(G_VEHP, e, i) { if (e != VEHe && ekey(e) && dist(epos(e), MP) < 90.f) cb_launch(eh(e), e, 0); } i = 0; POOL(G_PEDP, p, i) { if (p != MEe && ekey(p) && dist(epos(p), MP) < 60.f) { H h = eh(p); NC(N_RAGNOW, h); cb_launch(h, p, 0); } } snd(3); }
static void a_blowall(int a) { (void)a; int n = 0; u32 i = 0; POOL(G_VEHP, e, i) { float d; if (e != VEHe && ekey(e) && (d = dist(epos(e), MP)) > 9.f && d < 90.f && n < 14) { n++; NC(0x7192a70ull, eh(e), 1, 0, ME); } } snd(3); }
static void a_fill(int a) { (void)a; NC(0x71bbe60ull); NC(0x705a390ull); good("Les rues se remplissent"); }
static void a_clear(int a)                                /* passants et vehicules vides autour, jamais une entite de mission ni ton partenaire */
{
    (void)a; static H l[64]; static u8 ty[64]; static H pl, pv; int n = 0; H ph = NH(N_PARTNER), vh = NH(N_LASTVEH); u8 *pe = he(ph), *lv = he(vh); if (pe) pl = ph; else pe = he(pl); if (lv) pv = vh; else lv = he(pv);   /* pas rendu ce tour : le dernier connu */
    for (int t = 0; t < 2; t++) { u32 i = 0; POOL(t ? G_VEHP : G_PEDP, e, i) { if (n >= NEL(l) || e == MEe || e == VEHe || e == pe || e == lv || !ekey(e) || (*(u32 *)(e + 0xe8) & 0x380000) == 0x180000 || dist(epos(e), MP) > 60.f) continue; l[n] = eh(e); ty[n++] = (u8)t; } }
    for (int i = 0; i < n; i++) { u8 *q = he(l[i]); if (!q) continue; if (ty[i]) veh_del(l[i]); else if (etype(q) == 3 && q != GP(G_PL)) ped_kill(q); }
    good(n ? "Zone nettoyée" : "Rien à nettoyer");
}
static int ec_is(const u8 *e);
static int human(u8 *e) { u8 *m = *(u8 **)(e + 0x20); return m && *(u32 *)(m + 0x264) == 0xf6a70676u; }
static void a_armn(int a)
{
    (void)a; static const u32 LO[5] = { 0x07f64b53u, 0x037fd086u, 0x070404b0u, 0x07ec6102u, 0x03f8267eu }; int n = 0; u32 i = 0;
    POOL(G_PEDP, e, i) { if (e == MEe || etype(e) != 3 || !human(e) || dist(epos(e), MP) > 60.f || n > 30) continue; NC(0x717a0b0ull, eh(e), LO[n++ % 5], 0x66532ddu); } if (n) good("Tout le monde est armé"); else bad("Personne autour");
}
static struct { H h; u32 grp; } ch_l[48]; static int ch_n, ch_mode;
static void chaos_off(void) { for (int i = 0; i < ch_n; i++) if (he(ch_l[i].h)) { NC(N_SREL, ch_l[i].h, ch_l[i].grp); NC(N_CLRTASK, ch_l[i].h, 0, 0, 0, 0, 0); } ch_n = 0; }
#define GRP_RIOT 0x23c10bc9u
static void chaos_tick(void)
{
    if (c_chaos != ch_mode) { chaos_off(); ch_mode = c_chaos; } if (!ch_mode) return;
    if (EVERY(120)) { int k = 0; for (int i = 0; i < ch_n; i++) if (he(ch_l[i].h)) ch_l[k++] = ch_l[i]; ch_n = k; }
    if (!EVERY(24)) return; u32 i = 0; H pt = NH(N_PARTNER); u8 *pe = he(pt); int add = 0;
    POOL(G_PEDP, e, i) {
        if (ch_n >= NEL(ch_l) || add > 6) break; if (e == MEe || e == pe || etype(e) != 3 || !ekey(e) || !human(e) || ec_is(e) || dist(epos(e), MP) > 60.f) continue; if ((*(u32 *)(e + 0xe8) & 0x380000) == 0x180000) continue;
        H h = eh(e); int k = 0; for (; k < ch_n; k++) if (same(ch_l[k].h, h)) break; if (k < ch_n) continue;
        u32 g = (u32)NI(N_GREL, h); if (g == 0x6f0783f5u) continue; ch_l[ch_n].h = h; ch_l[ch_n++].grp = g; add++;
        H tg = ch_mode == 2 || (ch_mode == 3 && (ch_n & 1)) || ch_n < 2 ? ME : ch_l[ch_n - 2].h; NC(N_ATTACK, h, tg, 0, 0, ~0ull, 0);
    }
}
/* eau : bloc de 0x60 octets de la table des aspects du jeu */
static u8 *wt_blk(void)
{
    u8 *t = GP(0xdb97188ull); int lo = 0, hi = (int)G16(0xdb97190ull) - 1; if (!t) return 0; u8 *o = 0;
    while (lo <= hi) { int m = (lo + hi) >> 1; u32 k = *(u32 *)(t + m * 16); if (k == 0x45c49d82u) { o = *(u8 **)(t + m * 16 + 8); break; } if (k < 0x45c49d82u) lo = m + 1; else hi = m - 1; }
    if (!o || *(u32 *)(o + 4) != 8 || *(u64 *)(o + 0x28)) return 0; o = *(u8 **)(o + 8); return o && !((uintptr_t)o & 3) ? o : 0;
}
static void wx_tick(void)
{
    static u32 ow[256], oa[256]; static u64 oc[256]; static int on, won, sl = -1, sw = -1; static u8 sv[0x60]; u8 *T = GP(0xdb96a38ull), *C = GP(0xdb96a18ull); u32 n = G32(0xdb96a00ull); if (!T || n > 256) return;
    static const u64 IX[3] = { 0xdb96d10ull, 0xdb96d14ull, 0xdb96d4cull };
    int w = c_wind | c_cloud, a = c_water || c_wave;
    if (w || a) for (int k = 0; k < 3; k++) {
        i32 i = (i32)G32(IX[k]); if (i < 0 || (u32)i >= n) continue; u8 *e = T + i * 0x38;
        if (c_wind) { if (!ow[i] && *(u32 *)(e + 0x14) != D_WIND[c_wind]) ow[i] = *(u32 *)(e + 0x14); *(u32 *)(e + 0x14) = D_WIND[c_wind]; }
        if (c_cloud && C) { u64 p = (u64)C + (u64)c_cloud * 0x170 + 0x1590; if (!oc[i] && *(u64 *)(e + 0x28) != p) oc[i] = *(u64 *)(e + 0x28); if (oc[i] || *(u64 *)(e + 0x28)) *(u64 *)(e + 0x28) = p; }
        if (a) { if (!oa[i] && *(u32 *)(e + 0x20) != 0x45c49d82u) oa[i] = *(u32 *)(e + 0x20); *(u32 *)(e + 0x20) = 0x45c49d82u; }
    }
    if (on && (!c_wind || !c_cloud || !a)) for (u32 i = 0; i < n; i++) { u8 *e = T + i * 0x38; if (!c_wind && ow[i]) { *(u32 *)(e + 0x14) = ow[i]; ow[i] = 0; } if (!c_cloud && oc[i]) { *(u64 *)(e + 0x28) = oc[i]; oc[i] = 0; } if (!a && oa[i]) { *(u32 *)(e + 0x20) = oa[i]; oa[i] = 0; } }
    on = w || a;
    if (!a && !won) return; u8 *b = wt_blk(); if (!b) return;
    if (!a) { memcpy(b, sv, 0x60); won = 0; sl = sw = -1; return; }
    if (!won) { memcpy(sv, b, 0x60); won = 1; } if (sl == c_water && sw == c_wave && !EVERY(60)) return; sl = c_water; sw = c_wave;
    if (!c_water) memcpy(b, sv, 0x60); else { *(u32 *)b = 0x504; *(float *)(b + 4) = 1.f; *(u32 *)(b + 8) = 0; for (int i = 0; i < 6; i++) { *(u32 *)(b + 12 + i * 12) = 0x505u + (u32)i; *(float *)(b + 16 + i * 12) = D_WATER[c_water][i]; *(u32 *)(b + 20 + i * 12) = 0; } if (!c_wave) memcpy(b + 0x54, b, 12); }
    if (c_wave) { *(u32 *)(b + 0x54) = 0x4da; *(float *)(b + 0x58) = (float)c_wave; *(u32 *)(b + 0x5c) = 0; }
}
static H fz[96]; static int fz_n;
static void env_tick(void)
{
    wx_tick(); chaos_tick(); strike_tick(); static int fl, den; static V3 hc; static int hon; u32 i = 0;
    static int f0; if (!f0) { f0 = 1; float v = GF(0xe08b864ull); if (v >= -1000.f && v <= 300.f) fl = c_flood = (int)v; }
    if (c_flood != fl) { flood_set(c_flood); fl = c_flood; } else if (c_flood && EVERY(30)) GF(0xe08b864ull) = (float)c_flood;
    if (S.open && EVERY(20) && !f_tsync) { c_th = (int)G32(0xe0ec6e0ull) % 24; c_tm = (int)G32(0xe0ec6e4ull) % 60; }
    if (f_tsync && EVERY(60)) { i64 s = S.epoch ? S.epoch + (i64)((S.now() - S.epoch_at) / 1000000ull) + c_tz * 3600 : 0; if (s > 1600000000ll) clk((int)(s / 3600 % 24), (int)(s / 60 % 60), (int)(s % 60)); else { f_tsync = 0; bad("Heure de la console illisible"); } }
    if (f_tfreeze && !f_tsync) { if (tm_h < 0) { tm_h = (int)G32(0xe0ec6e0ull) % 24; tm_m = (int)G32(0xe0ec6e4ull) % 60; tm_s = (int)G32(0xe0ec6e8ull) % 60; } if (EVERY(4)) clk(tm_h, tm_m, tm_s); } else tm_h = -1;
    int dv = f_ghost ? 0 : c_dens, dp = f_ghost ? 0 : c_pdens;
    if (dv != 100 || dp != 100) { NC(0x71c3b10ull, (float)dv * .01f); NC(0x7065da0ull, (float)dp * .01f); NC(0x706abe0ull, (float)dp * .01f); den = 1; } else if (den) den = 0;
    if (f_storm && EVERY(24)) { V3 p = MP; float an = rndf(0, 6.28f), r = rndf(16.f, 75.f); p.x += f_sin(an) * r; p.y += f_cos(an) * r; bolt_at(p); }
    if (f_meteor && EVERY(16)) { V3 p = MP; float an = rndf(0, 6.28f), r = rndf(18.f, 90.f), z = 0; p.x += f_sin(an) * r; p.y += f_cos(an) * r; V3 h; if (los(((V3){ p.x, p.y, p.z + 120.f }), ((V3){ p.x, p.y, p.z - 60.f }), 0x1f, ME, &h, 0)) { boom(h, 0x11, .35f); boom(h, 3, 0.f); } (void)z; }
    if (g_nuke) { g_nuke++; if (g_nuke > 40) { int k = g_nuke - 40; if (k == 1) { boom(g_nukep, 0x11, 1.f); NC(N_TSCALE, .35f); } if (k == 40) NC(N_TSCALE, 1.f); if (k % 3 == 0 && k < 80) { float r = (float)k * .8f, an = rndf(0, 6.28f); V3 q = g_nukep; q.x += f_sin(an) * r; q.y += f_cos(an) * r; if (dist(q, MP) > 14.f) boom(q, k % 6 ? 0x11 : 3, .7f); } if (k == 80) g_nuke = 0; } }
    if (f_quake) { if (EVERY(20)) { NC(0x6f1a130ull, 0xec6aa82du, 4.f); } if (EVERY(9)) { i = 0; POOL(G_VEHP, e, i) if (e != VEHe && ekey(e) && dist(epos(e), MP) < 60.f && rnd() % 3 == 0) { H h = eh(e); V3 v = vel_of(h); v.z += rndf(1.5f, 4.5f); v.x += rndf(-2, 2); v.y += rndf(-2, 2); vel_set(h, v); } } }
    static int qk; if (qk && !f_quake) NC(0x6f1cd30ull, 1); qk = f_quake;
    /* trou noir : devant la camera a l'activation */
    if (f_hole) { if (!hon) { hc = vadd(MP, vmul(cam_dir(), 26.f)); hc.z = MP.z + 14.f; hon = 1; } if (EVERY(3)) { for (int t = 0; t < 2; t++) { i = 0; POOL(t ? G_VEHP : G_PEDP, e, i) { if (e == MEe || e == VEHe || !ekey(e)) continue; V3 d = vsub(hc, epos(e)); float l = vlen(d); if (l > 70.f || l < 1.f) continue; H h = eh(e); if (!t) NC(N_RAGNOW, h); V3 u = vnorm(d), tg = { -u.y, u.x, .1f }; V3 v = vadd(vmul(u, f_clamp(l, 2.f, 22.f)), vmul(tg, 13.f)); vel_set(h, v); } } } } else hon = 0;
    if (f_nograv && EVERY(6)) for (int t = 0; t < 2; t++) { i = 0; POOL(t ? G_VEHP : G_PEDP, e, i) { if (e == MEe || e == VEHe || !ekey(e) || dist(epos(e), MP) > 55.f) continue; H h = eh(e); if (!t) NC(N_RAGNOW, h); V3 v = vel_of(h); float up = epos(e).z < MP.z + 9.f ? 2.2f : .9f; v.z = up; vel_set(h, v); } }
    if (f_bounce && EVERY(3)) { i = 0; POOL(G_VEHP, e, i) { if (e == VEHe || !ekey(e) || dist(epos(e), MP) > 60.f) continue; H h = eh(e); V3 v = vel_of(h); if (f_abs(v.z) < .4f) { v.z = 7.5f; vel_set(h, v); } } }
    if ((f_tfreezeveh || f_emp) && EVERY(12)) { i = 0; POOL(G_VEHP, e, i) { if (e == VEHe || !ekey(e) || dist(epos(e), MP) > 70.f) continue; H h = eh(e); if (f_emp) NC(0x719abf0ull, h, 0, 1, 0); else vel_set(h, ((V3){ 0, 0, 0 })); } }
    if (f_tstop) { if (EVERY(10)) for (int t = 0; t < 2; t++) { i = 0; POOL(t ? G_VEHP : G_PEDP, e, i) { if (e == MEe || e == VEHe || !ekey(e) || fz_n >= NEL(fz) || dist(epos(e), MP) > 90.f) continue; H h = eh(e); int k = 0; for (; k < fz_n; k++) if (same(fz[k], h)) break; if (k < fz_n) continue; NC(N_FREEZE, h, 1); fz[fz_n++] = h; } } }
    else if (fz_n) { for (int k = 0; k < fz_n; k++) if (he(fz[k])) NC(N_FREEZE, fz[k], 0); fz_n = 0; }
    if (f_disco) { static const float HC[6][3] = { { 1, .1f, .2f }, { .1f, .3f, 1 }, { 1, 1, 1 }, { 1, .1f, .8f }, { .1f, 1, .4f }, { 1, .7f, .1f } }; int k = (int)(g_fr / 14) % 6; for (int j = 0; j < 3; j++) { float an = (float)g_fr * .03f + j * 2.09f; V3 p = { MP.x + f_sin(an) * 5.f, MP.y + f_cos(an) * 5.f, MP.z + 2.5f }; const float *c = HC[(k + j) % 6]; NC(0x6f80860ull, p, (int)(c[0] * 255), (int)(c[1] * 255), (int)(c[2] * 255), 9.f, 6.f); } }
}
