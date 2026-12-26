/* krm_garde.h - chargeur resident : surveille le programme GPU du menu sous FGNG (rt/krm_fg.h).
 * Gel du 24/12 : apres Toile, 1re reouverture du menu, 2 images du menu envoyees puis plus rien. Ici : programme abime = remis en etat ;
 * jeu arrete = etat des reperes GPU ecrit sur disque avant la mort de GTA. */
#include "rt/krm_ovl.h"
#define GD_ST 0x704000ull      /* FG_ST, FG_CODE, FG_FENCE de rt/krm_fg.h */
#define GD_CODE 0x700000ull
#define GD_FENCE 0x702000ull
static void gd_disque(void) { if (L) { fflush(L); fsync(fileno(L)); } }
/* fg_n : images avec menu ; tours : tours du menu dans le jeu (IMP.blend_us) */
static void garde(uint64_t rt, uint64_t lpzst, uint32_t etat, uint32_t fg_n, uint32_t tours, int t)
{
    static uint32_t ot, on, av[2]; static int fige, nr, ng, dit; uint32_t c[53], f[17];
    if (etat != 1 || lpzst < GD_ST) return;
    uint64_t G = lpzst - GD_ST;
#ifdef KRM_RT2_FGM
    { static int vu, nt; uint64_t v[9];                    /* temoin : ancienne adresse des ordres GPU et ses voisins */
      if (!vu) { vu = 1; out("garde : memoire du menu %#lx  %d.%ds\n", (unsigned long)G, t / 10, t % 10); }
      if (nt < 20 && !rd(rt + KRM_RT2_FGM - 32, v, sizeof v) && v[4] != G) {
          nt++; out("garde : TEMOIN ECRASE %#lx au lieu de %#lx, voisins", (unsigned long)v[4], (unsigned long)G); for (int i = 0; i < 9; i++) out(" %016lx", (unsigned long)v[i]);
          out("  %d.%ds\n", t / 10, t % 10); wr(rt + KRM_RT2_FGM, &G, 8); gd_disque(); } }
#endif
    if (rd(G + GD_CODE, c, sizeof c) || rd(G + GD_FENCE, f, sizeof f)) { if (!dit) { dit = 1; out("garde : memoire du menu illisible  %d.%ds\n", t / 10, t % 10); gd_disque(); } return; }
    if (memcmp(c, KRM_OVL, sizeof c)) {
        int i = 0, n = 0; for (int k = 52; k >= 0; k--) if (c[k] != KRM_OVL[k]) { i = k; n++; }
        int e = wr(G + GD_CODE, KRM_OVL, sizeof c);
        if (nr < 40) { nr++; out("garde : programme du menu abime, %d mots sur 53, 1er %d : %08x au lieu de %08x, remis %s  %d.%ds\n", n, i, c[i], KRM_OVL[i], e ? "REFUSE" : "ok", t / 10, t % 10); gd_disque(); }
    }
    if (tours == ot && tours) {
        if (++fige == 5 && ng < 20) {                       /* une demi-seconde sans un tour : gel ou chargement */
            ng++; out("garde : jeu arrete %d.%ds, images menu %u (avant %u), reperes %u / %u (avant %u / %u) : %s\n", t / 10, t % 10, fg_n, on, f[0], f[16], av[0], av[1],
                f[0] != f[16] ? "puce bloquee DANS le dessin du menu" : fg_n != on ? "dessin du menu fini, puce ou jeu bloque apres" : "menu pas en cause ou pas encore atteint"); gd_disque();
        }
    } else { fige = 0; on = fg_n; av[0] = f[0]; av[1] = f[16]; }
    ot = tours;
}
