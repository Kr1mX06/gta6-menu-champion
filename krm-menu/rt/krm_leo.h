/* krm_leo.h - fonctions portees de Leonida v0.7 (patron 2026-12-16), injectees en fin de page vehicule Champions.
 * Inclus par krm_feat.h (apres ncall / ent_t / ped_vehicle). Lot 1 : gravite voiture, rouler sous l'eau.
 * Crochets : krm_load5 patche entree Champions page_items (+0x21ba2) / get_item (+0x2293a) -> jmp abs
 * vers blob +0x18 / +0x20 (entry2.S) ; trampolines originaux construits par loader (IMP.leo_tr_pi / leo_tr_gi).
 * Champions active type 2 par *vp ^= 1 et type 4 par *vp += dir borne [min,max] (champ+0x25d5b) : items generiques. */

/* moteur GTA VI 1.002.001 (adresses runtime, appels directs Leonida v0.7) */
#define E_H2E 0xaccc70ull        /* (ent_t *) -> CEntity* ; +0x9c = id pool */
#define E_VEHPHYS 0x574910ull    /* (id) -> objet physique vehicule ; +0x438 = gravite */
#define E_VEHDMG 0x4029d0ull     /* (id) -> etat degats ; +0xf74 drapeaux moteur/eau */
#define E_VEHSUB 0x5725e0ull     /* (id) -> etat immersion ; +0x44 niveau, +0x10 bit0 */
#define E_VEHWHL 0x68bdb0ull     /* (id) -> roues : +0xf0 tableau (pas 0x120, +0xed), +0xec nombre */
#define E_FIXDMG 0x3766730ull    /* (dmg, code, 0) */
#define N_UW_DEPTH 0x70534c0ull  /* (veh, float) argc 3 : 100000 = sous l'eau OK, -1 = defaut */
#define N_UW_A 0x71a6780ull      /* (veh, 1.0f) argc 3 */
#define N_UW_B 0x719abf0ull      /* (veh, 1, 1, 0) argc 5 */

static int f_leo_uw, f_leo_grav;
static const char *const LEO_GRAV_OPT[] = { "Normale", "Lune", "Mars", "Faible", "Lourde" };
static const float LEO_GRAV_K[5] = { 1.f, 0.16530612f, 0.37857142f, 0.51020408f, 2.f };

typedef int (*leo_fn_pi)(int);
typedef int (*leo_fn_gi)(int, int, void *, char *);
static volatile int leo_vpage = -1;   /* page vehicule Champions (detectee via libelle) */
#define LEO_N 3

static int leo_ne16(const ent_t *a, const ent_t *b) { for (int i = 0; i < 16; i++) if (a->b[i] != b->b[i]) return 1; return 0; }
static int leo_streq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }

static int leo_item(int k, uint8_t *it)
{
    memset(it, 0, 64);
    const char *lab = 0; int *vp = 0; int mx = 0; const char *const *opts = 0;
    switch (k) {
    case 0: it[0] = 6; lab = "LEONIDA"; break;
    case 1: it[0] = 2; lab = "Rouler sous l'eau"; vp = &f_leo_uw; break;
    case 2: it[0] = 4; lab = "Gravite voiture"; vp = &f_leo_grav; mx = 4; opts = LEO_GRAV_OPT; break;
    default: return 0;
    }
    int idx = k; memcpy(it + 4, &idx, 4);
    memcpy(it + 8, &lab, 8); memcpy(it + 0x10, &vp, 8);
    memcpy(it + 0x1c, &mx, 4); memcpy(it + 0x28, &opts, 8);
    return 1;
}

#ifdef KRM_CHAMPC
/* items du runtime dans le menu CHAMPION : groupe 0 = page Commerces (Homestead puis Rent Mod, ordre inchange), 1 = Leonida vehicule */
static int ext_n(int g) { return g == 0 ? HS_ITEMS + RT_ITEMS : g == 1 ? LEO_N : g == 2 ? 1 + RT_ITEMS : 0; }
static const char *em_name(int i) { return i >= 0 && i < EMO_N ? EMOTES[i].full : ""; }
static const char *hs_get(int i, int *price, int *own) { if (i < 0 || i >= HS_N) return ""; *price = HS[i].price; *own = (int)(hs_own >> i & 1); return HS[i].name; }
static void hs_do(int i, int what) { if (i < 0 || i >= HS_N) return; f_hs_sel = i; hs_title[0] = 0; if (what == 1) f_hs_buy = 1; else if (what == 2) f_hs_go = 1; else f_hs_sell = 1; }
static const char *hs_note(void) { return hs_title; }
static const float *hs_pos(int i) { return i >= 0 && i < HS_N ? &HS[i].x : 0; }
#ifdef KRM_HSUI
static void hsui_menu(int kind);   /* krm_hsui.h */
#else
#define hsui_menu 0
#endif
static int ext_get(int g, int i, uint8_t *it)
{
    if (g == 1) return leo_item(i, it);
    if (g == 2) return i ? rt_item(i - 1, it) : hs_item(5, it);   /* page Immobilier : achat gratuit puis Rent Mod ; les maisons ont leur page */
    return i < HS_ITEMS ? hs_item(i, it) : rt_item(i - HS_ITEMS, it);
}
static void champ_link(void)      /* 1er tour de script : donne au menu ce que le runtime garde (noclip, commerces, banque, horloge) */
{
    ch_state *C = CHS;
    if (C->magic != CH2_MAGIC) return;
    C->nc_flag = (int *)&FLAG; C->nc_speed = &f_ncspeed;
    C->ext_n = ext_n; C->ext_get = ext_get; C->bank = rt_bank;
    C->em_n = EMO_N; C->em_name = em_name; C->em_req = &g_em_req; C->em_play = &g_em_play; C->tl_req = &g_tl_req; C->tl_rot = g_tl_rot;
    C->hs_n = HS_N; C->hs_get = hs_get; C->hs_do = hs_do; C->hs_note = hs_note; C->hs_pos = hs_pos; C->ui_open = hsui_menu;
    __atomic_store_n(&C->now, IMP.proc_time, __ATOMIC_RELEASE);
}
int leo_page_items(int page) { (void)page; return 0; }          /* entrees +0x18 / +0x20 : crochets de l'ancien menu seulement */
int leo_get_item(int page, int i, void *it, char *buf) { (void)page; (void)i; (void)it; (void)buf; return 0; }
#else
int leo_page_items(int page)
{
    int n = ((leo_fn_pi)(uintptr_t)IMP.leo_tr_pi)(page);
    if (page == leo_vpage && n > 0) n += LEO_N;
    else if (page == hs_page && n > 0) n += HS_ITEMS + RT_ITEMS;   /* Homestead (krm_home.h) fin page Deplacement */
    return n;
}

int leo_get_item(int page, int i, void *it, char *buf)
{
    if ((page == leo_vpage || page == hs_page) && i >= 0) {
        int n = ((leo_fn_pi)(uintptr_t)IMP.leo_tr_pi)(page);
        if (i >= n && page == hs_page) return i - n < HS_ITEMS ? hs_item(i - n, (uint8_t *)it) : rt_item(i - n - HS_ITEMS, (uint8_t *)it);
        if (i >= n) return leo_item(i - n, (uint8_t *)it);
    }
    int r = ((leo_fn_gi)(uintptr_t)IMP.leo_tr_gi)(page, i, it, buf);
    if (r && (leo_vpage < 0 || hs_page < 0)) {
        const char *l; memcpy(&l, (uint8_t *)it + 8, 8);
        if (l && leo_vpage < 0 && (leo_streq(l, "R\xc3\xa9parer v\xc3\xa9hicule") || leo_streq(l, "Repair vehicle"))) leo_vpage = page;   /* Champions FR (UTF-8) */
        if (l && hs_page < 0 && (leo_streq(l, "TP au marqueur") || leo_streq(l, "TP to waypoint"))) hs_page = page;
    }
    return r;
}

#endif
static uint8_t *leo_ent(const ent_t *e) { return ((uint8_t *(*)(const ent_t *))(uintptr_t)E_H2E)(e); }
static uint8_t *leo_eid(uint64_t fn, uint32_t id) { return ((uint8_t *(*)(uint32_t))(uintptr_t)fn)(id); }

static void leo_fix(uint32_t id)   /* Leonida 0x924c3 : degats eau effaces + roues */
{
    uint8_t *d = leo_eid(E_VEHDMG, id), *w = leo_eid(E_VEHWHL, id);
    if (d) ((void (*)(uint8_t *, int, int))(uintptr_t)E_FIXDMG)(d, 2, 0);
    uint8_t *wa = w ? *(uint8_t **)(w + 0xf0) : 0;
    if (!wa) return;
    uint32_t n = *(uint32_t *)(w + 0xec); if (n > 8) n = 8;
    for (uint32_t k = 0; k < n; k++) wa[k * 0x120 + 0xed] = 0;
}

static void leo_uw(const ent_t *veh)
{
    static ent_t on; static int has;
    int want = f_leo_uw && ent_ok(veh);
    if (has && (!want || leo_ne16(&on, veh))) {   /* coupe ou autre vehicule : profondeur defaut */
        arg_ent(&on); float m1 = -1.f; memcpy(g_na + 0x10, &m1, 4); ncall(N_UW_DEPTH, 3);
        has = 0;
    }
    if (!want) return;
    if (!has) { on = *veh; has = 1; arg_ent(veh); float big = 100000.f; memcpy(g_na + 0x10, &big, 4); ncall(N_UW_DEPTH, 3); }
    uint8_t *e = leo_ent(veh);
    if (!e) return;
    uint32_t id = *(uint32_t *)(e + 0x9c);
    uint8_t *d = leo_eid(E_VEHDMG, id), *s = leo_eid(E_VEHSUB, id), *w = leo_eid(E_VEHWHL, id);
    int wet = 0;
    uint8_t *wa = w ? *(uint8_t **)(w + 0xf0) : 0;
    if (wa) { uint32_t n = *(uint32_t *)(w + 0xec); if (n > 8) n = 8; for (uint32_t k = 0; k < n; k++) wet |= wa[k * 0x120 + 0xed]; }
    if (wet) leo_fix(id);
    if (d && (*(uint32_t *)(d + 0xf74) & 0x5ff)) { ((void (*)(uint8_t *, int, int))(uintptr_t)E_FIXDMG)(d, 5, 0); leo_fix(id); }
    if (s && *(float *)(s + 0x44) > 0.9724f) {
        s[0x10] &= 0xfe;
        if (d) {
            arg_ent(veh); float one = 1.f; memcpy(g_na + 0x10, &one, 4); ncall(N_UW_A, 3);
            arg_ent(veh); uint64_t t = 1; memcpy(g_na + 0x10, &t, 8); memcpy(g_na + 0x18, &t, 8); ncall(N_UW_B, 5);
        }
    }
}

static void leo_grav(const ent_t *veh)
{
    static ent_t on; static int has;
    int g = f_leo_grav;
    int want = g >= 1 && g <= 4 && ent_ok(veh);
    if (has && (!want || leo_ne16(&on, veh))) {   /* gravite d'origine (Leonida 29.4) */
        uint8_t *e = leo_ent(&on), *p = e ? leo_eid(E_VEHPHYS, *(uint32_t *)(e + 0x9c)) : 0;
        if (p) *(float *)(p + 0x438) = 29.4f;
        has = 0;
    }
    if (!want) return;
    uint8_t *e = leo_ent(veh), *p = e ? leo_eid(E_VEHPHYS, *(uint32_t *)(e + 0x9c)) : 0;
    if (!p) return;
    on = *veh; has = 1;
    *(float *)(p + 0x438) = 9.8f * LEO_GRAV_K[g];
}

static void leo_tick(void)
{
    static int idle;
    if (!f_leo_uw && !f_leo_grav) {   /* tout coupe : une derniere passe remet defauts */
        if (idle) return;
        idle = 1;
        ent_t z; memset(&z, 0, sizeof z); leo_uw(&z); leo_grav(&z); return;
    }
    idle = 0;
    ent_t ped = player_ped();
    if (!ent_ok(&ped)) return;
    ent_t veh = ped_vehicle(&ped);
    leo_uw(&veh);
    leo_grav(&veh);
}
