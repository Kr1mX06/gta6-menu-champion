/* ch_api.h - contrat entre le blob CHAMPION (champ2.c) et le runtime (rt/krm_rt2.c) / le chargeur (krm_load5.c).
 * Blob : +0 ch_script(ctx), +8 ch_pad(handle, data), +0x10 ch_view() -> ch_viewd, +0x40 ch_state. */
#ifndef CH_API_H
#define CH_API_H
#include <stdint.h>
#define CH2_MAGIC 0x31304348434d524bull          /* "KRMCHC01" */
#define CH2_OFF_SCRIPT 0x0u
#define CH2_OFF_PAD 0x8u
#define CH2_OFF_VIEW 0x10u
#define CH2_OFF_STATE 0x40u
typedef struct {
    uint64_t magic;
    uint64_t (*now)(void);                       /* us ; pose EN DERNIER par le runtime (0 = menu en attente) */
    int (*real_pad)(int, void *);                /* pose par le chargeur : vraie scePadReadState */
    volatile uint32_t open, btn;                 /* menu ouvert ; boutons bruts de la manette */
    volatile uint8_t lx, ly, rx, ry, l2, r2, pad0, pad1;
    int *nc_flag, *nc_speed;                     /* noclip du runtime (inchange) */
    int (*ext_n)(int g);                         /* 0 = commerces (Homestead + Rent), 1 = Leonida vehicule */
    int (*ext_get)(int g, int i, uint8_t *it64);
    volatile uint32_t ticks, err;
    int64_t epoch; uint64_t epoch_at;            /* heure UTC de la console (s), posee par le chargeur ; epoch_at = now() au 1er passage */
    int64_t (*bank)(int64_t delta);              /* banque du Rent Mod : 0 = lire */
    void *keep;                                  /* 0x3000 o hors du blob (page de controle), pose par le chargeur ; 0 = interne */
    uint32_t lpz, fps60;                         /* poses par le chargeur : LPZ Framegen present ; 60 images/s actif */
    volatile uint32_t l3_busy;                   /* rembobinage actif : le L3 tenu est pour lui, pas pour allumer le noclip */
    volatile uint32_t fgkeep;                    /* 1 = garder les images generees de LPZ quand le menu est affiche */
    volatile uint32_t act;                       /* journal : derniere ligne validee = compteur << 24 | page << 16 | arg << 8 | ligne */
    int em_n; const char *(*em_name)(int i);     /* emotes du runtime : page Joueur > Emotes */
    volatile int *em_req, *em_play;              /* 1..em_n = jouer, -1 = arreter ; en cours */
    int hs_n; const char *(*hs_get)(int i, int *price, int *own);   /* maisons (Homestead) */
    void (*hs_do)(int i, int what);              /* 1 acheter, 2 y aller, 3 vendre */
    const char *(*hs_note)(void);                /* dernier message de Homestead */
    void *lbr;                                   /* passerelle des plugins Lua (ch_lbr.h), posee par le menu au 1er tour ; 0 = pas de chargeur Lua */
    const float *(*hs_pos)(int i);               /* entree de la maison i : x, y, z (Homestead) */
    void (*ui_open)(int kind);                   /* interface Homestead : 0 plein ecran, 1 app telephone (krm_hsui.h) */
    volatile int hs_warp;                        /* maison i + 1 demandee par l'interface : teleport du menu */
    volatile uint32_t trace;                     /* journal : personnages crees = mode en cours << 24 | zombies << 16 | gardes << 8 | doubles << 4 | etat du double en route */
    volatile uint32_t film_off;                  /* bit 0 : en-tete fige ; bits 8-9 : video choisie, 0 = alterner */
    volatile uint32_t film_us;                   /* journal : cout moyen d'une image du film (us) | 1 << 31 = film a l'ecran */
    volatile uint32_t pref;                      /* 1 << 16 | en-tete << 8 | couleurs : pose au depart par le chargeur, tenu par le menu */
    volatile int *tl_req;                        /* pose du plugin Toile : 0 aucune, 1..14 */
    float *tl_rot;                               /* corps penche : quaternion x y z w, repere du perso */
} ch_state;
typedef struct {                                 /* vue double tampon, reecrite a chaque tour de script */
    int open, n, sel, top, ncat, cat, theme, stars, rain; float hour;
    const uint8_t *icons; const char *cat_name, *crumb, *help, *status, *note; const void *it;   /* it : krm_item / ch_item [n] */
} ch_viewd;
#endif
