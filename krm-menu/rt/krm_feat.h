/* krm_feat.h - fonctions menu KRM appelees dans thread script jeu (crochet PLAYER_PED_ID), natives directes.
 * Porte depuis noclip2.S / rewind.S / feats.S (testes en jeu). Inclus par krm_rt2.c (IMP, g_*).
 * Natives GTA VI v01.002.001 : ctx {args*, ret*, argc}, poignee entite = 16 o. */
#define N_PLAYER_PED_ID 0x707c1d0ull
#define N_GET_ENTITY_COORDS 0x6f5d2e0ull     /* (ent, bool) argc 3 -> ret x y z */
#define N_SET_ENTITY_COORDS 0x6f753e0ull     /* ent, x +0x10 y +0x14 z +0x18, 0 +0x1c, cap rad +0x20 ; argc 8 */
#define N_SET_ENTITY_INVINCIBLE 0x6f63a70ull /* (ent, bool) argc 3 */
#define N_GET_VEHICLE_PED_IS_IN 0x6eeeb50ull /* (ped, 0) argc 3 -> ret poignee */
#define N_SET_ENTITY_HEADING 0x6f5fa60ull    /* (ent, cap rad +0x10) argc 3 (noclip Leonida v0.2 original) */
#define G_CAMIDX 0xeab6fe8ull
#define G_CAM 0xe0c8400ull
#define G_PEDPOOL 0xe0ece80ull
#define G_PLAYERPED 0xe0dbcb0ull

typedef struct { uint8_t b[16]; } ent_t;
static uint8_t g_na[0x80] __attribute__((aligned(16))), g_nr[0x40] __attribute__((aligned(16)));
static void ncall(uint64_t fn, uint32_t argc)
{
    struct { void *args, *ret; uint32_t argc, pad; uint8_t z[0x40]; } ctx;
    memset(&ctx, 0, sizeof ctx);
    ctx.args = g_na; ctx.ret = g_nr; ctx.argc = argc;
    ((void (*)(void *))(uintptr_t)fn)(&ctx);
}
static inline int ent_ok(const ent_t *e) { for (int i = 0; i < 16; i++) if (e->b[i]) return 1; return 0; }
static void arg_ent(const ent_t *e) { memset(g_na, 0, sizeof g_na); memcpy(g_na, e, 16); memset(g_nr, 0, sizeof g_nr); }

static ent_t player_ped(void) { ent_t e; memset(g_na, 0, sizeof g_na); memset(g_nr, 0, sizeof g_nr); ncall(N_PLAYER_PED_ID, 0); memcpy(&e, g_nr, 16); return e; }
static int ent_coords(const ent_t *e, float *p) { arg_ent(e); g_na[0x10] = 1; ncall(N_GET_ENTITY_COORDS, 3); memcpy(p, g_nr, 12); return 1; }
static void ent_set_coords(const ent_t *e, const float *p, float head)
{
    arg_ent(e);
    memcpy(g_na + 0x10, p, 12);
    memcpy(g_na + 0x20, &head, 4);
    ncall(N_SET_ENTITY_COORDS, 8);
}
static void ent_invincible(const ent_t *e, int on) { arg_ent(e); g_na[0x10] = (uint8_t)(on != 0); ncall(N_SET_ENTITY_INVINCIBLE, 3); }
static void ent_heading(const ent_t *e, float h) { arg_ent(e); memcpy(g_na + 0x10, &h, 4); ncall(N_SET_ENTITY_HEADING, 3); }
static ent_t ped_vehicle(const ent_t *ped) { ent_t v; arg_ent(ped); ncall(N_GET_VEHICLE_PED_IS_IN, 3); memcpy(&v, g_nr, 16); return v; }

/* camera : avant = -axe +0x430 */
static void cam_fwd(float *f)
{
    uint32_t ci = *(volatile uint32_t *)(uintptr_t)G_CAMIDX;
    if (ci > 1) ci = 0;
    const volatile float *c = (const volatile float *)(uintptr_t)(G_CAM + ci * 0x730ull + 0x430);
    f[0] = -c[0]; f[1] = -c[1]; f[2] = -c[2];
}
static float cam_heading(void)   /* cap radians type SET_ENTITY_COORDS (atan2(fx, -fy) noclip2 v10) */
{
    float f[3]; cam_fwd(f);
    float x = -f[0], y = f[1];   /* noclip2 : xmm3 = axe arriere x, xmm8 = -(axe arriere y) */
    float ax = fabsf(x), ay = fabsf(y), mn = ax < ay ? ax : ay, mx = ax < ay ? ay : ax;
    if (mx <= 0.f) return 0.f;
    float q = mn / mx, s = q * q, r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * q + q;
    if (ax > ay) r = -(r - 1.57079633f);
    if (y < 0.f) r = -(r - 3.14159265f);
    if (x < 0.f) r = -r;
    return r;
}

/* ---- etat fonctions (pointes par items menu) ---- */
/* symboles pour noclip2_rt.S */
uint32_t G_PADBTN, PREV, V_X[5];
uint8_t G_PADLX = 128, G_PADLY = 128;
int FLAG;
void noclip_entry(void);
static int nc_lastmode = -1;
static int f_god, f_noclip, f_ncspeed = 3, f_rewind = 0, f_freeze, f_hole, f_vgod;
static float nc_pos[3];
static int nc_live;
static float rw_ring[200][3];
static int rw_head, rw_n;
static float fr_cache[640][3];
static uint8_t fr_has[640];
static int f_freeze_prev;
static volatile int g_tp_fwd;   /* action menu -> traitee thread script */

#include "ntest_tbl.h"
static int g_nt_idx = -1; static char g_nt_note[48]; static uint32_t g_nt_prev;
static void nt_hex(char *d, uint64_t v) { const char *h = "0123456789abcdef"; d[0]='0'; d[1]='x'; for (int i = 0; i < 7; i++) d[2+i] = h[(v >> (24 - 4*i)) & 15]; d[9] = 0; }
static void ntest_run(int i)
{
    ent_t ped = player_ped(); if (!ent_ok(&ped)) return;
    ent_t tg = ped;
    if (NTEST[i].veh) { tg = ped_vehicle(&ped); if (!ent_ok(&tg)) return; }
    arg_ent(&tg);
    for (int k = 0x10; k < 0x40; k += 4) g_na[k] = 1;   /* autres args : 1 (vrai / entier 1) */
    ncall(NTEST[i].fn, NTEST[i].argc);
}
static void ntest_tick(uint32_t btn)
{
    uint32_t pr = btn & ~g_nt_prev; g_nt_prev = btn;
    if (!(btn & 0x4)) return;                        /* R3 tenu */
    int go = 0;
    if (pr & 0x20) { g_nt_idx = (g_nt_idx + 1) % NNTEST; go = 1; }       /* + Droite : suivante */
    else if ((pr & 0x80) && g_nt_idx >= 0) go = 1;                         /* + Gauche : rejouer */
    if (!go) return;
    ntest_run(g_nt_idx);
    char h[10]; nt_hex(h, NTEST[g_nt_idx].fn);
    int n = g_nt_idx + 1, k = 0; const char *pfx = "TEST ";
    while (*pfx) g_nt_note[k++] = *pfx++;
    if (n >= 10) g_nt_note[k++] = (char)('0' + n / 10); g_nt_note[k++] = (char)('0' + n % 10);
    g_nt_note[k++] = '/'; g_nt_note[k++] = '6'; g_nt_note[k++] = '0'; g_nt_note[k++] = ' ';
    for (int j = 0; h[j]; j++) g_nt_note[k++] = h[j];
    g_nt_note[k] = 0;
}
static uint32_t g_sprev;
/* noclip on/off : L3 maintenu 1,5 s (patron 2026-12-19, ex L3+R3). 1 bascule par appui. Appele avant noclip_entry(). */
static void nc_l3(void)
{
    static uint64_t t; static int done;
    if (!(G_PADBTN & 0x2)) { t = 0; done = 0; return; }
    uint64_t now = IMP.proc_time();
    if (!t) t = now;
    else if (!done && now - t > 1500000) { FLAG ^= 1; done = 1; }
}
/* L2 noclip (patron 2026-12-15) : appui court = cran suivant (asm, front montant) ;
   maintenu > 250 ms = annule ce cran + vitesse lente (index 10 = cran 1 / 3) tant que tenu ;
   relache = retour cran d'avant. Appele apres noclip_entry(). */
static void nc_l2(void)
{
    static uint64_t t; static int slow; static uint32_t keep;
    uint64_t now = IMP.proc_time();
    if (FLAG && (G_PADBTN & 0x300) == 0x100) {
        if (!t) { t = now; keep = (uint32_t)(nc_lastmode < 0 ? 0 : nc_lastmode); }
        else if (!slow && now - t > 250000) slow = 1;
        if (slow) V_X[3] = 10;
    } else {
        if (slow) V_X[3] = keep;
        t = 0; slow = 0;
    }
    if (!slow) { nc_lastmode = (int)V_X[3]; f_ncspeed = nc_lastmode + 1; }
}
/* ---- roue emotes (patron 2026-12-16) : vraies emotes Fortnite = moteur poses VI-Emotes porte (krm_pose.h, crochet eval_pose).
   Fleche Gauche maintenue = roue (krm_rt2.c krm_pad), stick droit vise, relache = joue, rond = stop.
   Pad (thread jeu) -> g_em_req ; demarrage ici (thread script) ; poses ecrites par crochet (threads moteur). */
#include "krm_pose.h"
/* EMOTES[EMO_N] (118, ordre roue VI-Emotes) : krm_emo_list.h via krm_pose.h ; clips : emotes.bin */
static volatile int g_em_req;     /* 1..EMO_N = jouer emote, -1 = stop (ecrit crochet manette) */
static volatile int g_tl_req;     /* ligne "Pose toile" du menu : 0 = aucune, 1..TL_N */
static volatile int g_em_play;    /* emote en cours (1..EMO_N), 0 = aucune : lu crochet manette (rond) */
/* MUSIQUE : son joue DANS GTA (processus premier plan : loader en arriere-plan = muet). Thread audio runtime (pile g_tstk,
 * thread LPZ coupe) : port via imports GTA (GOT runtime = VA + 0x400000), lit anneau g_aring rempli par loader (music.bin). */
#define AUD_N 12288u
static int16_t g_aring[AUD_N];
#define GOT_AO_OPEN 0xa7ea508ull     /* sceAudioOutOpen (VA 0xa3ea508) */
#define GOT_AO_OUTPUT 0xa7ea510ull   /* sceAudioOutOutput */
#define GOT_AO_VOL 0xa7ea520ull      /* sceAudioOutSetVolume */
static void *krm_audio(void *arg)
{
    (void)arg;
    int32_t (*op)(int32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t) = *(int32_t (*volatile *)(int32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t))(uintptr_t)GOT_AO_OPEN;
    int32_t (*ou)(int32_t, const void *) = *(int32_t (*volatile *)(int32_t, const void *))(uintptr_t)GOT_AO_OUTPUT;
    int32_t (*vo)(int32_t, int32_t, int32_t *) = *(int32_t (*volatile *)(int32_t, int32_t, int32_t *))(uintptr_t)GOT_AO_VOL;
    if (!op || !ou) { IMP.aud_h = -2; return 0; }
    PS_CR(3, 2);
    int32_t h = op(0xff, 0, 0, 256, 48000, 1);          /* utilisateur systeme, port principal, S16 stereo */
    if (h < 0) h = op(0xff, 1, 0, 256, 48000, 1);       /* repli : port BGM */
    IMP.aud_h = h; PS_CR(3, 3);
    if (h < 0) return 0;
    if (vo) { int32_t v[8] = { 32768, 32768, 32768, 32768, 32768, 32768, 32768, 32768 }; vo(h, 0xff, v); }
    static int16_t buf[512];
    while (IMP.enabled) {
        uint32_t rd = IMP.aud_rd, av = IMP.aud_wr - rd;
        if (av > AUD_N) { rd = IMP.aud_wr; av = 0; }   /* loader a remis a zero / depasse */
        uint32_t k = av < 128 ? av : 128;
        for (uint32_t i = 0; i < 128; i++) { int16_t s = i < k ? g_aring[(rd + i) % AUD_N] : 0; buf[4 * i] = buf[4 * i + 1] = buf[4 * i + 2] = buf[4 * i + 3] = s; }
        IMP.aud_rd = rd + k;
        ou(h, buf);   /* bloquant : cadence 48 kHz */
    }
    return 0;
}
static void emote_tick(void)
{
    static int aud_started;
    if (!IMP.aud_ring) IMP.aud_ring = (uint64_t)(uintptr_t)g_aring;
    if (!aud_started && IMP.emo_play) { aud_started = 1; PS_CR(3, 1); if (krm_spawn(krm_audio, 0, "krm_aud")) IMP.aud_h = -3; }   /* thread lance a 1re danse (jeu charge depuis longtemps) */
    static uint64_t t_req;
    if (!IMP.emo) IMP.emo = (uint64_t)(uintptr_t)ps_cbuf;   /* tampon clip pour krm_load5 resident */
    {   /* TOILE : le plugin choisit une pose par la ligne "Pose toile" ; demarrage et arret passent par le chemin des danses */
        static int tl_vu;
        int tl = g_tl_req;
        if (tl < 0 || tl > TL_N) tl = 0;
        if (tl != tl_vu) {
            if (tl) { g_tl_n = tl; if (g_em_play != TL_CLIP + 1 || ps_tstop) g_em_req = TL_CLIP + 1; }
            else if (g_em_play == TL_CLIP + 1 || g_em_req == TL_CLIP + 1) g_em_req = -1;
            tl_vu = tl;
        }
    }
    int rq = g_em_req;
    if (rq >= 1 && rq <= TL_CLIP + 1 && IMP.emo_have != (uint32_t)rq) {   /* clip pas charge : arret net (tampon reecrit) + demande loader, attente 3 s max */
        uint64_t now = IMP.proc_time();
        if (IMP.emo_req != (uint32_t)rq) { ps_on = 0; g_em_play = 0; PS_CR(0, 3); IMP.emo_req = (uint32_t)rq; t_req = now; }
        else if (now - t_req > 3000000) { g_em_req = 0; IMP.render_us = 9; }   /* loader absent (diag 9) */
        return;
    }
    if (rq) {
        g_em_req = 0; PS_CR(0, 4);
        if (rq >= 1 && rq <= TL_CLIP + 1 && ps_play(rq - 1)) { g_em_play = rq; PS_CR(0, 5); }
        else { ps_stop(); g_em_play = 0; }
    }
    if (g_em_play && !ps_on) g_em_play = 0;   /* preparation ratee ou fondu fini */
    IMP.emo_play = ps_tstop || g_em_play > EMO_N ? 0 : (uint32_t)g_em_play;   /* musique : loader (coupe des debut fondu sortie) */
}

#include "krm_home.h"  /* Homestead : achat maisons (page Deplacement Champions) */
#include "krm_hsdoor.h"
#include "krm_rent.h"  /* Rent Mod : achat commerces + loyers (page Deplacement Champions, apres Homestead) */
#include "krm_leo.h"   /* fonctions Leonida v0.7 (page vehicule Champions) */
#ifdef KRM_CHAMPC
#define HSUI_WARP(i) (CHS->hs_warp = (i) + 1)   /* teleport du menu : charge la zone, cherche le sol */
#ifdef KRM_HSUI
#include "krm_hsui.h"  /* interface Homestead avec photos + app telephone : dessinees par le chargeur, image LPZ */
#include "krm_vue.h"   /* vue a la premiere personne : double clic du pave tactile */
#endif
#endif

static void feat_tick(void)
{
    if (IMP.champ) {   /* fusion Champions : seulement noclip KRM (10 vitesses, L2 maintenu), manette lue chez Champions */
#ifdef KRM_CHAMPC
        ch_state *C = CHS;
        uint32_t raw = C->btn;
        G_PADBTN = C->open ? 0 : C->l3_busy && !FLAG ? raw & ~2u : raw;   /* rembobinage : L3 tenu n'allume plus le noclip */
        G_PADLX = C->lx; G_PADLY = C->ly;   /* sticks actifs menu ouvert, boutons = menu */
#else
        uint8_t *ch = (uint8_t *)(uintptr_t)IMP.champ;
        int mo = *(volatile int *)(ch + 0xdcfbc);   /* g_open */
        G_PADBTN = mo ? 0 : *(volatile uint32_t *)(ch + 0xf2c2c);
        G_PADLX = *(volatile uint8_t *)(ch + 0xdc16c);   /* patron : noclip bouge menu ouvert (sticks), boutons = menu */
        G_PADLY = *(volatile uint8_t *)(ch + 0xdc16d);
#endif
        if (f_ncspeed - 1 != nc_lastmode) V_X[3] = (uint32_t)(f_ncspeed - 1);
        nc_l3();
        noclip_entry();
        nc_l2();
#ifdef KRM_CHAMPC
        ntest_tick(raw);
#else
        ntest_tick(*(volatile uint32_t *)(ch + 0xf2c2c));
#endif
        emote_tick();
        leo_tick();
        home_tick();
        hsdoor_tick();
#ifdef KRM_HSUI
        hsui_tick();
        vue_tick();
#endif
        rent_tick();
        return;
    }
    uint32_t b = IMP.pad_held, pr = b & ~g_sprev;
    g_sprev = b;
    int menu = IMP.menu_open;

    ent_t ped = player_ped();
    if (!ent_ok(&ped)) return;

    /* invincible joueur : appel a chaque changement + rappel 1 s */
    static int god_prev = -1, god_t;
    if (f_god != god_prev || (f_god && ++god_t > 60)) { ent_invincible(&ped, f_god); god_prev = f_god; god_t = 0; }
    ent_t veh = ped_vehicle(&ped);
    static int vgod_prev = -1, vgod_t;
    if (ent_ok(&veh) && (f_vgod != vgod_prev || (f_vgod && ++vgod_t > 60))) { ent_invincible(&veh, f_vgod); vgod_prev = f_vgod; vgod_t = 0; }

    /* noclip = asm Champions (noclip2_rt.S) : L3 maintenu, stick, R1/L1, L2 vitesse, R2 quitte */
    if (f_ncspeed - 1 != nc_lastmode) V_X[3] = (uint32_t)(f_ncspeed - 1);
    nc_l3();
    noclip_entry();
    nc_l2();
    f_noclip = FLAG;
    emote_tick();
    leo_tick();

    /* rembobinage : L3 maintenu = remonte positions (vehicule si dedans) */
    if (f_rewind && !f_noclip) {
        const ent_t *tg = ent_ok(&veh) ? &veh : &ped;
        if (!menu && (b & 0x2) && rw_n > 0) {
            rw_head = (rw_head + 199) % 200; rw_n--;
            ent_set_coords(tg, rw_ring[rw_head], cam_heading());
        } else if (!(b & 0x2)) {
            ent_coords(tg, rw_ring[rw_head]);
            rw_head = (rw_head + 1) % 200;
            if (rw_n < 200) rw_n++;
        }
    }

    /* TP avant 25 m (camera) */
    if (g_tp_fwd) {
        g_tp_fwd = 0;
        float p[3], f[3]; ent_coords(&ped, p); cam_fwd(f);
        for (int k = 0; k < 3; k++) p[k] += f[k] * 25.f;
        p[2] += 1.f;
        ent_set_coords(ent_ok(&veh) ? &veh : &ped, p, cam_heading());
    }

    /* arret temps + trou noir : positions PNJ en memoire (feats.S) */
    if (!f_freeze && f_freeze_prev) memset(fr_has, 0, sizeof fr_has);
    f_freeze_prev = f_freeze;
    if (f_freeze || f_hole) {
        uint8_t *pool = *(uint8_t *volatile *)(uintptr_t)G_PEDPOOL, *pl = *(uint8_t *volatile *)(uintptr_t)G_PLAYERPED;
        if (!pool || !pl) return;
        uint8_t *base = *(uint8_t **)pool;
        uint32_t sz = *(uint32_t *)(pool + 8), cnt = *(uint32_t *)(pool + 0xc);
        uint32_t *flg = *(uint32_t **)(pool + 0x20);
        if (!base || !flg || sz < 0x80 || sz > 0x10000) return;
        if (cnt > 640) cnt = 640;
        float *pp = (float *)(pl + 0x70);
        for (uint32_t i = 0; i < cnt; i++) {
            if ((~flg[i]) & 0x1ffff) continue;
            uint8_t *e = base + (uint64_t)i * sz;
            if (e == pl || !*(uint64_t *)(e + 0x20)) continue;
            float *ep = (float *)(e + 0x70);
            if (f_freeze) {
                if (!fr_has[i]) { memcpy(fr_cache[i], ep, 12); fr_has[i] = 1; }
                else memcpy(ep, fr_cache[i], 12);
            }
            if (f_hole) {
                float dx = pp[0] - ep[0], dy = pp[1] - ep[1], dz = pp[2] - ep[2];
                if (dx * dx + dy * dy + dz * dz < 2500.f) { ep[0] += dx * .06f; ep[1] += dy * .06f; ep[2] += dz * .06f + .15f; }
            }
        }
    }
}

/* appele par trampoline cave (thread script) a chaque PLAYER_PED_ID : 1 fois par image */
static volatile uint32_t g_sbusy;
static uint64_t g_slast;
void krm_script(void *nctx)
{
    (void)nctx;
    IMP.blend_us++;   /* diag blocage arrivee : ticks script (load5.log « melange ») ; avance = jeu en pause, fige = thread jeu bloque */
#ifdef KRM_CHAMPC
    if (IMP.champ && IMP.enabled) { if (!CHS->now) champ_link(); ((void (*)(void *))(uintptr_t)(IMP.champ + CH2_OFF_SCRIPT))(nctx); }   /* menu CHAMPION : se limite seul a 1 tour / 12 ms */
#else
    if (IMP.champ && IMP.enabled) ((void (*)(void *))(uintptr_t)(IMP.champ + 0x32))(nctx);   /* script Champions (fonctions) a chaque appel */
#endif
    if (!IMP.enabled || g_sbusy) return;
    uint64_t now = IMP.proc_time();   /* 1 fois par tick logique jeu (60/s vi-patch) : ecart >= 12 ms */
    if (now - g_slast < 12000) return;
    g_sbusy = 1;
    g_slast = now;
    feat_tick();
    g_sbusy = 0;
}
