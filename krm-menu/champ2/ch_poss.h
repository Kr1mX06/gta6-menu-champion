/* ch_poss.h - Possession (Krimo 2026-12-23) : entrer dans le corps d'un passant ou d'un policier, puis revenir.
 * Meme fonction du jeu que la page des personnages (become), mais sur quelqu'un qui est deja dans la rue.
 * GTA 6 n'a pas de reglage pour couper sa sauvegarde auto : le jeu relit l'octet de profil +0x3d4 juste avant de l'ecrire (0x575b2f6, 0x698fbb3),
 * on le met a 0 pendant la Possession, a 1 au retour et a chaque lancement (plantage entre-temps). Une sauvegarde a la main ne le lit pas :
 * Options ou la pause ramene donc dans ton corps. Ton corps reste sur place, fige et protege ; retour tout seul au moindre doute. */
#define PS_SWAP(h) ({ NC(0x707c7a0ull, 0, h, 0, 0, 0); nR[0] != 0; })
#define PS_MAX 250.f                                     /* plus loin, ton corps risque de ne plus etre charge */
static H ps_own, ps_it; static int ps_on, ps_ko, ps_sv = 1;
static u8 *ps_pf(void) { u8 *p = GP(0xeb6f510ull), *q = p ? *(u8 **)(p + 8) : 0; q = q ? FC(u8 *, (*(u64 **)q)[10], u8 *)(q) : 0; return q ? q + 0x3d4 : 0; }
static void ps_auto(int v) { u8 *p = ps_pf(); if (p && *p != v) *p = v; }
static int ps_stop(void) { return NB(0x70c6210ull) || NB(0x6ef8b70ull) || (NI(0x6fc45c0ull) & 7) || (S.btn & 8); }   /* sauvegarde en cours, scene, pause, Options */
static int ps_ok(u8 *e)
{
    if (!e || etype(e) != 3 || e == MEe || !ekey(e) || ec_is(e) || e == he(NH(N_PARTNER))) return 0;
    H h = eh(e); return ok(h) && !NB(0x6f5b5b0ull, h) && NB(0x70343c0ull, h) && !ok(NH(N_VEHIN, h, 0));   /* vivant, humain, a pied */
}
static void ps_body(H h, int keep) { NC(0x7064320ull, h, keep); NC(N_FREEZE, h, keep); NC(N_INV, h, keep); }
static int ps_back(void)
{
    if (!PS_SWAP(ps_own)) return 0;
    ps_body(ps_own, 0); if (he(ps_it)) { NC(N_INV, ps_it, 0); NC(N_CLRTASK, ps_it, 0, 0, 0, 0, 0); H t = ps_it; NC(0x6f6c5e0ull, &t); }
    ps_on = ps_ko = 0; return 1;
}
static void a_poss(int a)
{
    (void)a; if (ps_on) { bad("Reviens d'abord dans ton corps"); return; } if (drv()) { bad("Descends d'abord du véhicule"); return; }
    if (ps_stop() || !ps_pf() || pm.st || (ok(pm_hero) && he(pm_hero) && !same(pm_hero, ME))) { bad("Pas maintenant"); return; }
    V3 hit, c = cam_pos(), d = cam_dir(); H t; aim(&hit, &t); u8 *b = he(t); if (!ps_ok(b)) b = 0;
    if (!b) { float best = .92f; u32 i = 0; POOL(G_PEDP, e, i) { V3 v = vsub(epos(e), c); float l = vlen(v); if (l < 1.f || l > 40.f) continue; float k = vdot(v, d) / l; if (k > best && ps_ok(e)) { best = k; b = e; } } }
    if (!b) { bad("Regarde quelqu'un à pied, à moins de 40 m"); return; }
    ps_own = ME; ps_it = eh(b); NC(0x6f6b500ull, ps_own, 1, 1); NC(0x6f6b500ull, ps_it, 1, 1); NC(N_CLRTASK, ps_it, 0, 0, 0, 0, 0);
    ps_auto(0); ps_sv = 1;
    if (!PS_SWAP(ps_it)) { H q = ps_it; NC(0x6f6c5e0ull, &q); bad("Le jeu a refusé"); return; }
    ps_on = 1; ps_ko = 0; ps_body(ps_own, 1); NC(N_INV, ps_it, 1); good("Tu es dans son corps");
}
static void a_unposs(int a) { (void)a; if (!ps_on) { say("Tu es déjà dans ton corps"); return; } if (drv()) { bad("Descends d'abord du véhicule"); return; } if (ps_back()) good("Te revoilà"); else bad("Le jeu a refusé, réessaie"); }
static void ps_tick(void)
{
    if (!ps_on) { if (ps_sv && ps_pf()) { int in = same(ME, ps_it); ps_auto(!in); ps_sv = in; } return; }     /* corps perdu : reste bloque jusqu'a la partie rechargee */
    ps_auto(0); if (!EVERY(15)) { if (ps_ko || !ps_stop()) return; ps_ko = 1; if (ps_back()) say("Retour dans ton corps"); return; }
    u8 *o = he(ps_own); if (!o) { ps_on = 0; bad("Ton corps a disparu : recharge ta partie sans sauvegarder"); return; }
    if (same(ME, ps_own)) { ps_body(ps_own, 0); ps_on = 0; return; }                 /* le jeu t'a remis tout seul */
    NC(N_INV, ps_own, 1); if (same(ME, ps_it)) NC(N_INV, ps_it, 1);
    if (ps_ko || ps_stop() || NB(0x6f5b5b0ull, ME) || dist(epos(o), MP) > PS_MAX) { ps_ko = 1; if (ps_back()) say("Retour dans ton corps"); }
}
