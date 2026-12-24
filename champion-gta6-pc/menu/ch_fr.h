/* ch_fr.h - textes du runtime (Rent Mod, Homestead) affiches en francais. Le nom d'origine reste la cle de sauvegarde. */
#include "ch_frtab.h"
static const char *fr_put(char *d, int max, const char *s)
{
    static const char *const P[][2] = { { "trop loin : approche a 25 m de ", "trop loin : approche à 25 m de " }, { "rien achete", "rien acheté" }, { "paiement refuse", "paiement refusé" }, { "achete : ", "acheté : " }, { "loyers recus", "loyers reçus" }, { "indisponible (memoire", "indisponible (mémoire" } };
    int k = 0, st = 1;
    while (*s && k < max - 4) {
        if (st) {                                        /* debut possible d'un nom : le plus long qui finit juste avant "  ", " $", un prix ou la fin */
            u32 h = 0x811c9dc5u; int best = -1, bl = 0;
            for (int i = 0; s[i] && i < FRX_MAX; i++) { h = (h ^ (u8)s[i]) * 0x01000193u; char c = s[i + 1]; if (c && !(c == ' ' && (s[i + 2] == ' ' || (s[i + 2] >= '0' && s[i + 2] <= '9')))) continue; int o = ht_find(D_FRH, NEL(D_FRH), h); if (o >= 0) { best = o; bl = i + 1; } }
            if (best >= 0) { for (const char *q = D_FRX + best; *q && k < max - 4; ) d[k++] = *q++; s += bl; st = 0; continue; }
        }
        int p = -1; for (int i = 0; i < NEL(P) && p < 0; i++) { int j = 0; while (P[i][0][j] && s[j] == P[i][0][j]) j++; if (!P[i][0][j]) { p = i; s += j; } }
        if (p >= 0) { for (const char *q = P[p][1]; *q && k < max - 4; ) d[k++] = *q++; st = 1; continue; }
        st = s[0] == ' ' && k > 0 && (s[-1] == ':' || s[-1] == '-' || s[-1] == 'e');
        d[k++] = *s++;
    }
    d[k] = 0; return d;
}
/* libelle et choix d'une ligne du runtime : seul le choix en cours est affiche, donc toute la liste montre son texte (jamais de pointeur hors liste) */
#define FR_LST 3
#define FR_CH 512
static char g_frb[2][VIS][2][112]; static const char *g_fro[2][FR_LST][FR_CH]; static int g_frn;
static const char *const *fr_opts(int k, int vis, const char *const *o, int cur, int n)
{
    if (vis < 0 || vis >= VIS || g_frn >= FR_LST || n < 1 || n > FR_CH || !o[cur]) return o;
    const char **L = g_fro[k][g_frn++]; const char *t = fr_put(g_frb[k][vis][1], 112, o[cur]); for (int i = 0; i < FR_CH; i++) L[i] = t; return L;
}
static const char *fr_name(const char *s) { u32 h = 0x811c9dc5u; for (const char *q = s; *q; q++) h = (h ^ (u8)*q) * 0x01000193u; int o = ht_find(D_FRH, NEL(D_FRH), h); return o >= 0 ? D_FRX + o : s; }
static const char *fr_lab(int k, int vis, const char *s) { return !s ? "" : vis < 0 || vis >= VIS ? s : fr_put(g_frb[k][vis][0], 112, s); }
