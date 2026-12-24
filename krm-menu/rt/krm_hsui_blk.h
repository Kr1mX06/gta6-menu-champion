/* krm_hsui_blk.h - bloc partage entre le runtime (dans GTA) et le chargeur (a part) pour la page Homestead.
 * Le runtime ecrit une liste de rectangles ; le chargeur la dessine dans SA memoire avec les photos de /data/krm/hsui_fr.bin,
 * puis pose les bandes de 8 lignes changees dans l'image LPZ (1200 x 1464, la meme que le menu). Aucune image creee dans le jeu. */
#ifndef KRM_HSUI_BLK_H
#define KRM_HSUI_BLK_H
#define HUI_W 1200
#define HUI_H 1464
#define HUI_NB (HUI_H / 8)
#define HUI_Q 256                        /* pire cas mesure : 217 */
#define HUI_MAGIC 0x32495548u            /* "HUI2" */
typedef struct { int16_t p[4]; uint16_t uv[4]; uint32_t c; uint8_t img, r, z[2]; } hui_q;   /* p : 1/16 de pixel ; uv : 1/16 de point d'image ; r : coins arrondis en pixels */
typedef struct {
    volatile uint32_t magic, seq, n, on;     /* seq impair = liste en cours d'ecriture ; on = numero d'ouverture, 0 = fermee */
    volatile uint64_t img[2];                /* adresses de l'image LPZ (MihawkGen, XRS), 0 = pas vue */
    volatile uint32_t fl_ack, z0;            /* dernier envoi rendu visible au GPU */
    /* ---- ecrit par le chargeur ---- */
    volatile uint32_t busy, err;             /* envoi en cours ; 1 = hsui_fr.bin, 2 = memoire, 3 = ecriture refusee */
    volatile uint32_t done_on[2], done_seq;  /* ouverture entierement posee, par image */
    volatile uint32_t fl_k, fl_seq;          /* image concernee, numero d'envoi (ecrit en dernier) */
    volatile uint8_t fl[24];                 /* bandes changees, 1 bit chacune */
    /* sous FGNG : le chargeur n'ecrit jamais dans la memoire graphique (console figee le 23/12). Il pose une bande dans st_buf, le fil du
     * film la recopie. st_go = numero attendu (0 = tampon pas prete), st_have = numero livre, st_want = le chargeur a des bandes. */
    volatile uint64_t st_buf; volatile uint32_t st_go, st_want, st_have, st_k, st_b, z1;
    hui_q q[HUI_Q];
} hui_blk;
_Static_assert(sizeof(hui_q) == 24 && HUI_NB <= 192, "hui_q");
#define HUI_CARD0 4                      /* petites photos des maisons dans hsui_fr.bin : premiere et nombre */
#define HUI_CARDS 13
#define HUI_LD offsetof(hui_blk, busy)
/* relais : 1er mot de st_buf = nombre de bandes, elles suivent. Bande = 1 mot (numero | mots << 16) puis des suites : n | 1 << 31 et n pixels, ou n et 1 pixel repete n fois. */
#define HUI_PK 40960u
#define HUI_LIT 0x80000000u
#define HUI_RGB 0x20000000u                 /* avec HUI_LIT : n pixels opaques de 3 octets, (3 n + 3) / 4 mots */
#define HUI_SKIP 0x40000000u                /* n | 1 << 30 : n pixels inchanges depuis le dernier envoi */
#endif
