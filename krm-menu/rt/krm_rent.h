/* krm_rent.h - Rent Mod (mod PC de extralifemike, Luau/VISE) porte PS5 : achat de commerces, loyer chaque jour du jeu.
 * Inclus par krm_feat.h apres krm_home.h (hs_* reutilises) et avant krm_leo.h (items fin page Deplacement, apres Homestead).
 * Banque : meme methode que VISE core/src/cash.cpp (MIT, letilav0) = ecriture directe des piles CURRENCY_CASH,
 * fonctions moteur retrouvees dans eboot PPSA38500 01.002.001 (adresses runtime).
 * ATTENTION : natif _INVENTORY_GET_ITEM_QUANTITY_IN_PATHSET (0x6fe4370) rend la CAPACITE MAX, pas le solde.
 * Sauvegarde : bloc IMP.rent_va + IMP.rent_gen -> loader krm_load5 ecrit /data/krm/rent.txt.
 * Phase 2 (pas fait) : points sur la carte, gangs, noms de rues, appli telephone, marquage de batiments. */

#ifndef E_RT_LOCK
#define E_RT_LOCK 0x401050ull       /* (verrou *) */
#define E_RT_UNLOCK 0x401000ull
#define G_RT_LOCK 0xeab6f10ull      /* verrou pris par tous les natifs */
#define G_RT_INVMGR 0xe0dbca8ull    /* InventoryManager * */
#define E_RT_INVBYID 0x20681d0ull   /* (mgr, id) -> inventaire * */
#define E_RT_SUM 0x1eddb30ull       /* (inventaire, objet, pathset) -> int64 solde */
#define G_RT_DEFS 0xe0edb10ull      /* definitions : +0xb0 table pathsets (0x20 o, cle +0, def +8), +0xb8 nombre */
#define E_RT_CTXINIT 0x24d4040ull   /* (ctx, inventaire, u32 *id, 0) */
#define E_RT_CTXFREE 0x24d4430ull
#define G_RT_CTXID 0xe0db6b8ull
#define E_RT_WALK 0x5ab3eb0ull      /* (ctx, def, fermeture) */
#define E_RT_THUNK 0x5ab4b80ull     /* fermeture externe {inventaire, fermeture interne} */
#define E_RT_COPY16 0xc36050ull
#define E_RT_NOP 0x4012d0ull
#endif
#define N_CLOCK_DAY 0x6f14fa0ull        /* GET_CLOCK_DAY_OF_MONTH () -> int */
#define N_FADED_IN 0x6f19920ull         /* IS_SCREEN_FADED_IN () -> bool */
#define N_WAYPOINT 0x71165a0ull         /* _SET_NEW_WAYPOINT_AT_COORD (x, y, z, 0) argc 4, cellules 8 o */

#define RT_CASH 0x7C407083u             /* CURRENCY_CASH */
#define RT_BANK 0x545AA73Au             /* PATHSET_PLAYER_CURRENCY_BANK */
#define RT_VARIANT_ANY 0xa1212100u
#define RT_BAL_MAX 999999999ll           /* plafond VISE */
#define RT_PAYBACK 25u                  /* loyer/jour = prix / 25 */
#define RT_BUY_NEAR 25.f                /* metres, au sol */
#define RT_CONFIRM 6000000ull           /* us : 2e appui */
#define RT_START 15000000ull            /* us apres 1er passage en jeu */
#define RT_STACKS 8

static int f_rt_near, f_rt_mine, f_rt_buy, f_rt_wp, f_rt_wpm, f_rt_sell;
static char rt_title[112] = "RENT MOD", rt_info[80] = "Loyer : ...";
static volatile int rt_cur;             /* liste affichee (0/1) */
static volatile int rt_nn[2], rt_nm[2];
static float rt_pos[2];
static int rt_ready;
#define RT_ITEMS 8

#define RB ((rent_blk *)(uintptr_t)IMP.rent_va)
static int rt_has(void) { return IMP.rent_va && RB->magic == RENT_MAGIC && RB->n && RB->n <= RENT_MAX; }
static int rt_owned(uint32_t i) { return RB->own[i >> 3] >> (i & 7) & 1; }
static uint32_t rt_rent(uint32_t i) { return RB->s[i].price / RT_PAYBACK; }
static const char *rt_name(uint32_t i) { return RB->names + RB->s[i].name; }

static void rt_num(char *d, int *k, int64_t v, int max)   /* 135 000 */
{
    char t[28]; int n = 0, g = 0;
    if (v < 0) { hs_cat(d, k, "-", max); v = -v; }
    do { if (g == 3) { t[n++] = ' '; g = 0; } t[n++] = (char)('0' + v % 10); v /= 10; g++; } while (v && n < 26);
    while (n && *k < max - 1) d[(*k)++] = t[--n];
    d[*k] = 0;
}
static void rt_msg(const char *a, const char *nm, const char *b, int64_t v)   /* v < 0 : pas de montant */
{
    char t[sizeof rt_title]; int k = 0, m = (int)sizeof t;
    t[0] = 0;
    hs_cat(t, &k, "RENT MOD - ", m); hs_cat(t, &k, a, m);
    if (nm) hs_cat(t, &k, nm, m);
    if (b) hs_cat(t, &k, b, m);
    if (v >= 0) { rt_num(t, &k, v, m); hs_cat(t, &k, " $", m); }
    memcpy(rt_title, t, sizeof t);
}

/* ---- banque ---- */
typedef struct { uint8_t *it[RT_STACKS]; uint32_t n, over; } rt_coll;
typedef struct { uint8_t pay[0x50]; uint64_t invoke, copy, destroy, pad; } __attribute__((aligned(16))) rt_clo;   /* rage::function */
_Static_assert(sizeof(rt_clo) == 0x70, "fermeture");

static int rt_collect(void *pay, const uint8_t *el, uint32_t variant)   /* meme parcours que 0x5ac2330 (somme du jeu), garde les piles */
{
    rt_coll *c = *(rt_coll **)pay;
    uint8_t **l = *(uint8_t ***)(el + 8);
    uint32_t n = *(const uint16_t *)(el + 0x10);
    for (uint32_t i = 0; l && i < n; i++) {
        uint8_t *o = l[i], *df = o ? *(uint8_t **)(o + 0x38) : 0;
        if (!df || *(uint32_t *)(df + 8) != RT_CASH) continue;
        if (variant != RT_VARIANT_ANY && *(uint32_t *)(o + 0x40) != variant) continue;
        for (uint32_t k = 0; k < c->n; k++) if (c->it[k] == o) return 1;
        if (c->n < RT_STACKS) c->it[c->n++] = o; else c->over = 1;
        return 1;
    }
    return 1;
}
static const void *rt_pathset(uint32_t key)
{
    uint8_t *d = *(uint8_t *volatile *)(uintptr_t)G_RT_DEFS;
    if (!d) return 0;
    uint8_t *t = *(uint8_t **)(d + 0xb0); uint32_t n = *(uint16_t *)(d + 0xb8);
    for (uint32_t i = 0; t && i < n; i++) if (*(uint32_t *)(t + i * 0x20) == key) return t + i * 0x20 + 8;
    return 0;
}
/* delta 0 = lire. Rend solde apres, -1 = banque illisible (rien ecrit), -2 = pas assez (rien ecrit) */
static int64_t rt_bank(int64_t delta)
{
    typedef void (*fn_l)(void *);
    int id = hs_inventory();
    int64_t r = -1;
    void *lk = (void *)(uintptr_t)G_RT_LOCK;
    ((fn_l)(uintptr_t)E_RT_LOCK)(lk);
    void *mgr = *(void *volatile *)(uintptr_t)G_RT_INVMGR;
    uint8_t *inv = mgr ? ((uint8_t *(*)(void *, int))(uintptr_t)E_RT_INVBYID)(mgr, id) : 0;
    const void *def = rt_pathset(RT_BANK);
    if (inv && def && *(void **)(inv + 0x10)) {
        int64_t (*sum)(void *, uint32_t, uint32_t) = (int64_t (*)(void *, uint32_t, uint32_t))(uintptr_t)E_RT_SUM;
        int64_t tot = sum(inv, RT_CASH, RT_BANK), chk = 0;
        rt_coll c; memset(&c, 0, sizeof c);
        rt_clo in, ex; memset(&in, 0, sizeof in); memset(&ex, 0, sizeof ex);
        *(rt_coll **)in.pay = &c;
        in.invoke = (uint64_t)(uintptr_t)rt_collect; in.copy = E_RT_COPY16; in.destroy = E_RT_NOP;
        ((void **)ex.pay)[0] = inv; ((void **)ex.pay)[1] = &in;
        ex.invoke = E_RT_THUNK; ex.copy = E_RT_COPY16; ex.destroy = E_RT_NOP;
        uint8_t ctx[0x80] __attribute__((aligned(32))); memset(ctx, 0, sizeof ctx);
        uint32_t cid = *(volatile uint32_t *)(uintptr_t)G_RT_CTXID;
        ((void (*)(void *, void *, uint32_t *, void *))(uintptr_t)E_RT_CTXINIT)(ctx, inv, &cid, 0);
        ((void (*)(void *, const void *, void *))(uintptr_t)E_RT_WALK)(ctx, def, &ex);
        ((fn_l)(uintptr_t)E_RT_CTXFREE)(ctx);
        int bad = c.over || tot < 0;
        for (uint32_t i = 0; i < c.n; i++) { int64_t q = *(int64_t *)(c.it[i] + 0x18); if (q < 0) bad = 1; chk += q; }
        if (bad || chk != tot) r = -1;                       /* piles trouvees != total du jeu : ne rien toucher */
        else if (!delta) r = tot;
        else if (delta > 0) {                                /* derniere pile = palier le plus haut (VISE) */
            if (c.n) {
                int64_t add = tot >= RT_BAL_MAX ? 0 : tot + delta > RT_BAL_MAX ? RT_BAL_MAX - tot : delta;
                *(int64_t *)(c.it[c.n - 1] + 0x18) += add; r = tot + add;
            }
        } else if (-delta > tot) r = -2;
        else {
            int64_t left = -delta;
            for (int i = (int)c.n - 1; i >= 0 && left > 0; i--) {
                int64_t *q = (int64_t *)(c.it[i] + 0x18), t = *q < left ? *q : left;
                *q -= t; left -= t;
            }
            r = tot + delta;
        }
    }
    ((fn_l)(uintptr_t)E_RT_UNLOCK)(lk);
    return r;
}

/* ---- listes du menu ---- */
static float rt_dist2(uint32_t i) { float dx = RB->s[i].x - rt_pos[0], dy = RB->s[i].y - rt_pos[1]; return dx * dx + dy * dy; }
static float rt_sqrt(float v) { if (!(v > 0.f)) return 0.f; __asm__("sqrtss %1, %0" : "=x"(v) : "x"(v)); return v; }   /* pas de libm dans le runtime */
static void rt_lists(void)
{
    int o = rt_cur, w = !o, nn = 0, nm = 0;
    int keep_n = f_rt_near > 0 && f_rt_near < rt_nn[o] ? RB->near_id[o][f_rt_near] : -1;   /* 0 = suit le plus proche */
    int keep_m = f_rt_mine >= 0 && f_rt_mine < rt_nm[o] ? RB->mine_id[o][f_rt_mine] : -1;
    float d[RENT_NEAR];
    int64_t rent = 0;
    for (uint32_t i = 0; i < RB->n; i++) {
        if (rt_owned(i)) { RB->mine_id[w][nm] = (uint16_t)i; RB->mine_p[w][nm++] = rt_name(i); rent += rt_rent(i); continue; }
        float q = rt_dist2(i);
        int k = nn < RENT_NEAR ? nn : RENT_NEAR;
        if (k == RENT_NEAR && q >= d[k - 1]) continue;
        if (nn < RENT_NEAR) nn++; else k--;
        for (; k > 0 && d[k - 1] > q; k--) { d[k] = d[k - 1]; RB->near_id[w][k] = RB->near_id[w][k - 1]; }
        d[k] = q; RB->near_id[w][k] = (uint16_t)i;
    }
    int sn = 0, sm = 0;
    for (int k = 0; k < nn; k++) {
        uint32_t i = RB->near_id[w][k]; char *t = RB->near_txt[w][k]; int p = 0;
        t[0] = 0;
        hs_cat(t, &p, rt_name(i), 64); hs_cat(t, &p, "  ", 64); rt_num(t, &p, RB->s[i].price, 64);
        hs_cat(t, &p, "$ ", 64); rt_num(t, &p, (int64_t)rt_sqrt(d[k]), 64); hs_cat(t, &p, "m", 64);
        RB->near_p[w][k] = t;
        if ((int)i == keep_n) sn = k;
    }
    for (int k = 0; k < nm; k++) if (RB->mine_id[w][k] == keep_m) sm = k;
    if (!nn) RB->near_p[w][0] = "(rien a vendre)";
    if (!nm) RB->mine_p[w][0] = "(aucune)";
    rt_nn[w] = nn; rt_nm[w] = nm;
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    rt_cur = w; f_rt_near = sn; f_rt_mine = sm;
    int p = 0; char t[sizeof rt_info]; t[0] = 0;
    hs_cat(t, &p, "Biens ", 80); rt_num(t, &p, nm, 80); hs_cat(t, &p, "  Loyer/jour ", 80); rt_num(t, &p, rent, 80); hs_cat(t, &p, " $", 80);
    memcpy(rt_info, t, sizeof t);
}
static int rt_item(int k, uint8_t *it)
{
    static const char *const none[1] = { "..." };
    memset(it, 0, 64);
    const char *lab = 0; int *vp = 0; int mx = 0; const char *const *opts = 0;
    int c = rt_cur, ok = rt_ready && rt_has();
    switch (k) {
    case 0: it[0] = 6; lab = rt_title; break;
    case 1: it[0] = 4; lab = "A vendre pres de toi"; vp = &f_rt_near; mx = ok && rt_nn[c] ? rt_nn[c] - 1 : 0; opts = ok ? RB->near_p[c] : none; break;
    case 2: it[0] = 2; lab = "Acheter (a 25 m, 2 appuis)"; vp = &f_rt_buy; break;
    case 3: it[0] = 2; lab = "GPS vers ce commerce"; vp = &f_rt_wp; break;
    case 4: it[0] = 6; lab = rt_info; break;
    case 5: it[0] = 4; lab = "Mes biens"; vp = &f_rt_mine; mx = ok && rt_nm[c] ? rt_nm[c] - 1 : 0; opts = ok ? RB->mine_p[c] : none; break;
    case 6: it[0] = 2; lab = "GPS vers mon bien"; vp = &f_rt_wpm; break;
    case 7: it[0] = 2; lab = "Vendre a 50 % (2 appuis)"; vp = &f_rt_sell; break;
    default: return 0;
    }
    int idx = 1100 + k; memcpy(it + 4, &idx, 4);
    memcpy(it + 8, &lab, 8); memcpy(it + 0x10, &vp, 8);
    memcpy(it + 0x1c, &mx, 4); memcpy(it + 0x28, &opts, 8);
    return 1;
}

/* ---- actions ---- */
static int rt_pend; static uint64_t rt_pend_t;   /* +id+1 = achat attendu, -(id+1) = vente attendue */
static int rt_confirm(int code, uint64_t now)
{
    if (rt_pend == code && now - rt_pend_t < RT_CONFIRM) { rt_pend = 0; return 1; }
    rt_pend = code; rt_pend_t = now; return 0;
}
static void rt_save(void) { __atomic_thread_fence(__ATOMIC_SEQ_CST); IMP.rent_gen++; }
static void rt_way(uint32_t i)
{
    memset(g_na, 0, sizeof g_na); memset(g_nr, 0, sizeof g_nr);
    memcpy(g_na, &RB->s[i].x, 4); memcpy(g_na + 8, &RB->s[i].y, 4); memcpy(g_na + 0x10, &RB->s[i].z, 4);
    ncall(N_WAYPOINT, 4);
    rt_msg("GPS : ", rt_name(i), 0, -1);
}
static void rt_buy(uint32_t i, uint64_t now)
{
    float d2 = rt_dist2(i); int64_t price = RB->s[i].price;
    if (d2 > RT_BUY_NEAR * RT_BUY_NEAR) { rt_msg("trop loin : approche a 25 m de ", rt_name(i), 0, -1); return; }
    int64_t bal = rt_bank(0);
    if (bal < 0) { rt_msg("banque illisible, rien achete", 0, 0, -1); return; }
    if (bal < price) { rt_msg("banque trop basse : ", 0, 0, bal); return; }
    if (!rt_confirm((int)i + 1, now)) { rt_msg("appuie encore : ", rt_name(i), " ", price); return; }
    if (rt_bank(-price) < 0) { rt_msg("paiement refuse, rien achete", 0, 0, -1); return; }
    RB->own[i >> 3] |= (uint8_t)(1u << (i & 7)); RB->got[i] = 0;
    rt_save(); rt_msg("achete : ", rt_name(i), "  loyer/jour ", rt_rent(i));
}
static void rt_sell(uint32_t i, uint64_t now)
{
    int64_t v = RB->s[i].price / 2;
    if (!rt_confirm(-((int)i + 1), now)) { rt_msg("appuie encore pour vendre ", rt_name(i), " ", v); return; }
    if (rt_bank(v) < 0) { rt_msg("banque illisible, rien vendu", 0, 0, -1); return; }
    RB->own[i >> 3] &= (uint8_t)~(1u << (i & 7)); RB->got[i] = 0;
    rt_save(); rt_msg("vendu : ", rt_name(i), " ", v);
}
static void rt_day(void)   /* 1 fois / s : meme nouveau jour vu 3 fois de suite = loyer (partie en chargement ignoree) */
{
    static int cand, cn;
    memset(g_na, 0, sizeof g_na);
    int d = hs_int_call(N_CLOCK_DAY, 0);
    if (d < 1 || d > 31) return;
    if (!RB->day) { RB->day = (uint32_t)d; rt_save(); return; }
    if ((uint32_t)d == RB->day) { cand = cn = 0; return; }
    if (cand == d) cn++; else { cand = d; cn = 1; }
    if (cn < 3) return;
    int64_t tot = 0;
    for (uint32_t i = 0; i < RB->n; i++) if (rt_owned(i)) tot += rt_rent(i);
    if (tot) {
        if (rt_bank(tot) < 0) { rt_msg("loyer en attente : banque illisible", 0, 0, -1); return; }   /* reessaie dans 1 s */
        for (uint32_t i = 0; i < RB->n; i++) if (rt_owned(i)) RB->got[i] += rt_rent(i);
        rt_msg("loyers recus : ", 0, 0, tot);
    }
    RB->day = (uint32_t)d; cand = cn = 0;
    rt_save();
}
static void rent_tick(void)
{
    static uint64_t t0, t1;
    if (!rt_has()) {
        if (f_rt_buy | f_rt_wp | f_rt_wpm | f_rt_sell) { f_rt_buy = f_rt_wp = f_rt_wpm = f_rt_sell = 0; rt_msg("indisponible (memoire ou version du jeu)", 0, 0, -1); }
        return;
    }
    uint64_t now = IMP.proc_time();
    if (!t0) t0 = now;
    int act = f_rt_buy | f_rt_wp | f_rt_wpm | f_rt_sell;
    if (!act && now - t1 < 1000000) return;
    ent_t ped = player_ped();
    if (!ent_ok(&ped)) return;
    float p[3]; ent_coords(&ped, p); rt_pos[0] = p[0]; rt_pos[1] = p[1];
    if (act && rt_ready) {
        int c = rt_cur, a = f_rt_near, m = f_rt_mine;
        int in = a >= 0 && a < rt_nn[c] ? RB->near_id[c][a] : -1, im = m >= 0 && m < rt_nm[c] ? RB->mine_id[c][m] : -1;
        if (f_rt_buy && in >= 0) rt_buy((uint32_t)in, now);
        if (f_rt_wp && in >= 0) rt_way((uint32_t)in);
        if (f_rt_wpm && im >= 0) rt_way((uint32_t)im);
        if (f_rt_sell && im >= 0) rt_sell((uint32_t)im, now);
    }
    f_rt_buy = f_rt_wp = f_rt_wpm = f_rt_sell = 0;
    if (now - t1 >= 1000000) {
        t1 = now;
        memset(g_na, 0, sizeof g_na);
        if (now - t0 > RT_START && (hs_int_call(N_FADED_IN, 0) & 0xff)) rt_day();
    }
    rt_lists(); rt_ready = 1;
}
