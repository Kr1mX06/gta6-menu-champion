/* krm_rent_blk.h - bloc partage Rent Mod (inclus par rt/krm_rt2.c ET krm_load5.c) : meme disposition des 2 cotes.
 * Place prise a la fin de la reserve PNJ (IMP.npool[0]) par le loader : le bloc runtime de 1 Mo est plein. */
#define RENT_SZ 0xC000u
#define RENT_MAGIC 0x31544E52u   /* "RNT1" */
#define RENT_MAX 512
#define RENT_NEAR 40             /* commerces proches affiches (comme le mod PC) */
typedef struct { float x, y, z; uint32_t price; uint32_t name; } rent_shop;   /* name = decalage dans names[] */
typedef struct {
    uint32_t magic, n;                /* ecrit par loader */
    uint32_t day;                     /* dernier jour de loyer paye (0 = jamais vu) */
    uint32_t pad;
    uint8_t own[RENT_MAX / 8];        /* commerces achetes (bit = rang dans la liste) */
    uint32_t got[RENT_MAX];           /* loyers touches par commerce */
    rent_shop s[RENT_MAX];
    char names[0x2C00];
    /* travail runtime (listes du menu en double : une affichee, une en construction) */
    char near_txt[2][RENT_NEAR][64];
    const char *near_p[2][RENT_NEAR];
    const char *mine_p[2][RENT_MAX];
    uint16_t near_id[2][RENT_NEAR], mine_id[2][RENT_MAX];
} rent_blk;
_Static_assert(sizeof(rent_blk) <= RENT_SZ, "bloc Rent Mod trop grand");
#define RENT_SAVE_OFF 8u                                    /* day .. fin got : partie sauvegardee */
#define RENT_SAVE_SZ (8u + RENT_MAX / 8 + 4u * RENT_MAX)
