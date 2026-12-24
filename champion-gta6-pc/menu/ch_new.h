/* ch_new.h - nouveautes de Leonida 0.7.1 : zombies, faim et soif, remorques, arme posee, liquide bloque.
 * Valeurs relevees dans la 0.7.1 (reglages, listes, delais) ; le code est a nous. */

/* ---- zombies : 3 modeles du jeu, crees un par un par pm_tick (ch_look.h) ---- */
static int f_zomb, c_zn = 12, c_zspd = 1, c_zdif = 1, z_bad;
static const char *const O_ZSPD[] = { "Lente", "Normale", "Rapide" }, *const O_ZDIF[] = { "Facile", "Normal", "Difficile" };
static const u64 ZMOD[3] = { 0xfbc06c02c6060292ull, 0xcf33e8150110e5c8ull, 0x45ab7e764ce674a0ull };
static struct { H h; u32 dead; } zb[40]; static int zb_n;
static void z_init(H h, u64 key)
{
    static const u8 ON[] = { 7, 16, 17, 23, 36, 43, 141 }, OFF[] = { 6, 8, 102 }, DMG[] = { 1, 2, 4, 7, 8, 10, 11, 12, 17 };
    NC(N_SREL, h, 0xf2bfe2u); NC(0x7045e90ull, h, key == ZMOD[2] || c_zdif == 2 ? 0x49ffcfdbu : 0xb4de951eu);
    NC(0x717ebc0ull, h, 0xa2719263u, 1, 0, 1, 1, 0); for (int c = 1; c < 4; c++) NC(0x718c220ull, h, c, 0);   /* mains nues */
    for (int i = 0; i < NEL(ON); i++) NC(0x6f2fda0ull, h, (int)ON[i], 1);
    for (int i = 0; i < NEL(OFF); i++) NC(0x6f2fda0ull, h, (int)OFF[i], 0);
    NC(0x6f2f1e0ull, h, 2); NC(0x6f2cdd0ull, h, 8, 0.f); NC(0x7064320ull, h, 1); NC(N_CFG, h, 0xa9, 1); NC(N_CFG, h, 0xc5, 1);
    if (c_zdif) {
        float v = c_zdif == 1 ? 2.f : 3.f; NC(0x6f2e990ull, h, 2); NC(0x7053630ull, h, v); NC(0x7053340ull, h, v);
        for (int i = 0; i < NEL(DMG); i++) NC(N_DMGMOD, h, (int)DMG[i], c_zdif == 1 ? .5f : .33f);
    }
    NC(N_ATTACK, h, ME, 0, 0, ~0ull, 0); if (zb_n < NEL(zb)) { zb[zb_n].h = h; zb[zb_n++].dead = 0; }
}
static void z_drop(int i) { ped_del(zb[i].h); zb[i] = zb[--zb_n]; }
/* place libre dans la reserve de composants du jeu : 0.7.1 garde 400 places avant de creer un personnage */
static int z_room(void) { u8 *p = GP(0xdc27100ull); return okp(p) && *(u32 *)(p + 0x10) + 0x190u <= *(u32 *)(p + 0xc); }
static int z_place(V3 *o)                                 /* sol a 20-36 m, jamais dans l'eau */
{
    static float z[8] __attribute__((aligned(32))); float an = rndf(0, 6.2831f), r = rndf(20.f, 36.f); V3 p = MP; p.x += f_sin(an) * r; p.y += f_cos(an) * r; V3 q = p; q.z += 8.f; z[0] = 0;
    if (NI(N_WATERP, q, 1, z) != 2 || f_abs(z[0] - MP.z) > 7.f) return 0; p.z = z[0] + 1.f; *o = p; return 1;
}
static void zomb_tick(void)
{
    if (z_bad) { z_bad = 0; f_zomb = 0; }
    if (!f_zomb) { if (pm.st && pm.mode == PM_ZOMB) pm_end(0); for (int k = 0; k < 4 && zb_n; k++) z_drop(zb_n - 1); return; }
    if (EVERY(30)) for (int i = zb_n - 1; i >= 0; i--) {
        u8 *e = he(zb[i].h); if (!e) { zb[i] = zb[--zb_n]; continue; } if (dist(epos(e), MP) > 150.f) { z_drop(i); continue; }
        if (NB(0x6f5b5b0ull, zb[i].h)) { if (!zb[i].dead) zb[i].dead = g_fr; else if (g_fr - zb[i].dead > 600) z_drop(i); }
        else if (EVERY(120)) NC(N_ATTACK, zb[i].h, ME, 0, 0, ~0ull, 0);
    }
    static const u8 PER[3] = { 90, 30, 10 }; V3 p;
    if (zb_n >= c_zn || pm.st || gd_q > 0 || g_fr % PER[c_zspd] || NB(0x6f5b5b0ull, ME) || !z_room() || !z_place(&p)) return;
    if (pm_start(ZMOD[rnd() % 3], PM_ZOMB)) { pm.p = p; pm.hd = rndf(0, 6.2831f); } else f_zomb = 0;
}
static void a_zkill(int a) { (void)a; int n = zb_n; f_zomb = 0; good(n ? "Les zombies disparaissent" : "Aucun zombie"); }

/* ---- faim et soif ---- */
static int f_hung, f_hbars = 1, c_hmin = 60, c_tmin = 45, c_hfood = 40, c_hdrink = 40, c_hdmg = 2, c_hwarn = 20, c_hpos; static float hg_food = 1.f, hg_drink = 1.f;
static const char *const O_HPOS[] = { "En bas à droite", "En haut à droite", "En haut à gauche" };
static const u32 HITEM[76] = {                            /* 0-21 et 63 manger, le reste boire */
    0x9323dac4, 0xef98fd0e, 0x9acf60dc, 0x16f1802, 0x306775f6, 0x8c89f165, 0x36e74621, 0x590ff684, 0xc2af49a0, 0xf3b3957b, 0x1bfbee46, 0xe4679774, 0xa73aaf14, 0xb8399391, 0x835296dd, 0x2beda44a, 0xfb46c2fd, 0xf7680b7a, 0x342c6fb4,
    0x5cfd3336, 0x84e4017, 0xb34b51f9, 0x9a004546, 0xa3e67035, 0xa8b4c17a, 0x1b00d542, 0x367de062, 0x644970a6, 0xf6267653, 0xbd76596e, 0x6ce9804c, 0xa97b9828, 0xc6e5db4, 0xaef4a2d2, 0xe7db948f, 0x1b91fbfb, 0x5377ebc6, 0x559c7b9f,
    0x507f402d, 0xdd0ac33a, 0xeb2f2d22, 0x8c43c79, 0xf6f998e4, 0x422829a1, 0x980a7e5e, 0xd36b5c2b, 0xf1141769, 0x258b0101, 0x24e8ffc5, 0xb6332257, 0xc16ec68a, 0x74d97430, 0x3f9c09b6, 0x140fb29a, 0xaa685f49, 0x40e3c482, 0x69bc5388,
    0x2a91a3b2, 0x2e232a99, 0xd2801c3f, 0x5d2bdb2e, 0x11b52f05, 0x2d06662e, 0x71368dcf, 0x6210773, 0x38586be1, 0xa4d3299c, 0xbfd0c5c4, 0x83e46a4, 0x3c9c3511, 0x2c9435b6, 0xdbeca8c0, 0xa1de5a95, 0x86c4f67d, 0x98c9086d, 0xa6d437af };
#define SPR_DICT 0x6d1cc0f2d54799bbull
static void spr(u32 t, float x, float y, float w, float h, int r, int g, int b, int a, float u) { NC(0x6f7f5f0ull, SPR_DICT, (u64)t, x, y, w, h, 0.f, r, g, b, a, u, u, 1.f - u, 1.f - u); }
static void bar(float x, float y, float v, u32 ico, int r, int g, int b, int low)
{
    const float W = .070f, HH = .0062f; if (v < 0) v = 0; if (v > 1.f) v = 1.f; int blink = low && (g_fr / 20 & 1);
    spr(0x8b6d5bbau, x + W * .5f, y, W + .0026f, HH + .0046f, 5, 13, 40, 190, .46f);                 /* centre plein d'un pictogramme carre = rectangle uni */
    spr(0x8b6d5bbau, x + W * .5f, y, W, HH, 60, 76, 118, 160, .46f);
    if (v > .004f) spr(0x8b6d5bbau, x + W * v * .5f, y, W * v, HH, r, g, b, blink ? 110 : 245, .46f);
    spr(ico, x - .0105f, y, .0125f, .0222f, 255, blink ? 90 : 255, blink ? 90 : 255, 255, 0.f);
}
static void hg_eat(u32 it)
{
    int k = 0; for (; k < NEL(HITEM); k++) if (HITEM[k] == it) break;
    if (k == NEL(HITEM) || !it) { hg_drink += (float)c_hdrink * .00625f; if (hg_drink > 1.f) hg_drink = 1.f; return; }
    int food = k < 22 || k == 63; if (food) hg_food += (float)c_hfood * .01f; else { hg_drink += (float)c_hdrink * .01f; if (k == 37 || k == 47 || k == 48 || k == 49) hg_food += (float)c_hfood * .00375f; }
    if (hg_food > 1.f) hg_food = 1.f; if (hg_drink > 1.f) hg_drink = 1.f;
}
static int hg_low;
static void hung_draw(void) { if (!f_hung || !f_hbars || S.open) return; float x = c_hpos == 2 ? .034f : .905f, y = c_hpos ? .060f : .918f; if (c_hpos == 1) y = .200f; bar(x, y, hg_food, 0x8bfd1c07u, 226, 32, 56, hg_low & 1); bar(x, y + .026f, hg_drink, 0xc2e82c2cu, 90, 160, 255, hg_low >> 1); }
static void hung_tick(void)
{
    static u64 last, hurt; static int eat, warn; if (!f_hung) { hg_food = hg_drink = 1.f; last = 0; eat = warn = 0; return; }
    u64 dt = last ? g_now - last : 0; last = g_now; if (dt > 1000000ull) dt = 0;          /* pause, chargement */
    if (EVERY(15) && NB(0x6f5b5b0ull, ME)) { hg_food = hg_drink = 1.f; return; }
    float ms = (float)dt * .001f; hg_food -= ms / ((float)c_hmin * 60000.f); hg_drink -= ms / ((float)c_tmin * 60000.f); if (hg_food < 0) hg_food = 0; if (hg_drink < 0) hg_drink = 0;
    if (g_fr % 4 == 1) { int e = NB(0x7145d20ull, ME, 1); if (e && !eat) { u32 it = (u32)NI(0x7136160ull, ME, 1); if (!it) it = (u32)NI(0x7136160ull, ME, 0); hg_eat(it); } eat = e; }
    float w = (float)c_hwarn * .01f; int lf = hg_food <= w, ld = hg_drink <= w, z = hg_food <= 0 || hg_drink <= 0;
    if ((lf | ld << 1) & ~warn) { snd(2); say(z ? "Tu perds de la vie : mange ou bois" : lf ? "Tu as faim" : "Tu as soif"); } warn = hg_low = lf | ld << 1;
    if (z && c_hdmg && !f_god && !f_life && g_now - hurt >= 1000000ull) {
        hurt = g_now; int hp = NI(N_HP, ME), mx = NI(N_MAXHP, ME); if (hp > 0 && mx > 0) { hp -= mx * c_hdmg * (hg_food <= 0 && hg_drink <= 0 ? 2 : 1) / 100; NC(N_SETHP, ME, hp < 0 ? 0 : hp, 0ull, 0ull, 0, 0); }
    }
}
static void a_hfill(int a) { (void)a; hg_food = hg_drink = 1.f; good("Tu n'as plus ni faim ni soif"); }

/* ---- remorques : celle de 30 m la plus proche, sans moteur ni place assise (fiche du vehicule, +0x83d = 0) ---- */
static struct { H v, t; u32 at; int st; } tw;
static int is_trail(u8 *e) { u8 *l = FC(u8 *, 0x422430ull, u32)(eid(e)), *d; if (!okp(l)) return 0; d = *(u8 **)(l + 0x670); if (!okp(d)) d = *(u8 **)(l + 0x668); return okp(d) && !d[0x83d]; }
static void a_tow(int on)
{
    H v = drv() ? VEH : NH(N_LASTVEH); u8 *ve = he(v); if (!ve || etype(ve) != 2 || dist(epos(ve), MP) > 30.f) { bad("Monte d'abord dans le véhicule qui tire"); return; }
    int has = NB(0x71b2200ull, v); if (!on) { if (!has) { bad("Pas de remorque accrochée"); return; } NC(0x71aaca0ull, v); good("Remorque décrochée"); return; }
    if (has || tw.st) { bad("Une remorque est déjà accrochée"); return; }
    u32 i = 0; float best = 30.f; H t = { 0, 0 }; POOL(G_VEHP, e, i) { float d; if (e == ve || !ekey(e) || (d = dist(epos(e), epos(ve))) >= best || !is_trail(e)) continue; H h = eh(e); if (NB(0x719d6f0ull, h)) continue; best = d; t = h; }
    if (!ok(t)) { bad("Aucune remorque à moins de 30 m"); return; } NC(0x71a4530ull, v, t, 0.f); tw.v = v; tw.t = t; tw.at = g_fr; tw.st = 1;
}
static void tow_tick(void) { if (!tw.st || g_fr - tw.at < 15) return; tw.st = 0; if (he(tw.v) && NB(0x71b2200ull, tw.v)) good("Remorque accrochée"); else bad("Cette remorque ne va pas sur ce véhicule"); }

/* ---- divers ---- */
static void a_wput(int a) { (void)a; if (w_unarmed(w_cur())) { bad("Prends d'abord une arme en main"); return; } NC(0x717b240ull, ME, 1, 0, 0, 0); good("Arme posée au sol"); }
static void lock_tick(void)                               /* liquide bloque : ce qui part revient, ce qui rentre reste */
{
    static i64 want = -1; if (!f_lockc) { want = -1; return; } if (!EVERY(60) || m_left > 0) return; i64 b = m_bal(0); if (b < 0) return;
    if (want < 0 || b > want) want = b; else if (b < want) { i64 d = want - b; if (!m_add(0, d > 100000 ? 100000 : d)) { f_lockc = 0; bad("Le jeu a refusé l'argent"); } }
}
static void new_tick(void) { zomb_tick(); hung_tick(); tow_tick(); lock_tick(); }
