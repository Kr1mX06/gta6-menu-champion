/* ch_fun.h - scenes, rembobinage, petites fonctions Leonida 0.7 */
static int f_rew, f_nv, f_winvis, f_aura, c_auracol, c_fly2, f_swim, f_drunk, f_launch, f_ghostcar;
static const char *const O_AURA[] = { "Rouge", "Bleu", "Blanc", "Vert", "Arc-en-ciel" };
static struct { V3 p; float h; } rw[900]; static int rw_n, rw_h;
/* filtre d'image par empreinte, comme la 0.7 (0x7f41) */
static void tc_set(u32 h) { if (h) { NC(0x6f87970ull, h); NC(0x6f88150ull, 1.f); } else NC(0x6f84040ull); }
static void a_skydive(int a) { (void)a; if (drv()) { bad("Descends d'abord du véhicule"); return; } V3 p = MP; p.z += 700.f; NC(N_SETPOSN, ME, p, 1, 1, 1, 0.f); good("700 m de chute : parachute, ou cape si tu l'as mise"); }
static void a_ragdoll(int a) { (void)a; NC(N_RAGDOLL, ME, 1); NC(N_RAGNOW, ME); }
static void a_up(int a) { H h = me_veh_or_ped(); V3 v = vel_of(h); v.z = (float)a; vel_set(h, v); snd(3); }
/* ce qu'une ambiance allume, elle l'eteint en partant ; ce que tu avais deja allume toi-meme reste */
static int *scn_on[12]; static int scn_n;
static void sc_on(int *f) { if (!*f && scn_n < NEL(scn_on)) { *f = 1; scn_on[scn_n++] = f; } }
static int ec_off(void);
static void scn_off(void)
{
    while (scn_n) *scn_on[--scn_n] = 0;
    f_disco = f_storm = f_meteor = f_nograv = f_hole = f_quake = f_bounce = f_tstop = f_nv = 0; c_chaos = 0; c_slow = 0; c_wind = c_cloud = c_water = c_wave = 0; f_ghost = 0; NC(0x6f84040ull); NC(0x6f88150ull, 1.f); NC(N_WXNAT);
}
static void a_scene(int k)
{
    scn_off(); if (k == 0) { ec_off(); f_inv = 0; f_ignore = 0; f_jump = 0; f_run = 0; good("Retour à la normale"); return; }
    switch (k) {
    case 1: clk(22, 30, 0); a_wx(1); f_disco = 1; c_water = 4; good("Nuit de Paris"); break;
    case 2: clk(20, 30, 0); a_wx(12); f_storm = f_meteor = f_quake = 1; c_chaos = 1; c_wind = 6; c_water = 3; good("Fin du monde : mets-toi à l'abri"); break;
    case 3: c_slow = 2; sc_on(&f_slowaim); sc_on(&f_slowjump); sc_on(&f_jump); c_water = 8; good("Tout va lentement, sauf toi"); break;
    case 4: sc_on(&f_inv); sc_on(&f_ignore); sc_on(&f_run); c_run = 1; good("Personne ne te voit"); break;
    case 5: sc_on(&f_god); sc_on(&f_jump); c_jump = 8; sc_on(&f_run); c_run = 2; sc_on(&c_ff); sc_on(&f_multi); sc_on(&f_dash); sc_on(&f_wing); good("Tu es intouchable"); break;
    case 6: f_nograv = 1; clk(2, 0, 0); a_wx(0); c_cloud = 1; good("Les rues flottent"); break;
    case 7: f_ghost = 1; clk(5, 30, 0); a_wx(6); a_clear(0); good("Il n'y a plus que toi"); break;
    case 8: c_chaos = 3; clk(0, 0, 0); a_wx(11); a_armn(0); good("La purge commence"); break;
    }
}
static void fun_tick(void)
{
    static int nv, inv, dr; static H wp; static u32 wc;
    if (f_nv != nv) { tc_set(f_nv ? 0x8655eac1u : 0); nv = f_nv; }
    if (f_winvis || inv) if (f_winvis != inv || EVERY(20)) { u32 w = w_cur(); (void)wc; NC(0x718aa10ull, ME, !f_winvis, 0, 0); (void)w; inv = f_winvis; wp = ME; } (void)wp;
    if (f_aura) { static const u8 C[4][3] = { { 218, 26, 44 }, { 30, 90, 255 }, { 255, 255, 255 }, { 40, 255, 110 } }; u8 c[3]; if (c_auracol < 4) memcpy(c, C[c_auracol], 3); else { float a = (float)g_fr * .02f; c[0] = (u8)(127 + 127 * f_sin(a)); c[1] = (u8)(127 + 127 * f_sin(a + 2.1f)); c[2] = (u8)(127 + 127 * f_sin(a + 4.2f)); } V3 p = MP; p.z += .4f; NC(0x6f80860ull, p, (int)c[0], (int)c[1], (int)c[2], 7.f, 5.f); }
    if (f_swim && NB(N_SWIM, ME) && NB(N_SPRINT, ME)) { V3 d = cam_dir(); vel_set(ME, vmul(d, 11.f)); }
    if (f_drunk != dr) { NC(0x7036950ull, ME, f_drunk, f_drunk ? 1.f : 0.f); tc_set(f_drunk ? 0x926b7772u : 0); if (f_drunk) NC(0x6f1a130ull, 0x38208c89u, 1.6f); else NC(0x6f1cd30ull, 1); dr = f_drunk; }
    S.l3_busy = f_rew;
    if (f_rew) {                                      /* L3 tenu : remonte ta route des 10 dernieres secondes */
        H h = me_veh_or_ped(); u8 *e = drv() ? VEHe : MEe; int hold = !S.open && (S.btn & 2) && !(S.nc_flag && *S.nc_flag);
        if (!hold) { rw[rw_h].p = epos(e); rw[rw_h].h = head_of(efwd(e)); rw_h = (rw_h + 1) % NEL(rw); if (rw_n < NEL(rw)) rw_n++; }
        else if (rw_n > 2) { rw_h = (rw_h + NEL(rw) - 2) % NEL(rw); rw_n -= 2; vel_set(h, ((V3){ 0, 0, 0 })); pos_set(h, rw[rw_h].p, rw[rw_h].h); }
    } else rw_n = 0;
}
