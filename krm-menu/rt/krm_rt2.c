/* krm_rt2.c - runtime KRM v2 DANS GTA : menu krm_ui complet + crochet manette.
 * Blob plat PIC (rt2.ld) : +0 jmp krm_hook (sceAgcDcbSetFlip), +8 jmp krm_pad (scePadReadState), +0x40 IMP.
 * Charge dans memoire mmap du jeu (amorce boot.c), bss inclus (canevas + calque tuiles).
 *
 * Image : crochet flip -> label GPU -> thread : attend label, (re)dessine si besoin, melange calque tuiles,
 * sceVideoOutSubmitFlip. Calque = tuiles 128x128 en ordre memoire ecran (swizzle 64KB_R_X), couleur 10 bits
 * premultipliee + alpha 8 bits, refait seulement quand menu change. Hypothese SDR 10 bits (canal = code sRGB * 4).
 * Manette : crochet note boutons tenus + fronts ; menu ouvert -> jeu recoit manette neutre.
 */
#include <stddef.h>
#include <stdint.h>

/* ---- shims libc / libm (blob sans lib) ---- */
void *memset(void *d, int c, size_t n) { uint8_t *p = d; while (n--) *p++ = (uint8_t)c; return d; }
void *memcpy(void *d, const void *s, size_t n) { uint8_t *p = d; const uint8_t *q = s; while (n--) *p++ = *q++; return d; }
static inline float k_sqrtf(float x) { float r; __asm__("sqrtss %1, %0" : "=x"(r) : "x"(x)); return r; }
static inline float k_floorf(float x) { float r; __asm__("roundss $9, %1, %0" : "=x"(r) : "x"(x)); return r; }
static inline float k_ceilf(float x) { float r; __asm__("roundss $10, %1, %0" : "=x"(r) : "x"(x)); return r; }
static inline float k_fabsf(float x) { union { float f; uint32_t u; } v = { x }; v.u &= 0x7fffffffu; return v.f; }
static float k_expf(float x)  /* x <= 0 seulement (table halo) */
{
    float r = 1.f, t = 1.f;
    int k = 0;
    while (x < -0.5f) { x *= 0.5f; k++; }
    for (int i = 1; i < 12; i++) { t *= x / i; r += t; }
    while (k--) r *= r;
    return r;
}
#define sqrtf k_sqrtf
#define floorf k_floorf
#define ceilf k_ceilf
#define fabsf k_fabsf
#define expf k_expf
#define KRM_NO_MATH_H
/* rendu glass vectoriel (krm-ui/krm_glass.h) recalcule chaque image : net, anime, verre = image jeu floutee */
#ifdef KRM_CHAMPC                /* 2026-12-22 : menu CHAMPION en C (champ2/) + nouveau dessin ; sans ce drapeau = ancien menu */
#define KRM_FONT_FILE "krm_font2.h"
#define KRM_VISIBLE 10
#else
#define KRM_FONT_FILE "krm_font_g.h"
#define KRM_VISIBLE 7
#endif
static float g_ease_sel = .5f, g_ease_tab = .35f;   /* LPZ : rendu ~22 fps + image lue par GPU pendant ecriture -> saut direct */
#define KG_EASE_SEL g_ease_sel
#define KG_EASE_TAB g_ease_tab
#ifndef KRM_CHAMPC
static int wh_build(float tsec);
#define KG_OVERLAY wh_build
#endif
#ifdef KRM_CHAMPC
#define KRM_FILM 1                 /* en-tete vivant (krm-ui/krm_film.h) */
#include "../../krm-ui/krm_glass2.h"
#include "../champ2/ch_api.h"
#define CHS ((ch_state *)(uintptr_t)(IMP.champ + CH2_OFF_STATE))
#else
#include "../../krm-ui/krm_glass.h"
#endif


/* ---- imports + etat (offset 0x40) ---- */
typedef uint32_t *(*fn_release_mem)(void *, uint8_t, int16_t, uint64_t, int8_t, void *, uint32_t, uint64_t, uint16_t,
                                    uint16_t, int8_t, int32_t);
typedef uint64_t (*fn_setflip)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
typedef int32_t (*fn_pad)(int32_t, void *);
typedef int32_t (*fn_submit_flip)(int32_t, int32_t, uint32_t, int64_t);
typedef int32_t (*fn_pthread_create)(void *, const void *, void *(*)(void *), void *, const char *);
typedef int32_t (*fn_usleep)(uint32_t);
typedef uint64_t (*fn_time)(void);

typedef struct {
    uint64_t magic;                 /* 'KRMRT002' */
    fn_setflip orig_setflip;
    fn_release_mem release_mem;
    fn_submit_flip submit_flip;
    fn_pthread_create pthread_create;
    fn_usleep usleep;
    fn_time proc_time;
    fn_pad orig_pad;
    uint64_t buf[2];
    volatile uint32_t enabled, thread_state;
    volatile uint64_t seq, done, timeouts, flip_err, drawn, renders;
    volatile int32_t last_rc;
    volatile uint32_t last_label;
    volatile uint32_t pad_held, pad_pressed;   /* ecrit crochet manette */
    volatile uint32_t menu_open;
    volatile uint32_t blend_us;                /* duree dernier melange */
    volatile uint32_t render_us;
    uint64_t champ;                            /* base image ChampionsMenu (0 = menu KRM autonome) */
    int32_t (*attr_init)(void *);
    int32_t (*attr_stack)(void *, uint64_t);
    int32_t (*attr_detach)(void *, int32_t);
    volatile uint32_t pad_lx, pad_ly;          /* stick gauche (crochet manette) */
    uint64_t lpz3;                             /* LPZ Framegen : etat 3e tampon (+4 index, +8 va) */
    uint64_t lpzst;                            /* LPZ Framegen : mh_state (0 = absent) -> menu dans overlay GPU LPZ */
    uint64_t lzui;                             /* LPZ : offset mh_state.ui selon version (1.3.3 0xa48, 1.3.4 0xa68) */
    int32_t (*attr_setstack)(void *, void *, uint64_t);   /* pthread_attr_setstack : pile dans runtime (GTA refuse pile noyau) */
    uint64_t lzimg_off;                        /* LPZ : offset image ovmenu dans va (4K 0x4c30000, 1080p 0x2ed0000) */
    uint32_t lz1080;                           /* LPZ sortie 1080p : pas tampon jeu 4K -> fond verre fixe */
    uint32_t lzkoff;                           /* LPZ : offset mh_state.pipe_kind (0 = 0x874 ; v2.0 0x974) */
    uint64_t lzimg_ex;                         /* LPZ v2.0 : image ovmenu pipe XRS (kind 10), 0 = XRS pas gere */
    uint64_t leo_tr_pi, leo_tr_gi;             /* trampolines Champions page_items / get_item (krm_leo.h), 0 = pas crochete */
    volatile uint64_t emo;                     /* tampon clip (ps_cbuf, ecrit par runtime) : loader y copie clip emotes.bin */
    volatile uint32_t emo_req, emo_have;       /* clip demande / charge (index+1) */
    volatile uint32_t emo_play;                /* danse en cours (index+1, 0 = aucune) : loader joue musique (music.bin) */
    volatile int32_t aud_h;                    /* port audio ouvert par thread runtime (diag, <0 = erreur) */
    volatile uint64_t aud_ring;                /* anneau PCM s16 mono 24 kHz (AUD_N ech) rempli par loader */
    volatile uint32_t aud_wr, aud_rd;          /* compteurs echantillons : ecrit loader / lu runtime */
    volatile uint32_t lz_want;                 /* overlay KRM affiche (roue/menu) : loader force ui LPZ 2.0 (patch ui_build processus LPZ) */
    volatile uint64_t npool[6], npsz[6];       /* reserve PNJ danses : blocs mmap loader (0 = absent) */
    volatile uint32_t home_own, home_gen;      /* Homestead : masque maisons (loader charge/ecrit /data/krm/homestead.txt quand gen change) */
    volatile uint64_t rent_va;                 /* Rent Mod : bloc partage (krm_rent_blk.h) en fin de npool[0], 0 = indisponible */
    volatile uint32_t rent_gen, rent_pad;      /* +1 a chaque achat / vente / loyer : loader ecrit /data/krm/rent.txt */
#ifdef KRM_CHAMPC
    volatile uint64_t hui_buf;                 /* interface Homestead : bloc partage (krm_hsui_blk.h), 0 = pas pret */
    volatile uint32_t hui_size, hui_req, hui_have, hui_pad;   /* taille du bloc ; libres ; suivi (journal) */
    volatile uint64_t fg_launch;               /* FGNG : bloc ng_launch, 0 = pas FGNG (krm_fg.h) */
    uint64_t fg_alloc, fg_map, fg_nop, fg_end; /* fonctions systeme trouvees par FGNG */
    volatile uint32_t fg_state, fg_n, fg_skip; volatile int32_t fg_rc; volatile uint32_t fg_gen, fg_late;   /* 1 pret, 2 memoire refusee, 3 projection refusee ; images posees / sautees */
    volatile uint64_t vid_buf; volatile uint32_t vid_size, vid_req, vid_have; volatile int32_t vid_rc;   /* vraie video d'en-tete (vid_step) : relais, taille du fichier (0 = absent), morceau demande / livre */
#endif
} krm_imp2;


__attribute__((section(".imp"), used)) krm_imp2 IMP = { 0x323030545241524bull };

/* creation thread pile 64 Ko (defaut trop gros : memoire flexible GTA presque pleine) */
static uint8_t g_tstk[0x8000] __attribute__((aligned(4096), section(".bss.0pile")));   /* premiere du bloc : un debordement tombe dans les tables de lien, mortes, plus sur g_fgm */   /* 64 -> 32 Ko (place contextes PNJ) */
static int g_tstk_used;
static int32_t krm_spawn(void *(*fn)(void *), void *arg, const char *name)
{
    uint64_t tid = 0, attr = 0;
    if (IMP.attr_init && IMP.attr_stack && !IMP.attr_init(&attr)) {
        IMP.attr_stack(&attr, 0x10000);
        if (IMP.attr_setstack && !g_tstk_used && !IMP.attr_setstack(&attr, g_tstk, sizeof g_tstk)) g_tstk_used = 1;
        if (IMP.attr_detach) IMP.attr_detach(&attr, 1);   /* detache : ressources liberees a la sortie */
        int32_t rc = IMP.pthread_create(&tid, &attr, fn, arg, name);
        if (rc) IMP.last_rc = rc;
        return rc;
    }
    int32_t rc = IMP.pthread_create(&tid, 0, fn, arg, name);
    if (rc) IMP.last_rc = rc;
    return rc;
}

#include "krm_rent_blk.h"
#include "krm_feat.h"

#ifdef KRM_CHAMPC
/* CHAMPION : plus de roue (Krimo 22/12, les emotes sont dans le menu : Joueur > Emotes). Fleche Gauche rendue au jeu. */
enum { g_wh_open = 0 };
static void wheel_pad(uint8_t *d)            /* thread jeu, apres lecture manette */
{
#ifdef KRM_HSUI
    if (IMP.champ && hsui_pad(d)) return;     /* interface Homestead ouverte : la manette est a elle */
    if (IMP.champ) vue_pad(d, IMP.proc_time(), CHS->open);
#endif
    static uint32_t prev;
    uint32_t b = IMP.champ ? CHS->btn : *(uint32_t *)d, pr = b & ~prev;
    prev = b;
    if (IMP.champ && CHS->open) IMP.menu_open = 1;
    if (IMP.menu_open) return;
    if (IMP.champ) { IMP.pad_held = b; IMP.renders = 0; }
    if ((pr & 0x2000) && g_em_play && g_em_play <= EMO_N) g_em_req = -1;   /* rond : stop emote (passe aussi au jeu) */
}
#else
/* ---- roue emotes : dessin calque glass (crochet KG_OVERLAY dans kg_build) + manette (wheel_pad) ---- */
static volatile int g_wh_open, g_wh_sel = -1, g_wh_page;   /* page roue 0..WH_NP-1 (L1/R1), gardee entre ouvertures */
#define WH_NP ((EMO_N + 7) / 8)
#define WH_SUB K_SUB
#define WH_HELP "L1 R1 PAGE  ROND STOP"
#define WH_PAGE "PAGE "
#define WH_HI K_CYAN
static int wh_build(float tsec)
{
    if (!g_wh_open) return 0;
    PS_CR(0, 2);
    const float S = KG, R = 270 * S, RI = 92 * S, RC = 181 * S, CD = 118 * S;
    float cx = KG_W * .5f, cy = KG_M + KG_GY + 14 * S + R;
    float led = kg_frac(tsec * .18f), gp = kg_frac(tsec * .12f);
    kg_add(KG_FILL, KP_GLASS, cx - R, cy - R, 2 * R, 2 * R, R, 0, K_PANEL, K_NAVY, 1.f, 0);
    kg_add(KG_FILL, KP_SOL, cx - R + 2 * S, cy - R + 2 * S, 2 * R - 4 * S, R * .7f, R, 0, K_WHITE, K_WHITE, .035f, 0);
    kg_add(KG_IGLOW, KP_LED, cx - R, cy - R, 2 * R, 2 * R, R, 9 * S, K_WHITE, K_WHITE, .75f, led);
    kg_add(KG_RING, KP_LED, cx - R, cy - R, 2 * R, 2 * R, R, 2.5f * S, K_WHITE, K_WHITE, 1.f, led);
    static const float DX[8] = { 0, .70710678f, 1, .70710678f, 0, -.70710678f, -1, -.70710678f };
    static const float DY[8] = { -1, -.70710678f, 0, .70710678f, 1, .70710678f, 0, -.70710678f };
    int sel = g_wh_sel;
    for (int i = 0; i < 8; i++) {
        float d = i == sel ? CD * 1.12f : CD, ex = cx + DX[i] * RC, ey = cy + DY[i] * RC, x = ex - d * .5f, y = ey - d * .5f;
        if (i == sel) {
            kg_add(KG_GLOW, KP_SOL, x, y, d, d, d * .5f, 8 * S, K_RED, K_RED, .7f, 0);
            kg_add(KG_FILL, KP_HGRAD, x, y, d, d, d * .5f, 0, K_NAVY, K_RED, .95f, gp);
            kg_add(KG_RING, KP_SOL, x, y, d, d, d * .5f, 2 * S, K_WHITE, K_WHITE, .7f, 0);
        } else {
            kg_add(KG_FILL, KP_SOL, x, y, d, d, d * .5f, 0, K_WHITE, K_WHITE, .08f, 0);
            kg_add(KG_RING, KP_SOL, x, y, d, d, d * .5f, 1.f * S, K_WHITE, K_WHITE, .22f, 0);
        }
        int k = g_wh_page * 8 + i;
        if (k >= EMO_N) continue;
        const char *n = EMOTES[k].name;
        float sp = 2 * S, tw = k_text_w(KF_SMALL, n, sp);
        if (tw > d * .92f) { sp = 0; tw = k_text_w(KF_SMALL, n, sp); }
        kg_text(KF_SMALL, ex - tw * .5f, ey - KF[KF_SMALL].line * .5f, n, i == sel ? K_WHITE : WH_SUB, 1.f, sp);
    }
    kg_add(KG_FILL, KP_SOL, cx - RI, cy - RI, 2 * RI, 2 * RI, RI, 0, K_INK, K_INK, .55f, 0);
    kg_add(KG_RING, KP_SOL, cx - RI, cy - RI, 2 * RI, 2 * RI, RI, 1.f * S, K_WHITE, K_WHITE, .25f, 0);
    static char t1[24];
    { int p = g_wh_page + 1, j = 0; const char *a = WH_PAGE; while (*a) t1[j++] = *a++;
      if (p >= 10) t1[j++] = (char)('0' + p / 10); t1[j++] = (char)('0' + p % 10); t1[j++] = '/';
      t1[j++] = (char)('0' + WH_NP / 10); t1[j++] = (char)('0' + WH_NP % 10); t1[j] = 0; }
    int ks = g_wh_page * 8 + sel;
    const char *t2 = sel >= 0 && ks < EMO_N ? EMOTES[ks].full : "Stick droit", *t3 = WH_HELP;
    float w1 = k_text_w(KF_SMALL, t1, 4 * S), w2 = k_text_w(KF_ROW, t2, 1 * S), w3 = k_text_w(KF_SMALL, t3, 2 * S);
    kg_text(KF_SMALL, cx - w1 * .5f, cy - 52 * S, t1, WH_HI, 1.f, 4 * S);
    kg_stext(KF_ROW, cx - w2 * .5f, cy - KF[KF_ROW].line * .5f, t2, K_WHITE, 1.f, 1 * S, 2 * S);
    kg_text(KF_SMALL, cx - w3 * .5f, cy + 30 * S, t3, WH_SUB, .8f, 2 * S);
    return 1;
}
static uint64_t g_wh_t0;
static uint32_t g_wh_prev;
static void wheel_pad(uint8_t *d)   /* thread jeu, apres lecture manette ; roue ouverte -> jeu recoit manette neutre */
{
    uint32_t b = IMP.champ ? *(volatile uint32_t *)(uintptr_t)(IMP.champ + 0xf2c2c) : *(uint32_t *)d, pr = b & ~g_wh_prev;   /* Champions : boutons bruts (sa copie, comme noclip) */
    g_wh_prev = b;
    if (IMP.menu_open) { g_wh_open = 0; g_wh_t0 = 0; return; }
    if (IMP.champ) { IMP.pad_held = b; IMP.renders = 0; }
    if (!g_wh_open) {
        if ((pr & 0x2000) && g_em_play && g_em_play <= EMO_N) g_em_req = -1;   /* rond : stop emote (passe aussi au jeu) */
        if ((b & 0x80) && !(b & 0xc04)) {                /* Gauche seule (R3+Gauche = test natives, L1/R1 = combos) */
            uint64_t now = IMP.proc_time();
            if (!g_wh_t0) g_wh_t0 = now;
            else if (now - g_wh_t0 > 250000) { g_wh_open = 1; g_wh_sel = -1; PS_CR(0, 1); }
        } else g_wh_t0 = 0;
        if (!g_wh_open) return;
    }
    int dx = (int)d[6] - 128, dy = (int)d[7] - 128, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    if (dx * dx + dy * dy > 60 * 60) {   /* 8 secteurs horaires depuis haut (tan 22,5 = 0,4142) */
        int s;
        if (ax * 10000 < ay * 4142) s = dy < 0 ? 0 : 4;
        else if (ay * 10000 < ax * 4142) s = dx > 0 ? 2 : 6;
        else s = dx > 0 ? (dy < 0 ? 1 : 3) : (dy < 0 ? 7 : 5);
        g_wh_sel = s;
    }
    if (pr & 0x400) { g_wh_page = g_wh_page ? g_wh_page - 1 : WH_NP - 1; g_wh_sel = -1; }   /* L1 : page precedente */
    if (pr & 0x800) { g_wh_page = g_wh_page + 1 < WH_NP ? g_wh_page + 1 : 0; g_wh_sel = -1; }   /* R1 : page suivante */
    IMP.pad_held = b; IMP.renders = (uint64_t)(100 + g_wh_sel);   /* diag log load5 : boutons + roue (99 = ouverte sans choix) */
    if (pr & 0x2000) { g_em_req = -1; g_wh_open = 0; g_wh_t0 = 0; }
    else if (!(b & 0x80)) { int k = g_wh_page * 8 + g_wh_sel; if (g_wh_sel >= 0 && k < EMO_N) g_em_req = k + 1; g_wh_open = 0; g_wh_t0 = 0; }
    *(uint32_t *)d = 0;
    d[4] = d[5] = d[6] = d[7] = 0x80;
    d[8] = d[9] = 0;
}
#endif

/* ---- menu KRM autonome (fonctions krm_feat.h) ---- */
static int f_radar = 1;
static void a_tp(int id) { (void)id; g_tp_fwd = 1; }
static const krm_item P_JOUEUR[] = {
    { KI_SECTION, "POUVOIRS" },
    { KI_TOGGLE, "Invincible", "G", &f_god },
    { KI_TOGGLE, "Noclip  (L3 maintenu)", "N", &FLAG },
    { KI_SLIDER, "Vitesse noclip  (L2)", "S", &f_ncspeed, 1, 10 },
    { KI_TOGGLE, "Rembobinage  (L3)", "R", &f_rewind },
    { KI_SECTION, "TELEPORT" },
    { KI_ACTION, "Avancer 25 m", "T", 0, 0, 0, 0, "Ã—", 0, a_tp },
};
static const krm_item P_VEH[] = { { KI_SECTION, "VEHICULE" }, { KI_TOGGLE, "Vehicule invincible", "V", &f_vgod } };
static const krm_item P_MONDE[] = { { KI_SECTION, "MONDE" }, { KI_TOGGLE, "Arret du temps", "A", &f_freeze }, { KI_TOGGLE, "Trou noir", "O", &f_hole } };
static const krm_item P_PLUS[] = { { KI_SECTION, "AFFICHAGE" }, { KI_TOGGLE, "Radar", "R", &f_radar } };
static const krm_page PAGES[] = {
    { "JOUEUR", 0, P_JOUEUR, sizeof P_JOUEUR / sizeof *P_JOUEUR },
    { "VEHICULE", 0, P_VEH, 2 },
    { "MONDE", 0, P_MONDE, 3 },
    { "PLUS", 0, P_PLUS, 2 },
};
static krm_menu g_m;

/* ---- sortie : tuiles ecran 64KB_R_X A2R10G10B10 ---- */
#define BUF_BYTES 33423360ull
#define OX 2816u                                   /* position calque a l'ecran (px 4K), multiple 32 : blocs 4x8 alignes */
#define OY 360u   /* droite ; 480 - bande du titre (120) : video et liste restent a leur place */
static uint32_t g_dx[128], g_dy[128];
static kg_anim g_an;

static void tiling_init(void)
{
    for (uint32_t i = 0; i < 128; i++) {  /* disposition 64KB_R_X (meme formule que ps5-mvfg md_init_tiling) */
        g_dx[i] = ((i << 2) & 0x0Cu) ^ ((i << 5) & 0x380u) ^ ((i << 4) & 0x400u) ^ ((i << 6) & 0x800u) ^ ((i << 9) & 0xA000u);
        g_dy[i] = ((i << 4) & 0x70u) ^ ((i << 5) & 0xF00u) ^ ((i << 9) & 0x1000u) ^ ((i << 8) & 0x4000u);
    }
}
static inline volatile uint32_t *tex(uint64_t buf, uint32_t sx, uint32_t sy)
{
    return (volatile uint32_t *)(uintptr_t)(buf + ((uint64_t)(sy >> 7) * 30u + (sx >> 7)) * 65536u + (g_dx[sx & 127] ^ g_dy[sy & 127]));
}
static uint32_t fetch_tile(void *ctx, int X, int Y) { return *tex((uint64_t)(uintptr_t)ctx, OX + (uint32_t)X, OY + (uint32_t)Y); }
/* sortie par bande 8 lignes : bloc 4x8 px = 128 o contigus en tuile -> ecriture stream si opaque.
 * NW threads (principal + workers) : bandes entrelacees, etat propre par thread. */
#include <emmintrin.h>
#define NW 1   /* 3 -> 1 : place contextes squelette PNJ (rendu LPZ = 1 seul worker ; sans LPZ rendu plus lent) */
typedef struct {
    uint32_t bc[8][KG_W];
    uint16_t ba[8][KG_W];
    int band, bx0, bx1;
    uint64_t buf;
    kg_ws ws;
} wk_t;
static wk_t g_wk[NW];

static void band_flush(wk_t *w)
{
    if (w->band < 0 || w->bx1 <= w->bx0) { w->band = -1; return; }
    uint32_t sy0 = (uint32_t)w->band * 8u;
    uint64_t row = w->buf + (uint64_t)(sy0 >> 7) * 30u * 65536u;
    uint32_t dyv = g_dy[sy0 & 127];
    for (int lx = w->bx0 & ~3; lx < w->bx1; lx += 4) {
        uint32_t sx = OX + (uint32_t)lx;
        uint8_t *blk = (uint8_t *)(uintptr_t)(row + (uint64_t)(sx >> 7) * 65536u + (g_dx[sx & 127] ^ dyv));
        int full = lx + 4 <= KG_W;
        for (int j = 0; j < 8 && full; j++)
            for (int i = 0; i < 4; i++) if (w->ba[j][lx + i] < 1020) { full = 0; break; }
        if (full) {
            for (int j = 0; j < 8; j++) _mm_stream_si128((__m128i *)(blk + j * 16), _mm_loadu_si128((const __m128i *)&w->bc[j][lx]));
            continue;
        }
        for (int j = 0; j < 8; j++)
            for (int i = 0; i < 4 && lx + i < KG_W; i++) {
                uint32_t a = w->ba[j][lx + i];
                if (!a) continue;
                volatile uint32_t *d = (volatile uint32_t *)(blk + j * 16 + i * 4);
                uint32_t sc = w->bc[j][lx + i];
                if (a >= 1020) { *d = sc; continue; }
                uint32_t dv = *d, ia = 1024 - a;
                uint32_t r = (sc & 1023u) + (((dv & 1023u) * ia) >> 10), g = (sc >> 10 & 1023u) + (((dv >> 10 & 1023u) * ia) >> 10),
                         b = (sc >> 20 & 1023u) + (((dv >> 20 & 1023u) * ia) >> 10);
                *d = (dv & 0xC0000000u) | (r > 1023 ? 1023 : r) | (g > 1023 ? 1023 : g) << 10 | (b > 1023 ? 1023 : b) << 20;
            }
    }
    w->band = -1;
}
static void emit_tiles(void *ctx, int X, int Y, int n, const uint16_t *px)
{
    wk_t *w = ctx;
    uint32_t sy = OY + (uint32_t)Y;
    int band = (int)(sy >> 3), j = (int)(sy & 7);
    if (band != w->band) {
        band_flush(w);
        w->band = band; w->bx0 = KG_W; w->bx1 = 0;
        memset(w->ba, 0, sizeof w->ba);
    }
    if (X < w->bx0) w->bx0 = X;
    if (X + n > w->bx1) w->bx1 = X + n;
    for (int i = 0; i < n; i++, px += 4) {
        uint32_t r = px[0] > 1023 ? 1023 : px[0], g = px[1] > 1023 ? 1023 : px[1], b = px[2] > 1023 ? 1023 : px[2];
        w->bc[j][X + i] = 0xC0000000u | r | g << 10 | b << 20;
        w->ba[j][X + i] = px[3];
    }
}
/* bandes ecran 8 lignes distribuees dynamiquement : principal fait tout si aides absents (jamais strie) */
static volatile int g_bnext, g_bend, g_bdone, g_bwk;
static void wk_run(int k, uint64_t buf)
{
    wk_t *w = &g_wk[k];
    w->band = -1; w->buf = buf;
    for (;;) {
        int b = __atomic_fetch_add(&g_bnext, 1, __ATOMIC_ACQ_REL);
        if (b >= g_bend) break;
        kg_rows(&w->ws, b, 1 << 30, OY, emit_tiles, w);   /* seulement bande b */
        band_flush(w);
        __atomic_add_fetch(&g_bdone, 1, __ATOMIC_ACQ_REL);
        if (k) __atomic_add_fetch(&g_bwk, 1, __ATOMIC_RELAXED);
    }
}

static volatile uint64_t g_job_gen, g_job_buf;
static void *krm_worker(void *arg)
{
    int k = (int)(uintptr_t)arg;
    uint64_t seen = g_job_gen;
    while (IMP.enabled) {
        uint64_t t0 = IMP.proc_time();
        while (g_job_gen == seen && IMP.enabled) {   /* attente courte active, puis sommeil */
            if (IMP.proc_time() - t0 < 3000) __asm__ volatile("pause");
            else IMP.usleep(300);
        }
        if (!IMP.enabled) break;
        seen = g_job_gen;
        wk_run(k, g_job_buf);
    }
    return 0;
}

/* ---- radar : pool PNJ jeu (VA absolues eboot, verifiees feats.S) ---- */
#define RD_PEDPOOL 0xe0ece80ull
#define RD_PLAYER 0xe0dbcb0ull
#define RD_CAMIDX 0xeab6fe8ull
#define RD_CAM 0xe0c8400ull
#define RD_RANGE 60.f
static const uint32_t RD_COPS[] = { 0xd9f800aeu };   /* hash modele (+0x60) flics identifies par dump krm_peds */
static void radar_collect(void)
{
#ifndef KRM_CHAMPC   /* radar retire (Krimo) : plus de code dans la version C */
    g_nkblip = 0; g_kradar = 0;   /* radar retire (Krimo) */
    if (!g_kradar) return;
    uint8_t *pl = *(uint8_t *volatile *)(uintptr_t)RD_PLAYER;
    if (!pl) return;
    float px = *(volatile float *)(pl + 0x70), py = *(volatile float *)(pl + 0x74);
    uint32_t ci = *(volatile uint32_t *)(uintptr_t)RD_CAMIDX;
    if (ci > 1) ci = 0;
    const volatile float *cb = (const volatile float *)(uintptr_t)(RD_CAM + ci * 0x730ull + 0x430);   /* axe arriere camera */
    float fx = -cb[0], fy = -cb[1], fl = fx * fx + fy * fy;
    if (fl < 1e-4f) { fx = *(volatile float *)(pl + 0x50); fy = *(volatile float *)(pl + 0x54); fl = fx * fx + fy * fy; }
    if (fl < 1e-4f) { fx = 0.f; fy = 1.f; fl = 1.f; }
    fl = 1.f / sqrtf(fl); fx *= fl; fy *= fl;
    uint8_t *pool = *(uint8_t *volatile *)(uintptr_t)RD_PEDPOOL;
    if (!pool) return;
    uint8_t *base = *(uint8_t *volatile *)pool;
    uint32_t sz = *(volatile uint32_t *)(pool + 8), cnt = *(volatile uint32_t *)(pool + 0xc);
    const volatile uint32_t *flg = *(const volatile uint32_t *volatile *)(pool + 0x20);
    if (!base || !flg || sz < 0x80 || sz > 0x10000) return;
    if (cnt > 640) cnt = 640;
    float ir = 1.f / RD_RANGE;
    for (uint32_t i = 0; i < cnt && g_nkblip < 256; i++) {
        if ((~flg[i]) & 0x1ffff) continue;
        uint8_t *e = base + (uint64_t)i * sz;
        uint8_t *mi = *(uint8_t *volatile *)(e + 0x20);
        if (e == pl || !mi) continue;
        if (*(volatile uint32_t *)(mi + 0x264) != 0xf6a70676u) continue;   /* humains seulement (test ESP Champions), pas animaux */
        float dx = *(volatile float *)(e + 0x70) - px, dy = *(volatile float *)(e + 0x74) - py, d2 = dx * dx + dy * dy;
        if (d2 > RD_RANGE * RD_RANGE * 1.69f) continue;
        kg_blip *b = &g_kblip[g_nkblip++];
        b->x = (dx * fy - dy * fx) * ir;     /* droite camera = (fy, -fx) */
        b->y = -(dx * fx + dy * fy) * ir;    /* avant = haut ecran */
        b->kind = d2 < 15.f * 15.f;
        uint32_t h = *(volatile uint32_t *)(mi + 0x60);
        for (unsigned c = 0; c < sizeof RD_COPS / sizeof *RD_COPS; c++) if (h == RD_COPS[c]) b->kind = 2;
    }
#endif
}

static void layer_blend(uint64_t buf)
{
    radar_collect();
    uint64_t tp0 = IMP.proc_time();
    int okp = kg_prepare(&g_m, &g_an, (float)(IMP.proc_time() % 600000000ull) * 1e-6f, fetch_tile, (void *)(uintptr_t)buf);
    IMP.render_us = (uint32_t)(IMP.proc_time() - tp0);
    if (!okp) return;
    g_job_buf = buf;
    int b0 = (int)(OY >> 3), b1 = (int)((OY + KG_H + 7) >> 3);
    g_bwk = 0; g_bdone = 0; g_bend = b1;
    __atomic_store_n(&g_bnext, b0, __ATOMIC_RELEASE);
    __atomic_add_fetch(&g_job_gen, 1, __ATOMIC_ACQ_REL);
    wk_run(0, buf);
    uint64_t t0 = IMP.proc_time();
    while (__atomic_load_n(&g_bdone, __ATOMIC_ACQUIRE) < b1 - b0 && IMP.proc_time() - t0 < 50000) __asm__ volatile("pause");
    __asm__ volatile("sfence" ::: "memory");
}

/* ---- thread ---- */
#define RING 16
typedef struct { uint64_t handle, index, mode, arg; } slot_t;
static slot_t g_slot[RING];
static inline void clflush(volatile void *p) { __asm__ volatile("clflush (%0)" ::"r"(p) : "memory"); }
static inline volatile uint32_t *label_ptr(void) { return (volatile uint32_t *)(uintptr_t)(IMP.buf[0] + BUF_BYTES - 64); }

static volatile uint32_t g_layer_ready;

#ifdef KRM_CHAMPC
/* ---- menu CHAMPION en C : vue prete a dessiner, ecrite par le thread script (double tampon) ---- */
_Static_assert(sizeof(krm_item) == 80, "krm_item != ch_item (champ2/ch_menu.h)");
static krm_page g_cp[1];
static void champ_update(void)
{
    static int key = -1;
    const ch_viewd *v = ((const ch_viewd *(*)(void))(uintptr_t)(IMP.champ + CH2_OFF_VIEW))();
    int open = v->open;
    g_m.open = open;
    IMP.menu_open = (uint32_t)open;
    g_layer_ready = (uint32_t)(open || g_wh_open);
    if (!open) { g_an.init = 0; key = -1; if (g_wh_open) { g_kx.hour = v->hour; g_kx.theme = v->theme; } return; }
    int k = v->cat << 16 ^ (int)((uintptr_t)v->crumb & 0xffff);   /* page changee : curseur pose direct */
    if (k != key) { key = k; if (g_an.init) g_an.sel_y = -1e6f; }
    g_cp[0].tab = 0; g_cp[0].title = v->crumb ? v->crumb : v->cat_name; g_cp[0].it = (const krm_item *)v->it; g_cp[0].n = v->n;
    g_m.pages = g_cp; g_m.npages = 1; g_m.ntabs = 1; g_m.page = 0; g_m.sp = 1; g_m.stack[0] = 0;
    g_m.sel[0] = v->sel; g_m.top[0] = v->top;
    g_m.note = g_nt_note[0] ? g_nt_note : v->note;
    g_kx = (kg_ext){ v->ncat, v->cat, v->icons, v->cat_name, v->crumb, v->help, v->status, v->theme, v->hour, v->stars, v->rain };
}
#else
/* ---- fusion ChampionsMenu : etat lu dans son image, items via ses fonctions (meme process) ---- */
#define CH_OPEN 0xdcfbcu
#define CH_UIACT 0xdcfb8u
#define CH_PAGE 0xdd198u
#define CH_SEL 0xf4510u
#define CH_PAGE_ITEMS 0x21ba2u
#define CH_GET_ITEM 0x2293au
#define CH_MAX 64
typedef int (*fn_page_items)(int);
typedef int (*fn_get_item)(int, int, void *, char *);
static krm_item g_ci[CH_MAX];
static char g_cl[CH_MAX][56], g_cic[CH_MAX][2];
static int g_cv[CH_MAX];
static krm_page g_cp[1];
static int g_ctop, g_cpage = -1, g_csel, g_cdepth;
static struct { int page; char title[48]; } g_cst[8];

static void k_scpy(char *d, const char *s, int n)
{
    int i = 0;
    if (s) while (s[i] && i < n - 1) { d[i] = s[i]; i++; }
    d[i] = 0;
}

static void champ_update(void)
{
    uint8_t *im = (uint8_t *)(uintptr_t)IMP.champ;
    int open = *(volatile int *)(im + CH_OPEN) && !*(volatile int *)(im + CH_UIACT);
    g_m.open = open;
    IMP.menu_open = (uint32_t)open;
    g_layer_ready = (uint32_t)(open || g_wh_open);
    if (!open) { g_an.init = 0; return; }
    int page = *(volatile int *)(im + CH_PAGE), sel = *(volatile int *)(im + CH_SEL);
    if (page != g_cpage) {   /* pile titres : retour = depile, sinon empile libelle selectionne */
        if (g_cdepth > 0 && g_cst[g_cdepth - 1].page == page) g_cdepth--;
        else if (g_cpage >= 0 && g_cdepth < 8) {
            g_cst[g_cdepth].page = g_cpage;
            k_scpy(g_cst[g_cdepth].title, g_csel >= 0 && g_csel < CH_MAX ? g_cl[g_csel] : "", 48);
            g_cdepth++;
        }
        if (page == 0) g_cdepth = 0;
        g_cpage = page; g_ctop = 0; g_an.init = 0;
    }
    int n = ((fn_page_items)(uintptr_t)(im + CH_PAGE_ITEMS))(page);
    if (n < 0) n = 0;
    if (n > CH_MAX) n = CH_MAX;
    fn_get_item gi = (fn_get_item)(uintptr_t)(im + CH_GET_ITEM);
    for (int i = 0; i < n; i++) {
        __attribute__((aligned(32))) uint8_t it[64];
        static char buf[1024];
        memset(it, 0, sizeof it); buf[0] = 0;
        krm_item *k = &g_ci[i];
        memset(k, 0, sizeof *k);
        if (!gi(page, i, it, buf)) { k->type = KI_SECTION; g_cl[i][0] = 0; k->label = g_cl[i]; continue; }
        const char *lab; memcpy(&lab, it + 8, 8);
        k_scpy(g_cl[i], lab, 56);
        k->label = g_cl[i];
        g_cic[i][0] = (g_cl[i][0] >= 'a' && g_cl[i][0] <= 'z') ? (char)(g_cl[i][0] - 32) : (g_cl[i][0] > 32 && g_cl[i][0] < 127 ? g_cl[i][0] : '+');
        g_cic[i][1] = 0;
        k->icon = g_cic[i];
        int *vp; memcpy(&vp, it + 0x10, 8);
        int mn, mx; memcpy(&mn, it + 0x18, 4); memcpy(&mx, it + 0x1c, 4);
        const char *const *opts; memcpy(&opts, it + 0x28, 8);
        int v = vp ? *(volatile int *)vp : 0;
        switch (it[0]) {
        case 6: k->type = KI_SECTION; break;
        case 1: k->type = KI_PAGE; break;
        case 2: k->type = vp ? KI_TOGGLE : KI_ACTION; g_cv[i] = v != 0; k->val = &g_cv[i]; break;
        case 3: case 5:
            if (!vp || mx <= mn) { k->type = KI_ACTION; break; }
            k->type = KI_SLIDER; k->min = mn; k->max = mx;
            g_cv[i] = v < mn ? mn : v > mx ? mx : v; k->val = &g_cv[i]; break;
        case 4:
            if (!vp || mx < mn) { k->type = KI_ACTION; break; }
            k->type = KI_LIST; k->min = mn; k->max = mx; k->opts = opts;
            g_cv[i] = v < mn ? mn : v > mx ? mx : v; k->val = &g_cv[i];
            if (!opts) { k->type = KI_SLIDER; }
            break;
        default: k->type = KI_ACTION; k->hint = ""; break;
        }
    }
    if (sel < 0) sel = 0;
    if (sel >= n) sel = n ? n - 1 : 0;
    g_csel = sel;
    if (sel < g_ctop) g_ctop = sel;
    if (sel >= g_ctop + KRM_VISIBLE) g_ctop = sel - KRM_VISIBLE + 1;
    if (g_ctop > 0 && g_ctop - 1 < n && g_ci[g_ctop - 1].type == KI_SECTION && sel - (g_ctop - 1) < KRM_VISIBLE) g_ctop--;
    g_cp[0].tab = 0;
    g_cp[0].title = page == 0 ? "ACCUEIL" : g_cdepth ? g_cst[g_cdepth - 1].title : "";
    g_cp[0].it = g_ci; g_cp[0].n = n;
    g_m.pages = g_cp; g_m.npages = 1; g_m.ntabs = 1; g_m.page = 0; g_m.sp = 1; g_m.stack[0] = 0;
    g_m.sel[0] = sel; g_m.top[0] = g_ctop;
    g_m.note = g_nt_note[0] ? g_nt_note : page == 0 ? "BY RIMKA06510" : "â€¹ ROND  RETOUR";
}
#endif

static void ui_update(uint64_t now)
{
    (void)now;
    if (IMP.champ) {   /* lecture etat Champions limitee ~60/s */
        static uint64_t last;
        if (now - last >= (KRM_VISIBLE == 10 ? 4000u : 15000u)) { last = now; champ_update(); }
        return;
    }
    uint32_t pressed = __atomic_exchange_n(&IMP.pad_pressed, 0, __ATOMIC_ACQ_REL), held = IMP.pad_held;
    g_m.prev = (held | pressed) & ~pressed;   /* fronts = pressed */
    if (krm_menu_input(&g_m, held | pressed)) IMP.renders++;
    IMP.menu_open = (uint32_t)g_m.open;
    if (!g_m.open) g_an.init = 0;              /* reouverture : pas glissement depuis ancienne position */
    g_layer_ready = (uint32_t)(g_m.open || g_wh_open);
}

/* ---- mode LPZ Framegen : pas de flip CPU. Menu ecrit dans image overlay LPZ (passe ovmenu, MihawkGen + Guard, v1.3.3) :
 * image RGBA8 premultipliee 1200 x 1464 a va + 0x4c30000, melangee par GPU a (2570,340) sur images reelles ET generees.
 * Visible si mots UI 0 et 2 (mh_state.ui +0xa48) ; blob LPZ copie ui -> GPU chaque image. */
#define LZ_VA 0xa0u
#define LZ_STAGE 0x70u
#define LZ_KIND 0x874u
#define LZ_KINDV (*(volatile uint32_t *)(uintptr_t)(st + (IMP.lzkoff ? IMP.lzkoff : LZ_KIND)))
#define LZ_KIND_OK (LZ_KINDV == 9 || (LZ_KINDV == 10 && IMP.lzimg_ex))   /* 9 MihawkGen, 10 XRS (v2.0) */
#define LZ_IMG_OFF (LZ_KINDV == 10 ? IMP.lzimg_ex : IMP.lzimg_off)
#define LZ_UI 0xa48u
#define LZ_IMG 0x4c30000ull
#define LZ_OW 1200
#define LZ_OH 1464
#define LZ_DX ((int)OX - 2570)
#define LZ_DY ((int)OY - 340)
#define LZ_VH (LZ_OH - LZ_DY < KG_H ? LZ_OH - LZ_DY : KG_H)   /* lignes menu visibles dans overlay (reste = radar hors image : pas rendu) */
static uint32_t g_lzrow[KG_W];
static uint8_t g_lzold[KG_H], g_lznew[KG_H];
static uint64_t g_lzimg, g_lzimg2;   /* g_lzimg2 : v2.0, autre image (MihawkGen 9 <-> XRS 10 alternent -> roue/menu disparaissaient) */
#define LZ_IMG2(va) ((void)(va), 0ull)   /* 2e image coupee : crash (image autre mode pas allouee) */
#ifdef KRM_CHAMPC
#define LZ_FMT 0x94u
#include "krm_fg.h"
#define LZ_FGF (IMP.fg_launch != 0)
#else
#define LZ_FGF 0
#define fg_flush(a, n) (void)0
#endif
#define LZ_SET(ptr_off, v, n) do { memset((void *)(uintptr_t)(g_lzimg + (ptr_off)), (v), (n)); if (LZ_FGF) fg_flush(g_lzimg + (ptr_off), (n)); if (g_lzimg2) memset((void *)(uintptr_t)(g_lzimg2 + (ptr_off)), (v), (n)); } while (0)
#ifdef KRM_CHAMPC
/* controle : LPZ ecrit parfois par-dessus notre image (2 traits transparents). Empreinte de 4 pixels par ligne, relue ensuite. */
static uint32_t g_lzck[2][KG_H];
static int g_lzim, g_lzfull2;               /* g_lzfull2 : bit par image, panneau complet */
#define LZC_N 12                             /* colonnes relues : LPZ ecrit parfois un petit texte (lignes 423 a 430, journal du 22/12), 4 colonnes le rataient */
static uint32_t lzc_sum(const volatile uint32_t *r) { uint32_t h = 0; for (int i = 0; i < LZC_N; i++) h = h * 3u ^ r[4 + i * (KG_W - 8) / (LZC_N - 1)]; return h; }
#endif
static void emit_lpz(void *ctx, int X, int Y, int n, const uint16_t *px)
{
    (void)ctx;
    int oy = Y + LZ_DY;
    if (oy < 0 || oy >= LZ_OH) return;
    memset(g_lzrow, 0, sizeof g_lzrow);
#ifdef KRM_CHAMPC
    {   /* 8 pixels a la fois : 10 bits -> 8 bits, alpha 0..1024 -> 0..255 */
        const __m256i mx = _mm256_set1_epi64x(0x040003ff03ff03ffll), ma = _mm256_set1_epi64x((long long)0xffff000000000000ull);
        for (; n >= 8; n -= 8, X += 8, px += 32) {
            __m256i u = _mm256_min_epu16(_mm256_loadu_si256((const __m256i *)px), mx), v = _mm256_min_epu16(_mm256_loadu_si256((const __m256i *)(px + 16)), mx);
            u = _mm256_srli_epi16(_mm256_sub_epi16(u, _mm256_and_si256(_mm256_srli_epi16(u, 8), ma)), 2); v = _mm256_srli_epi16(_mm256_sub_epi16(v, _mm256_and_si256(_mm256_srli_epi16(v, 8), ma)), 2);
            _mm256_storeu_si256((__m256i *)(g_lzrow + X), _mm256_permute4x64_epi64(_mm256_packus_epi16(u, v), 0xd8));
        }
    }
#endif
    for (int i = 0; i < n; i++, px += 4) {
        uint32_t r = px[0] > 1023 ? 1023 : px[0], g = px[1] > 1023 ? 1023 : px[1], b = px[2] > 1023 ? 1023 : px[2], a = px[3] > 1024 ? 1024 : px[3];
        g_lzrow[X + i] = (r >> 2) | (g >> 2) << 8 | (b >> 2) << 16 | ((a * 255u + 512u) >> 10) << 24;
    }
#ifdef KRM_FILM
    int fy = Y - KV_IY;
    if (g_kfilm && KV.init && g_lzfull2 >> g_lzim & 1 && fy >= 0 && fy < KV_OH) {   /* interieur du bandeau : au film seul */
        uint32_t *d = (uint32_t *)(uintptr_t)(g_lzimg + ((uint64_t)oy * LZ_OW + LZ_DX) * 4); int a = KV_IX + KV.in0[fy], b = KV_IX + KV_OW - KV.in0[fy];
        memcpy(d, g_lzrow, (size_t)a * 4); memcpy(d + b, g_lzrow + b, (size_t)(KG_W - b) * 4);
    } else
#endif
    memcpy((void *)(uintptr_t)(g_lzimg + ((uint64_t)oy * LZ_OW + LZ_DX) * 4), g_lzrow, sizeof g_lzrow);
#ifdef KRM_CHAMPC
    g_lzck[g_lzim][Y] = lzc_sum(g_lzrow);
    { const char *p = (const char *)(uintptr_t)(g_lzimg + ((uint64_t)oy * LZ_OW + LZ_DX) * 4); for (size_t k = 0; k < sizeof g_lzrow + 64; k += 64) __asm__ volatile("clflushopt %0" :: "m"(*(p + (k < sizeof g_lzrow ? k : sizeof g_lzrow - 4)))); }
#endif
    if (g_lzimg2) memcpy((void *)(uintptr_t)(g_lzimg2 + ((uint64_t)oy * LZ_OW + LZ_DX) * 4), g_lzrow, sizeof g_lzrow);
    g_lznew[Y] = 1;
}
#define LZ_FMT 0x94u   /* mh_state.fmt : 24 HDR (A2R10G10B10), 28 SDR (RGBA8) */
static uint32_t g_lzsdr;
static uint32_t fetch_lpz(void *ctx, int X, int Y)
{
    (void)ctx;
    if (IMP.lz1080) return 48u | 48u << 10 | 64u << 20 | 3u << 30;
    uint32_t p = *tex(IMP.buf[0], OX + (uint32_t)X, OY + (uint32_t)Y);
    if (g_lzsdr) p = (p & 255u) << 2 | (p >> 8 & 255u) << 12 | (p >> 16 & 255u) << 22 | 3u << 30;
    else if (LZ_FGF) {   /* HDR : la puce graphique remet le menu a 65 % (blanc papier) ; fond vitre compense */
        uint32_t q = 3u << 30; for (int k = 0; k < 30; k += 10) { uint32_t c = (p >> k & 1023u) * 393u >> 8; q |= (c > 1023u ? 1023u : c) << k; } p = q; }
    return p;
}
#define LZ_FG 0x924u   /* LPZ v2.0 : mh_state.fg_on */
static int g_lzfgp;      /* 1 = frame gen mise en pause par Glass */
static void lpz_ui(uint32_t on)
{
    volatile uint32_t *w = (volatile uint32_t *)(uintptr_t)(IMP.lpzst + IMP.lzui);
    volatile int32_t *fg = (volatile int32_t *)(uintptr_t)(IMP.lpzst + LZ_FG);
    if (on) {   /* XRS interpole menu sur image generee (pas d'ovmenu dessus) = clignote : pause comme menu LPZ */
#ifdef KRM_CHAMPC
        int keep = g_m.open && IMP.champ && CHS->fgkeep;   /* Reglages : images generees gardees (essai, coupe par defaut) */
        if (keep && g_lzfgp) { *fg = 1; g_lzfgp = 0; }
#else
        const int keep = 0;
#endif
        if (!keep && IMP.lzkoff && !g_lzfgp && *fg) { *fg = 0; g_lzfgp = 1; }
        w[0] = 1; w[2] = 1;   /* = valeur LPZ (patch ov) : 2 alternait avec 1 pousse par LPZ = clignote ; fg remis par LPZ apply_live */
        IMP.lz_want = keep ? 2 : 1;   /* 2 : le chargeur ne coupe pas les images generees */
    } else {
        if (w[0] || w[2]) { w[0] = 0; w[2] = 0; }
        IMP.lz_want = 0;
        if (g_lzfgp) { *fg = 1; g_lzfgp = 0; }
    }
}
static void lpz_loop(void)
{
    uint32_t shown = 0;
    g_ease_sel = g_ease_tab = 1.f;
    while (IMP.enabled) {
        ui_update(IMP.proc_time());
        uint64_t st = IMP.lpzst, va = *(volatile uint64_t *)(uintptr_t)(st + LZ_VA);
        int ok = va && *(volatile int32_t *)(uintptr_t)(st + LZ_STAGE) == 5 && LZ_KIND_OK;
        if (ok && g_layer_ready) {
            g_lzimg = va + LZ_IMG_OFF; g_lzimg2 = LZ_IMG2(va);
            if (!shown) { LZ_SET(0, 0, (size_t)LZ_OW * LZ_OH * 4); memset(g_lzold, 0, sizeof g_lzold); }   /* ouverture : vieux panneau FrameGen efface */
            uint64_t t0 = IMP.proc_time();
            radar_collect();
            g_lzsdr = *(volatile int32_t *)(uintptr_t)(st + LZ_FMT) == 28;
            if (kg_prepare(&g_m, &g_an, (float)(IMP.proc_time() % 600000000ull) * 1e-6f, fetch_lpz, 0)) {
                memset(g_lznew, 0, sizeof g_lznew);
                kg_rows(&g_wk[0].ws, 0, 1, 0, emit_lpz, 0);
                for (int Y = 0; Y < KG_H; Y++)   /* lignes devenues vides : effacer */
                    if (g_lzold[Y] && !g_lznew[Y] && Y + LZ_DY >= 0 && Y + LZ_DY < LZ_OH)
                        LZ_SET(((uint64_t)(Y + LZ_DY) * LZ_OW + LZ_DX) * 4, 0, sizeof g_lzrow);
                memcpy(g_lzold, g_lznew, sizeof g_lzold);
                __asm__ volatile("sfence" ::: "memory");
                IMP.drawn++;
            }
            IMP.blend_us = (uint32_t)(IMP.proc_time() - t0);
            lpz_ui(1); shown = 1;
            IMP.usleep(1000);   /* rendu ~44 ms : pas de pause en plus (menu plus fluide) */
        } else {
            if (shown && IMP.lpzst) { lpz_ui(0); shown = 0; memset(g_lzold, 0, sizeof g_lzold); }
            IMP.usleep(4000);
        }
    }
    if (shown) lpz_ui(0);
}

/* mode LPZ sans thread (GTA refuse threads : memoire pleine) : appele par crochet flip, rendu reparti sur LZ_NB appels */
#define LZ_NB 8
static int g_lzinit, g_lzband, g_lzshown, g_lzclr, g_lzfull;
static float g_lzsel = -1.f, g_lztab = -1.f;
static int g_lztop = -1;
static float g_lzrh = -1.f;
static float lz_rows_h(void)   /* = rows_h de kg_build (SEC 30, ROW+GAP 58) */
{
    const krm_page *P = &g_m.pages[g_m.page];
    int top = g_m.top[g_m.page], nv = P->n - top;
    if (nv > KRM_VISIBLE) nv = KRM_VISIBLE;
    float h = 0.f;
    for (int i = 0; i < nv; i++) h += P->it[top + i].type == KI_SECTION ? 30 * KG : (50 + 8) * KG;
    return h;
}
#define LZ_NBV (IMP.lzkoff ? 4 : LZ_NB)   /* v2.0 : frame gen en pause, 8 = menu ~10 fps */
#ifdef KRM_CHAMPC
/* CHAMPION : seules les bandes de 8 lignes qui changent sont redessinees, tout le changement dans le meme appel, puis repos.
 * Avant : tout le panneau (~65 ms) redessine en boucle dans le crochet image = FPS du jeu perdus, et verre relu dans
 * l'image du jeu en cours de rendu a chaque passage = panneau qui palit d'un coup. Animations figees a l'ouverture. */
#define LZC_US0 14000u       /* ouverture : panneau pas encore visible */
#define LZC_USN 45000u       /* menu affiche : un changement est dessine en entier dans le meme appel (5 a 10 ms). Coupe a 4 ms (version 6) = deux moities de pages a l'ecran apres Rond, tuile en double (Krimo 22/12). Borne = secours seulement */
static uint64_t g_lzh[2][KG_NB], g_lznext;   /* 2 images LPZ possibles (MihawkGen / XRS) : etat separe */
static uint8_t g_lzo[2][KG_H];
static float g_lztsec, g_lzhour;
static int g_lzkey = -1;
/* relit 1 bande sur 8 par passage + toujours les bandes deja abimees ; empreinte differente = bande a redessiner */
static uint8_t g_lzhot[KG_NB];
static void lzc_check(int im, int nb)
{
    static int turn;
    static unsigned turn2; if (!(turn = (turn + 1) & 7)) turn2++;
    for (int b = 0; b < nb; b++) {
        if ((b & 7) != turn && !g_lzhot[b]) continue;
        if (!g_lzh[im][b]) continue;         /* pas encore dessinee */
#ifdef KRM_FILM
        if (g_kfilm && b * 8 >= KV_IY && b * 8 + 8 <= KV_IY + KV_OH) continue;   /* bandeau : redessine sans arret par le film */
#endif
        for (int Y = b * 8 + (turn2 & 1); Y < b * 8 + 8 && Y < KG_H; Y += 2) {   /* une ligne sur deux, puis l'autre moitie au tour suivant */
            int oy = Y + LZ_DY;
#ifdef KRM_FILM
            if (g_kfilm && Y >= KV_IY && Y < KV_IY + KV_OH) continue;   /* bandes du bord du film : seulement les lignes hors du film (v12 : redessinees 70 fois par seconde pour rien) */
#endif
            if (oy < 0 || oy >= LZ_OH || lzc_sum((const volatile uint32_t *)(uintptr_t)(g_lzimg + ((uint64_t)oy * LZ_OW + LZ_DX) * 4)) == g_lzck[im][Y]) continue;
            static uint16_t n, lo = 0xffff, hi;
            n++; if (oy < lo) lo = (uint16_t)oy; if (oy > hi) hi = (uint16_t)oy;
            IMP.last_label = (uint32_t)n | (uint32_t)oy << 16; IMP.last_rc = (int32_t)((uint32_t)lo | (uint32_t)hi << 16);
            g_lzh[im][b] = 0; g_lzhot[b] = 1;
            for (int k = b * 8; k < b * 8 + 8 && k < KG_H; k++) g_lzo[im][k] = 1;   /* lignes vides chez nous : a effacer aussi */
            break;
        }
    }
}
#ifdef KRM_FILM
/* en-tete vivant : une image du film par image du jeu, directement dans l'image LPZ. Trop lent = 1 image sur 2, sur 3, puis ancien bandeau. */
static void emit_film(void *ctx, int X, int Y, int n, const uint16_t *px)
{
    int oy = Y + LZ_DY; if (oy < 0 || oy >= LZ_OH) return;
    uint32_t *d = ctx ? (uint32_t *)ctx + (Y - KV_IY) * LZ_OW + X - KV_IX : (uint32_t *)(uintptr_t)(g_lzimg + ((uint64_t)oy * LZ_OW + LZ_DX + (uint64_t)X) * 4), *e = d + n; const char *s0 = (const char *)d;
    const __m128i mx = _mm_set1_epi16(1023), al = _mm_set1_epi32((int)0xff000000u);
    for (; n >= 4; n -= 4, d += 4, px += 16) {
        __m128i u = _mm_srli_epi16(_mm_min_epu16(_mm_loadu_si128((const __m128i *)px), mx), 2), v = _mm_srli_epi16(_mm_min_epu16(_mm_loadu_si128((const __m128i *)(px + 8)), mx), 2);
        _mm_storeu_si128((__m128i *)d, _mm_or_si128(_mm_packus_epi16(u, v), al));
    }
    for (; n > 0; n--, d++, px += 4) *d = (uint32_t)(px[0] > 1023 ? 255 : px[0] >> 2) | (uint32_t)(px[1] > 1023 ? 255 : px[1] >> 2) << 8 | (uint32_t)(px[2] > 1023 ? 255 : px[2] >> 2) << 16 | 0xff000000u;
    for (const char *p = (const char *)((uintptr_t)(e - 1) & ~(uintptr_t)63); p + 64 > s0; p -= 64) __asm__ volatile("clflushopt %0" :: "m"(*p));
}
static __attribute__((minsize)) void emit_titre(void *ctx, int X, int Y, int n, const uint16_t *px)   /* boite du titre : couleurs premultipliees, fond transparent */
{
    uint32_t *d = (uint32_t *)ctx + Y * LZ_OW + X; const char *s0 = (const char *)d, *e = (const char *)(d + n);
    for (int i = 0; i < n; i++, px += 4) { uint32_t a = px[3] > 1024 ? 1024 : px[3]; d[i] = a ? (uint32_t)(px[0] > 1023 ? 255 : px[0] >> 2) | (uint32_t)(px[1] > 1023 ? 255 : px[1] >> 2) << 8 | (uint32_t)(px[2] > 1023 ? 255 : px[2] >> 2) << 16 | (a * 255u + 512u) >> 10 << 24 : 0u; }
    for (const char *p = (const char *)((uintptr_t)s0 & ~(uintptr_t)63); p < e; p += 64) __asm__ volatile("clflushopt %0" :: "m"(*p));
}
static int g_fmfix;                          /* 1 = film fige : une seule image (reglage coupe, ou console trop lente) */
static uint32_t g_fmus;                      /* cout moyen d'une image du film (us) */
static void film_fix(void) { KV.topen = KV.t - 9.f; KV.tp = KV.t - 1.7f; KV.sweep = 3.f; KV.party = 0.f; kv_jets(); }
/* vraie video d'en-tete (/data/krm/entete.bc1) : lue par le chargeur, qui la livre par morceaux dans le tampon ordinaire du film, menu
 * ferme ; recopiee ici vers une memoire reservee a part. Jamais d'ecriture du chargeur dans la memoire graphique (page Homestead : gel). */
#define VID_CH 40960u
#define VID_CLIP 513u         /* images par video ; un fichier de plusieurs fois 513 = plusieurs videos, une autre a chaque ouverture du menu */
static uint8_t *g_vid; static uint32_t g_vn, g_vk, g_vsz, g_vq; static volatile uint32_t g_vc;   /* images par video, morceaux lus, taille, video en cours, videos pretes */ static volatile int g_vst, g_vdirty; static float g_vt;   /* g_vst : 0 rien, 1 charge, 2 prete, 3 refusee (film calcule) */
_Static_assert(sizeof g_wk[0].bc + sizeof g_wk[0].ba >= VID_CH + 32, "relais video");
static void vid_step(void)
{
    uint8_t *st = (uint8_t *)(((uintptr_t)g_wk[0].bc + 31) & ~(uintptr_t)31); if (!g_vst) {
        const uint32_t all = IMP.vid_size / KV_VSZ; g_vn = all % VID_CLIP ? all : VID_CLIP; g_vsz = all * KV_VSZ;
    retry:;
        const uint32_t len = (g_vsz + 0x1fffffu) & ~0x1fffffu;
        int64_t phys = 0; void *at = 0; uint32_t al = 0x200000; int32_t rc = ((fg_alloc_t)IMP.fg_alloc)(0, (int64_t)IMP.fg_end, len, al, 0, &phys);
        if (rc) rc = ((fg_alloc_t)IMP.fg_alloc)(0, (int64_t)IMP.fg_end, len, al = 0x10000, 0, &phys);
        if (!rc) rc = ((fg_map_t)IMP.fg_map)(&at, len, 3, 0, phys, al);
        if ((rc || !at) && g_vsz > g_vn * KV_VSZ) { IMP.vid_rc = rc ? rc : -1; g_vsz = g_vn * KV_VSZ; goto retry; }   /* pas assez de memoire : une seule video */
        if (rc || !at) { IMP.vid_rc = rc ? rc : -1; g_vst = 3; return; }
        g_vid = at; IMP.vid_buf = (uint64_t)(uintptr_t)st; g_vst = 1;
    }
    const uint32_t size = g_vsz; uint32_t off = g_vk * VID_CH, n = size - off < VID_CH ? size - off : VID_CH;
    __atomic_store_n(&IMP.vid_req, g_vk + 1, __ATOMIC_RELEASE);
    for (int i = 0; __atomic_load_n(&IMP.vid_have, __ATOMIC_ACQUIRE) != g_vk + 1; i++) { if (i > 20000 || !IMP.enabled) { IMP.vid_req = 0; IMP.vid_rc = -2; g_vst = 3; return; } IMP.usleep(200); }
    memcpy(g_vid + off, st, n); g_vk++;
    g_vc = (off + n) / (g_vn * KV_VSZ); if (off + n >= size) g_vst = 2;
}
#ifdef KRM_HSUI
/* page Homestead sous FGNG : bandes livrees dans le meme relais, deballees ici dans l'image CACHEE ; hsui_lz bascule quand tout est la */
#define UI_BB (8u * HUI_W * 4u)
_Static_assert(HUI_PK <= VID_CH && UI_BB + 12 <= HUI_PK && FG_FSZ * 8u >= (uint32_t)HUI_W * HUI_H * 4u && LZ_OW == HUI_W && LZ_OH == HUI_H, "relais Homestead");
static void ui_wait(void) { for (int i = 0; i < 400 && (uint32_t)IMP.done - g_uswap < 2u && IMP.enabled; i++) IMP.usleep(250); }   /* le GPU finit avec l'image cachee */
static const uint32_t *ui_unpack(uint64_t B, const uint32_t *p, const uint32_t *end, uint8_t *old)   /* une bande ; 0 = abimee */
{
    if (p >= end) return 0;
    uint32_t b = *p & 0xffffu, w = *p >> 16; p++; if (b >= HUI_NB || w > (uint32_t)(end - p)) return 0;
    const uint32_t *e = p + w; uint32_t *d = (uint32_t *)(uintptr_t)(B + (uint64_t)b * UI_BB), *de = d + UI_BB / 4; const uint64_t a = (uint64_t)(uintptr_t)d;
    old[b] = 1;
    while (p < e) {
        uint32_t n = *p++, lit = n & HUI_LIT, sk = n & HUI_SKIP, rgb = n & HUI_RGB; n &= ~(HUI_LIT | HUI_SKIP | HUI_RGB); if (n > (uint32_t)(de - d)) return 0; if (sk) { d += n; continue; }
        const uint32_t w3 = lit ? rgb ? (n * 3u + 3u) / 4u : n : 1u; if (w3 > (uint32_t)(e - p)) return 0;
        if (lit && rgb) { const uint8_t *s = (const uint8_t *)p; for (; n; n--, s += 3) { uint32_t c; memcpy(&c, s, 4); *d++ = c | 0xff000000u; } p += w3; continue; }   /* lit 1 octet de trop : reste dans le tampon (VID_CH + 32) */
        if (lit) { memcpy(d, p, n * 4u); p += n; d += n; } else { uint32_t c = *p++; while (n--) *d++ = c; }
    }
    if (d != de) return 0;
    fg_flush(a, UI_BB); return e;
}
static void ui_relay(void)
{
    static uint8_t old[HUI_NB]; const uint32_t f = g_uf; const uint64_t A = g_fgm + (f ? FG_UI2 : 0u), B = g_fgm + (f ? 0u : FG_UI2);   /* montree, cachee */
    const uint32_t *st = (const uint32_t *)(((uintptr_t)g_wk[0].bc + 31) & ~(uintptr_t)31);
    g_uidirty = 1; ui_wait();
    for (uint32_t b = 0; b < HUI_NB && g_uf == f && ui_b.on; b++) if (old[b]) { old[b] = 0; memcpy((void *)(uintptr_t)(B + (uint64_t)b * UI_BB), (void *)(uintptr_t)(A + (uint64_t)b * UI_BB), UI_BB); fg_flush(B + (uint64_t)b * UI_BB, UI_BB); }   /* rattrape l'envoi precedent */
    for (int i = 0; i < 20000;) {
        uint32_t g = ui_b.st_have + 1; __atomic_store_n(&ui_b.st_go, g, __ATOMIC_RELEASE);
        for (i = 0; i < 20000 && ui_b.st_want && __atomic_load_n(&ui_b.st_have, __ATOMIC_ACQUIRE) != g; i++) IMP.usleep(100);
        if (__atomic_load_n(&ui_b.st_have, __ATOMIC_ACQUIRE) != g) break;
        const uint32_t *p = st + 1; for (uint32_t k = st[0]; k && p && g_uf == f && ui_b.on; k--) p = ui_unpack(B, p, st + HUI_PK / 4, old);
    }
    __atomic_store_n(&ui_b.st_go, 0, __ATOMIC_RELEASE);
}
static void ui_clean(void)                   /* page fermee : place rendue au film, transparente comme au depart */
{
    ui_wait(); memset((void *)(uintptr_t)(g_fgm + FG_UI2), 0, FG_FSZ * 8u); fg_flush(g_fgm + FG_UI2, FG_FSZ * 8u);
}
#endif
/* sous FGNG : deux images du film ; tourne dans son fil, jamais en meme temps que lpz_step (krm_hook regarde busy) */
static void ff_run(void)
{
    void *buf = (void *)(((uintptr_t)g_wk[0].bc + 31) & ~(uintptr_t)31);
    for (int k = 0; k < 2; k++) {
        if (g_vc) { if (g_ff.open && !k) { g_vq++; g_vt = 0.f; } if (!g_fmfix) g_vt += g_ff.dt; while (g_vt * 60.f >= (float)g_vn) g_vt -= (float)g_vn / 60.f; uint32_t f = (uint32_t)(g_vt * 60.f); const uint32_t vh = CHS->film_off >> 8 & 3; g_kvid = g_vid + (size_t)((vh ? vh <= g_vc ? vh - 1 : 0 : g_vq % g_vc) * g_vn + (f < g_vn ? f : 0)) * KV_VSZ; }
        kv_tick(buf, g_fmfix ? 0.f : g_ff.dt, g_ff.open && !k, g_ff.cat, g_ff.sel); if (g_fmfix) film_fix();
        uint64_t t0 = IMP.proc_time();
        kv_draw(&g_wk[0].ws, buf, emit_film, (void *)(uintptr_t)(g_fgm + FG_FILM + (uint64_t)(g_ff.pair * 2 + k) * FG_FSZ));
        kv_title(&g_wk[0].ws, emit_titre, (void *)(uintptr_t)(g_fgm + FG_TITR(g_ff.pair * 2 + k)));
        __asm__ volatile("sfence" ::: "memory");
        uint32_t us = (uint32_t)(IMP.proc_time() - t0); if (us > 20000) us = 20000;
        g_fmus = g_fmus ? (g_fmus * 31 + us) / 32 : us; CHS->film_us = g_fmus | 1u << 31;
    }
    __atomic_store_n(&g_ff.ready, g_ff.pair, __ATOMIC_RELEASE);
}
static void *ff_thread(void *a)
{
    (void)a;
    while (IMP.enabled) {
#ifdef KRM_HSUI
        int net = 0;
        if (ui_b.st_want && !g_m.open) { g_vdirty = 1; __sync_synchronize(); if (!g_m.open) ui_relay(); }
        else if (g_uidirty && !ui_b.on) { ui_clean(); net = 1; }
        else
#endif
        if (g_vst < 2 && IMP.vid_size && !g_m.open) {
            g_vdirty = 1; __sync_synchronize();
            if (!g_m.open) { vid_step(); if (g_vst < 2) continue; }
        }
        if (g_vdirty) { KV.init = 0; __atomic_store_n(&g_vdirty, 0, __ATOMIC_RELEASE); }   /* tampon rendu au film */
#ifdef KRM_HSUI
        if (net) { __atomic_store_n(&g_ff.busy, 0, __ATOMIC_RELEASE); __atomic_store_n(&g_uidirty, 0, __ATOMIC_RELEASE); continue; }
        if (g_uidirty) { __atomic_store_n(&g_ff.busy, 0, __ATOMIC_RELEASE); IMP.usleep(1000); continue; }   /* la page occupe la place du film */
#endif
        if (__atomic_load_n(&g_ff.busy, __ATOMIC_ACQUIRE)) { ff_run(); __atomic_store_n(&g_ff.busy, 0, __ATOMIC_RELEASE); }
        else IMP.usleep(g_m.open ? 500 : 5000);
    }
    return 0;
}
static void ff_kick(uint64_t now)            /* fin du crochet : paire suivante */
{
    static uint64_t last; static float ema = 1.f / 30.f; static uint32_t turn;
    float d = (float)(now - last) * 1e-6f; last = now; if (d > .004f && d < .1f) ema += (d - ema) * .1f;
    if (!g_ff.want || g_ff.busy) return;
    g_ff.want = 0;
    if (!g_ff.th) g_ff.th = krm_spawn(ff_thread, 0, "krm_film") ? 2 : 1;
    if (g_ff.th == 2 && turn++ % 3) return;  /* pas de fil : ici, une fois sur 3 */
    g_ff.pair = (g_ff.pair + 1) & 3; g_ff.open = 0; g_ff.dt = ema * .5f; g_ff.cat = g_kx.cat; g_ff.sel = g_m.sel[g_m.page];
    if (g_ff.th == 2) ff_run(); else __atomic_store_n(&g_ff.busy, 1, __ATOMIC_RELEASE);
}
static void film_step(uint64_t now, int im)
{
    static uint64_t last; static uint32_t turn;
    _Static_assert(sizeof g_wk[0].bc + sizeof g_wk[0].ba >= KV_BUFSZ + 32, "tampon du film");
    _Static_assert(KG_H + LZ_DY <= LZ_OH && FG_TITR(7) + KT_H * LZ_OW * 4u - KT_W * 4u <= FG_BYTES && FG_TITR(0) >= FG_FILM + 8u * FG_FSZ, "place du titre");
    if (!g_kfilm || !g_m.open || g_lzkey == 8) return;
    int open = !g_lzshown; turn++;
    if (LZ_FGF) {
        if (open && g_vdirty) { g_lzim = im; g_ff.want = 1; }                  /* video en chargement : le fil finit son morceau d'abord */
        else if (open) { g_lzim = im; g_ff.pair = (g_ff.pair + 1) & 3; g_ff.open = 1; g_ff.dt = 0.f; g_ff.cat = g_kx.cat; g_ff.sel = g_m.sel[g_m.page]; ff_run(); g_ff.want = 1; }   /* pret avant d'etre montre */
        else if (!g_fmfix || !(turn % 60)) g_ff.want = 1;
        return;
    }
    static uint32_t dv = 1; if (g_fmus > 5000) dv = 3; else if (g_fmus > 3000) dv = 2; else if (g_fmus < 2700) dv = 1;   /* deux seuils : pas de va-et-vient */
    if (!open && turn % (g_fmfix ? 60 : dv)) return;
    void *buf = (void *)(((uintptr_t)g_wk[0].bc + 31) & ~(uintptr_t)31);   /* bc et ba : libres en mode LPZ */
    g_lzim = im; kv_tick(buf, open || g_fmfix ? 0.f : (float)(now - last) * 1e-6f, open, g_kx.cat, g_m.sel[g_m.page]); last = now;
    if (g_fmfix) film_fix();
    uint64_t t0 = IMP.proc_time();
    kv_draw(&g_wk[0].ws, buf, emit_film, 0);
    __asm__ volatile("sfence" ::: "memory");
    uint32_t us = (uint32_t)(IMP.proc_time() - t0); if (us > 20000) us = 20000;   /* pause du systeme : ne compte pas en entier */
    g_fmus = g_fmus ? (g_fmus * 31 + us) / 32 : us > 2500 ? 2500 : us;
    CHS->film_us = g_fmus | 1u << 31;
}
#endif
static void lpz_step(void)
{
    if (!g_lzinit) { g_lzinit = 1; tiling_init(); krm_menu_init(&g_m, PAGES, 4, 4); g_ease_sel = g_ease_tab = 1.f; }
    IMP.done++;
    uint64_t now = IMP.proc_time();
    ui_update(now);
    uint64_t st = IMP.lpzst, va = *(volatile uint64_t *)(uintptr_t)(st + LZ_VA);
    int ok = va && *(volatile int32_t *)(uintptr_t)(st + LZ_STAGE) == 5 && LZ_KIND_OK;
#ifdef KRM_HSUI
    {   /* page Homestead : dessinee par le chargeur dans cette image, ici on la montre */
        static int hs_shown; int k = LZ_KINDV == 10, r = hsui_lz((int)g_layer_ready, ok, va + LZ_IMG_OFF, k);
        if (r == 2) { hs_shown = 1; g_lzshown = 0; g_lzclr = 0; lpz_ui(1); return; }
        if (hs_shown) { hs_shown = 0; lpz_ui(0); g_lzclr = 0; g_lzfull2 = 0; g_lzkey = -1; g_lznext = 0; }
        if (r) { if (g_lzshown) { lpz_ui(0); g_lzshown = 0; } g_lzclr = 0; g_lzfull2 = 0; g_lzkey = -1; g_lznext = 0; return; }   /* image en cours d'echange : rien d'affiche */
    }
#endif
    if (!ok && g_layer_ready) return;        /* LPZ change de mode un instant : ne pas cacher puis remontrer (clignotement) */
    if (!g_layer_ready) {
        if (g_lzshown) lpz_ui(0);
        g_lzshown = 0; g_lzclr = 0; g_lzfull2 = 0; g_lzkey = -1; g_lznext = 0;
        return;
    }
    g_fgm = st - FG_ST;   /* gel 25/12 : voir fg_draw ; ici pour la 1re image du film, calculee avant l'affichage */
    static uint64_t t_on; static int redo;   /* LPZ prevenu en 100 ms au plus : ce qu'il a ecrit avant est redessine une fois */
    if (!g_lzclr) { t_on = now; redo = 1; }
    if (g_lzshown) lpz_ui(1);                /* drapeaux d'affichage : LPZ les remet a 0 */
    int im = LZ_KINDV == 10, key = g_wh_open && !g_m.open ? 8 : g_kx.theme & 7;
    static uint64_t base[2];
    g_lzimg = va + LZ_IMG_OFF; g_lzimg2 = 0;
    if (!(g_lzclr >> im & 1) || base[im] != g_lzimg) {   /* ouverture ou image deplacee : ancien contenu efface */
        base[im] = g_lzimg; g_lzfull2 &= ~(1 << im);
        LZ_SET(0, 0, (size_t)LZ_OW * LZ_OH * 4);
        memset(g_lzo[im], 0, sizeof g_lzo[im]); memset(g_lzh[im], 0, sizeof g_lzh[im]); memset(g_lzck[im], 0, sizeof g_lzck[im]);
        g_lzclr |= 1 << im; g_lznext = 0;
    }
#ifdef KRM_FILM
    { static int fon = -1; int f = IMP.champ != 0; static int lent; if (g_fmus > (LZ_FGF ? 14000u : 9000u)) lent = 1; g_fmfix = f && (CHS->film_off & 1 || lent); if (f != fon) { fon = g_kfilm = f; g_ktit = f && LZ_FGF; g_lzkey = -1; g_lznext = 0; } }   /* reglage change : tout redessiner */
    if (now < g_lznext) { if (g_lzfull2 >> im & 1) film_step(now, im); return; }
#else
    if (now < g_lznext) return;
#endif
    g_khold = key == g_lzkey;
    if (!g_khold) { g_lztsec = (float)(now % 600000000ull) * 1e-6f; g_lzhour = g_kx.hour; g_lzsdr = *(volatile int32_t *)(uintptr_t)(st + LZ_FMT) == 28; memset(g_lzh, 0, sizeof g_lzh); }
    g_kx.hour = g_lzhour;
    static uint64_t t_an; static int part;
    float dt = (float)(now - t_an) * 1e-6f;
    g_an.dt = part ? -1.f : dt > .040f ? .040f : dt < .001f ? .001f : dt; t_an = now;   /* image precedente pas finie : la tuile attend */
    int drawn = kg_prepare(&g_m, &g_an, g_lztsec, fetch_lpz, 0);
    g_khold = 0;
    if (!drawn) return;
    g_lzkey = key;
    kg_sign(1);
    float ytop = g_an.sel_t < g_an.sel_y ? g_an.sel_t : g_an.sel_y;
    int nb = (LZ_VH + 7) / 8, left = 0, any = 0, b0 = g_m.open && ytop > 0.f ? (int)(ytop - 20 * KG) >> 3 : 0;   /* tuile rouge d'abord */
    uint32_t max = g_lzfull2 >> im & 1 ? LZC_USN : LZC_US0;
    uint8_t *old = g_lzo[im];
    if (b0 < 0 || b0 >= nb) b0 = 0;
    g_lzim = im; lzc_check(im, nb);
    if (redo && g_lzfull2 >> im & 1 && now - t_on > 400000) { redo = 0; for (int b = (420 - LZ_DY) / 8; b <= (440 - LZ_DY) / 8; b++) g_lzh[im][b] = 0; }
    for (int i = 0; i < nb; i++) {
        int b = b0 + i < nb ? b0 + i : b0 + i - nb;
        if (g_lzh[im][b] == g_kh[b]) continue;
        if (any && IMP.proc_time() - now > max) { left = 1; break; }
        int y1 = b * 8 + 8 < KG_H ? b * 8 + 8 : KG_H;
        memset(g_lznew + b * 8, 0, (size_t)(y1 - b * 8));
        kg_rows(&g_wk[0].ws, b, 1 << 30, 0, emit_lpz, 0);
        for (int Y = b * 8; Y < y1; Y++) {   /* lignes devenues vides : effacer */
            if (old[Y] && !g_lznew[Y] && Y + LZ_DY >= 0 && Y + LZ_DY < LZ_OH) LZ_SET(((uint64_t)(Y + LZ_DY) * LZ_OW + LZ_DX) * 4, 0, sizeof g_lzrow);
            if (!g_lznew[Y]) g_lzck[im][Y] = 0;
            old[Y] = g_lznew[Y];
        }
        g_lzh[im][b] = g_kh[b]; any++;
    }
    if (any) { __asm__ volatile("sfence" ::: "memory"); IMP.drawn++; }
    uint64_t end = IMP.proc_time(); uint32_t us = (uint32_t)(end - now);
    { static uint16_t w[3]; uint16_t u = us > 65535 ? 65535 : (uint16_t)us;   /* mesures load5.log : seq = dernier dessin | repos << 16 | pire << 32 */
      if (!any) w[1] = u; else { w[0] = u; if (u > w[2]) w[2] = u; }
      IMP.seq = w[0] | (uint64_t)w[1] << 16 | (uint64_t)w[2] << 32; }
    part = left;
#ifdef KRM_FILM
    if (!left) film_step(now, im);           /* avant l'affichage : le bandeau de base ne se voit jamais */
#endif
    if (!left) { g_lzfull2 |= 1 << im; if (!g_lzshown) { lpz_ui(1); g_lzshown = 1; } }
    g_lznext = end + (left || g_an.sel_t != g_an.sel_y ? 0u : any ? 2ull * us : 8000u);   /* tuile en route : a chaque image ; sinon au plus 1/3 du temps ; rien a faire : relire l'etat ~100 fois/s */
}
#else
static int g_lzidle;   /* roue seule dessinee entierement, rien change -> plus de rendu (cout ~65 ms/image = jeu quelques FPS + clignote) */
static void lpz_step(void)
{
    if (!g_lzinit) { g_lzinit = 1; tiling_init(); krm_menu_init(&g_m, PAGES, 4, 4); g_ease_sel = g_ease_tab = 1.f; }   /* thread_state 3 = repli sans thread */
    IMP.done++;   /* mesure : appels crochet (champ libre en mode LPZ) */
    uint64_t now = IMP.proc_time();
    ui_update(now);
    uint64_t st = IMP.lpzst, va = *(volatile uint64_t *)(uintptr_t)(st + LZ_VA);
    int ok = va && *(volatile int32_t *)(uintptr_t)(st + LZ_STAGE) == 5 && LZ_KIND_OK;
    if (!ok || !g_layer_ready) {
        if (g_lzshown) ps_dbg[9] += ok ? 1ull << 40 : 1ull << 20;   /* diag : masque par layer (haut) / par ok LPZ (milieu) */
        if (g_lzshown) { lpz_ui(0); g_lzshown = 0; memset(g_lzold, 0, sizeof g_lzold); }
        g_lzband = 0; g_lzclr = 0; g_lzidle = 0;
        return;
    }
    { static uint32_t lk; uint32_t kv = LZ_KINDV; if (kv != lk) { lk = kv; ps_dbg[9] += 1; } }   /* diag : changements mode LPZ (bas) */
    g_lzimg = va + LZ_IMG_OFF; g_lzimg2 = LZ_IMG2(va);
    { static int wkey = -2; int wk = g_wh_open && !g_m.open ? (g_wh_sel + 2) | g_wh_page << 8 : -1;
      if (wk != wkey) { wkey = wk; g_lzidle = 0; }
      else if (g_lzidle && wk >= 0 && g_lzband == 0) { lpz_ui(1); IMP.blend_us = 0; return; } }   /* drapeau affichage reecrit chaque image (LPZ le remet a 0 ?) */
    if (IMP.lzkoff) {   /* v2.0 : curseur bouge en milieu de cycle -> relancer tout de suite (sinon attente 4 images) */
        static int key = -1; int k = (g_m.page << 16 | g_m.sel[g_m.page] << 8 | g_m.top[g_m.page]) ^ (g_wh_open ? (g_wh_sel + 2) << 26 ^ g_wh_page << 20 : 0);
        if (k != key) { key = k; g_lzband = 0; }
    }
    if (g_lzband == 0) {
        if (!g_lzshown && !g_lzclr) {   /* ouverture : image LPZ garde ancien panneau FrameGen -> tout effacer */
            LZ_SET(0, 0, (size_t)LZ_OW * LZ_OH * 4);
            memset(g_lzold, 0, sizeof g_lzold);
            g_lzclr = 1;
        }
        radar_collect();
        g_lzsdr = *(volatile int32_t *)(uintptr_t)(st + LZ_FMT) == 28;
        if (!kg_prepare(&g_m, &g_an, (float)(now % 600000000ull) * 1e-6f, fetch_lpz, 0)) return;
        memset(g_lznew, 0, sizeof g_lznew);
        /* barre/onglet bouge : bandes entrelacees = barre a 2 endroits pendant 8 appels -> tout d'un coup */
        if (0 && IMP.lzkoff && g_lzshown && g_lzsel >= 0.f && g_an.sel_y != g_lzsel && g_an.tab_x == g_lztab
            && g_m.top[g_m.page] * 64 + g_m.page == g_lztop) {   /* v2.0 : seule barre bouge -> redessiner ancienne + nouvelle zone (rendu complet ~70 ms) */
            float r[2] = { g_lzsel, g_an.sel_y };
            for (int j = 0; j < 2; j++) {
                int b0 = (int)(r[j] - 16 * KG) >> 3, b1 = (int)(r[j] + 66 * KG) >> 3;
                if (b0 < 0) b0 = 0;
                for (int b = b0; b <= b1 && b * 8 < LZ_VH; b++) kg_rows(&g_wk[0].ws, b, 1 << 30, 0, emit_lpz, 0);
            }
            g_lzsel = g_an.sel_y;
            __asm__ volatile("sfence" ::: "memory");
            IMP.drawn++;
            IMP.blend_us = (uint32_t)(IMP.proc_time() - now);
            return;
        }
        { int tp = g_m.top[g_m.page] * 64 + g_m.page; float rh = lz_rows_h();
          /* v2.0 : defilement / page, hauteur liste identique -> onglets + liste seulement (header, radar intacts ; cycle fond corrige reste) */
          if (0 && IMP.lzkoff && g_lzshown && g_lzsel >= 0.f && rh == g_lzrh && (tp != g_lztop || g_an.tab_x != g_lztab)) {
              float y0 = KG_M + 194 * KG, ys = (tp & 63) == (g_lztop & 63) && g_an.tab_x == g_lztab ? y0 : KG_M + 140 * KG;
              int b0 = (int)(ys - 10 * KG) >> 3, b1 = (int)(y0 + rh + 2 * KG) >> 3;
              for (int b = b0; b <= b1 && b * 8 < LZ_VH; b++) kg_rows(&g_wk[0].ws, b, 1 << 30, 0, emit_lpz, 0);
              g_lzsel = g_an.sel_y; g_lztab = g_an.tab_x; g_lztop = tp;
              __asm__ volatile("sfence" ::: "memory");
              IMP.drawn++;
              IMP.blend_us = (uint32_t)(IMP.proc_time() - now);
              return;
          }
          if (g_an.sel_y != g_lzsel || g_an.tab_x != g_lztab || tp != g_lztop) { g_lzsel = g_an.sel_y; g_lztab = g_an.tab_x; g_lztop = tp; g_lzrh = rh; g_lzfull = 1; } }
    }
    if (g_lzfull && IMP.lzkoff) { for (int b = 0; b * 8 < LZ_VH; b++) kg_rows(&g_wk[0].ws, b, 1 << 30, 0, emit_lpz, 0); g_lzband = LZ_NBV - 1; g_lzfull = 0; }
    else if (g_lzfull) { kg_rows(&g_wk[0].ws, 0, 1, 0, emit_lpz, 0); g_lzband = LZ_NBV - 1; g_lzfull = 0; }
    else if (IMP.lzkoff) {   /* v2.0 : entrelace = scanlines -> blocs contigus haut-bas */
        int nb = (LZ_VH + 7) / 8, b0 = g_lzband * nb / LZ_NBV, b1 = (g_lzband + 1) * nb / LZ_NBV;
        for (int b = b0; b < b1; b++) kg_rows(&g_wk[0].ws, b, 1 << 30, 0, emit_lpz, 0);
    }
    else kg_rows(&g_wk[0].ws, g_lzband, LZ_NBV, 0, emit_lpz, 0);
    if (++g_lzband == LZ_NBV) {
        g_lzband = 0;
        for (int Y = 0; Y < KG_H; Y++)
            if (g_lzold[Y] && !g_lznew[Y] && Y + LZ_DY >= 0 && Y + LZ_DY < LZ_OH)
                LZ_SET(((uint64_t)(Y + LZ_DY) * LZ_OW + LZ_DX) * 4, 0, sizeof g_lzrow);
        memcpy(g_lzold, g_lznew, sizeof g_lzold);
        __asm__ volatile("sfence" ::: "memory");
        IMP.drawn++;
        lpz_ui(1); g_lzshown = 1;
        g_lzidle = g_wh_open && !g_m.open;
    }
    IMP.blend_us = (uint32_t)(IMP.proc_time() - now);
}
#endif

static void *krm_thread(void *arg)
{
    (void)arg;
    IMP.thread_state = 1;
    tiling_init();
    krm_menu_init(&g_m, PAGES, 4, 4);
    if (IMP.lpzst) { lpz_loop(); IMP.menu_open = 0; IMP.thread_state = 2; return 0; }
    for (int k = 1; k < NW; k++) krm_spawn(krm_worker, (void *)(uintptr_t)k, "krm_w");
    volatile uint32_t *lab = label_ptr();
    for (;;) {
        uint64_t n = IMP.done + 1;
        if (n > IMP.seq) {
            if (!IMP.enabled) break;
            ui_update(IMP.proc_time());
            IMP.usleep(500);
            continue;
        }
        uint64_t t0 = IMP.proc_time();
        for (;;) {
            clflush(lab);
            __asm__ volatile("mfence" ::: "memory");
            IMP.last_label = *lab;
            if ((int32_t)(*lab - (uint32_t)n) >= 0) break;
            if (IMP.proc_time() - t0 > 20000) { IMP.timeouts++; break; }
            ui_update(IMP.proc_time());           /* travail utile pendant attente GPU */
            IMP.usleep(200);
        }
        slot_t *s = &g_slot[n % RING];
        if (IMP.enabled && g_layer_ready) {
            uint64_t b0 = IMP.proc_time();
            uint64_t bb = s->index < 2 ? IMP.buf[s->index] : 0;   /* LPZ : images generees dans 3e tampon */
            if (!bb && IMP.lpz3 && *(volatile uint32_t *)(uintptr_t)IMP.lpz3 == 2 && *(volatile uint32_t *)(uintptr_t)(IMP.lpz3 + 4) == (uint32_t)s->index)
                bb = *(volatile uint64_t *)(uintptr_t)(IMP.lpz3 + 8);
            if (bb) layer_blend(bb);
            IMP.blend_us = (uint32_t)(IMP.proc_time() - b0);
            IMP.drawn++;
        }
        int32_t rc = 0;
        for (int k = 0; k < 20; k++) {
            rc = IMP.submit_flip((int32_t)s->handle, (int32_t)s->index, (uint32_t)s->mode, (int64_t)s->arg);
            if (rc != (int32_t)0x80290012) break;
            IMP.usleep(2000);
        }
        if (rc) { IMP.flip_err++; IMP.last_rc = rc; }
        __atomic_store_n(&IMP.done, n, __ATOMIC_RELEASE);
    }
    IMP.menu_open = 0;
    IMP.thread_state = 2;
    return 0;
}

/* ---- crochets ---- */
static volatile uint32_t g_started;
static int g_lzth;   /* LPZ : 0 pas essaye, 1 thread, 2 refus */
static uint64_t g_lzt0;

/* 2026-12-18 BLOCAGE ARRIVEE (motel) : thread principal GTA entre dans attente suspension (wrapper VA 0x8bd3a50 -> sceKernelWaitSema
 * sur sema global VA 0xe6b6fd0) que AUCUN code du jeu ne signale (seulement cree/attendu/supprime) -> logique figee, images continuent.
 * Si 0 tick script (IMP.blend_us, krm_script) pendant 300 flips (~5 s) : signaler ce sema (deblocage). Diag : rendus += 1000. */
#define GTA_SEMA_SUSP 0xeab6fd0ull     /* VA 0xe6b6fd0 + base 0x400000 : handle + 1 */
#define GTA_GOT_SIGSEMA 0xa7ea8b8ull   /* GOT sceKernelSignalSema (VA 0xa3ea8b8, NID 4czppHBiriw) */
/* krm_unfreeze RETIRE 2026-12-18 : crash GTA apres essai a chaud (voir rt/krm_rt2_unfreeze_crash.c) */

uint64_t krm_hook(uint64_t dcb, uint64_t handle, uint64_t index, uint64_t mode, uint64_t arg, uint64_t f)
{
#ifdef KRM_CHAMPC
    if (IMP.fg_launch) {   /* FGNG : le flip du jeu n'est jamais avale */
        if (IMP.enabled && !IMP.fg_state) fg_init();
#ifdef KRM_HSUI
        ui_b.st_buf = ((uint64_t)(uintptr_t)g_wk[0].bc + 31) & ~31ull;
        if (IMP.enabled && IMP.fg_state == 1 && ui_b.on && !g_ff.th) g_ff.th = krm_spawn(ff_thread, 0, "krm_film") ? 2 : 1;
#endif
        if (IMP.enabled && IMP.fg_state == 1 && IMP.vid_size && !g_ff.th) g_ff.th = krm_spawn(ff_thread, 0, "krm_film") ? 2 : 1;
        if (IMP.enabled && IMP.fg_state == 1) {
            fg_look(); if (!__atomic_load_n(&g_ff.busy, __ATOMIC_ACQUIRE)) lpz_step();   /* film en cours de calcul (rare ici) : menu garde tel quel une image */
            fg_draw((fg_cb *)(uintptr_t)dcb, handle, index, g_kfilm && g_m.open && g_lzshown);
            uint64_t r = fg_chain(dcb, handle, index, mode, arg, f);
            ff_kick(IMP.proc_time()); return r;
        }
        return IMP.orig_setflip(dcb, handle, index, mode, arg, f);
    }
#endif
    if (IMP.lpzst) {   /* LPZ : thread rendu (autre coeur) ; refus -> rendu par bandes dans crochet */
        if (IMP.enabled) {
            /* injection jeu neuf + thread immediat = crash : ~30 s ancien mode crochet (stable), puis thread */
            uint64_t tn = IMP.proc_time();   /* crochet ~400 appels/s : delai en temps (60 s), pas en appels */
            if (!g_lzt0) g_lzt0 = tn;
            if (0 && !g_lzth && tn - g_lzt0 > 60000000ull && !g_layer_ready)   /* patron : rendu crochet plus fluide que thread -> thread coupe */ { g_lzth = krm_spawn(krm_thread, 0, "krm_lpz") ? 2 : 1; if (g_lzth == 2) IMP.thread_state = 3; }
            if (g_lzth != 1) lpz_step();
        }
        return IMP.orig_setflip(dcb, handle, index, mode, arg, f);
    }
    if (!g_started && IMP.enabled) {
        g_started = 1;
        if (krm_spawn(krm_thread, 0, "krm_rt2")) IMP.thread_state = 3;
    }
    if (IMP.lpzst) return IMP.orig_setflip(dcb, handle, index, mode, arg, f);   /* LPZ : menu via overlay GPU, flip intact */
    if (!IMP.enabled || IMP.thread_state != 1 || IMP.seq - IMP.done >= RING - 2)
        return IMP.orig_setflip(dcb, handle, index, mode, arg, f);
    if (!g_layer_ready && IMP.seq == IMP.done)   /* menu ferme, rien en attente : flip direct (LPZ : label GPU timeouts -> 7 fps) */
        return IMP.orig_setflip(dcb, handle, index, mode, arg, f);
    uint64_t n = IMP.seq + 1;
    uint32_t *flush = IMP.release_mem((void *)(uintptr_t)dcb, 45, 12, 1, 0, 0, 0, 0, 0, 1, 0, 0);
    uint32_t *lab = flush ? IMP.release_mem((void *)(uintptr_t)dcb, 40, 0x30c, 0, 0, (void *)label_ptr(), 1,
                                            (uint64_t)(uint32_t)n, 0, 0, 0, 0)
                          : 0;
    if (!lab) return IMP.orig_setflip(dcb, handle, index, mode, arg, f);
    slot_t *s = &g_slot[n % RING];
    s->handle = handle; s->index = index; s->mode = mode; s->arg = arg;
    __atomic_store_n(&IMP.seq, n, __ATOMIC_RELEASE);
    return (uint64_t)(uintptr_t)lab;
}

int32_t krm_pad(int32_t handle, void *data)
{
    int32_t rc = IMP.orig_pad(handle, data);
    if (rc != 0 || !data || !IMP.enabled) return rc;
    wheel_pad(data);
    if (IMP.champ) return rc;   /* Champions (orig_pad) gere menu + manette noclip */
    uint32_t b = *(volatile uint32_t *)data;          /* ScePadData.buttons */
    static uint32_t prev;
    __atomic_or_fetch(&IMP.pad_pressed, b & ~prev, __ATOMIC_ACQ_REL);
    prev = b;
    IMP.pad_held = b;
    IMP.pad_lx = ((uint8_t *)data)[4]; IMP.pad_ly = ((uint8_t *)data)[5];
    if (IMP.menu_open) { G_PADBTN = 0; G_PADLX = G_PADLY = 128; }   /* noclip ignore navigation menu */
    else { G_PADBTN = b; G_PADLX = ((uint8_t *)data)[4]; G_PADLY = ((uint8_t *)data)[5]; }
    if (IMP.menu_open) {                              /* jeu recoit manette neutre */
        uint8_t *d = data;
        *(uint32_t *)d = 0;
        d[4] = d[5] = d[6] = d[7] = 0x80;             /* sticks centres */
        d[8] = d[9] = 0;                              /* gachettes */
    }
    return rc;
}
