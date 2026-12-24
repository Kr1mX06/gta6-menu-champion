/* mode 9 : textes du runtime en francais */
#include "../rt/krm_rent_data.h"
static int fr_test(void)
{
    int er = 0; char d[112]; static const char *const T[][2] = {
        { "A vendre pres de toi", "À vendre près de toi" }, { "Vendre a 50 % (2 appuis)", "Vendre à 50 % (2 appuis)" }, { "RENT MOD - acheté", "RENT MOD - acheté" },
        { "RENT MOD - trop loin : approche a 25 m de Ambrosia Liquors", "RENT MOD - trop loin : approche à 25 m de Alcools Ambrosia" }, { "RENT MOD - achete : LTD Gas - Ocean Beach  loyer/jour 1200 $", "RENT MOD - acheté : Station-service LTD - Ocean Beach  loyer/jour 1200 $" },
        { "RENT MOD - appuie encore pour vendre Ambrosia Liquors 5000 $", "RENT MOD - appuie encore pour vendre Alcools Ambrosia 5000 $" }, { "RENT MOD - paiement refuse, rien achete", "RENT MOD - paiement refusé, rien acheté" },
        { "Jewelry Store - Capri  90000$ 25m", "Bijouterie - Capri  90000$ 25m" }, { "247 - Bayside  12000$ 30m", "247 (supérette) - Bayside  12000$ 30m" }, { "(rien a vendre)", "(rien à vendre)" }, { "Biens 3  Loyer/jour 120 $", "Biens 3  Loyer/jour 120 $" }, { "", "" } };
    for (int i = 0; i < NEL(T); i++) { fr_put(d, 112, T[i][0]); if (strcmp(d, T[i][1])) { er++; printf("FAUX : [%s] -> [%s]\n", T[i][0], d); } }
    int n = 0, ch = 0; for (int i = 0; i < NEL(RENT_ROWS); i++) { char q[160]; snprintf(q, sizeof q, "%s  %d$ 12m", RENT_ROWS[i].name, 1000 + i); fr_put(d, 112, q); const char *w = fr_name(RENT_ROWS[i].name); char e[160]; snprintf(e, sizeof e, "%s  %d$ 12m", w, 1000 + i); n++; ch += w != RENT_ROWS[i].name; if (strlen(e) < 108 && strcmp(e, d)) { er++; printf("FAUX : [%s] -> [%s]\n", e, d); } }
    { char l[400]; memset(l, 'a', 399); l[399] = 0; fr_put(d, 112, l); if (strlen(d) > 111) er++; }
    printf("francais : %d commerces, %d traduits, maison « %s », %d erreurs\n", n, ch, fr_name("Capri Mansion"), er); return er;
}
