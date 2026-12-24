/* krm_home.h - Homestead (mod PC seven 0.2.0-rc.13) porte PS5 (patron 2026-12-18) : achat maisons.
 * Inclus par krm_feat.h avant krm_leo.h (items injectes fin page Deplacement Champions via crochet Leonida).
 * Natives : carte re/gta6_ps5_natives_1002001.json (hash -> gestionnaire PS5 1.002.001, cellules 8 o).
 * Sauvegarde : IMP.home_own (masque) / IMP.home_gen -> loader krm_load5 ecrit /data/krm/homestead.txt.
 * Phase 2 (pas fait) : blips, meubles (furnishings.tsv), portes, parking, animaux. */

#define N_GET_PLAYER_INDEX 0x707c550ull       /* () -> int */
#define N_GET_PLAYER_CHAR_HASH 0x707c8d0ull   /* _GET_PLAYER_CHARACTER_HASH (int) -> hash */
#define N_INV_OF_CHAR 0x6fee200ull            /* _INVENTORY_GET_INVENTORY_OF_CHARACTER (hash) -> int */
#define N_INV_QTY 0x6fe8950ull                /* _INVENTORY_GET_ITEM_QUANTITY_WITH_ITEMID (inv, hash, bool) -> int */
#define N_INV_SPEND 0x6fdef70ull              /* _INVENTORY_SPEND_ITEM (inv, objet*) -> transaction */

#define HS_N 13
typedef struct { float x, y, z; int price; const char *name; } hs_home;
static const hs_home HS[HS_N] = {   /* Player/listings.tsv */
    { -1001.5f, 1070.5f, 6.1f, 12000, "10th Ave Apartment" },
    { -778.7f, 1470.7f, 4.0f, 55000, "9th Ave House" },
    { -6661.0f, -263.7f, 5.7f, 650000, "Capri Mansion" },
    { 595.1f, 378.9f, 4.8f, 1000000, "Star Island Mansion" },
    { 537.4f, 2288.2f, 4.3f, 475000, "Leaf Links Mansion" },
    { -1444.0f, 2986.4f, 15.2f, 110000, "Belville House" },
    { -15.9f, 3507.9f, 3.7f, 260000, "Lake Bonner House" },
    { -1355.2f, -727.7f, 3.6f, 75000, "Salton House" },
    { -2668.8f, -3226.7f, 6.7f, 25000, "Hamlet Cottage" },
    { -1958.5f, 7047.4f, 44.8f, 85000, "Lake Tallaloko Cabin" },
    { -4578.9f, -2939.8f, 6.3f, 190000, "Watson Lake House" },
    { -2585.3f, 4244.0f, 23.2f, 150000, "Kelly County House" },
    { -1874.5f, -2074.7f, 5.8f, 40000, "Southside House" },
};

static int f_hs_sel, f_hs_buy, f_hs_go, f_hs_free, f_hs_sell;
static uint32_t hs_own, hs_own_built = ~0u;
static int hs_loaded;
static char hs_opt[HS_N][48], hs_title[64] = "HOMESTEAD";
static const char *hs_optp[HS_N];
static volatile int hs_page = -1;   /* page Deplacement Champions (detectee via libelle) */
#define HS_ITEMS 6

static uint32_t hs_joaat(const char *s)
{
    uint32_t h = 0;
    for (; *s; s++) { char c = *s; if (c >= 'A' && c <= 'Z') c += 32; h += (uint8_t)c; h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; h += h << 15;
    return h;
}
static void hs_cat(char *d, int *k, const char *s, int max) { while (*s && *k < max - 1) d[(*k)++] = *s++; d[*k] = 0; }
static void hs_num(char *d, int *k, int v, int max)
{
    char t[12]; int n = 0; if (v <= 0) t[n++] = '0';
    while (v > 0 && n < 11) { t[n++] = (char)('0' + v % 10); v /= 10; }
    while (n && *k < max - 1) d[(*k)++] = t[--n];
    d[*k] = 0;
}
static void hs_build(void)   /* libelles selecteur : "Nom  12000$" ou "Nom  (a toi)" */
{
    if (hs_own_built == hs_own) return;
    hs_own_built = hs_own;
    for (int i = 0; i < HS_N; i++) {
        int k = 0;
        hs_cat(hs_opt[i], &k, HS[i].name, 48); hs_cat(hs_opt[i], &k, "  ", 48);
        if (hs_own >> i & 1) hs_cat(hs_opt[i], &k, "(a toi)", 48);
        else { hs_num(hs_opt[i], &k, HS[i].price, 48); hs_cat(hs_opt[i], &k, "$", 48); }
        hs_optp[i] = hs_opt[i];
    }
}
static void hs_msg(const char *m, int v)
{
    int k = 0; hs_cat(hs_title, &k, "HOMESTEAD - ", 64); hs_cat(hs_title, &k, m, 64);
    if (v >= 0) hs_num(hs_title, &k, v, 64);
}

static int hs_item(int k, uint8_t *it)
{
    memset(it, 0, 64);
    hs_build();
    const char *lab = 0; int *vp = 0; int mx = 0; const char *const *opts = 0;
    switch (k) {
    case 0: it[0] = 6; lab = hs_title; break;
    case 1: it[0] = 4; lab = "Maison"; vp = &f_hs_sel; mx = HS_N - 1; opts = hs_optp; break;
    case 2: it[0] = 2; lab = "Acheter"; vp = &f_hs_buy; break;
    case 3: it[0] = 2; lab = "Aller a la maison"; vp = &f_hs_go; break;
    case 4: it[0] = 2; lab = "Vendre (sans remboursement)"; vp = &f_hs_sell; break;
    case 5: it[0] = 2; lab = "Achat gratuit"; vp = &f_hs_free; break;
    default: return 0;
    }
    int idx = 1000 + k; memcpy(it + 4, &idx, 4);
    memcpy(it + 8, &lab, 8); memcpy(it + 0x10, &vp, 8);
    memcpy(it + 0x1c, &mx, 4); memcpy(it + 0x28, &opts, 8);
    return 1;
}

static int hs_int_call(uint64_t fn, uint32_t argc) { memset(g_nr, 0, sizeof g_nr); ncall(fn, argc); int r; memcpy(&r, g_nr, 4); return r; }
static int hs_inventory(void)
{
    memset(g_na, 0, sizeof g_na);
    int pl = hs_int_call(N_GET_PLAYER_INDEX, 0);
    memset(g_na, 0, sizeof g_na); memcpy(g_na, &pl, 4);
    int ch = hs_int_call(N_GET_PLAYER_CHAR_HASH, 1);
    memset(g_na, 0, sizeof g_na); memcpy(g_na, &ch, 4);
    return hs_int_call(N_INV_OF_CHAR, 1);
}
static int hs_cash(int inv)
{
    memset(g_na, 0, sizeof g_na); uint32_t c = hs_joaat("cash");
    memcpy(g_na, &inv, 4); memcpy(g_na + 8, &c, 4);
    return hs_int_call(N_INV_QTY, 3);
}
/* objet depense (vi-natives) : +0 type (hash 0x23D1470118D0F6AD a +0x10), +8 raison, +0x10 devise cash, +0x14 article frais "Base" prix 1, +0x18 nombre, +0x1C 0x039094F0 */
static int hs_spend(int inv, int amount, int *tx)
{
    static uint64_t type_rec[3] = { 0, 0, 0x23D1470118D0F6ADull };
    struct { void *type; uint32_t reason, z, cur, item, count, k; void *arr; } sp;
    memset(&sp, 0, sizeof sp);
    sp.type = type_rec; sp.reason = hs_joaat("purchased"); sp.cur = hs_joaat("cash");
    sp.item = 0x8F09CCF8u; sp.count = (uint32_t)amount; sp.k = 0x039094F0u;
    int before = hs_cash(inv);
    memset(g_na, 0, sizeof g_na); memcpy(g_na, &inv, 4); void *p = &sp; memcpy(g_na + 8, &p, 8);
    *tx = hs_int_call(N_INV_SPEND, 2);
    int after = hs_cash(inv);
    if (before > 0 || after > 0) return after < before;   /* argent lisible : verite = solde */
    return *tx != -1 && *tx != 0;
}

static void hs_save(void) { IMP.home_own = hs_own; IMP.home_gen++; }

static void home_tick(void)
{
    if (!hs_loaded) { hs_own = IMP.home_own & ((1u << HS_N) - 1); hs_loaded = 1; }
    int s = f_hs_sel; if (s < 0 || s >= HS_N) s = 0;
    if (f_hs_buy) {
        f_hs_buy = 0;
        if (hs_own >> s & 1) hs_msg("deja a toi", -1);
        else if (f_hs_free) { hs_own |= 1u << s; hs_save(); hs_msg("achetee (gratuit)", -1); }
        else {
            int inv = hs_inventory(), tx = 0;
            int have = hs_cash(inv);
            if (have > 0 && have < HS[s].price) hs_msg("argent manquant ", HS[s].price - have);
            else if (hs_spend(inv, HS[s].price, &tx)) { hs_own |= 1u << s; hs_save(); hs_msg("achetee ", HS[s].price); }
            else hs_msg("achat refuse tx ", tx);
        }
    }
    if (f_hs_sell) {
        f_hs_sell = 0;
        if (hs_own >> s & 1) { hs_own &= ~(1u << s); hs_save(); hs_msg("vendue", -1); }
        else hs_msg("pas a toi", -1);
    }
    if (f_hs_go) {
        f_hs_go = 0;
        if (!(hs_own >> s & 1) && !f_hs_free) { hs_msg("achete d'abord", -1); return; }
        ent_t ped = player_ped();
        if (!ent_ok(&ped)) return;
        float p[3] = { HS[s].x, HS[s].y, HS[s].z + 0.5f };
        ent_set_coords(&ped, p, 0.f);
        hs_msg(HS[s].name, -1);
    }
}
