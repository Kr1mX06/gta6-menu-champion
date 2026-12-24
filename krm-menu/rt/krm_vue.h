/* krm_vue.h - vue a la premiere personne : double clic du pave tactile (Krimo 2026-12-23). Un seul clic = la carte, comme avant.
 * Meme reglage du jeu que l'ancien "First person" de VI-Patch (mode de la camera a pied : 0 = 3e personne, 2 = 1re), par la fonction du jeu. */
#define N_VUE1_SET 0x6f189b0ull         /* _SET_VIEW_MODE_FIRST_PERSON (bool) */
#define N_VUE1_GET 0x6f1d160ull         /* _IS_IN_FULL_FIRST_PERSON_MODE () -> bool */
#define VUE_DBL 350000u                 /* 2e clic au plus tard 0,35 s apres le 1er */
#define VUE_CLIC 90000u                 /* duree du clic rendu au jeu */
static volatile uint32_t g_vue_req;     /* +1 = changer de vue */
static void vue_pad(uint8_t *d, uint64_t now, int busy)   /* thread jeu, apres lecture manette ; d = etat donne au jeu */
{
    static int st; static uint64_t t; const uint32_t b = *(uint32_t *)d & PAD_TOUCH; int out = 0;
    if (busy) { st = b ? 4 : 0; return; }
    switch (st) {
    case 0: if (b) { st = 1; t = now; } break;                                   /* 1er clic : garde pour nous un instant */
    case 1: if (now - t > VUE_DBL) { st = 4; out = b != 0; } else if (!b) st = 2; break;   /* appui long : rendu au jeu */
    case 2: if (b) { st = 3; g_vue_req++; } else if (now - t > VUE_DBL) { st = 5; t = now; out = 1; } break;
    case 3: if (!b) st = 0; break;                                               /* 2e clic : jamais vu par le jeu */
    case 4: out = b != 0; if (!b) st = 0; break;
    case 5: out = now - t < VUE_CLIC; if (!out) st = 0; break;                   /* un seul clic : rejoue pour la carte */
    }
    *(uint32_t *)d = (*(uint32_t *)d & ~PAD_TOUCH) | (out ? PAD_TOUCH : 0u);
}
static void vue_tick(void)              /* fil des scripts du jeu */
{
    static uint32_t seen; const uint32_t r = g_vue_req; if (r == seen) return;
    const uint32_t n = r - seen; seen = r; if (!(n & 1)) return;
    memset(g_na, 0, sizeof g_na); const int on = (sp_u32(N_VUE1_GET, 0) & 0xff) != 0;
    memset(g_na, 0, sizeof g_na); memset(g_nr, 0, sizeof g_nr); g_na[0] = (uint8_t)!on; ncall(N_VUE1_SET, 1);
}
