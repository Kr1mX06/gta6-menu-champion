/* champion5.c - Menu CHAMPION (Krimo / rimka06510) pour GTA V PC, mode histoire. Script Hook V, fichier .asi.
 * Memes pages et meme moteur de menu que la version GTA VI (champion-gta6-pc/menu/ch_menu.h) ; fonctions reecrites pour GTA V.
 * Liste fonction par fonction : FONCTIONS.md */
#include "jeu5.h"
#undef IN                       /* mot vide de windows.h, repris par le menu */
#define DT(o) ""
#include "../champion-gta6-pc/menu/ch_menu.h"
static void snd(int i)
{
    static const char *const N[] = { "NAV_UP_DOWN", "SELECT", "BACK", "SELECT", "BACK", "NAV_UP_DOWN", "ERROR" };
    if (c_sound) NC(n_PLAY_SOUND_FRONTEND, -1, N[i < 0 || i > 6 ? 0 : i], "HUD_FRONTEND_DEFAULT_SOUNDSET", 1);
}
enum { PG_FAVS = PG_FAV, PG_SELF, PG_WANT, PG_VEH, PG_WEAP, PG_TP, PG_WORLD, PG_LOOK, PG_LEO, PG_IMMO, PG_SET,
       PG_MOVE, PG_BODY, PG_STAT, PG_FF, PG_MONEY, PG_HUNG, PG_VSPAWN, PG_VDRIVE, PG_VLOOK, PG_VPAINT, PG_VHAND, PG_VBREAK, PG_WBUL, PG_SCENE, PG_WX, PG_TIME, PG_WATER, PG_FXP, PG_STREET, PG_CHAOS, PG_ESP, PG_GUARD, PG_ZOMB, PG_HELP,
       PG_DYN, PG_VCLS = PG_DYN, PG_VLIST, PG_WCLS, PG_WLIST, PG_PCLS, PG_PLIST, PG_MCLS, PG_MLIST, PG_CUST, PG_TEN, PG_FXC, PG_FXL, PG_EMO, PG_N };
static u64 g_t; static float g_dt = .016f;                 /* us ; secondes depuis le tour d'avant */
static int g_kbm, g_l3, g_carre, g_rond, g_l2, g_r2, g_r1;  /* actions hors menu : g_* = tenu, bit 2 = vient d'etre appuye */
#define TENU(x) ((x) & 1)
#define FRONT(x) ((x) & 2)

/* ================================================================== chargement de modeles, creations en attente */
enum { Q_VEH = 1, Q_MOI, Q_GARDE, Q_ENNEMI, Q_ANIMAL, Q_ZOMBIE, Q_TIR };
static struct { int k, w; u32 h; } g_q[24]; static int c_inside = 1, c_replace, c_maxed, g_lastv;
static int demande(int k, u32 h)
{
    if (!NB(n_IS_MODEL_IN_CDIMAGE, h) || !NB(n_IS_MODEL_VALID, h)) return 0;
    for (int i = 0; i < NEL(g_q); i++) if (!g_q[i].k) { NC(n_REQUEST_MODEL, h); g_q[i].k = k; g_q[i].h = h; g_q[i].w = 0; return 1; }
    return 0;
}
/* ---- gardes, ennemis, animaux, zombies ---- */
static struct { int e, k; } g_cr[72]; static int g_ncr, c_gn = 3, c_gwp = 1, f_ggod, c_foes = 3, f_zomb, c_zn = 10, c_zspd = 1, c_zdif = 1;
static const char *const O_GWP[] = { "Sans arme", "Pistolet", "Arme auto", "Lourde" }, *const O_ZSPD[] = { "Lente", "Normale", "Rapide" }, *const O_ZDIF[] = { "Facile", "Normal", "Difficile" };
static int cr_n(int k) { int n = 0; for (int i = 0; i < g_ncr; i++) n += g_cr[i].k == k; return n; }
static int a_nous(int e) { for (int i = 0; i < g_ncr; i++) if (g_cr[i].e == e) return 1; return 0; }
static void arme_de(int e, int k) { static const char *const W[] = { 0, "WEAPON_PISTOL", "WEAPON_CARBINERIFLE", "WEAPON_COMBATMG" }; if (k > 0) NC(n_GIVE_WEAPON_TO_PED, e, joaat(W[k]), 9999, 0, 1); }
static void ne(int k, u32 h)                                /* modele pret : on cree la personne */
{
    if (g_ncr >= NEL(g_cr)) { bad("Trop de monde"); return; }
    float a = alea(0, 6.28f), r = k == Q_ZOMBIE ? alea(18, 45) : k == Q_ENNEMI ? 25.f : alea(2, 4); V3 p = { POS.x + f_cos(a) * r, POS.y + f_sin(a) * r, POS.z }; static float z; z = 0;
    if (NB(n_GET_GROUND_Z_FOR_3D_COORD, p.x, p.y, p.z + 8.f, &z, 0, 0)) p.z = z + 1.f;
    int e = NI(n_CREATE_PED, k == Q_ANIMAL ? 28 : 26, h, V(p), alea(0, 360), 0, 1); if (!e) { bad("Création refusée"); return; }
    NC(n_SET_ENTITY_AS_MISSION_ENTITY, e, 1, 1); g_cr[g_ncr].e = e; g_cr[g_ncr++].k = k;
    if (k == Q_GARDE || k == Q_ANIMAL) { int gr = NI(n_GET_PLAYER_GROUP, PL); NC(n_SET_PED_AS_GROUP_MEMBER, e, gr); NC(n_SET_PED_NEVER_LEAVES_GROUP, e, 1); NC(n_SET_PED_RELATIONSHIP_GROUP_HASH, e, joaat("PLAYER")); }
    if (k == Q_GARDE) { arme_de(e, c_gwp); NC(n_SET_PED_COMBAT_ATTRIBUTES, e, 46, 1); NC(n_SET_PED_ACCURACY, e, 60); NC(n_SET_PED_ARMOUR, e, 100); NC(n_SET_ENTITY_INVINCIBLE, e, f_ggod, 0); }
    if (k == Q_ENNEMI) { arme_de(e, 1 + (int)(rnd() % 2)); NC(n_SET_PED_COMBAT_ATTRIBUTES, e, 46, 1); NC(n_TASK_COMBAT_PED, e, PED, 0, 16); }
    if (k == Q_ZOMBIE) {
        static const int HP[] = { 120, 200, 450 }; static const char *const CL = "move_m@drunk@verydrunk";
        NC(n_SET_BLOCKING_OF_NON_TEMPORARY_EVENTS, e, 1); NC(n_SET_ENTITY_HEALTH, e, HP[c_zdif], 0, 0); NC(n_APPLY_PED_BLOOD, e, 3, 0.f, 0.f, 0.f, "wound_sheet"); NC(n_SET_PED_SUFFERS_CRITICAL_HITS, e, c_zdif < 2);
        NC(n_REQUEST_ANIM_SET, CL); if (NB(n_HAS_ANIM_SET_LOADED, CL)) NC(n_SET_PED_MOVEMENT_CLIPSET, e, CL, 1.f);
        NC(n_TASK_GO_TO_ENTITY, e, PED, -1, 1.f, c_zdif == 0 ? 1.f : c_zdif == 1 ? 2.f : 3.f, 0.f, 0);
    }
}
static void a_guard(int k) { static const char *const G[] = { "s_m_m_security_01", "s_m_y_blackops_01", "s_m_m_bouncer_01" }, *const F[] = { "g_m_y_ballaeast_01", "g_m_y_lost_01", "g_m_y_mexgoon_01" }; int n = k == Q_GARDE ? c_gn : c_foes; if (k == Q_GARDE && n + cr_n(k) > 7) n = 7 - cr_n(k); if (n <= 0) { bad("7 gardes au maximum"); return; } for (int i = 0; i < n; i++) demande(k, joaat((k == Q_GARDE ? G : F)[rnd() % 3])); good(k == Q_GARDE ? "Les gardes arrivent" : "Ils arrivent"); }
static void cr_ote(int i) { efface(g_cr[i].e); g_cr[i] = g_cr[--g_ncr]; }
static void a_gdel(int k) { if (k == 1) { if (g_ncr) cr_ote(g_ncr - 1); } else for (int i = g_ncr - 1; i >= 0; i--) if (k == 2 ? g_cr[i].k == Q_ZOMBIE : g_cr[i].k != Q_ZOMBIE) cr_ote(i); if (k == 2) f_zomb = 0; good("Partis"); }
static void a_gcall(int k) { int s = 0; for (int i = 0; i < g_ncr; i++) if (g_cr[i].k == Q_GARDE) { if (!k) { V3 p = POS; p.x += alea(-2, 2); p.y += alea(-2, 2); place(g_cr[i].e, p); } else if (VEH5) for (; s < 8; s++) if (NB(n_IS_VEHICLE_SEAT_FREE, VEH5, s, 0)) { NC(n_SET_PED_INTO_VEHICLE, g_cr[i].e, VEH5, s++); break; } } if (k && !VEH5) bad("Monte dans une voiture"); else snd(3); }
static void a_ggod(int v) { for (int i = 0; i < g_ncr; i++) if (g_cr[i].k == Q_GARDE) NC(n_SET_ENTITY_INVINCIBLE, g_cr[i].e, v, 0); }
static void cr_tick(void)
{
    if (TOUS(30)) for (int i = g_ncr - 1; i >= 0; i--) {
        int e = g_cr[i].e; if (!NB(n_DOES_ENTITY_EXIST, e)) { g_cr[i] = g_cr[--g_ncr]; continue; }
        int mort = NB(n_IS_ENTITY_DEAD, e, 0); if ((mort || g_cr[i].k == Q_ZOMBIE) && dist5(pos(e), POS) > (mort ? 40.f : 90.f)) { cr_ote(i); continue; }
        if (mort || g_cr[i].k != Q_ZOMBIE) continue; if (dist5(pos(e), POS) < 2.2f) NC(n_TASK_COMBAT_PED, e, PED, 0, 16); else if (TOUS(120)) NC(n_TASK_GO_TO_ENTITY, e, PED, -1, 1.f, c_zdif == 0 ? 1.f : c_zdif == 1 ? 2.f : 3.f, 0.f, 0);
    }
    static const int EV[] = { 180, 70, 25 }; static const char *const Z[] = { "u_m_y_zombie_01", "a_m_m_tramp_01", "a_f_m_trampbeac_01", "s_m_y_autopsy_01" };
    if (f_zomb && TOUS(EV[c_zspd])) { int n = cr_n(Q_ZOMBIE); for (int i = 0; i < NEL(g_q); i++) n += g_q[i].k == Q_ZOMBIE; if (n < c_zn) demande(Q_ZOMBIE, joaat(Z[rnd() % 4])); }
}

/* ---- vehicules : apparition et tuning ---- */
static void tune(int v, int k)                              /* 1 performances, 2 style au hasard */
{
    NC(n_SET_VEHICLE_MOD_KIT, v, 0);
    for (int m = 0; m < 49; m++) {
        int perf = m == 11 || m == 12 || m == 13 || m == 15 || m == 16, tg = m >= 17 && m <= 22; if (tg || (perf ? !(k & 1) : !(k & 2)) || m == 23 || m == 24) continue;
        int n = NI(n_GET_NUM_VEHICLE_MODS, v, m); if (n > 0) NC(n_SET_VEHICLE_MOD, v, m, perf ? n - 1 : (int)(rnd() % (u32)n), 0);
    }
    if (k & 1) NC(n_TOGGLE_VEHICLE_MOD, v, 18, 1); if (k & 2) { NC(n_TOGGLE_VEHICLE_MOD, v, 22, 1); NC(n_SET_VEHICLE_COLOURS, v, (int)(rnd() % 160), (int)(rnd() % 160)); }
}
static void ne_veh(u32 h, int tir)
{
    V3 d = cam_dir5(), p; if (tir) p = vadd(cam_pos(), vmul(d, 9.f)); else { float a = NF(n_GET_ENTITY_HEADING, PED) / DEG; p = (V3){ POS.x - f_sin(a) * (c_inside ? 0.f : 5.f), POS.y + f_cos(a) * (c_inside ? 0.f : 5.f), POS.z + .5f }; }
    float cap = tir ? head_of(d) * DEG : NF(n_GET_ENTITY_HEADING, moi()); V3 el = VEH5 ? vit(VEH5) : (V3){ 0 };
    if (!tir && c_replace && g_lastv && g_lastv != VEH5) { efface(g_lastv); g_lastv = 0; }
    int old = VEH5; if (!tir && c_inside && old) { NC(n_SET_ENTITY_COLLISION, old, 0, 0); p = pos(old); }
    int v = NI(n_CREATE_VEHICLE, h, V(p), cap, 0, 1, 0); if (!v) { if (old && !tir) NC(n_SET_ENTITY_COLLISION, old, 1, 1); bad("Création refusée"); return; }
    NC(n_SET_VEHICLE_HAS_BEEN_OWNED_BY_PLAYER, v, 1);
    if (tir) { pousse(v, vmul(d, 60.f)); static int t[8], k; if (t[k]) efface(t[k]); t[k] = v; NC(n_SET_ENTITY_AS_MISSION_ENTITY, v, 1, 1); k = (k + 1) % 8; return; }
    NC(n_SET_ENTITY_AS_MISSION_ENTITY, v, 1, 1);
    if (c_inside) { NC(n_SET_PED_INTO_VEHICLE, PED, v, -1); NC(n_SET_VEHICLE_ENGINE_ON, v, 1, 1, 0); if (old) { pousse(v, el); if (c_replace && old == g_lastv) efface(old); else NC(n_SET_ENTITY_COLLISION, old, 1, 1); } }
    else NC(n_SET_VEHICLE_ON_GROUND_PROPERLY, v, 5.f);
    if (c_maxed) tune(v, c_maxed); g_lastv = v; good("Véhicule prêt");
}
static int g_moi_ch; static u32 g_moi_h;
static void q_tick(void)
{
    for (int i = 0; i < NEL(g_q); i++) if (g_q[i].k) {
        if (!NB(n_HAS_MODEL_LOADED, g_q[i].h)) { NC(n_REQUEST_MODEL, g_q[i].h); if (++g_q[i].w > 400) { g_q[i].k = 0; bad("Modèle trop long à charger"); } continue; }
        int k = g_q[i].k; u32 h = g_q[i].h; g_q[i].k = 0;
        if (k == Q_VEH || k == Q_TIR) ne_veh(h, k == Q_TIR);
        else if (k == Q_MOI) { if (!g_moi_ch) { g_moi_h = (u32)NI(n_GET_ENTITY_MODEL, PED); g_moi_ch = 1; } NC(n_SET_PLAYER_MODEL, PL, h); PED = NI(n_PLAYER_PED_ID); NC(n_SET_PED_DEFAULT_COMPONENT_VARIATION, PED); if (h == g_moi_h) g_moi_ch = 0; good("Te voilà changé"); }
        else ne(k, h);
        NC(n_SET_MODEL_AS_NO_LONGER_NEEDED, h); return;     /* une creation par tour */
    }
}
static void a_spawn(int i) { if (demande(Q_VEH, joaat(D5_VEH[i].m))) say("Arrive..."); else bad("Absent de ta version du jeu"); }
static void a_vrand(int a) { (void)a; a_spawn((int)(rnd() % 600)); }
static void a_vdel(int a) { (void)a; if (g_lastv && NB(n_DOES_ENTITY_EXIST, g_lastv)) { efface(g_lastv); g_lastv = 0; good("Retiré"); } else bad("Rien à retirer"); }

/* ================================================================== joueur */
static int f_god, f_life, f_norag, f_stam, f_focus, f_breath, f_inv, f_ignore, f_rew, c_slow, f_jump, c_jump = 3, f_multi, f_dash, f_wing, f_soft, f_slowjump, f_run, c_run, f_swim, f_sweat, c_sweat, f_drunk, f_aura, c_auracol, c_ff, c_ffr = 10, f_lock, c_cash = 3;
static int f_nc, c_ncs = 3, f_slowaim, f_tstop;
static const char *const O_SLOW[] = { "Non", "75 %", "50 %", "25 %" }, *const O_RUN[] = { "+15 %", "+25 %", "+35 %", "+49 % (max du jeu)" }, *const O_AURA[] = { "Rouge", "Bleu", "Blanc", "Vert", "Arc-en-ciel" };
static const char *const O_FF[] = { "Non", "Pousser", "Exploser", "Les deux" }, *const O_CASH[] = { "1 000 $", "10 000 $", "100 000 $", "1 000 000 $", "10 000 000 $", "1 milliard $" }; static const int CASHV[] = { 1000, 10000, 100000, 1000000, 10000000, 1000000000 };
static void a_heal(int a) { (void)a; int m = NI(n_GET_ENTITY_MAX_HEALTH, PED); NC(n_SET_ENTITY_HEALTH, PED, m, 0, 0); good("Soigné"); }
static void a_armor(int a) { (void)a; int m = NI(n_GET_PLAYER_MAX_ARMOUR, PL); NC(n_SET_PED_ARMOUR, PED, m); good("Armure au maximum"); }
static void a_clean(int a) { (void)a; NC(n_CLEAR_PED_BLOOD_DAMAGE, PED); NC(n_RESET_PED_VISIBLE_DAMAGE, PED); NC(n_CLEAR_PED_WETNESS, PED); NC(n_SET_PED_SWEAT, PED, 0.f); good("Tout propre"); }
static void a_ragdoll(int a) { (void)a; if (VEH5) { bad("Descends d'abord"); return; } NC(n_SET_PED_CAN_RAGDOLL, PED, 1); NC(n_SET_PED_TO_RAGDOLL, PED, 3000, 3000, 0, 0, 0, 0); }
static void a_up(int a) { V3 v = vit(moi()); v.z = (float)a; if (!VEH5) { NC(n_GIVE_WEAPON_TO_PED, PED, joaat("GADGET_PARACHUTE"), 1, 0, 0); } pousse(moi(), v); snd(3); }
static void a_skydive(int a) { (void)a; if (VEH5) { bad("Descends d'abord"); return; } V3 p = POS; p.z += 700.f; NC(n_GIVE_WEAPON_TO_PED, PED, joaat("GADGET_PARACHUTE"), 1, 0, 0); place(PED, p); good("700 m de chute. Parachute donné."); }
static const char *heros(void) { u32 m = (u32)NI(n_GET_ENTITY_MODEL, PED); return m == joaat("player_zero") ? "SP0_" : m == joaat("player_one") ? "SP1_" : m == joaat("player_two") ? "SP2_" : 0; }
static u32 cle(const char *p, const char *s) { char b[64]; scpy(b, 64, p); scat(b, 64, s); return joaat(b); }
static int stat_lit(u32 h) { static u64 v; v = 0; NC(n_STAT_GET_INT, h, &v, -1); return (int)(u32)v; }
static void a_cash(int k) { const char *p = heros(); if (!p) { bad("Reprends Michael, Franklin ou Trevor"); return; } u32 h = cle(p, "TOTAL_CASH"); i64 n = (i64)stat_lit(h) + (k ? -(i64)CASHV[c_cash] : CASHV[c_cash]); if (n < 0) n = 0; if (n > 2147483647) n = 2147483647; NC(n_STAT_SET_INT, h, (int)n, 1); good(k ? "Retiré" : "Ajouté"); }
/* capacites : 7 jauges par personnage */
static const char *const ST_N[] = { "SPECIAL_ABILITY_UNLOCKED", "STAMINA", "STRENGTH", "LUNG_CAPACITY", "SHOOTING_ABILITY", "WHEELIE_ABILITY", "FLYING_ABILITY", "STEALTH_ABILITY" }, *const O_HERO[] = { "Michael", "Franklin", "Trevor" }; static int c_hero, c_st[8];
static const char *hp_(void) { static const char *const P[] = { "SP0_", "SP1_", "SP2_" }; return P[c_hero]; }
static void st_lire(int v) { (void)v; for (int i = 0; i < 8; i++) c_st[i] = stat_lit(cle(hp_(), ST_N[i])); }
static void st_ecrit(int v) { (void)v; for (int i = 0; i < 8; i++) if (stat_lit(cle(hp_(), ST_N[i])) != c_st[i]) NC(n_STAT_SET_INT, cle(hp_(), ST_N[i]), c_st[i], 1); }
static void a_stmax(int a) { (void)a; for (int i = 0; i < 8; i++) c_st[i] = 100; st_ecrit(0); good("Tout au maximum"); }
/* faim et soif */
static int f_hung, f_hbars = 1, c_hmin = 48, c_tmin = 30, c_hwarn = 20, c_hdmg = 1; static float hg_f = 100, hg_s = 100;
static void a_hfill(int k) { static const char *const A[][2] = { { 0, 0 }, { "mp_player_inteat@burger", "mp_player_int_eat_burger" }, { "mp_player_intdrink", "loop_bottle" } }; if (!k || k == 1) hg_f = 100; if (!k || k == 2) hg_s = 100; if (k && !VEH5) { NC(n_REQUEST_ANIM_DICT, A[k][0]); if (NB(n_HAS_ANIM_DICT_LOADED, A[k][0])) NC(n_TASK_PLAY_ANIM, PED, A[k][0], A[k][1], 8.f, -8.f, 2500, 48, 0.f, 0, 0, 0); } good("C'est mieux"); }
/* no-clip : meme reglage que la version PS5 */
static V3 nc_p;
static void noclip(void)
{
    static int on; int e = moi();
    if (f_nc && !on) { on = 1; nc_p = pos(e); } if (!f_nc) { if (on) { on = 0; NC(n_SET_ENTITY_COLLISION, e, 1, 1); NC(n_FREEZE_ENTITY_POSITION, e, 0); } return; }
    static const float VN[] = { .10f, .22f, .5f, 1.f, 1.75f, 2.75f, 4.f, 6.f, 8.f, 10.f }; static const int D[] = { 24, 25, 21, 22, 36, 44, 37, 71, 72, 59, 60, 63, 64, 75, 140, 141, 142, 143 };
    for (int i = 0; i < NEL(D); i++) NC(n_DISABLE_CONTROL_ACTION, 0, D[i], 1);
    if (!S.open && FRONT(g_r2)) { f_nc = 0; return; } if (!S.open && FRONT(g_l2)) c_ncs = c_ncs % 10 + 1;
    V3 d = cam_dir5(), r = vnorm((V3){ d.y, -d.x, 0 }); float v = VN[c_ncs - 1] * g_dt * 60.f, f = -NF(n_GET_DISABLED_CONTROL_NORMAL, 0, 31), s = NF(n_GET_DISABLED_CONTROL_NORMAL, 0, 30); if (f_abs(f) < .1f) f = 0; if (f_abs(s) < .1f) s = 0;
    nc_p = vadd(nc_p, vadd(vmul(d, f * v), vmul(r, s * v))); if (NB(n_IS_DISABLED_CONTROL_PRESSED, 0, g_kbm ? 22 : 44)) nc_p.z += v; if (NB(n_IS_DISABLED_CONTROL_PRESSED, 0, g_kbm ? 36 : 37)) nc_p.z -= v;
    NC(n_SET_ENTITY_COLLISION, e, 0, 0); NC(n_FREEZE_ENTITY_POSITION, e, 1); place(e, nc_p); NC(n_SET_ENTITY_HEADING, e, head_of(d) * DEG);
}
static struct { V3 p, r, v; int e; } rw[900]; static int rw_n, rw_h;
static void rembobine(void)
{
    static int en; if (!f_rew || f_nc) { rw_n = 0; return; } int e = moi();
    if (TENU(g_l3) && !S.open && rw_n) { int i = rw_h = (rw_h + 899) % 900; rw_n--; if (rw[i].e == e) { place(e, rw[i].p); NC(n_SET_ENTITY_ROTATION, e, V(rw[i].r), 2, 1); pousse(e, rw[i].v); en = 1; } else rw_n = 0; return; }
    if (en) { en = 0; snd(5); } rw[rw_h].p = pos(e); rw[rw_h].r = NV5(n_GET_ENTITY_ROTATION, e, 2); rw[rw_h].v = vit(e); rw[rw_h].e = e; rw_h = (rw_h + 1) % 900; if (rw_n < 900) rw_n++;
}
static void coul(int k, int *c) { static const u8 C[][3] = { { 224, 24, 44 }, { 20, 80, 220 }, { 255, 255, 255 }, { 30, 220, 80 } }; if (k < 4) { c[0] = C[k][0]; c[1] = C[k][1]; c[2] = C[k][2]; } else { float t = (float)(g_t / 1000 % 3000) / 3000.f * 6.2831853f; c[0] = (int)(127 + 127 * f_sin(t)); c[1] = (int)(127 + 127 * f_sin(t + 2.09f)); c[2] = (int)(127 + 127 * f_sin(t + 4.19f)); } }
static void rel(int *was, int on, void (*f)(int)) { if (on || *was) f(on); *was = on; }   /* chaque tour quand allume, une fois quand on coupe */
static void on_god(int v) { NC(n_SET_PLAYER_INVINCIBLE, PL, v); }
static void on_rag(int v) { NC(n_SET_PED_CAN_RAGDOLL, PED, !v); }
static void on_brea(int v) { NC(n_SET_PED_MAX_TIME_UNDERWATER, PED, v ? 100000.f : 30.f); }
static void on_inv(int v) { NC(n_SET_ENTITY_VISIBLE, PED, !v, 0); }
static void on_ign(int v) { NC(n_SET_EVERYONE_IGNORE_PLAYER, PL, v); NC(n_SET_POLICE_IGNORE_PLAYER, PL, v); }
static void on_run(int v) { static const float R[] = { 1.15f, 1.25f, 1.35f, 1.49f }; NC(n_SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER, PL, v ? R[c_run] : 1.f); }
static void on_swim(int v) { NC(n_SET_SWIM_MULTIPLIER_FOR_PLAYER, PL, v ? 1.49f : 1.f); }
static void on_drunk(int v) { static int d; if (v == d) { if (v && TOUS(300)) NC(n_SHAKE_GAMEPLAY_CAM, "DRUNK_SHAKE", 1.f); return; } static const char *const C = "move_m@drunk@verydrunk"; if (v) { NC(n_REQUEST_ANIM_SET, C); if (!NB(n_HAS_ANIM_SET_LOADED, C)) return; NC(n_SET_PED_MOVEMENT_CLIPSET, PED, C, 1.f); NC(n_SHAKE_GAMEPLAY_CAM, "DRUNK_SHAKE", 1.f); } else { NC(n_RESET_PED_MOVEMENT_CLIPSET, PED, 0.f); NC(n_STOP_GAMEPLAY_CAM_SHAKING, 1); } d = v; }
static void joueur_tick(void)
{
    static int w[8]; rel(&w[0], f_god, on_god); rel(&w[1], f_norag, on_rag); rel(&w[2], f_breath, on_brea); rel(&w[3], f_inv, on_inv); rel(&w[4], f_ignore, on_ign); rel(&w[5], f_run, on_run); rel(&w[6], f_swim, on_swim); rel(&w[7], f_drunk, on_drunk);
    if (f_life) { int m = NI(n_GET_ENTITY_MAX_HEALTH, PED); if (!NB(n_IS_ENTITY_DEAD, PED, 0) && NI(n_GET_ENTITY_HEALTH, PED) < m) NC(n_SET_ENTITY_HEALTH, PED, m, 0, 0); }
    if (f_stam) NC(n_RESTORE_PLAYER_STAMINA, PL, 1.f); if (f_focus && TOUS(20)) NC(n_SPECIAL_ABILITY_FILL_METER, PL, 1, 0); if (f_sweat && TOUS(30)) NC(n_SET_PED_SWEAT, PED, (float)c_sweat);
    int air = !VEH5 && NB(n_IS_ENTITY_IN_AIR, PED) && !f_nc; static int sauts, spec; float sol = NF(n_GET_ENTITY_HEIGHT_ABOVE_GROUND, PED);
    if (f_jump && !VEH5) { static int saut; int j = NB(n_IS_PED_JUMPING, PED); if (j && !saut) { V3 v = vit(PED); v.z = 4.f + 2.4f * (float)c_jump; pousse(PED, v); spec = 1; } saut = j; }
    if (!air) { sauts = 0; if (spec) spec--; } else if (!S.open) {
        if (f_multi && FRONT(g_carre) && sauts < 6) { V3 v = vit(PED); v.z = 9.f; pousse(PED, v); sauts++; spec = 30; }
        if (f_dash && FRONT(g_rond)) { pousse(PED, vmul(cam_dir5(), 32.f)); spec = 30; }
        if (f_wing && TENU(g_carre) && vit(PED).z < 0.f) { V3 d = cam_dir5(), v = vmul(d, 22.f - 26.f * d.z); if (v.z > -1.5f) v.z = -1.5f; pousse(PED, v); spec = 30; }
        if (f_soft && spec) { V3 v = vit(PED); if (v.z < -6.f && sol < 12.f) { v.z = -5.f; pousse(PED, v); } }
    }
    if ((f_jump || f_multi || f_dash || f_wing) && !f_god) NC(n_SET_ENTITY_PROOFS, PED, 0, 0, 0, spec > 0, 0, 0, 0, 0);   /* pas de degat de chute apres un saut special */
    float ts = c_slow == 1 ? .75f : c_slow == 2 ? .5f : c_slow == 3 ? .25f : 1.f; if (f_slowjump && air && sol > 2.f) ts *= .4f; if (f_slowaim && TENU(g_l2) && !VEH5 && !S.open && !f_nc) ts = ts > .4f ? .4f : ts;
    static float ots = 1.f; if (ts != ots || ts < 1.f) NC(n_SET_TIME_SCALE, ts); ots = ts;
    if (f_aura) { int c[3]; coul(c_auracol, c); NC(n_DRAW_LIGHT_WITH_RANGE, POS.x, POS.y, POS.z + .4f, c[0], c[1], c[2], 7.f, 6.f); }
    if (c_ff && TOUS(4)) {
        VEHS(e, (float)c_ffr) { if (e == g_lastv) continue; if (c_ff & 2) NC(n_EXPLODE_VEHICLE, e, 1, 0); if (c_ff & 1) { V3 d = vmul(vnorm(vsub(pos(e), POS)), 22.f); d.z = 5.f; pousse(e, d); } }
        PEDS(e, (float)c_ffr) if (!a_nous(e) && !NB(n_IS_PED_IN_ANY_VEHICLE, e, 0)) { NC(n_SET_PED_TO_RAGDOLL, e, 1500, 1500, 0, 0, 0, 0); V3 d = vmul(vnorm(vsub(pos(e), POS)), 14.f); d.z = 4.f; pousse(e, d); }
    }
    if (f_lock && TOUS(30)) { static const char *was; static int v0; const char *p = heros(); if (p) { u32 h = cle(p, "TOTAL_CASH"); int v = stat_lit(h); if (p == was && v < v0) NC(n_STAT_SET_INT, h, v0, 1); else v0 = v; } was = p; }
    if (f_hung) {
        hg_f -= g_dt * 100.f / (60.f * (float)c_hmin); hg_s -= g_dt * 100.f / (60.f * (float)c_tmin); if (hg_f < 0) hg_f = 0; if (hg_s < 0) hg_s = 0; static u64 nx; int vide = (hg_f <= 0) + (hg_s <= 0);
        if (g_t > nx) { nx = g_t + 1000000; if (vide && c_hdmg && !f_god) { int h = NI(n_GET_ENTITY_HEALTH, PED) - vide * c_hdmg; if (h > 0) NC(n_SET_ENTITY_HEALTH, PED, h, 0, 0); } }
        if (f_hbars && !S.open) for (int i = 0; i < 2; i++) { float q = i ? hg_s : hg_f, x = .90f, y = .93f + .018f * (float)i, l = .08f * q / 100.f; int bas = q < (float)c_hwarn && g_t / 400000 & 1; NC(n_DRAW_RECT, x, y, .082f, .012f, 6, 14, 36, 200, 0); if (!bas) NC(n_DRAW_RECT, x - .04f + l * .5f, y, l, .008f, i ? 40 : 226, i ? 120 : 32, i ? 230 : 56, 255, 0); }
    }
    noclip(); rembobine();
}

/* ================================================================== recherche */
static int c_stars, f_wlock, f_wnever, f_wpol, c_wdiff; static char w_l1[24]; static const char *const O_STARS[] = { "Aucune", "1 étoile", "2 étoiles", "3 étoiles", "4 étoiles", "5 étoiles" }, *const O_DIFF[] = { "Jeu", "Très facile", "Facile", "Normal", "Difficile", "Très difficile" };
static void w_met(int n) { NC(n_SET_PLAYER_WANTED_LEVEL, PL, n, 0); NC(n_SET_PLAYER_WANTED_LEVEL_NOW, PL, 0); }
static void a_wset(int a) { (void)a; w_met(c_stars); good(O_STARS[c_stars]); }
static void a_wclear(int a) { (void)a; NC(n_CLEAR_PLAYER_WANTED_LEVEL, PL); good("Recherche effacée"); }
static void a_wdiff(int v) { static const float D[] = { 0, .1f, .3f, .5f, .8f, 1.f }; if (v) NC(n_SET_WANTED_LEVEL_DIFFICULTY, PL, D[v]); else NC(n_RESET_WANTED_LEVEL_DIFFICULTY, PL); }
static void on_pol(int v) { NC(n_SET_POLICE_IGNORE_PLAYER, PL, v); }
static void rech_tick(void)
{
    static int lk = -1, a, b; int n = NI(n_GET_PLAYER_WANTED_LEVEL, PL); g_stars_ui = n; w_l1[0] = 0; snum(w_l1, 24, n);
    if (f_wlock) { if (lk < 0) lk = n; else if (n != lk) w_met(lk); } else lk = -1;
    if (f_wnever) { NC(n_CLEAR_PLAYER_WANTED_LEVEL, PL); NC(n_SET_MAX_WANTED_LEVEL, 0); a = 1; } else if (a) { NC(n_SET_MAX_WANTED_LEVEL, 5); a = 0; } rel(&b, f_wpol, on_pol);
}

/* ================================================================== vehicule */
static int f_vgod, f_vtyre, f_vlock, f_vflip, f_vsteal, f_vnit, c_vboost = 40, c_vtop, c_vmax, f_vfly, f_vjump, f_vwater, f_vstick, f_vdrift, f_vmag, f_rainbow, c_rspd = 4, c_vlight, c_vblink, c_vsiren, f_valarm, f_vdoor, c_vdirt, c_pzone, c_pcol, c_pfin, c_hpow = 100, f_hdrift, f_hlow, f_neon, f_vauto;
static const char *const O_LIGHT[] = { "Auto", "Non", "Oui" }, *const O_BLINK[] = { "Non", "Gauche", "Droite", "Warnings" }, *const O_SIREN[] = { "Jeu", "Sirène", "Lumières seules", "Coupée" }, *const O_ZONE[] = { "Carrosserie", "Secondaire", "Tout", "Reflet nacré", "Jantes" }, *const O_FIN[] = { "Couleur du jeu", "Chrome", "Or brossé", "Noir mat", "Blanc mat" };
static int need(void) { if (!VEH5) bad("Monte dans un véhicule"); return VEH5; }
static void a_vfix(int k) { int v = need(); if (!v) return; if (k) { NC(n_SET_VEHICLE_FIXED, v); NC(n_SET_VEHICLE_DEFORMATION_FIXED, v); NC(n_SET_VEHICLE_DIRT_LEVEL, v, 0.f); } NC(n_SET_VEHICLE_ENGINE_HEALTH, v, 1000.f); NC(n_SET_VEHICLE_PETROL_TANK_HEALTH, v, 1000.f); NC(n_SET_VEHICLE_UNDRIVEABLE, v, 0); NC(n_SET_VEHICLE_ENGINE_ON, v, 1, 1, 0); good("Réparé"); }
static void a_vup(int a) { (void)a; int v = need(); if (v) { V3 r = NV5(n_GET_ENTITY_ROTATION, v, 2); NC(n_SET_ENTITY_ROTATION, v, 0.f, 0.f, r.z, 2, 1); NC(n_SET_VEHICLE_ON_GROUND_PROPERLY, v, 5.f); snd(3); } }
static void a_vdirt(int p) { int v = need(); if (v) NC(n_SET_VEHICLE_DIRT_LEVEL, v, .15f * (float)p); }
static void a_vwash(int a) { (void)a; c_vdirt = 0; int v = need(); if (v) { NC(n_SET_VEHICLE_DIRT_LEVEL, v, 0.f); NC(n_WASH_DECALS_FROM_VEHICLE, v, 1.f); good("Lavé"); } }
static void a_tow(int on) { int v = need(); if (!v) return; if (!on) { NC(n_DETACH_VEHICLE_FROM_TRAILER, v); snd(3); return; } int b = 0; float bd = 30.f; VEHS(e, 30.f) if (NI(n_GET_VEHICLE_CLASS, e) == 11 && dist5(pos(e), POS) < bd) { bd = dist5(pos(e), POS); b = e; } if (!b) { bad("Pas de remorque à 30 m"); return; } NC(n_ATTACH_VEHICLE_TO_TRAILER, v, b, 30.f); good("Accrochée"); }
static void a_vboost(int a) { (void)a; int v = need(); if (v) { float s = NF(n_GET_ENTITY_SPEED, v) + (float)c_vboost; NC(n_SET_VEHICLE_FORWARD_SPEED, v, s); } }
static void a_vtop(int p) { if (VEH5) NC(n_MODIFY_VEHICLE_TOP_SPEED, VEH5, (float)p); }
static void a_vtrick(int k) { int v = need(); if (!v) return; V3 s = vit(v); s.z += 9.f; pousse(v, s); static const float R[3][3] = { { -6.5f, 0, 0 }, { 0, 6.5f, 0 }, { 0, 0, 6.5f } }; NC(n_APPLY_FORCE_TO_ENTITY, v, 1, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0, 1, 1, 1, 0, 1); V3 d = NV5(n_GET_ENTITY_FORWARD_VECTOR, v), r = { d.y, -d.x, 0 }, w = k == 0 ? vmul(r, R[0][0]) : k == 1 ? vmul(d, R[1][1]) : (V3){ 0, 0, R[2][2] }; NC(n_SET_ENTITY_ANGULAR_VELOCITY, v, V(w)); }
static int marqueur(V3 *o) { int b = NI(n_GET_FIRST_BLIP_INFO_ID, 8); if (!b || !NB(n_DOES_BLIP_EXIST, b)) return 0; *o = NV5(n_GET_BLIP_INFO_ID_COORD, b); return 1; }
static void a_vdrive(int a) { (void)a; V3 m; if (!drv()) { bad("Prends le volant"); return; } if (!marqueur(&m)) { bad("Pose un marqueur sur la carte"); return; } NC(n_TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE, PED, VEH5, V(m), 28.f, 786603, 15.f); f_vauto = 1; good("C'est parti. Gâchette pour reprendre."); }
static void a_vcrand(int a) { (void)a; int v = need(); if (v) { tune(v, 2); good("Nouveau style"); } } static void a_vcmax(int a) { (void)a; int v = need(); if (v) { tune(v, 1); good("Performances au maximum"); } }
static void peint(int c) { int v = need(); if (!v) return; static u64 a, b, p, r; a = b = p = r = 0; NC(n_CLEAR_VEHICLE_CUSTOM_PRIMARY_COLOUR, v); NC(n_CLEAR_VEHICLE_CUSTOM_SECONDARY_COLOUR, v); NC(n_GET_VEHICLE_COLOURS, v, &a, &b); NC(n_GET_VEHICLE_EXTRA_COLOURS, v, &p, &r); int A = (int)a, B = (int)b, Pn = (int)p, R = (int)r; if (c_pzone == 0 || c_pzone == 2) A = c; if (c_pzone == 1 || c_pzone == 2) B = c; if (c_pzone == 3) Pn = c; if (c_pzone == 4) R = c; NC(n_SET_VEHICLE_COLOURS, v, A, B); NC(n_SET_VEHICLE_EXTRA_COLOURS, v, Pn, R); }
static void a_pcol(int v) { peint(v); } static void a_pfin(int k) { static const int C[] = { 0, 120, 159, 12, 131 }; peint(k ? C[k] : c_pcol); }
static void a_hreset(int a) { c_hpow = 100; c_vtop = 0; f_hdrift = f_hlow = 0; if (a) { c_hpow = a == 1 ? 180 : 140; f_hdrift = a == 2; } a_vtop(0); good(a ? "Réglé" : "D'origine"); }
static void a_vbreak(int k) { int v = need(); if (!v) return; if (k == 0) NC(n_SET_VEHICLE_ENGINE_ON, v, 0, 1, 1); else if (k == 1) NC(n_SET_VEHICLE_PETROL_TANK_HEALTH, v, 400.f); else if (k == 2) for (int i = 0; i < 8; i++) NC(n_SET_VEHICLE_TYRE_BURST, v, i, 1, 1000.f); else if (k == 3) for (int i = 0; i < 8; i++) NC(n_SET_VEHICLE_DAMAGE, v, alea(-1, 1), alea(-2, 2), alea(-.3f, .5f), 800.f, 100.f, 1); else NC(n_EXPLODE_VEHICLE, v, 1, 0); snd(3); }
static void neons(int v, int on) { for (int i = 0; i < 4; i++) NC(n_SET_VEHICLE_NEON_ENABLED, v, i, on); }
static void veh_tick(void)
{
    static int last, g, ty, lk, dr, al, li, bl, si, dg, hl, po, mx, ne_; int v = VEH5;
    if (last && last != v && NB(n_DOES_ENTITY_EXIST, last)) { if (g) { NC(n_SET_ENTITY_INVINCIBLE, last, 0, 0); } if (lk) NC(n_SET_VEHICLE_DOORS_LOCKED, last, 1); if (dg) NC(n_SET_VEHICLE_REDUCE_GRIP, last, 0); if (mx) NC(n_SET_ENTITY_MAX_SPEED, last, 1000.f); }
    if (last != v) { g = ty = lk = dr = al = li = bl = si = dg = hl = po = mx = ne_ = 0; last = v; if (v && c_vtop) a_vtop(c_vtop); }
    if (f_vsteal && !v && TOUS(20)) VEHS(e, 12.f) { NC(n_SET_VEHICLE_DOORS_LOCKED, e, 1); NC(n_SET_VEHICLE_NEEDS_TO_BE_HOTWIRED, e, 0); }
    if (!v) return; int c = drv() && !S.open;
    if (f_vgod != g || (f_vgod && TOUS(60))) { NC(n_SET_ENTITY_INVINCIBLE, v, f_vgod, 0); NC(n_SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED, v, !f_vgod); g = f_vgod; } if (f_vtyre != ty) { NC(n_SET_VEHICLE_TYRES_CAN_BURST, v, !f_vtyre); ty = f_vtyre; } if (f_vlock != lk) { NC(n_SET_VEHICLE_DOORS_LOCKED, v, f_vlock ? 4 : 1); lk = f_vlock; }
    if (f_vflip && TOUS(60) && NB(n_IS_ENTITY_UPSIDEDOWN, v) && NF(n_GET_ENTITY_SPEED, v) < 3.f) a_vup(0);
    if (f_vdoor != dr) { if (f_vdoor) for (int i = 0; i < 6; i++) NC(n_SET_VEHICLE_DOOR_OPEN, v, i, 0, 0); else NC(n_SET_VEHICLE_DOORS_SHUT, v, 0); dr = f_vdoor; } if (f_valarm != al) { NC(n_SET_VEHICLE_ALARM, v, f_valarm); if (f_valarm) NC(n_START_VEHICLE_ALARM, v); al = f_valarm; }
    if (c_vlight != li) { NC(n_SET_VEHICLE_LIGHTS, v, c_vlight); li = c_vlight; } if (c_vblink != bl) { NC(n_SET_VEHICLE_INDICATOR_LIGHTS, v, 1, c_vblink == 1 || c_vblink == 3); NC(n_SET_VEHICLE_INDICATOR_LIGHTS, v, 0, c_vblink >= 2); bl = c_vblink; }
    if (c_vsiren != si) { if (c_vsiren) { NC(n_SET_VEHICLE_SIREN, v, c_vsiren != 3); NC(n_SET_VEHICLE_HAS_MUTED_SIRENS, v, c_vsiren == 2); } else NC(n_SET_VEHICLE_HAS_MUTED_SIRENS, v, 0); si = c_vsiren; }
    if (c_vmax != mx) { NC(n_SET_ENTITY_MAX_SPEED, v, c_vmax ? (float)c_vmax / 3.6f : 1000.f); mx = c_vmax; } if (c_hpow != 100 || po) { NC(n_SET_VEHICLE_CHEAT_POWER_INCREASE, v, (float)c_hpow / 100.f); po = c_hpow != 100; }
    int gl = f_hdrift || (f_vdrift && c && TENU(g_r1)); if (gl != dg) { NC(n_SET_VEHICLE_REDUCE_GRIP, v, gl); dg = gl; } if (f_hlow != hl) { NC(n_SET_REDUCED_SUSPENSION_FORCE, v, f_hlow); hl = f_hlow; }
    if (f_vauto) { if (!drv() || (c && (TENU(g_r2) || TENU(g_l2)))) { f_vauto = 0; NC(n_CLEAR_PED_TASKS, PED); say("Tu reprends le volant"); } }
    if (c && f_vnit && TENU(g_l3)) { V3 d = NV5(n_GET_ENTITY_FORWARD_VECTOR, v); pousse(v, vadd(vit(v), vmul(d, (float)c_vboost * g_dt))); } if (c && f_vjump && FRONT(g_l3)) { V3 s = vit(v); s.z += 9.f; pousse(v, s); }
    if (f_vfly && c && !f_nc) { V3 d = cam_dir5(); static float sp; float in = (float)TENU(g_r2) * 60.f * g_dt - (float)TENU(g_l2) * 90.f * g_dt; sp = f_clamp(sp + in, 0.f, 140.f); if (!TENU(g_r2)) sp *= 1.f - .3f * g_dt; NC(n_SET_ENTITY_ROTATION, v, pitch_of(d), 0.f, head_of(d) * DEG, 2, 1); pousse(v, vmul(d, sp)); NC(n_SET_VEHICLE_GRAVITY, v, 0); po |= 2; } else if (po & 2) { NC(n_SET_VEHICLE_GRAVITY, v, 1); po &= 1; }
    if (f_vwater && !f_vfly) { static float z; z = 0; V3 p = pos(v), s = vit(v); if (NB(n_GET_WATER_HEIGHT, V(p), &z) && p.z < z + .9f) { float k = f_clamp((z + .75f - p.z) * 6.f, 0.f, 9.f); if (s.z < k) { s.z = k; pousse(v, s); } NC(n_SET_VEHICLE_ENGINE_ON, v, 1, 1, 0); } }
    if (f_vstick && !f_vfly && NB(n_IS_ENTITY_IN_AIR, v) && NF(n_GET_ENTITY_HEIGHT_ABOVE_GROUND, v) < 2.5f) { V3 s = vit(v); s.z -= 40.f * g_dt; pousse(v, s); }
    if (f_vmag && TOUS(2)) VEHS(e, 60.f) if (!mission(e)) { V3 d = vsub(pos(v), pos(e)); if (vlen(d) > 9.f) pousse(e, vadd(vit(v), vmul(vnorm(d), 12.f))); }
    if (f_rainbow || f_neon) { float t = (float)(g_t / 1000 % 60000) * .0006f * (float)c_rspd; int r = (int)(127 + 127 * f_sin(t)), gg = (int)(127 + 127 * f_sin(t + 2.09f)), b = (int)(127 + 127 * f_sin(t + 4.19f)); if (f_rainbow) { NC(n_SET_VEHICLE_CUSTOM_PRIMARY_COLOUR, v, r, gg, b); NC(n_SET_VEHICLE_CUSTOM_SECONDARY_COLOUR, v, b, r, gg); } if (f_neon) { if (!ne_) neons(v, 1); NC(n_SET_VEHICLE_NEON_COLOUR, v, r, gg, b); } } if (ne_ && !f_neon) neons(v, 0); ne_ = f_neon;
}

/* ================================================================== armes */
static int f_winf, f_wnr, f_w1, f_wrap, f_wx10, f_winvis, c_wexp, f_wbolt, f_wstrike, f_wtp, f_wcar, c_wcar, f_wgrav, f_wpush, f_wfreeze;
static const char *const O_EXP[] = { "Non", "Grenade", "Bombe collante", "Molotov", "Obus de char", "Super carburant", "Voiture", "Avion", "Pompe essence", "Moto", "Vapeur", "Flammes", "Jet d'eau", "Bonbonne gaz", "Bateau", "Camion", "Balle explosive", "Fumée", "Lacrymo", "Feu d'artifice", "Boule de neige", "Canon orbital" }; static const u8 EXPV[] = { 0, 0, 2, 3, 5, 8, 7, 8, 9, 10, 11, 12, 13, 15, 17, 10, 18, 19, 20, 38, 39, 59 };
static const char *const O_WCAR[] = { "Au hasard", "Bus", "Moto", "Avion", "Bateau" };
static u32 arme(void) { static u64 h; h = 0; NC(n_GET_CURRENT_PED_WEAPON, PED, &h, 1); return (u32)h; }
static void explose(V3 p, int t, float r) { NC(n_ADD_EXPLOSION, V(p), t, r, 1, 0, .3f, 0); }
static void a_wgive(int i) { u32 h = joaat(D5_WEAP[i].m); if (!NB(n_IS_WEAPON_VALID, h)) { bad("Absente de ta version du jeu"); return; } NC(n_GIVE_WEAPON_TO_PED, PED, h, 9999, 0, 1); good("La voilà"); }
static void a_wall(int a) { (void)a; for (int i = 0; i < NEL(D5_WEAP); i++) { u32 h = joaat(D5_WEAP[i].m); if (NB(n_IS_WEAPON_VALID, h)) NC(n_GIVE_WEAPON_TO_PED, PED, h, 9999, 0, 0); } good("Toutes les armes données"); }
static void a_wnone(int a) { (void)a; NC(n_REMOVE_ALL_PED_WEAPONS, PED, 1); good("Plus d'armes"); }
static void a_wammo(int k) { if (k) { u32 h = arme(); int m = NI(n_GET_MAX_AMMO_IN_CLIP, PED, h, 1); NC(n_SET_AMMO_IN_CLIP, PED, h, m); } else for (int i = 0; i < NEL(D5_WEAP); i++) { u32 h = joaat(D5_WEAP[i].m); static u64 m; m = 0; if (NB(n_HAS_PED_GOT_WEAPON, PED, h, 0) && NB(n_GET_MAX_AMMO, PED, h, &m)) NC(n_SET_PED_AMMO, PED, h, (int)m, 0); } good("Munitions faites"); }
static void a_wput(int a) { (void)a; NC(n_SET_PED_DROPS_WEAPON, PED); snd(3); }
static void a_wimp(int a) { (void)a; for (int i = 0; i < NEL(D5_WEAP); i++) { u32 h = joaat(D5_WEAP[i].m); if (NB(n_HAS_PED_GOT_WEAPON, PED, h, 0)) NC(n_SET_PED_WEAPON_TINT_INDEX, PED, h, 1 + (int)(rnd() % 7)); } good("Nouvelles teintes"); }
static void on_w1(int v) { NC(n_SET_PLAYER_WEAPON_DAMAGE_MODIFIER, PL, v ? 100.f : 1.f); NC(n_SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER, PL, v ? 100.f : 1.f, 1); }
static struct { V3 p; int n; u64 t; } g_fr_[8];
static void frappe(V3 p, int n) { for (int i = 0; i < 8; i++) if (!g_fr_[i].n) { g_fr_[i].p = p; g_fr_[i].n = n; g_fr_[i].t = g_t + 700000; return; } }
static void balle(V3 a, V3 b, u32 w, int d, float v) { NC(n_SHOOT_SINGLE_BULLET_BETWEEN_COORDS, V(a), V(b), d, 1, w, PED, 1, 0, v); }
static void arme_tick(void)
{
    static int w1; static u64 ne; rel(&w1, f_w1, on_w1); static int inf, nr, iv; if (f_winf || inf) { u32 h = arme(); NC(n_SET_PED_INFINITE_AMMO, PED, f_winf, h); inf = f_winf; } if (f_wnr != nr || (f_wnr && TOUS(60))) { NC(n_SET_PED_INFINITE_AMMO_CLIP, PED, f_wnr); nr = f_wnr; } if (f_winvis || iv) { NC(n_SET_PED_CURRENT_WEAPON_VISIBLE, PED, !f_winvis, 0, 0, 0); iv = f_winvis; }
    if (!VEH5 && NB(n_IS_PED_ARMED, PED, 4)) {
        V3 h; u32 w = arme(); int tir = NB(n_IS_PED_SHOOTING, PED), t2 = TENU(g_r2) && !S.open;
        if (f_wrap && t2 && g_t > ne && vise(&h, 0)) { ne = g_t + 55000; V3 d = cam_dir5(), m = vadd(cam_pos(), vmul(d, 3.2f)); balle(m, h, w, 40, -1.f); }
        if (f_wx10 && tir && vise(&h, 0)) { V3 m = vadd(cam_pos(), vmul(cam_dir5(), 3.2f)); float s = dist5(m, h) * .03f; for (int i = 0; i < 9; i++) balle(m, (V3){ h.x + alea(-s, s), h.y + alea(-s, s), h.z + alea(-s, s) }, w, 30, -1.f); }
        static u64 ic[3]; if ((c_wexp || f_wbolt || f_wstrike || f_wtp) && NB(n_GET_PED_LAST_WEAPON_IMPACT_COORD, PED, ic)) {
            float f[6]; memcpy(f, ic, 24); V3 p = { f[0], f[2], f[4] };
            if (c_wexp) explose(p, EXPV[c_wexp], 1.f); if (f_wbolt) { NC(n_FORCE_LIGHTNING_FLASH); explose(p, 18, 1.f); } if (f_wstrike) frappe(p, 6); if (f_wtp) { p.z += 1.f; place(PED, p); }
        }
        if (f_wcar && tir) { static const char *const M[] = { 0, "bus", "bati", "vestra", "dinghy" }; demande(Q_TIR, joaat(c_wcar ? M[c_wcar] : D5_VEH[rnd() % 600].m)); }
        int e = 0; if ((f_wgrav || f_wpush || f_wfreeze) && tir && vise(&h, &e) && e && NB(n_DOES_ENTITY_EXIST, e) && (NB(n_IS_ENTITY_A_PED, e) || NB(n_IS_ENTITY_A_VEHICLE, e)) && e != PED) {
            if (NB(n_IS_ENTITY_A_PED, e) && !f_wfreeze) NC(n_SET_PED_TO_RAGDOLL, e, 4000, 4000, 0, 0, 0, 0); if (f_wgrav) pousse(e, (V3){ 0, 0, 18.f }); if (f_wpush) pousse(e, vmul(cam_dir5(), 45.f)); if (f_wfreeze) NC(n_FREEZE_ENTITY_POSITION, e, 1); }
    }
    for (int i = 0; i < 8; i++) if (g_fr_[i].n && g_t > g_fr_[i].t) { V3 p = g_fr_[i].p; p.x += alea(-5, 5); p.y += alea(-5, 5); V3 a = p; a.z += 90.f; balle(a, p, joaat("WEAPON_AIRSTRIKE_ROCKET"), 250, 300.f); NC(n_REQUEST_WEAPON_ASSET, joaat("WEAPON_AIRSTRIKE_ROCKET"), 31, 0); g_fr_[i].n--; g_fr_[i].t = g_t + 180000; }
}

/* ================================================================== teleport */
static int c_seat, c_near, c_nmin, c_fwd = 20, g_sv; static V3 g_svp; static const char *const O_SEAT[] = { "Conducteur", "Passager" }, *const O_NEAR[] = { "Tous", "Voitures", "Motos", "Avions", "Bateaux" };
static struct { V3 p; int st, n; } g_tp; static const float HZ[] = { 1000, 800, 600, 450, 300, 200, 150, 100, 70, 45, 25, 10, 0 };
static void tp_go(V3 p, int sol) { NC(n_REQUEST_COLLISION_AT_COORD, V(p)); if (sol) { g_tp.p = p; g_tp.st = 1; g_tp.n = 0; place(moi(), (V3){ p.x, p.y, 900.f }); } else place(moi(), p); }
static void tp_tick(void) { if (!g_tp.st) return; int e = moi(); static float z; for (int i = 0; i < NEL(HZ); i++) { z = 0; if (NB(n_GET_GROUND_Z_FOR_3D_COORD, g_tp.p.x, g_tp.p.y, HZ[i], &z, 0, 0)) { place(e, (V3){ g_tp.p.x, g_tp.p.y, z + 1.f }); g_tp.st = 0; good("Te voilà"); return; } } NC(n_REQUEST_COLLISION_AT_COORD, g_tp.p.x, g_tp.p.y, HZ[g_tp.n % NEL(HZ)]); place(e, (V3){ g_tp.p.x, g_tp.p.y, HZ[g_tp.n / 8 % NEL(HZ)] }); if (++g_tp.n > 150) { place(e, (V3){ g_tp.p.x, g_tp.p.y, 60.f }); g_tp.st = 0; say("Sol introuvable"); } }
static void a_tp_wp(int a) { (void)a; V3 p; if (marqueur(&p)) tp_go(p, 1); else bad("Pose un marqueur sur la carte"); }
static void a_tp_obj(int a) { (void)a; static const u8 C[] = { 5, 60, 66, 2, 3 }; for (int k = 0; k < NEL(C); k++) for (int b = NI(n_GET_FIRST_BLIP_INFO_ID, 1), g = 0; b && NB(n_DOES_BLIP_EXIST, b) && g < 200; b = NI(n_GET_NEXT_BLIP_INFO_ID, 1), g++) if (NI(n_GET_BLIP_COLOUR, b) == C[k]) { V3 p = NV5(n_GET_BLIP_INFO_ID_COORD, b); p.z += 1.f; tp_go(p, 0); good("Objectif"); return; } bad("Pas d'objectif trouvé"); }
static void a_near(int a) { (void)a; int b = 0; float bd = 1e9f; VEHS(e, 1000.f) { int c = NI(n_GET_VEHICLE_CLASS, e), av = c == 15 || c == 16, k = c_near == 0 || (c_near == 1 && c != 8 && c < 13) || (c_near == 2 && c == 8) || (c_near == 3 && av) || (c_near == 4 && c == 14); float d = dist5(pos(e), POS); if (k && d >= (float)c_nmin && d < bd && NB(n_IS_VEHICLE_SEAT_FREE, e, c_seat ? 0 : -1, 0)) { bd = d; b = e; } } if (b) { NC(n_SET_PED_INTO_VEHICLE, PED, b, c_seat ? 0 : -1); good("Monté"); } else bad("Aucun véhicule libre"); }
static void a_lastv(int k) { int v = NI(n_GET_PLAYERS_LAST_VEHICLE); if (!v || !NB(n_DOES_ENTITY_EXIST, v)) { bad("Aucun dernier véhicule"); return; } if (k) { V3 p = POS; p.x += 3.f; place(v, p); NC(n_SET_VEHICLE_ON_GROUND_PROPERLY, v, 5.f); } else NC(n_SET_PED_INTO_VEHICLE, PED, v, c_seat ? 0 : -1); snd(3); }
static void a_fwd(int a) { (void)a; V3 d = cam_dir5(); d.z = 0; tp_go(vadd(pos(moi()), vmul(vnorm(d), (float)c_fwd)), 0); }
static void a_sky(int a) { (void)a; a_up(1); V3 p = pos(moi()); p.z += 500.f; tp_go(p, 0); }
static void a_save(int k) { if (!k) { g_svp = pos(moi()); g_sv = 1; good("Position gardée"); } else if (g_sv) tp_go(g_svp, 0); else bad("Rien de gardé"); }
static void ipl(const char *l, u64 n) { char b[64]; while (l && *l) { int k = 0; while (*l && *l != '|') { if (k < 63) b[k++] = *l; l++; } b[k] = 0; if (*l) l++; NC(n, b); } }

/* ================================================================== monde */
static const char *const WX[] = { "EXTRASUNNY", "CLEAR", "CLOUDS", "OVERCAST", "SMOG", "FOGGY", "CLEARING", "RAIN", "THUNDER", "NEUTRAL", "SNOWLIGHT", "SNOW", "XMAS", "BLIZZARD", "HALLOWEEN" };
static const char *const O_WIND[] = { "Jeu", "Calme", "Léger", "Moyen", "Fort", "Tempête" }, *const O_CLD[] = { "Jeu", "Sans nuages", "Épars", "Rayures", "Gros nuages", "Orageux", "Pluvieux", "Bandes" }, *const O_CLK[] = { "Jeu", "Temps réel", "Lent x0.5", "Rapide x2", "Très rapide x10" };
static int f_wxhold = 1, c_wind, c_cloud, c_th, c_tm, f_tfreeze, c_clk, f_tsync, c_wave, c_dens = 100, c_pdens = 100, f_ghost, f_figv, f_emp, c_chaos, f_storm, f_meteor, f_hole, f_nograv, f_bounce, f_quake, f_disco, f_nv, f_th, f_moon, f_black, f_nohud, f_norad;
static const char *const O_CHAOS[] = { "Non", "Émeute", "Agressif", "Purge" };
static void a_wx(int i) { NC(n_CLEAR_OVERRIDE_WEATHER); NC(f_wxhold ? n_SET_WEATHER_TYPE_NOW_PERSIST : n_SET_WEATHER_TYPE_NOW, WX[i]); good("La météo change"); }
static void a_wxnat(int a) { (void)a; NC(n_CLEAR_OVERRIDE_WEATHER); NC(n_CLEAR_WEATHER_TYPE_PERSIST); good("Météo du jeu"); }
static void a_wind(int v) { static const float W[] = { -1.f, 0.f, 3.f, 6.f, 9.f, 12.f }; NC(n_SET_WIND_SPEED, W[v]); }
static void a_cloud(int v) { static const char *const C[] = { 0, 0, "Puffs", "Stripey", "Cloudy 01", "Stormy 01", "RAIN", "horizonband1" }; NC(n_UNLOAD_ALL_CLOUD_HATS); if (v > 1) NC(n_LOAD_CLOUD_HAT, C[v], 0.f); }
static void heure(int h, int m, int s) { NC(n_SET_CLOCK_TIME, h, m, s); }
static void a_time(int t) { f_tsync = 0; heure(t / 100, t % 100, 0); snd(3); } static void a_hour(int d) { f_tsync = 0; heure((NI(n_GET_CLOCK_HOURS) + 24 + d) % 24, NI(n_GET_CLOCK_MINUTES), 0); snd(3); } static void a_tmset(int v) { (void)v; f_tsync = 0; heure(c_th, c_tm, 0); }
static void a_wave(int v) { if (v) NC(n_WATER_OVERRIDE_SET_STRENGTH, 1.f); NC(n_SET_DEEP_OCEAN_SCALER, (float)v / 100.f); if (!v) { NC(n_RESET_DEEP_OCEAN_SCALER); NC(n_WATER_OVERRIDE_SET_STRENGTH, 0.f); } else { NC(n_WATER_OVERRIDE_SET_OCEANWAVEAMPLITUDE, (float)v / 100.f); NC(n_WATER_OVERRIDE_SET_OCEANWAVEMAXAMPLITUDE, (float)v / 50.f); } }
static void a_fxoff(int a) { (void)a; NC(n_CLEAR_TIMECYCLE_MODIFIER); NC(n_ANIMPOSTFX_STOP_ALL); f_nv = f_th = 0; good("Image normale"); }
static void on_nv(int v) { NC(n_SET_NIGHTVISION, v); } static void on_th(int v) { NC(n_SET_SEETHROUGH, v); } static void on_moon(int v) { NC(n_SET_GRAVITY_LEVEL, v ? 2 : 0); } static void on_black(int v) { NC(n_SET_ARTIFICIAL_LIGHTS_STATE, v); } static void on_rad(int v) { NC(n_DISPLAY_RADAR, !v); }
static void a_clear(int a) { (void)a; int me[2] = { VEH5, g_lastv }; int l[128], n = 0; VEHS(e, 60.f) if (e != me[1] && !mission(e) && n < 128) l[n++] = e; PEDS(e, 60.f) if (!mission(e) && n < 128) l[n++] = e; for (int i = 0; i < n; i++) efface(l[i]); NC(n_CLEAR_AREA, V(POS), 60.f, 1, 0, 0, 0); good(n ? "Zone nettoyée" : "Rien à nettoyer"); }
static void a_armn(int a) { (void)a; int n = 0; PEDS(e, 60.f) if (NB(n_IS_PED_HUMAN, e) && !a_nous(e)) { arme_de(e, 1 + (int)(rnd() % 3)); n++; } if (n) good("Tout le monde est armé"); else bad("Personne autour"); }
static void a_bolt(int a) { (void)a; V3 h; if (vise(&h, 0) && dist5(h, POS) > 10.f) { NC(n_FORCE_LIGHTNING_FLASH); explose(h, 18, 1.f); } else bad("Vise plus loin"); }
static void a_strike(int a) { (void)a; V3 h; if (vise(&h, 0) && dist5(h, POS) > 12.f) { frappe(h, 9); good("Frappe en route"); } else bad("Vise plus loin"); }
static int g_nk; static V3 g_nkp; static void a_nuke(int a) { (void)a; V3 h; if (!vise(&h, 0) || dist5(h, POS) < 60.f) { bad("Vise à 60 m au moins"); return; } g_nkp = h; g_nk = 1; good("Décollage..."); }
static void a_launch(int a) { (void)a; VEHS(e, 90.f) { V3 v = vit(e); v.z = alea(14, 26); pousse(e, v); } PEDS(e, 60.f) { NC(n_SET_PED_TO_RAGDOLL, e, 5000, 5000, 0, 0, 0, 0); pousse(e, (V3){ alea(-4, 4), alea(-4, 4), alea(12, 22) }); } snd(3); }
static void a_blowall(int a) { (void)a; int n = 0; VEHS(e, 90.f) if (e != g_lastv && dist5(pos(e), POS) > 9.f && n++ < 14) NC(n_EXPLODE_VEHICLE, e, 1, 0); snd(3); }
/* ambiances : ce qu'une ambiance allume, elle l'eteint en partant */
static int *sc_l[14], sc_n; static void sc_on(int *f) { if (!*f && sc_n < NEL(sc_l)) { *f = 1; sc_l[sc_n++] = f; } }
static void a_scene(int k)
{
    while (sc_n) *sc_l[--sc_n] = 0; c_slow = 0; c_ff = 0; c_chaos = 0; c_wind = 0; a_wind(0); NC(n_CLEAR_OVERRIDE_WEATHER); NC(n_CLEAR_WEATHER_TYPE_PERSIST); if (!k) { f_tstop = f_meteor = f_storm = f_hole = f_nograv = f_bounce = f_quake = f_disco = f_ghost = f_emp = f_moon = f_black = 0; good("Retour au jeu normal"); return; }
    #define SCN(x) sc_on(&x)
    switch (k) {
    case 1: heure(23, 0, 0); NC(n_SET_WEATHER_TYPE_NOW_PERSIST, "EXTRASUNNY"); SCN(f_disco); break; case 2: NC(n_SET_WEATHER_TYPE_NOW_PERSIST, "THUNDER"); c_wind = 5; a_wind(5); c_chaos = 1; SCN(f_meteor); SCN(f_storm); SCN(f_quake); break; case 3: c_slow = 2; SCN(f_slowjump); SCN(f_slowaim); break;
    case 4: SCN(f_inv); SCN(f_run); SCN(f_ignore); break; case 5: SCN(f_god); SCN(f_wing); SCN(f_jump); c_ff = 1; break; case 6: SCN(f_nograv); SCN(f_moon); break; case 7: heure(6, 0, 0); NC(n_SET_WEATHER_TYPE_NOW_PERSIST, "FOGGY"); SCN(f_ghost); break; case 8: heure(0, 0, 0); c_chaos = 3; a_armn(0); break; }
    good("Ambiance lancée");
}
static int g_gel[200], g_ngel;
static void degel(void) { for (int i = 0; i < g_ngel; i++) if (NB(n_DOES_ENTITY_EXIST, g_gel[i])) NC(n_FREEZE_ENTITY_POSITION, g_gel[i], 0); g_ngel = 0; }
static void gel(int e) { for (int i = 0; i < g_ngel; i++) if (g_gel[i] == e) return; if (g_ngel < NEL(g_gel)) { g_gel[g_ngel++] = e; NC(n_FREEZE_ENTITY_POSITION, e, 1); } }
static void monde_tick(void)
{
    static int a, b, c, d, r, og; rel(&a, f_nv, on_nv); rel(&b, f_th, on_th); rel(&c, f_moon, on_moon); rel(&d, f_black, on_black); rel(&r, f_norad, on_rad); if (f_nohud) NC(n_HIDE_HUD_AND_RADAR_THIS_FRAME);
    static int pf; if (f_tfreeze != pf) { NC(n_PAUSE_CLOCK, f_tfreeze); pf = f_tfreeze; }
    if (f_tsync && TOUS(30)) { SYSTEMTIME t; GetLocalTime(&t); heure(t.wHour, t.wMinute, t.wSecond); }
    if (c_clk && !f_tfreeze && !f_tsync) { static const float M[] = { 0, 1.f / 60.f, .25f, 1.f, 5.f }; static float ac; static int on; if (!on) on = 1; NC(n_PAUSE_CLOCK, 1); og = 1; ac += g_dt * M[c_clk]; if (ac >= 1.f) { int n = (int)ac, t = NI(n_GET_CLOCK_HOURS) * 60 + NI(n_GET_CLOCK_MINUTES) + n; ac -= (float)n; heure(t / 60 % 24, t % 60, 0); } } else if (og) { og = 0; NC(n_PAUSE_CLOCK, f_tfreeze); }
    if (c_dens != 100 || f_ghost) { float k = f_ghost ? 0.f : (float)c_dens / 100.f; NC(n_SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME, k); NC(n_SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME, k); NC(n_SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME, k); }
    if (c_pdens != 100 || f_ghost) { float k = f_ghost ? 0.f : (float)c_pdens / 100.f; NC(n_SET_PED_DENSITY_MULTIPLIER_THIS_FRAME, k); NC(n_SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME, k, k); }
    int fz = f_tstop || f_figv; static int wfz; if (fz && TOUS(6)) { VEHS(e, 200.f) if (e != g_lastv) gel(e); if (f_tstop) PEDS(e, 150.f) if (!a_nous(e)) { gel(e); NC(n_SET_BLOCKING_OF_NON_TEMPORARY_EVENTS, e, 1); } } if (!fz && wfz) degel(); wfz = fz;
    if (f_emp && TOUS(15)) VEHS(e, 80.f) NC(n_SET_VEHICLE_ENGINE_ON, e, 0, 1, 1);
    static int cm; if (c_chaos != cm) { NC(n_SET_RIOT_MODE_ENABLED, c_chaos == 1 || c_chaos == 3); cm = c_chaos; } if (c_chaos >= 2 && TOUS(60)) { int n = 0; PEDS(e, 50.f) if (NB(n_IS_PED_HUMAN, e) && !a_nous(e) && !mission(e) && !NB(n_IS_PED_IN_COMBAT, e, PED) && n++ < 6) { NC(n_SET_PED_COMBAT_ATTRIBUTES, e, 46, 1); NC(n_TASK_COMBAT_PED, e, PED, 0, 16); } }
    static u64 no; if (f_storm && g_t > no) { no = g_t + 2500000; NC(n_FORCE_LIGHTNING_FLASH); V3 p = POS; float q = alea(0, 6.28f), l = alea(25, 80); p.x += f_cos(q) * l; p.y += f_sin(q) * l; explose(p, 18, 1.f); }
    static u64 nm_; if (f_meteor && g_t > nm_) { nm_ = g_t + 450000; float q = alea(0, 6.28f), l = alea(15, 90); V3 p = { POS.x + f_cos(q) * l, POS.y + f_sin(q) * l, POS.z }, h = { p.x + 25.f, p.y + 25.f, p.z + 110.f }; NC(n_REQUEST_WEAPON_ASSET, joaat("WEAPON_AIRSTRIKE_ROCKET"), 31, 0); balle(h, p, joaat("WEAPON_AIRSTRIKE_ROCKET"), 200, 120.f); }
    if (g_nk && TOUS(5)) { float l = 4.f * (float)g_nk; for (int i = 0; i < 4; i++) { float q = alea(0, 6.28f); explose((V3){ g_nkp.x + f_cos(q) * l, g_nkp.y + f_sin(q) * l, g_nkp.z + 1.f + (float)g_nk }, g_nk < 3 ? 59 : 8, 5.f); } if (++g_nk > 9) g_nk = 0; }
    if (f_hole && TOUS(2)) { V3 dd = cam_dir5(); dd.z = 0; V3 o = vadd(POS, vmul(vnorm(dd), 28.f)); o.z += 12.f; NC(n_DRAW_LIGHT_WITH_RANGE, V(o), 120, 20, 255, 25.f, 12.f); VEHS(e, 90.f) if (e != g_lastv) { V3 k = vsub(o, pos(e)); pousse(e, vmul(vnorm(k), 8.f + 300.f / (vlen(k) + 8.f))); } PEDS(e, 70.f) if (!a_nous(e)) { NC(n_SET_PED_TO_RAGDOLL, e, 1500, 1500, 0, 0, 0, 0); pousse(e, vmul(vnorm(vsub(o, pos(e))), 16.f)); } }
    if (f_nograv && TOUS(3)) { VEHS(e, 70.f) { V3 v = vit(e); v.z = NF(n_GET_ENTITY_HEIGHT_ABOVE_GROUND, e) < 6.f ? 1.6f : -.2f; pousse(e, v); } PEDS(e, 50.f) if (!a_nous(e)) { NC(n_SET_PED_TO_RAGDOLL, e, 1500, 1500, 0, 0, 0, 0); pousse(e, (V3){ 0, 0, NF(n_GET_ENTITY_HEIGHT_ABOVE_GROUND, e) < 4.f ? 1.4f : -.2f }); } }
    if (f_bounce && TOUS(45)) VEHS(e, 70.f) { V3 v = vit(e); v.z = 7.f; pousse(e, v); }
    if (f_quake && TOUS(60)) { NC(n_SHAKE_GAMEPLAY_CAM, "LARGE_EXPLOSION_SHAKE", .12f); VEHS(e, 70.f) { V3 v = vit(e); v.x += alea(-2, 2); v.y += alea(-2, 2); v.z += 2.f; pousse(e, v); } }
    if (f_disco) for (int i = 0; i < 6; i++) { float q = (float)(g_t / 1000 % 6283) / 1000.f + (float)i * 1.047f; int k[3]; coul(i % 3, k); NC(n_DRAW_LIGHT_WITH_RANGE, POS.x + 6.f * f_cos(q), POS.y + 6.f * f_sin(q), POS.z + 1.5f, k[0], k[1], k[2], 9.f, 9.f); }
}
/* traits et cadres */
static int f_esp, f_espl = 1, f_espb = 1, f_esph = 1, c_espc, c_espr = 100, c_espn = 20, f_espa, f_espd; static const char *const O_ESPC[] = { "Rouge", "Bleu", "Blanc", "Rouge près, bleu loin" };
static int ecran(V3 p, float *x, float *y) { static float a, b; if (!NB(n_GET_SCREEN_COORD_FROM_WORLD_COORD, V(p), &a, &b)) return 0; *x = a; *y = b; return 1; }
static void rect(float x, float y, float w, float h, int r, int g, int b, int a) { NC(n_DRAW_RECT, x, y, w, h, r, g, b, a, 0); }
static void esp_tick(void)
{
    if (!f_esp) return; int n = 0; PEDS(e, (float)c_espr) {
        if (n >= c_espn) break; int mort = NB(n_IS_ENTITY_DEAD, e, 0); if ((mort && !f_espd) || (!f_espa && !NB(n_IS_PED_HUMAN, e))) continue; V3 p = pos(e), h = p, b = p; h.z += .95f; b.z -= .98f; float x, y0, x1, y1; if (!ecran(h, &x, &y0) || !ecran(b, &x1, &y1)) continue; n++;
        int c[3]; coul(c_espc == 3 ? dist5(p, POS) > 25.f : c_espc, c); float ht = y1 - y0, W = ht * .28f, cx = (x + x1) * .5f, cy = (y0 + y1) * .5f;
        if (f_espb) { rect(cx, y0, W, .0018f, c[0], c[1], c[2], 230); rect(cx, y1, W, .0018f, c[0], c[1], c[2], 230); rect(cx - W * .5f, cy, .001f, ht, c[0], c[1], c[2], 230); rect(cx + W * .5f, cy, .001f, ht, c[0], c[1], c[2], 230); }
        if (f_espl) NC(n_DRAW_LINE, POS.x, POS.y, POS.z - .8f, V(p), c[0], c[1], c[2], 220); if (f_esph) { int m = NI(n_GET_ENTITY_MAX_HEALTH, e), v = NI(n_GET_ENTITY_HEALTH, e); float q = m > 100 ? f_clamp((float)(v - 100) / (float)(m - 100), 0, 1) : 0; rect(cx - W * .5f - .004f, cy, .003f, ht, 0, 0, 0, 180); rect(cx - W * .5f - .004f, y1 - ht * q * .5f, .002f, ht * q, q < .3f ? 230 : 40, q < .3f ? 30 : 210, 50, 255); } }
}

/* ================================================================== personnage */
static int g_mm = Q_MOI; static void a_model(int i) { if (demande(g_mm, joaat(D5_PED[i].m))) say("Arrive..."); else bad("Absent de ta version du jeu"); }
static void a_hero(int a) { (void)a; if (g_moi_ch) demande(Q_MOI, g_moi_h); else bad("Tu es déjà toi"); }
static void a_ofrand(int a) { (void)a; NC(n_SET_PED_RANDOM_COMPONENT_VARIATION, PED, 0); NC(n_SET_PED_RANDOM_PROPS, PED); good("Nouvelle tenue"); } static void a_ofdef(int a) { (void)a; NC(n_SET_PED_DEFAULT_COMPONENT_VARIATION, PED); NC(n_CLEAR_ALL_PED_PROPS, PED, 0); good("Tenue de base"); }
/* emotes : dictionnaire, animation */
static const char *const EMO[][3] = { { "Danse club 1", "anim@amb@nightclub@dancers@crowddance_facedj@hi_intensity", "hi_dance_facedj_09_v1_female^1" }, { "Danse club 2", "anim@amb@nightclub@dancers@podium_dancers@", "hi_dance_facedj_17_v2_male^5" }, { "Danse club 3", "anim@amb@nightclub@mini@dance@dance_solo@male@var_b@", "high_center_down" }, { "Danse club 4", "anim@amb@nightclub@mini@dance@dance_solo@female@var_a@", "high_center" }, { "Danse timide", "anim@amb@nightclub@mini@dance@dance_solo@male@var_a@", "low_center" }, { "Danse plage", "amb@world_human_partying@female@partying_beer@base", "base" }, { "Guitare", "anim@mp_player_intcelebrationmale@air_guitar", "air_guitar" }, { "DJ", "anim@mp_player_intcelebrationmale@dj", "dj" }, { "Synthé", "anim@mp_player_intcelebrationmale@air_synth", "air_synth" }, { "Bisou", "anim@mp_player_intcelebrationmale@blow_kiss", "blow_kiss" }, { "Salut militaire", "anim@mp_player_intcelebrationmale@salute", "salute" }, { "Applaudir", "anim@mp_player_intcelebrationmale@slow_clap", "slow_clap" }, { "Facepalm", "anim@mp_player_intcelebrationmale@face_palm", "face_palm" }, { "Poule", "anim@mp_player_intcelebrationmale@chicken_taunt", "chicken_taunt" }, { "Jazz hands", "anim@mp_player_intcelebrationmale@jazz_hands", "jazz_hands" }, { "Mains en l'air", "missminuteman_1ig_2", "handsup_base" }, { "Pompes", "amb@world_human_push_ups@male@base", "base" }, { "Abdos", "amb@world_human_sit_ups@male@base", "base" }, { "Yoga", "amb@world_human_yoga@male@base", "base_a" }, { "Bronzer", "amb@world_human_sunbathe@male@back@base", "base" }, { "Méditer", "rcmcollect_paperleadinout@", "meditiate_idle" } };
static int g_emo = -1, g_emw; static void emo_tick(void) { if (g_emo < 0 || !g_emw) return; const char *const *E_ = EMO[g_emo]; NC(n_REQUEST_ANIM_DICT, E_[1]); if (NB(n_HAS_ANIM_DICT_LOADED, E_[1])) { NC(n_TASK_PLAY_ANIM, PED, E_[1], E_[2], 4.f, -4.f, -1, 1, 0.f, 0, 0, 0); g_emw = 0; } else if (++g_emw > 200) { g_emw = 0; g_emo = -1; bad("Absente de ta version du jeu"); } }
static void emo_do(int i) { if (!i) { NC(n_CLEAR_PED_TASKS, PED); g_emo = -1; return; } if (VEH5) { bad("Descends d'abord"); return; } if (NB(n_DOES_ANIM_DICT_EXIST, EMO[i - 1][1])) { g_emo = i - 1; g_emw = 1; } else bad("Absente de ta version du jeu"); }

/* ================================================================== pages */
static const char *const O_THEME[] = { "Paris domicile", "Paris rouge", "Nuit au Parc", "Paris étoile" }, *const O_MAXED[] = { "D'origine", "Performances", "Style au hasard", "Les deux" };
static const mi I_SELF[] = { PG("Émotes", PG_EMO, "Danses et gestes."), SEC("VIE"), TG("Invincible", f_god, "Rien ne te blesse."), TG("Vie infinie", f_life, "Ta vie remonte toujours."), TG("Pas de chute", f_norag, "Ton perso reste debout."), AC("Soin complet", a_heal, 0, "Vie au maximum tout de suite."), AC("Armure au maximum", a_armor, 0, ""),
    SEC("ENDURANCE"), TG("Endurance infinie", f_stam, "Sprinte sans t'arrêter."), TG("Capacité spéciale infinie", f_focus, "La jauge jaune reste pleine."), TG("Souffle infini", f_breath, "Reste sous l'eau autant que tu veux."),
    SEC("DÉPLACEMENT"), TG("Noclip (F7)", f_nc, "Clic droit ou L2 : vitesse. Clic gauche ou R2 : quitter. Espace / Ctrl : monter, descendre."), SL("Vitesse noclip", c_ncs, 1, 10, 1, "De 1 (lent) à 10 (très rapide)."), PG("Sauts et vitesse", PG_MOVE, "Super saut, sauts multiples, dash, planer."), TG("Rembobinage", f_rew, "Tiens X (ou L3) pour remonter ta route."), LI("Ralenti", c_slow, O_SLOW, "Vitesse de tout le jeu."),
    SEC("PRÉSENCE"), TG("Invisible", f_inv, "On ne te voit plus."), TG("Tout le monde t'ignore", f_ignore, "Passants et police ne réagissent plus."), PG("Champ de force", PG_FF, "Repousse ou détruit ce qui s'approche."),
    SEC("PERSO"), PG("Faim et soif", PG_HUNG, "Mange et bois, sinon tu perds de la vie."), PG("Corps", PG_BODY, "Sueur, propreté."), PG("Argent", PG_MONEY, ""), PG("Michael, Franklin, Trevor", PG_STAT, "Leurs capacités.") };
static const mi I_MOVE[] = { SEC("SAUTS"), TG("Super saut", f_jump, "Sans te faire mal en retombant."), SL("Hauteur", c_jump, 1, 10, 1, ""), TG("Sauts multiples (C / carré)", f_multi, "En l'air, 6 fois."), TG("Dash en l'air (R / rond)", f_dash, "File là où tu regardes."), TG("Planer (C / carré tenu)", f_wing, "Regarde vers le bas pour accélérer."), TG("Atterrissage doux", f_soft, "Après un saut spécial."), TG("Ralenti pendant les sauts", f_slowjump, ""),
    SEC("VITESSE"), TG("Super sprint", f_run, ""), LI("Vitesse", c_run, O_RUN, "GTA V bloque à +49 %."), TG("Nage rapide", f_swim, ""), SEC("CIEL"), AC("Sauter de 700 m", a_skydive, 0, "Avec un parachute."), AC("Bond vers le ciel", a_up, 30, "À pied ou en voiture."), AC("Tomber par terre", a_ragdoll, 0, "Pour rire.") };
static const mi I_BODY[] = { SEC("CORPS"), AC("Nettoyer le perso", a_clean, 0, "Sang, saleté, eau."), TG("Bloquer la sueur", f_sweat, ""), SL("Sueur (%)", c_sweat, 0, 100, 10, ""), TG("Ivre", f_drunk, "Démarche et caméra qui tanguent."), SEC("LUMIÈRE"), TG("Aura lumineuse", f_aura, "Une lumière te suit."), LI("Couleur de l'aura", c_auracol, O_AURA, "") };
static const mi I_FF[] = { SEC("CHAMP DE FORCE"), LI("Effet", c_ff, O_FF, "Pousser, exploser les voitures, ou les deux."), SL("Taille (m)", c_ffr, 4, 30, 1, "") };
static const mi I_MONEY[] = { SEC("ARGENT"), LA("Ajouter", c_cash, O_CASH, a_cash, 0, "Gauche/droite pour le montant, puis valider."), LA("Retirer", c_cash, O_CASH, a_cash, 1, ""), TG("Argent bloqué", f_lock, "Ce que tu dépenses revient.") };
static const mi I_STAT[] = { LIF("Personnage", c_hero, O_HERO, st_lire, ""), SEC("CAPACITÉS"), SLF("Capacité spéciale", c_st[0], 0, 100, 10, st_ecrit, ""), SLF("Endurance", c_st[1], 0, 100, 10, st_ecrit, ""), SLF("Force", c_st[2], 0, 100, 10, st_ecrit, ""), SLF("Souffle", c_st[3], 0, 100, 10, st_ecrit, ""), SLF("Tir", c_st[4], 0, 100, 10, st_ecrit, ""), SLF("Conduite", c_st[5], 0, 100, 10, st_ecrit, ""), SLF("Pilotage", c_st[6], 0, 100, 10, st_ecrit, ""), SLF("Discrétion", c_st[7], 0, 100, 10, st_ecrit, ""), AC("Tout au maximum", a_stmax, 0, "") };
static const mi I_HUNG[] = { SEC("FAIM ET SOIF"), TG("Faim et soif", f_hung, "Deux jauges qui baissent."), TG("Jauges à l'écran", f_hbars, ""), AC("Manger", a_hfill, 1, ""), AC("Boire", a_hfill, 2, ""), AC("Tout remplir", a_hfill, 0, ""), SEC("RÉGLAGES"), SL("Faim complète en (min)", c_hmin, 5, 240, 5, ""), SL("Soif complète en (min)", c_tmin, 5, 240, 5, ""), SL("Alerte sous (%)", c_hwarn, 5, 50, 5, ""), SL("Vie perdue par seconde", c_hdmg, 0, 10, 1, "0 = aucune.") };
static const mi I_WANT[] = { SEC("EN DIRECT"), IN("Étoiles", w_l1), SEC("ÉTOILES"), LA("Mettre des étoiles", c_stars, O_STARS, a_wset, 0, "Gauche/droite, puis valider."), AC("Effacer la recherche", a_wclear, 0, ""), TG("Bloquer les étoiles", f_wlock, "Garde le niveau actuel."), TG("Jamais recherché", f_wnever, "Zéro étoile, quoi que tu fasses."), SEC("POLICE"), TG("La police t'ignore", f_wpol, ""), LIF("Difficulté", c_wdiff, O_DIFF, a_wdiff, "Force de la police.") };
static const mi I_VEH[] = { PG("Faire apparaître", PG_VSPAWN, "910 véhicules."), PG("Conduite", PG_VDRIVE, "Nitro, saut, voiture volante, drift."), PG("Peinture", PG_VPAINT, "Couleurs, arc-en-ciel, néons."), PG("Personnaliser", PG_CUST, "Toutes les pièces de ton véhicule."), PG("Maniabilité", PG_VHAND, "Moteur, adhérence, hauteur."), PG("Look et sons", PG_VLOOK, "Phares, portes, sirène, saleté."),
    SEC("RÉPARER"), AC("Comme neuf", a_vfix, 1, "Moteur, carrosserie, pneus."), AC("Réparer le moteur", a_vfix, 0, ""), AC("Remettre droit", a_vup, 0, ""), AC("Laver", a_vwash, 0, ""), SEC("PROTECTION"), TG("Véhicule invincible", f_vgod, ""), TG("Pneus increvables", f_vtyre, ""), TG("Portes verrouillées", f_vlock, "Personne ne monte."), TG("Redresser tout seul", f_vflip, ""), TG("Ouvrir les voitures fermées", f_vsteal, "Déverrouille celles qui t'entourent."),
    SEC("REMORQUES"), AC("Accrocher la remorque", a_tow, 1, "La plus proche, à 30 m au maximum."), AC("Décrocher", a_tow, 0, ""), PGA("Faire apparaître une remorque", PG_VLIST, 22, "Coupe d'abord « Apparaître dedans »."), PG("Destruction", PG_VBREAK, "Couper, crever, exploser.") };
static const mi I_VSPAWN[] = { SEC("CHOISIR"), PG("Liste par classe", PG_VCLS, "23 classes."), AC("Au hasard", a_vrand, 0, "Une surprise."), SEC("RÉGLAGES"), TG("Apparaître dedans", c_inside, ""), TG("Remplacer le précédent", c_replace, ""), LI("Réglage à l'arrivée", c_maxed, O_MAXED, ""), AC("Retirer le dernier", a_vdel, 0, "") };
static const mi I_VDRIVE[] = { SEC("PUISSANCE"), TG("Nitro (X / L3 tenu)", f_vnit, ""), AC("Turbo", a_vboost, 0, "Coup d'accélérateur."), SL("Force du turbo", c_vboost, 10, 80, 5, "En m/s."), SLF("Vitesse max (+%)", c_vtop, 0, 300, 10, a_vtop, "0 = d'origine."), SL("Limiteur (km/h)", c_vmax, 0, 300, 10, "0 = coupé."), SEC("FOLIES"), TG("Voiture volante", f_vfly, "Avancer, freiner, la caméra donne la direction."), TG("Saut (X / L3)", f_vjump, ""), TG("Rouler sur l'eau", f_vwater, ""), TG("Collé à la route", f_vstick, ""), TG("Drift (Maj / R1 tenu)", f_vdrift, ""), TG("Aimant à voitures", f_vmag, ""), TG("Peinture arc-en-ciel", f_rainbow, ""), SEC("FIGURES"), AC("Vrille avant", a_vtrick, 0, ""), AC("Tonneau", a_vtrick, 1, ""), AC("360", a_vtrick, 2, ""), AC("Décoller", a_up, 18, ""), SEC("ROUTE"), AC("Pilote auto au marqueur", a_vdrive, 0, "Gâchette pour reprendre.") };
static const mi I_VLOOK[] = { SEC("LUMIÈRES"), LI("Phares", c_vlight, O_LIGHT, ""), LI("Clignotants", c_vblink, O_BLINK, ""), LI("Sirène", c_vsiren, O_SIREN, "Pour les véhicules qui en ont une."), TG("Alarme", f_valarm, ""), SEC("CARROSSERIE"), TG("Portes ouvertes", f_vdoor, ""), SLF("Saleté (%)", c_vdirt, 0, 100, 10, a_vdirt, ""), SEC("PIÈCES"), AC("Style au hasard", a_vcrand, 0, ""), AC("Performances au maximum", a_vcmax, 0, "") };
static const mi I_VPAINT[] = { SEC("COULEUR"), LI("Zone", c_pzone, O_ZONE, "La partie à peindre."), SLF("Couleur", c_pcol, 0, 160, 1, a_pcol, "Les 161 couleurs du jeu."), LIF("Finition", c_pfin, O_FIN, a_pfin, ""), SEC("ARC-EN-CIEL"), TG("Peinture arc-en-ciel", f_rainbow, ""), TG("Néons arc-en-ciel", f_neon, ""), SL("Vitesse", c_rspd, 1, 10, 1, "") };
static const mi I_VHAND[] = { SEC("RÉGLAGES TOUT PRÊTS"), AC("Course", a_hreset, 1, ""), AC("Drift", a_hreset, 2, ""), AC("Remettre d'origine", a_hreset, 0, ""), SEC("À LA MAIN"), SL("Moteur (%)", c_hpow, 10, 500, 10, "100 = d'origine."), TG("Moins d'adhérence", f_hdrift, ""), TG("Suspension basse", f_hlow, "") };
static const mi I_VBREAK[] = { SEC("TON VÉHICULE"), AC("Couper le moteur", a_vbreak, 0, ""), AC("Percer le réservoir", a_vbreak, 1, ""), AC("Crever les pneus", a_vbreak, 2, ""), AC("Détruire la carrosserie", a_vbreak, 3, ""), AC("Exploser", a_vbreak, 4, "Descends avant !") };
static const mi I_WEAP[] = { PG("Donner une arme", PG_WCLS, "116 armes."), AC("Toutes les armes", a_wall, 0, ""), AC("Retirer toutes les armes", a_wnone, 0, ""), PG("Balles spéciales", PG_WBUL, "Explosives, foudre, frappe aérienne."), SEC("MUNITIONS"), AC("Munitions au maximum", a_wammo, 0, ""), AC("Remplir le chargeur", a_wammo, 1, ""), AC("Poser l'arme au sol", a_wput, 0, ""), TG("Munitions infinies", f_winf, ""), TG("Sans recharger", f_wnr, ""), SEC("TIR"), TG("Tue en une balle", f_w1, ""), TG("Tir rapide", f_wrap, ""), TG("Balles multipliées", f_wx10, "Dix balles par tir."), TG("Ralenti en visant", f_slowaim, ""), TG("Arme invisible", f_winvis, ""), AC("Teintes au hasard", a_wimp, 0, "") };
static const mi I_WBUL[] = { SEC("BALLES"), LI("Balles explosives", c_wexp, O_EXP, "21 types."), TG("Balles de foudre", f_wbolt, ""), TG("Frappe aérienne", f_wstrike, "Chaque tir appelle 6 obus."), SEC("ARMES FOLLES"), TG("Pistolet téléporteur", f_wtp, ""), TG("Tirer des véhicules", f_wcar, ""), LI("Véhicules tirés", c_wcar, O_WCAR, ""), TG("Pistolet anti-gravité", f_wgrav, ""), TG("Pistolet qui repousse", f_wpush, ""), TG("Pistolet qui fige", f_wfreeze, "") };
static const mi I_TP[] = { AC("Au marqueur", a_tp_wp, 0, "Le point posé sur ta carte."), AC("À l'objectif", a_tp_obj, 0, "La mission en cours."), PG("Lieux et secrets", PG_PCLS, "454 lieux de ton menu PS5."), SEC("VÉHICULES"), LA("Véhicule proche", c_seat, O_SEAT, a_near, 0, "Valider pour monter dedans."), LI("Type cherché", c_near, O_NEAR, ""), SL("Pas avant (m)", c_nmin, 0, 500, 10, ""), AC("Dernier véhicule", a_lastv, 0, ""), AC("Faire venir mon véhicule", a_lastv, 1, ""), SEC("SE DÉPLACER"), AC("Avancer", a_fwd, 0, ""), SL("Distance (m)", c_fwd, 5, 500, 5, ""), AC("Monter dans le ciel", a_sky, 0, ""), SEC("POSITION"), AC("Garder cette position", a_save, 0, ""), AC("Y retourner", a_save, 1, "") };
static const mi I_WORLD[] = { PG("Scènes", PG_SCENE, "Change toute l'ambiance en un bouton."), PG("Météo", PG_WX, ""), PG("Heure", PG_TIME, ""), PG("Eau", PG_WATER, ""), PG("Image", PG_FXP, "474 effets d'écran."), PG("Rues", PG_STREET, "Circulation et passants."), PG("Traits et cadres", PG_ESP, "Repère les passants."), PG("Chaos", PG_CHAOS, "Émeutes, météores, trou noir.") };
static const mi I_SCENE[] = { SEC("AMBIANCES"), AC("Nuit de Paris", a_scene, 1, ""), AC("Fin du monde", a_scene, 2, "Orage, météores, séisme, émeute."), AC("Hors du temps", a_scene, 3, ""), AC("Fantôme", a_scene, 4, ""), AC("Intouchable", a_scene, 5, ""), AC("Apesanteur", a_scene, 6, ""), AC("Dernier humain", a_scene, 7, "Rues vides, brume."), AC("La purge", a_scene, 8, "Minuit, tout le monde armé."), SEC("FIN"), AC("Tout arrêter", a_scene, 0, "Retour au jeu normal.") };
static const mi I_WX[] = { SEC("CIEL"), AC("Météo du jeu", a_wxnat, 0, ""), TG("Garder la météo choisie", f_wxhold, ""), LIF("Vent", c_wind, O_WIND, a_wind, ""), LIF("Nuages", c_cloud, O_CLD, a_cloud, ""), SEC("CHOISIR"), AC("Ensoleillé", a_wx, 0, ""), AC("Dégagé", a_wx, 1, ""), AC("Nuages", a_wx, 2, ""), AC("Couvert", a_wx, 3, ""), AC("Brumeux", a_wx, 4, ""), AC("Brouillard", a_wx, 5, ""), AC("Éclaircies", a_wx, 6, ""), AC("Pluie", a_wx, 7, ""), AC("Orage", a_wx, 8, ""), AC("Neutre", a_wx, 9, ""), AC("Neige légère", a_wx, 10, ""), AC("Neige", a_wx, 11, ""), AC("Noël", a_wx, 12, ""), AC("Blizzard", a_wx, 13, ""), AC("Halloween", a_wx, 14, "") };
static const mi I_TIME[] = { SEC("RÉGLER"), SLF("Heure", c_th, 0, 23, 1, a_tmset, ""), SLF("Minute", c_tm, 0, 59, 1, a_tmset, ""), AC("+1 heure", a_hour, 1, ""), AC("-1 heure", a_hour, -1, ""), TG("Figer l'heure", f_tfreeze, ""), LI("Vitesse du temps", c_clk, O_CLK, ""), TG("Heure du PC", f_tsync, "Le jeu suit l'heure réelle."), SEC("MOMENTS"), AC("Minuit", a_time, 0, ""), AC("Aube (5 h)", a_time, 500, ""), AC("Matin (8 h)", a_time, 800, ""), AC("Midi", a_time, 1200, ""), AC("Après-midi (16 h)", a_time, 1600, ""), AC("Coucher (19 h)", a_time, 1900, ""), AC("Nuit (22 h)", a_time, 2200, "") };
static const mi I_WATER[] = { SEC("EAU"), SLF("Force des vagues", c_wave, 0, 1000, 25, a_wave, "0 = comme le jeu.") };
static const mi I_FXP[] = { AC("Image normale", a_fxoff, 0, "Retire tout."), TG("Vision nocturne", f_nv, ""), TG("Vision thermique", f_th, ""), PG("Effets d'écran", PG_FXC, "173 effets."), PGA("Caméra et couleurs", PG_FXC, 1, "301 effets."), TG("Cacher l'interface", f_nohud, ""), TG("Cacher le radar", f_norad, "") };
static const mi I_STREET[] = { SEC("FOULE"), SL("Circulation (%)", c_dens, 0, 100, 10, ""), SL("Passants (%)", c_pdens, 0, 100, 10, ""), TG("Ville fantôme", f_ghost, "Plus personne."), TG("Circulation figée", f_figv, ""), TG("Panne générale", f_emp, "Coupe les moteurs autour de toi."), TG("Panne de courant", f_black, "Toute la ville dans le noir."), AC("Nettoyer la zone", a_clear, 0, "60 m autour de toi."), TG("Arrêt du temps", f_tstop, "Tout se fige, sauf toi.") };
static const mi I_CHAOS[] = { SEC("PASSANTS"), LI("Chaos", c_chaos, O_CHAOS, "Émeute : entre eux. Agressif : contre toi. Purge : les deux."), AC("Armer tout le monde", a_armn, 0, ""), SEC("CIEL"), AC("Foudre où tu vises", a_bolt, 0, ""), TG("Orage électrique", f_storm, ""), TG("Pluie de météores", f_meteor, ""), AC("Frappe aérienne", a_strike, 0, "Là où tu vises."), AC("Méga explosion", a_nuke, 0, "Vise loin, très loin."), SEC("GRAVITÉ"), TG("Trou noir", f_hole, ""), TG("Sans gravité", f_nograv, ""), TG("Gravité lunaire", f_moon, ""), TG("Voitures qui rebondissent", f_bounce, ""), TG("Tremblement de terre", f_quake, ""), AC("Tout envoyer en l'air", a_launch, 0, ""), AC("Exploser les voitures", a_blowall, 0, "14 au maximum."), SEC("FÊTE"), TG("Lumières de boîte", f_disco, "") };
static const mi I_ESP[] = { SEC("TRAITS ET CADRES"), TG("Repérer les passants", f_esp, ""), SEC("AFFICHER"), TG("Traits", f_espl, ""), TG("Cadres", f_espb, ""), TG("Barre de vie", f_esph, ""), SEC("RÉGLAGES"), LI("Couleur", c_espc, O_ESPC, ""), SL("Distance (m)", c_espr, 20, 300, 10, ""), SL("Combien au maximum", c_espn, 5, 40, 5, ""), TG("Animaux aussi", f_espa, ""), TG("Morts aussi", f_espd, "") };
static const mi I_LOOK[] = { SEC("PERSONNAGE"), PG("Changer de personnage", PG_MCLS, "1 104 modèles, animaux compris."), AC("Redevenir mon perso", a_hero, 0, ""), SEC("TENUE"), PG("Pièce par pièce", PG_TEN, "Toutes les pièces de ce modèle."), AC("Tenue au hasard", a_ofrand, 0, ""), AC("Tenue de base", a_ofdef, 0, "") };
static const mi I_LEO[] = { PG("Zombies", PG_ZOMB, "Ils arrivent de partout."), PG("Faim et soif", PG_HUNG, ""), PG("Gardes, ennemis, animaux", PG_GUARD, "Fais venir qui tu veux."), PG("Sauts, dash, vol plané", PG_MOVE, ""), PG("Conduite folle", PG_VDRIVE, ""), PG("Balles spéciales", PG_WBUL, ""), PG("Rues", PG_STREET, ""), PG("Chaos", PG_CHAOS, "") };
static const mi I_IMMO[] = { SEC("IMMOBILIER"), PGA("Se rendre à une maison", PG_PLIST, 111, "Lieux connus. GTA V solo ne permet pas l'achat libre.") };
static const mi I_GUARD[] = { SEC("GARDES DU CORPS"), AC("Appeler des gardes", a_guard, Q_GARDE, "7 au maximum."), SL("Combien", c_gn, 1, 7, 1, ""), PGA("Garde au choix", PG_MCLS, Q_GARDE, "Choisis un modèle : il arrive."), LI("Leur arme", c_gwp, O_GWP, ""), { T_TOG, 0, 0, "Gardes invincibles", &f_ggod, 0, 1, 1, .fn = a_ggod, .help = "" }, AC("Les faire venir ici", a_gcall, 0, ""), AC("Monter dans ma voiture", a_gcall, 1, ""), SEC("AUTRES"), PGA("Faire venir un animal", PG_MLIST, 2 | Q_ANIMAL << 8, ""), AC("Ennemis armés", a_guard, Q_ENNEMI, "Un gang vient pour toi."), SL("Combien d'ennemis", c_foes, 1, 8, 1, ""), AC("Renvoyer le dernier arrivé", a_gdel, 1, ""), AC("Tous les renvoyer", a_gdel, 0, "") };
static const mi I_ZOMB[] = { SEC("ZOMBIES"), TG("Invasion de zombies", f_zomb, ""), SL("Combien", c_zn, 2, 40, 2, ""), LI("Arrivée", c_zspd, O_ZSPD, ""), LI("Difficulté", c_zdif, O_ZDIF, ""), AC("Les faire disparaître", a_gdel, 2, ""), SEC("AMBIANCE"), AC("Rues vides, brume", a_scene, 7, ""), AC("Retour au jeu normal", a_scene, 0, "") };
static const mi I_SET[] = { PG("Favoris", PG_FAV, "F9 (ou carré) sur une ligne pour l'ajouter."), SEC("APPARENCE"), LI("Couleurs", c_theme, O_THEME, ""), TG("Sons du menu", c_sound, ""), PG("Touches", PG_HELP, "") };
static const char H1[] = "F6", H2[] = "Pg préc / Pg suiv", H3[] = "F9", H4[] = "F7", H5[] = "X", H6[] = "L1 + Droite";
static const mi I_HELP[] = { SEC("CLAVIER"), IN("Ouvrir, fermer", H1), IN("Catégories", H2), IN("Ajouter aux favoris", H3), IN("Noclip", H4), IN("Nitro, saut, rembobinage", H5), SEC("MANETTE"), IN("Ouvrir, fermer", H6) };
#define D(t, a) { t, a, NEL(a), -1 }
const pagedef PAGES[PG_N] = { [PG_FAV] = { "Favoris", .ext = -1 }, [PG_SELF] = D("Joueur", I_SELF), [PG_WANT] = D("Recherche", I_WANT), [PG_VEH] = D("Véhicule", I_VEH), [PG_WEAP] = D("Armes", I_WEAP), [PG_TP] = D("Téléport", I_TP), [PG_WORLD] = D("Monde", I_WORLD), [PG_LOOK] = D("Tenues", I_LOOK), [PG_LEO] = D("Leonida", I_LEO), [PG_IMMO] = D("Immobilier", I_IMMO), [PG_SET] = D("Réglages", I_SET),
    [PG_MOVE] = D("", I_MOVE), [PG_BODY] = D("", I_BODY), [PG_STAT] = D("", I_STAT), [PG_FF] = D("", I_FF), [PG_MONEY] = D("", I_MONEY), [PG_HUNG] = D("", I_HUNG), [PG_VSPAWN] = D("", I_VSPAWN), [PG_VDRIVE] = D("", I_VDRIVE), [PG_VLOOK] = D("", I_VLOOK), [PG_VPAINT] = D("", I_VPAINT), [PG_VHAND] = D("", I_VHAND), [PG_VBREAK] = D("", I_VBREAK), [PG_WBUL] = D("", I_WBUL), [PG_SCENE] = D("", I_SCENE), [PG_WX] = D("", I_WX), [PG_TIME] = D("", I_TIME), [PG_WATER] = D("", I_WATER), [PG_FXP] = D("", I_FXP), [PG_STREET] = D("", I_STREET), [PG_CHAOS] = D("", I_CHAOS), [PG_ESP] = D("", I_ESP), [PG_GUARD] = D("", I_GUARD), [PG_ZOMB] = D("", I_ZOMB), [PG_HELP] = D("", I_HELP) };
const i16 CATPAGE[NCAT] = { PG_SELF, PG_WANT, PG_VEH, PG_WEAP, PG_TP, PG_WORLD, PG_LOOK, PG_LEO, PG_IMMO, PG_SET };
const char *const CATNAME[NCAT] = { "Joueur", "Recherche", "Véhicule", "Armes", "Téléport", "Monde", "Tenues", "Leonida", "Immobilier", "Réglages" };
static const u8 CATICON[NCAT] = { 0 };

/* ---- pages calculees ---- */
static const char *const MODN[49] = { "Aileron", "Pare-chocs avant", "Pare-chocs arrière", "Bas de caisse", "Échappement", "Châssis", "Calandre", "Capot", "Aile gauche", "Aile droite", "Toit", "Moteur", "Freins", "Transmission", "Klaxon", "Suspension", "Blindage", 0, 0, 0, 0, 0, 0, "Roues avant", "Roue arrière", "Support de plaque", "Plaque perso", "Habillage", "Ornements", "Tableau de bord", "Compteurs", "Haut-parleurs portes", "Sièges", "Volant", "Levier", "Plaques", "Haut-parleurs", "Coffre", "Hydraulique", "Bloc moteur", "Filtre à air", "Entretoises", "Passages de roue", "Antennes", "Finitions", "Réservoir", "Vitres", 0, "Livrée" };
static int cu_r[52], cu_n, cu_v[52], cu_m[52]; static const char *const TENN[12] = { "Tête", "Barbe / masque", "Cheveux", "Haut", "Jambes", "Mains / sac", "Chaussures", "Accessoires 1", "Accessoires 2", "Gilet", "Écussons", "Veste" }; static int te_d[12], te_m[12], te_t[12], te_tm[12], te_r[24], te_n;
static void cu_scan(void) { cu_n = 0; if (!VEH5) return; NC(n_SET_VEHICLE_MOD_KIT, VEH5, 0); for (int m = 0; m < 49; m++) if (MODN[m]) { int n = NI(n_GET_NUM_VEHICLE_MODS, VEH5, m); if (n <= 0) continue; cu_m[cu_n] = n; cu_v[cu_n] = NI(n_GET_VEHICLE_MOD, VEH5, m) + 1; cu_r[cu_n++] = m; } }
static void te_scan(void) { te_n = 0; for (int c = 0; c < 12; c++) { te_m[c] = NI(n_GET_NUMBER_OF_PED_DRAWABLE_VARIATIONS, PED, c); te_d[c] = NI(n_GET_PED_DRAWABLE_VARIATION, PED, c); te_t[c] = NI(n_GET_PED_TEXTURE_VARIATION, PED, c); te_tm[c] = NI(n_GET_NUMBER_OF_PED_TEXTURE_VARIATIONS, PED, c, te_d[c]); if (te_m[c] > 1) te_r[te_n++] = c; if (te_tm[c] > 1) te_r[te_n++] = c | 16; } }
static int no_fav(int pg) { return pg == PG_CUST || pg == PG_TEN; }
static int dyn_n(int pg, int a)
{
    switch (pg) { case PG_VCLS: return NEL(D5_VEH_C); case PG_VLIST: return D5_VEH_C[a].n; case PG_WCLS: return NEL(D5_WEAP_C); case PG_WLIST: return D5_WEAP_C[a].n; case PG_PCLS: return NTPC; case PG_PLIST: return TPC[a % 100].n; case PG_MCLS: return NEL(D5_PED_C); case PG_MLIST: return D5_PED_C[a & 255].n;
    case PG_CUST: return cu_n ? cu_n : 1; case PG_TEN: return te_n ? te_n : 1; case PG_FXC: return a ? NEL(D5_TC_C) : NEL(D5_FX_C); case PG_FXL: return a & 256 ? D5_TC_C[a & 255].n : D5_FX_C[a].n; case PG_EMO: return NEL(EMO) + 1; } return -1;
}
static void dyn_row(int pg, int a, int i, row *r, char *b)
{
    r->t = KI_ACTION; r->l = b; r->page = -1; b[0] = 0; if (i < 0 || i >= dyn_n(pg, a)) return;
    #define SOUS(tx, p, ar) { r->t = KI_PAGE; r->l = tx; r->page = p; r->arg = ar; return; }
    switch (pg) {
    case PG_VCLS: SOUS(D5_VEH_C[i].t, PG_VLIST, i) case PG_WCLS: SOUS(D5_WEAP_C[i].t, PG_WLIST, i) case PG_PCLS: SOUS(TPC[i].t, PG_PLIST, i) case PG_MCLS: SOUS(D5_PED_C[i].t, PG_MLIST, i | a << 8) case PG_FXC: SOUS(a ? D5_TC_C[i].t : D5_FX_C[i].t, PG_FXL, a ? i | 256 : i)
    case PG_VLIST: r->l = D5_VEH[D5_VEH_C[a].s + i].n; return; case PG_WLIST: r->l = D5_WEAP[D5_WEAP_C[a].s + i].n; return; case PG_PLIST: r->l = TPD[TPC[a % 100].a + i].n; return; case PG_MLIST: r->l = D5_PED[D5_PED_C[a & 255].s + i].n; return;
    case PG_FXL: r->l = a & 256 ? D5_TC[D5_TC_C[a & 255].s + i].n : D5_FX[D5_FX_C[a].s + i].n; return; case PG_EMO: r->l = i ? EMO[i - 1][0] : "Arrêter"; if (i && g_emo == i - 1) r->hint = "En cours"; return;
    case PG_CUST: if (!cu_n) { r->l = "Monte dans un véhicule"; return; } r->t = KI_SLIDER; r->l = MODN[cu_r[i]]; r->v = &cu_v[i]; r->mx = cu_m[i]; return;
    case PG_TEN: { if (!te_n) { r->l = "Rien à changer sur ce modèle"; return; } int c = te_r[i] & 15, t = te_r[i] >> 4; r->t = KI_SLIDER; scpy(b, 72, TENN[c]); if (t) scat(b, 72, " : couleur"); r->v = t ? &te_t[c] : &te_d[c]; r->mx = (t ? te_tm[c] : te_m[c]) - 1; return; } }
}
static void dyn_do(int pg, int a, int i, int dir)
{
    if (i < 0 || i >= dyn_n(pg, a)) return;
    if (pg == PG_CUST) { if (!cu_n) { cu_scan(); return; } if (!VEH5) { cu_n = 0; bad("Monte dans un véhicule"); return; } int n = cu_m[i] + 1; cu_v[i] = (cu_v[i] + (dir ? dir : 1) + n) % n; if (cu_v[i]) NC(n_SET_VEHICLE_MOD, VEH5, cu_r[i], cu_v[i] - 1, 0); else NC(n_REMOVE_VEHICLE_MOD, VEH5, cu_r[i]); snd(5); return; }
    if (pg == PG_TEN) { if (!te_n) { te_scan(); return; } int c = te_r[i] & 15, t = te_r[i] >> 4, *v = t ? &te_t[c] : &te_d[c], n = t ? te_tm[c] : te_m[c]; if (n < 1) return; *v = (*v + (dir ? dir : 1) + n) % n; if (!t) te_t[c] = 0; NC(n_SET_PED_COMPONENT_VARIATION, PED, c, te_d[c], te_t[c], 0); snd(5); if (!t) te_scan(); return; }
    if (dir) return;
    switch (pg) {
    case PG_VLIST: a_spawn(D5_VEH_C[a].s + i); break; case PG_WLIST: a_wgive(D5_WEAP_C[a].s + i); break; case PG_MLIST: g_mm = a >> 8 ? a >> 8 : Q_MOI; a_model(D5_PED_C[a & 255].s + i); break; case PG_EMO: emo_do(i); break;
    case PG_FXL: NC(n_ANIMPOSTFX_STOP_ALL); if (a & 256) NC(n_SET_TIMECYCLE_MODIFIER, D5_TC[D5_TC_C[a & 255].s + i].m); else NC(n_ANIMPOSTFX_PLAY, D5_FX[D5_FX_C[a].s + i].m, 0, 1); snd(3); break;
    case PG_PLIST: { const tpl *t = &TPD[TPC[a % 100].a + i]; ipl(t->rm, n_REMOVE_IPL); ipl(t->ipl, n_REQUEST_IPL); if (t->z > 900.f && !VEH5) NC(n_GIVE_WEAPON_TO_PED, PED, joaat("GADGET_PARACHUTE"), 1, 0, 0); tp_go((V3){ t->x, t->y, t->z }, 0); good("Te voilà"); break; } }
}
static const char *dyn_help(int pg, int a) { (void)a; return pg == PG_CUST || pg == PG_TEN ? "Gauche / droite pour changer." : pg == PG_VLIST ? "Les véhicules du mode en ligne peuvent disparaître en solo." : "Valider pour choisir."; }
static void page_enter(int pg, int a) { (void)a; if (pg == PG_CUST) cu_scan(); else if (pg == PG_TEN) te_scan(); else if (pg == PG_STAT) st_lire(0); else if (pg == PG_TIME) { c_th = NI(n_GET_CLOCK_HOURS); c_tm = NI(n_GET_CLOCK_MINUTES); } }

/* ================================================================== dessin avec les fonctions du jeu (Legacy et Enhanced) */
static void texte(const char *s, float x, float y, float t, int f, int al, const u8 *c) { NC(n_SET_TEXT_FONT, f); NC(n_SET_TEXT_SCALE, 0.f, t); NC(n_SET_TEXT_COLOUR, (int)c[0], (int)c[1], (int)c[2], 255); if (al == 1) NC(n_SET_TEXT_CENTRE, 1); if (al == 2) { NC(n_SET_TEXT_RIGHT_JUSTIFY, 1); NC(n_SET_TEXT_WRAP, 0.f, x); } if (al == 3) NC(n_SET_TEXT_WRAP, x, x + .23f); NC(n_BEGIN_TEXT_COMMAND_DISPLAY_TEXT, "STRING"); NC(n_ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME, s); NC(n_END_TEXT_COMMAND_DISPLAY_TEXT, x, y, 0); }
static void dessine(void)
{
    static const u8 TH[4][3][3] = { { { 224, 24, 44 }, { 4, 18, 46 }, { 13, 74, 148 } }, { { 20, 71, 156 }, { 74, 4, 16 }, { 140, 14, 34 } }, { { 224, 24, 44 }, { 2, 6, 15 }, { 7, 20, 46 } }, { { 200, 150, 40 }, { 3, 16, 44 }, { 8, 38, 84 } } }, BL[3] = { 255, 255, 255 }, GR[3] = { 170, 190, 220 };
    const ch_viewd *v = ch_view(); if (!v->open) return; const u8(*T)[3] = TH[c_theme & 3]; const ch_item *it = v->it; const float X = .845f, W = .25f, L = X - W * .5f + .010f, R = X + W * .5f - .010f, HL = .037f; float y = .10f;
    rect(X, y, W, .085f, T[2][0], T[2][1], T[2][2], 245); rect(X, y, .030f, .085f, T[0][0], T[0][1], T[0][2], 255); rect(X - .017f, y, .003f, .085f, 255, 255, 255, 255); rect(X + .017f, y, .003f, .085f, 255, 255, 255, 255); texte("CHAMPION", X, y - .034f, .95f, 7, 1, BL); texte(v->status, R, y - .038f, .28f, 0, 2, BL);
    y += .0425f + .015f; rect(X, y, W, .030f, T[1][0], T[1][1], T[1][2], 250); for (int i = 0; i < NCAT; i++) { float x = X - W * .5f + W * ((float)i + .5f) / NCAT; rect(x, y, W / NCAT * .7f, .006f, i == v->cat ? T[0][0] : 90, i == v->cat ? T[0][1] : 110, i == v->cat ? T[0][2] : 140, 255); }
    y += .015f + .018f; rect(X, y, W, .036f, T[1][0], T[1][1], T[1][2], 235); char b[96]; scpy(b, 96, v->cat_name); if (v->crumb) { scat(b, 96, " > "); scat(b, 96, v->crumb); } texte(b, L, y - .015f, .38f, 0, 0, BL); b[0] = 0; snum(b, 96, v->sel + 1); scat(b, 96, "/"); snum(b, 96, v->n); texte(b, R, y - .013f, .32f, 0, 2, GR); y += .018f + HL * .5f;
    for (int k = 0; k < VIS && v->top + k < v->n; k++, y += HL) {
        const ch_item *m = &it[v->top + k]; int s = v->top + k == v->sel; float ty = y - .0145f; rect(X, y, W, HL, T[1][0], T[1][1], T[1][2], 205);
        if (m->type == KI_SECTION) { texte(m->label, L, ty + .004f, .28f, 0, 0, GR); rect(X, y + HL * .45f, W - .02f, .0012f, T[0][0], T[0][1], T[0][2], 255); continue; } if (s) rect(X, y, W - .006f, HL - .004f, T[0][0], T[0][1], T[0][2], 255);
        texte(m->label, L, ty, .35f, 0, 0, BL); int val = m->val ? *m->val : 0; char q[64] = { 0 }; const char *d = m->hint;
        if (m->type == KI_TOGGLE) { rect(R - .011f, y, .022f, .015f, val ? 30 : 70, val ? 170 : 78, val ? 90 : 95, 255); rect(R - (val ? .005f : .017f), y, .009f, .013f, 255, 255, 255, 255); continue; } if (m->type == KI_PAGE) d = ">"; else if (m->type == KI_SLIDER) { scpy(q, 64, "< "); snum(q, 64, val); scat(q, 64, " >"); d = q; } else if (m->type == KI_LIST && m->opts) { scpy(q, 64, "< "); scat(q, 64, m->opts[val]); scat(q, 64, " >"); d = q; }
        if (d && d[0]) texte(d, R, ty, .33f, 0, 2, BL); }
    y += .004f; rect(X, y, W, .044f, T[2][0], T[2][1], T[2][2], 245); texte(v->note ? v->note : v->help ? v->help : "", L, y - .020f, .26f, 0, 3, BL); y += .033f; rect(X, y, W, .022f, T[1][0], T[1][1], T[1][2], 250); texte("by rimka06510", R, y - .010f, .24f, 0, 2, GR);
}

/* ================================================================== touches et boucle */
static int vk(int k) { DWORD p = 0; GetWindowThreadProcessId(GetForegroundWindow(), &p); return p == GetCurrentProcessId() && (GetAsyncKeyState(k) & 0x8000) != 0; }
static int ctl(int c) { return NB(n_IS_DISABLED_CONTROL_PRESSED, 2, c) || NB(n_IS_CONTROL_PRESSED, 2, c); }
static void bouton(int *g, int on) { *g = on ? (*g & 1 ? 1 : 3) : 0; }
static int manette(int h, void *d)
{
    (void)h; u8 *p = d; u32 b = 0; static int o; static u8 f6; g_kbm = NB(n_IS_USING_KEYBOARD_AND_MOUSE, 2);
    static const struct { int k, c; u32 b; } T[] = { { VK_UP, 188, 0x10 }, { VK_DOWN, 187, 0x40 }, { VK_LEFT, 189, 0x80 }, { VK_RIGHT, 190, 0x20 }, { VK_RETURN, 201, 0x4000 }, { VK_BACK, 202, 0x2000 }, { VK_PRIOR, 205, 0x400 }, { VK_NEXT, 206, 0x800 }, { VK_F9, 203, 0x8000 } };
    for (int i = 0; i < NEL(T); i++) if (g_kbm ? vk(T[i].k) : ctl(T[i].c)) b |= T[i].b; if (g_kbm && (b & 0x420) == 0x420) b &= ~0x400u;
    int k = vk(VK_F6); if (k && !f6) o = 1; f6 = (u8)k; if (o) { b = 0x420; o = 0; } memset(p, 0, 128); memcpy(p, &b, 4); p[4] = p[5] = p[6] = p[7] = 128; return 0;
}
static u64 temps(void) { static LARGE_INTEGER f; LARGE_INTEGER t; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return 1000000 + (u64)(t.QuadPart / f.QuadPart) * 1000000 + (u64)(t.QuadPart % f.QuadPart) * 1000000 / (u64)f.QuadPart; }
static void tour(void)
{
    u64 t = temps(); g_dt = g_t ? f_clamp((float)(t - g_t) * 1e-6f, .001f, .1f) : .016f; g_t = g_now = t; g_fr++; g_rng ^= (u32)t; if (!g_rng) g_rng = 1; static _Alignas(16) u8 pad[128]; S.real_pad = manette; S.now = temps;
    PL = NI(n_PLAYER_ID); PED = NI(n_PLAYER_PED_ID); if (!NB(n_DOES_ENTITY_EXIST, PED)) return; ME = (H){ (u64)(u32)PED, 1 }; VEH5 = NB(n_IS_PED_IN_ANY_VEHICLE, PED, 0) ? NI(n_GET_VEHICLE_PED_IS_IN, PED, 0) : 0; POS = pos(PED); if (g_fr % 3 == 0 || g_fr < 4) scan();
    static u8 f7; int k = vk(VK_F7); if (k && !f7) f_nc ^= 1; f7 = (u8)k; bouton(&g_l3, g_kbm ? vk('X') : ctl(209)); bouton(&g_carre, g_kbm ? vk('C') : ctl(203)); bouton(&g_rond, g_kbm ? vk('R') : ctl(202)); bouton(&g_l2, VEH5 ? NB(n_IS_DISABLED_CONTROL_PRESSED, 0, 72) || NB(n_IS_CONTROL_PRESSED, 0, 72) : NB(n_IS_DISABLED_CONTROL_PRESSED, 0, 25) || NB(n_IS_CONTROL_PRESSED, 0, 25)); bouton(&g_r2, VEH5 ? NB(n_IS_DISABLED_CONTROL_PRESSED, 0, 71) || NB(n_IS_CONTROL_PRESSED, 0, 71) : NB(n_IS_DISABLED_CONTROL_PRESSED, 0, 24) || NB(n_IS_CONTROL_PRESSED, 0, 24)); bouton(&g_r1, g_kbm ? vk(VK_SHIFT) : ctl(206));
    ch_pad(0, pad); menu_input();
    if (S.open) { static const int G[] = { 27, 19, 20, 85, 80, 140, 141, 142, 143, 37, 22, 45, 44, 74, 99, 100, 199, 200, 23, 75, 24, 25, 73, 172, 173, 174, 175 }; for (int i = 0; i < NEL(G); i++) if (!(g_kbm && (G[i] == 24 || G[i] == 25 || G[i] == 22))) NC(n_DISABLE_CONTROL_ACTION, 0, G[i], 1); }
    q_tick(); joueur_tick(); rech_tick(); veh_tick(); arme_tick(); tp_tick(); cr_tick(); monde_tick(); emo_tick(); esp_tick();
    if (S.open) { g_status[0] = 0; int h = NI(n_GET_CLOCK_HOURS), m = NI(n_GET_CLOCK_MINUTES); if (h < 10) scat(g_status, 24, "0"); snum(g_status, 24, h); scat(g_status, 24, ":"); if (m < 10) scat(g_status, 24, "0"); snum(g_status, 24, m); }
    static int wo; if (S.open || wo) view_build(); wo = (int)S.open; dessine();
}
static void script(void)
{
    for (;; scriptWait(0)) { if (NB(n_NETWORK_IS_SESSION_STARTED) || NB(n_GET_IS_LOADING_SCREEN_ACTIVE) || NB(n_IS_PLAYER_SWITCH_IN_PROGRESS)) continue; tour(); }
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r) { (void)r; if (why == DLL_PROCESS_ATTACH) scriptRegister(h, script); else if (why == DLL_PROCESS_DETACH) scriptUnregister(h); return TRUE; }
