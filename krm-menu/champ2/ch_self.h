/* ch_self.h - joueur et recherche */
static int f_god, f_life, f_norag, f_breath, f_stam, f_focus, f_sweat, c_sweat, f_propre, f_jump, c_jump = 5, f_run, c_run = 1, f_inv, c_slow, c_ff, c_ffr = 9;
static int f_ignore, f_multi, f_dash, f_wing, f_heroland = 1, f_slowjump, f_slowaim, f_trail;
static const char *const O_RUN[] = { "x2", "x3", "x4", "x5" }, *const O_SLOW[] = { "Non", "75 %", "50 %", "25 %" }, *const O_FF[] = { "Non", "Pousser", "Exploser", "Les deux" };
static void a_heal(int a)
{
    (void)a; int m = NI(N_MAXHP, ME); if (m > 0) NC(N_SETHP, ME, m, 0ull, 0ull, 0, 0);
    if (a != 9) good("Vie au maximum");
}
static void a_armor(int a) { (void)a; int n = 0; for (int i = 0; i < 6; i++) { float m = NF(N_GARM, ME, i); if (m > 0.f) { NC(N_SARM, ME, m, i); n++; } } if (n) good("Armure rechargée"); else bad("Mets d'abord un gilet"); }
static void a_clean(int a)
{
    NC(0x7043c40ull, ME); NC(0x7055e90ull, ME, 0, 0); NC(0x703c290ull, ME); NC(0x703c380ull, ME); if (!f_sweat) NC(0x70380a0ull, ME); if (!a) good("Tout propre");
}
static void god_set(H p, int on)
{
    static const u8 TY[9] = { 1, 2, 4, 7, 8, 0xa, 0xb, 0xc, 0x11 };
    NC(N_INV, p, on); NC(N_RAGDOLL, p, !on && !f_norag);
    for (int i = 0; i < 9; i++) NC(N_DMGMOD, p, (int)TY[i], on ? 0.f : 1.f);
}
static int keep_ped(H *o, int *was, int want, int per) { int c = want && (!*was || !same(*o, ME) || EVERY(per)); if (c) { *o = ME; *was = 1; } return c; }
static u32 w_cur(void); static int w_unarmed(u32 h);
static void self_tick(void)
{
    static H gp, ip, bp, sp; static int gon, gproof, gdmg, ion, bon, son, visoff, ragoff, slowl, fon; static float fsav, fcap;
    u32 ed = 0; static u32 pb; u32 b = S.open ? 0 : S.btn; ed = b & ~pb; pb = b;
    /* invincible */
    if (gon && (!f_god || !same(gp, ME))) { god_set(gp, 0); NC(N_SPROOF, gp, gproof, 0); NC(N_SCANDMG, gp, gdmg); gon = 0; }
    if (f_god && !gon) { gproof = NI(N_GPROOF, ME); gdmg = NB(N_GCANDMG, ME); gp = ME; gon = 1; god_set(ME, 1); NC(N_SPROOF, ME, 0xff, 0); NC(N_SCANDMG, ME, 0); }
    else if (f_god && EVERY(30)) { god_set(ME, 1); NC(N_SPROOF, ME, 0xff, 0); NC(N_SCANDMG, ME, 0); }
    /* vie infinie : degats lourds /4, releve si a terre */
    static const u8 HV[3] = { 7, 0xa, 0x11 };
    if (ion && (!f_life || !same(ip, ME))) { if (!f_god) for (int i = 0; i < 3; i++) NC(N_DMGMOD, ip, (int)HV[i], 1.f); ion = 0; }
    if (f_life) {
        if (!ion || EVERY(60)) { if (!f_god) for (int i = 0; i < 3; i++) NC(N_DMGMOD, ME, (int)HV[i], .25f); ip = ME; ion = 1; }
        int st = NI(N_HSTATE, ME);
        if (st == 5) NC(N_RESURR, ME); else if (!st) { int m = NI(N_MAXHP, ME), h = NI(N_HP, ME); if (m > 0 && h < m) a_heal(9); }
    }
    int nr = f_norag; if (nr != ragoff || (nr && EVERY(60))) { NC(N_RAGDOLL, ME, !(nr || f_god)); ragoff = nr; }
    if (keep_ped(&bp, &bon, f_breath, 300)) NC(N_BREATH, ME, 100000.f); else if (bon && !f_breath) { NC(N_BREATH, bp, -1.f); bon = 0; }
    if (f_stam) NC(N_STAMINA, ME, 1.f);
    if (f_focus) { if (!fon) { fsav = NF(N_GFOCUS, ME, 0); fon = 1; } NC(N_SFOCUS, ME, 0, 1.f); fcap = NF(N_GFOCUS, ME, 0); }
    else if (fon) { fon = 0; if (fcap > 0) NC(N_SFOCUS, ME, 0, fsav / fcap); }
    static int slast; if (f_sweat && (keep_ped(&sp, &son, 1, 30) || slast != c_sweat)) { NC(0x7036ad0ull, ME, (float)c_sweat * .01f); slast = c_sweat; } else if (son && !f_sweat) { NC(0x7036ad0ull, sp, -1.f); son = 0; }
    if (f_propre && EVERY(60)) a_clean(1);
    if (f_inv ? (!visoff || EVERY(15)) : visoff) { NC(N_VIS, ME, !f_inv); visoff = f_inv; }
    /* ignores par tous */
    static int igon; static H igp;
    if (f_ignore) { if (!igon) NC(0x6f57b80ull, 0); NC(0x6f59930ull); NC(0x6f58d00ull); NC(0x70337b0ull, 1); }
    if (igon && (!f_ignore || !same(igp, ME))) { NC(0x6fbbd40ull, igp, 0); igon = 0; }
    if (f_ignore && (!igon || EVERY(30))) { NC(0x6fbbd40ull, ME, 1); igon = 1; igp = ME; }
    if (drv()) goto slow;
    /* super sprint */
    if (f_run && NB(N_SPRINT, ME) && !NB(N_ISRAG, ME) && !NB(N_SWIM, ME) && NF(N_HAG, ME, 0) < 1.3f) {
        V3 v = MV; v.z = 0; float sp2 = vlen(v);
        if (sp2 >= 3.f && sp2 < 30.f) { V3 st = vmul(v, .0166f * (float)(c_run + 1)), a = vadd(MP, ((V3){ 0, 0, .3f })), q = vadd(a, vadd(st, vmul(vnorm(v), .6f))); if (!los(a, q, 0x13, ME, 0, 0)) NC(N_SETPOSN, ME, vadd(MP, st), 1, 1, 1, 0.f); }
    }
    /* sauts : super saut, sauts multiples, dash, planer */
    {
        static const u8 JH[10] = { 2, 4, 6, 9, 12, 16, 20, 25, 32, 40 };
        static int was, left, safe, nair; int j = NB(N_JUMPING, ME);
        float h = JH[c_jump < 1 ? 0 : c_jump > 10 ? 9 : c_jump - 1], up = f_sqrt(19.62f * h + .96236f) - .981f;
        if (j && !was) { if (f_jump) left = 3; if (f_jump || f_multi || f_dash || f_wing) safe = 420; nair = 0; }
        was = j;
        float hag = safe || f_multi || f_dash || f_wing ? NF(N_HAG, ME, 0) : 0.f; int air = hag > 1.4f && !NB(N_SWIM, ME); V3 v = MV; int set = 0;
        if (left) { left--; if (v.z < up) { v.z = up; set = 1; } }
        if (f_multi && air && (ed & 0x8000) && nair < 6) { nair++; v.z = f_jump ? up * .8f : 8.5f; set = 1; safe = 420; }
        if (f_dash && air && (ed & 0x2000)) { V3 d = cam_dir(); v = vmul(d, 26.f); if (v.z < 2.f) v.z = 2.f; set = 1; safe = 420; }
        if (f_wing && air && (b & 0x8000) && v.z < 0.f) {           /* carre tenu : vol plane, direction camera */
            V3 d = cam_dir(); float dive = f_clamp(-d.z, 0.f, .9f), sp3 = 18.f + 34.f * dive; d.z = 0; d = vnorm(d);
            v.x += (d.x * sp3 - v.x) * .08f; v.y += (d.y * sp3 - v.y) * .08f; float vz = -2.2f - 26.f * dive; v.z += (vz - v.z) * .12f; set = 1; safe = 420;
        }
        if (safe && !left && !set) {                                 /* atterrissage doux */
            safe--; float cap = hag > 4.f ? -14.f : -5.f; if (hag < 1.2f && v.z > -1.f && !j) safe = 0; else if (f_heroland && hag < 14.f && v.z < cap) { v.z = cap; set = 1; }
        }
        if (set) vel_set(ME, v);
        if (f_slowjump && air && hag > 2.5f && c_slow == 0) slowl |= 0x100;
    }
slow:;
    {
        static const float K[4] = { 1.f, .75f, .5f, .25f }; static float last = 1.f;
        float t = K[c_slow & 3]; if (slowl & 0x100) t = .45f; slowl = 0;
        /* L2 = aussi la vitesse du noclip : jamais de ralenti en noclip, ni a mains nues */
        if (f_slowaim && !S.open && S.l2 > 80 && t > .4f && !drv() && !(S.nc_flag && *(volatile int *)S.nc_flag) && !w_unarmed(w_cur())) t = .4f;
        if (t != last || (t != 1.f && EVERY(30))) { NC(N_TSCALE, t); last = t; }
    }
    /* champ de force */
    if (c_ff) {
        float R = (float)c_ffr; u32 i = 0; int nx = 0;
        POOL(G_PEDP, e, i) { if (e == MEe || !ekey(e)) continue; V3 d = vsub(epos(e), MP); float l = vlen(d); if (l > R) continue; if (EVERY(3)) { H h = eh(e); NC(N_RAGNOW, h); V3 v = vmul(vnorm(d), 14.f); v.z = 5.f; vel_set(h, v); } }
        i = 0;
        POOL(G_VEHP, e, i) {
            if (e == VEHe) continue; V3 d = vsub(epos(e), MP); float l = vlen(d); if (l > R + 3.f) continue; H h = eh(e);
            if ((c_ff & 1) && EVERY(3)) { V3 v = vmul(vnorm(d), 18.f); v.z = 6.f; vel_set(h, v); }
            if ((c_ff & 2) && EVERY(12) && nx < 3 && l > 4.5f) { nx++; NC(0x7192a70ull, h, 1, 0, ME); }
        }
    }
}

/* ---- recherche ---- */
static int c_stars, f_wlock, f_wnever, f_wpol, f_wcrime, c_wdiff, wl_lvl; static char w_l1[24], w_l2[32], w_l3[24];
static const char *const O_STARS[] = { "Aucune", "1 étoile", "2 étoiles", "3 étoiles", "4 étoiles", "5 étoiles", "6 étoiles" };
static const char *const O_DIFF[] = { "Jeu", "Très facile", "Facile", "Normal", "Difficile", "Très difficile" };
#define N_WTHR 0x6fbe9a0ull
#define N_WCAP 0x6fbbf00ull
#define N_WSET 0x6fb9f60ull
#define N_WGET 0x6fb9b40ull
static void w_set(int n) { n = n < 0 ? 0 : n > 6 ? 6 : n; if (n > NI(0x6fbbb20ull)) { int t = NI(N_WTHR, n < 6 ? n + 1 : 6); NC(N_WCAP, t - 1); } NC(N_WSET, ME, n); }
static void inc_del(int i) { if (i == -1 || NB(0x6fc5700ull, i, 0)) return; NC(0x6fc4c80ull, i); }
static void w_clear(H p)
{
    if (!he(p)) return;
    int i = NI(0x6fbdf40ull, p, 0, 1); NC(0x6f940c0ull, p, 0x11ca4541u, 0, 0); NC(0x6fc1e60ull, p); NC(0x6fbad60ull, p); inc_del(i); NC(0x6fc01a0ull, p, 0); NC(N_WSET, p, 0);
}
static void a_wclear(int a) { (void)a; w_clear(ME); w_clear(NH(N_PARTNER)); wl_lvl = 0; good("Police : plus rien"); }
static void a_wforget(int a) { (void)a; NC(0x6fc01a0ull, ME, 0); good("Ta tenue et ton visage sont oubliés"); }
static void a_wset(int n) { if (n < 0) n = c_stars; if (f_wnever || f_wcrime) { bad("Coupe d'abord « Jamais recherché » et « Crimes sans étoiles »"); return; } w_set(n); wl_lvl = n; }
static void wanted_tick(void)
{
    static int cap, omax, saved, diff, cr, polon, crold; static H dp, cp, pp;
    int lv = g_stars_ui;
    if ((f_wlock || f_wnever || EVERY(8))) lv = g_stars_ui = NI(N_WGET, ME);
    int hold = f_wlock || f_wnever;
    if (hold && !saved) { cap = (i32)G32(0xcf25de0ull); omax = (i32)G32(0xcf25de4ull); wl_lvl = lv; saved = 1; }
    if (f_wnever) {
        if (NI(0x6fbbb20ull)) NC(0x6fbbea0ull, 0);
        if (lv > 0) NC(N_WSET, ME, 0);
        if (g_fr % 24 == 11) { inc_del(NI(0x6fbdf40ull, ME, 0, 1)); NC(0x6fc01a0ull, ME, 0); }
    } else if (f_wlock && EVERY(12)) { if (wl_lvl > 0) { int t = NI(N_WTHR, wl_lvl < 6 ? wl_lvl + 1 : 6) - 1; if ((i32)G32(0xcf25de0ull) != t) NC(N_WCAP, t); } if (lv != wl_lvl) w_set(wl_lvl); }
    if (!hold && saved) { NC(N_WCAP, cap); if ((i32)G32(0xcf25de4ull) != omax) NC(0x6fbbea0ull, omax); saved = 0; }
    int wc = f_wcrime || f_wnever;
    if (cr && (!wc || !same(cp, ME))) { NC(0x6fbf3e0ull, cp, crold); cr = 0; }
    if (wc && !cr) { u8 *q = FC(u8 *, 0x2b626b0ull, u32)(eid(MEe)); crold = q ? (*(u32 *)(q + 0x14) >> 5) & 1 : 0; NC(0x6fbf3e0ull, ME, 1); cr = 1; cp = ME; }
    if (polon && (!f_wpol || !same(pp, ME))) { NC(0x6fba9d0ull, pp, 0); polon = 0; }
    if (f_wpol && (!polon || EVERY(24))) { NC(0x6fba9d0ull, ME, 1); polon = 1; pp = ME; }
    static const float KD[6] = { 0.f, .01f, .25f, .5f, .75f, 1.f };
    if (c_wdiff && (diff != c_wdiff || EVERY(24))) { NC(0x6fbee40ull, ME, KD[c_wdiff]); diff = c_wdiff; dp = ME; } else if (!c_wdiff && diff) { NC(0x6fbf2c0ull, dp); diff = 0; }
    if (S.open && EVERY(10)) {
        scpy(w_l1, sizeof w_l1, ""); snum(w_l1, sizeof w_l1, lv); scat(w_l1, sizeof w_l1, " / "); snum(w_l1, sizeof w_l1, NI(0x6fbbb20ull));
        w_l2[0] = 0; snum(w_l2, sizeof w_l2, NI(0x6fb9c60ull, ME)); if (lv < 6) { scat(w_l2, sizeof w_l2, " / "); snum(w_l2, sizeof w_l2, NI(N_WTHR, lv + 1)); }
        scpy(w_l3, sizeof w_l3, NB(0x6fbb1d0ull, ME, 0, 1) ? "te cherche" : "calme");
    }
}
