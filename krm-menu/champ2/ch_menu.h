/* ch_menu.h - moteur du menu Champions C : pages, navigation, favoris, vue pour le dessin (krm_glass2.h).
 * Tout tourne dans le thread script (pas de course avec les fonctions) ; le thread dessin lit une vue double tampon. */
enum { KI_ACTION, KI_TOGGLE, KI_SLIDER, KI_LIST, KI_PAGE, KI_SECTION };
typedef struct {                 /* == krm_item de krm_ui.h (taille verifiee cote runtime) */
    u8 type; const char *label, *icon; int *val; int min, max; const char *const *opts; const char *hint; int page; void (*act)(int); int id;
} ch_item;
typedef struct { u32 t; u16 s, n; } ch_cls;
typedef struct { u64 k; u32 h, t; u8 c, f; } ch_vehd;
typedef struct { u32 h, lh, pre, t; u8 f; } ch_weapd;
typedef struct { float x, y, z, h; u32 t; } ch_place;
typedef struct { u64 k; u32 t; } ch_model;
typedef struct { u32 h, t; } ch_ht;
typedef struct { u32 cls; u16 lst, stp, off, two; } ch_hf;
#include "ch_data.h"
#define NEL(a) ((int)(sizeof(a) / sizeof((a)[0])))
#define DT(o) (D_T + (o))

#include "ch_api.h"
__attribute__((section(".imp"), used)) ch_state S = { .magic = CH2_MAGIC };

/* ---- description des pages ---- */
enum { T_SEC, T_PAGE, T_TOG, T_SLI, T_LIST, T_LACT, T_ACT, T_INFO };
typedef struct mi { u8 t; i16 page; int arg; const char *l; int *v; int mn, mx, st; const char *const *o; void (*fn)(int); const char *help; } mi;
#define SEC(l) { T_SEC, 0, 0, l }
#define PG(l, p, h) { T_PAGE, p, 0, l, .help = h }
#define PGA(l, p, a, h) { T_PAGE, p, a, l, .help = h }
#define TG(l, var, h) { T_TOG, 0, 0, l, &(var), 0, 1, 1, .help = h }
#define SL(l, var, a, b, s, h) { T_SLI, 0, 0, l, &(var), a, b, s, .help = h }
#define SLF(l, var, a, b, s, f, h) { T_SLI, 0, 0, l, &(var), a, b, s, .fn = f, .help = h }
#define LI(l, var, op, h) { T_LIST, 0, 0, l, &(var), 0, NEL(op) - 1, 1, op, .help = h }
#define LIF(l, var, op, f, h) { T_LIST, 0, 0, l, &(var), 0, NEL(op) - 1, 1, op, f, h }
#define LA(l, var, op, f, a, h) { T_LACT, 0, a, l, &(var), 0, NEL(op) - 1, 1, op, f, h }
#define AC(l, f, a, h) { T_ACT, 0, a, l, .fn = f, .help = h }
#define IN(l, buf) { T_INFO, 0, 0, l, .o = (const char *const *)(buf) }

typedef struct { const char *title; const mi *it; int n; int ext; } pagedef;   /* ext : -1 aucun, sinon groupe ajoute a la fin */
/* pages calculees */
typedef struct { u8 t; const char *l, *hint; int page, arg; int *v; int mn, mx; } row;
static int dyn_n(int pg, int arg);                       /* < 0 = page fixe */
static void dyn_row(int pg, int arg, int i, row *r, char *buf);
static void dyn_do(int pg, int arg, int i, int dir);     /* dir 0 = croix, +-1 */
static const char *dyn_help(int pg, int arg);
static void page_enter(int pg, int arg);
static int no_fav(int pg);                               /* liste qui change avec le perso ou le vehicule */
extern const pagedef PAGES[];

#define MAXR 420
#define VIS 10
typedef struct { i16 pg; int arg; int sel, top; char title[40]; } lvl;
static lvl g_st[8]; static int g_sp, g_cat;
static ch_item g_rows[2][MAXR]; static int g_vals[2][MAXR]; static char g_buf[2][VIS + 2][72];
static ch_viewd g_vw[2]; static volatile u32 g_front;
static u64 g_now;                 /* us */
static int g_novis;               /* ligne hors ecran : pas besoin de son nom */
static char g_note[96]; static u64 g_note_t;
static int c_theme, c_rain, c_sound = 1, c_fgkeep, c_film = 1, c_head; enum { N_THEME = 6 };

static void snd(int i) { if (c_sound) FC(void, 0x2312970ull, u64, u32, u32, u64, u64, float)(0xd12ad40ull, D_SND[i], 0xc39b8368u, 0, 0, -100.f); }
static void say(const char *s) { scpy(g_note, sizeof g_note, s); g_note_t = g_now + 2800000; }
static void good(const char *s) { say(s); snd(3); }
static void bad(const char *s) { say(s); snd(6); }

/* favoris (session) */
typedef struct { i16 pg; i16 i; int arg; } fav; static fav g_fav[24]; static int g_nfav;
#define PG_FAV 0                 /* page 0 = favoris */
static int fav_find(int pg, int arg, int i) { for (int k = 0; k < g_nfav; k++) if (g_fav[k].pg == pg && g_fav[k].arg == arg && g_fav[k].i == i) return k; return -1; }

static int ext_n(int g) { int n = g >= 0 && S.ext_n ? S.ext_n(g) : 0; return n < 0 ? 0 : n > 64 ? 64 : n; }
static int page_n(int pg, int arg)
{
    if (pg == PG_FAV) return g_nfav ? g_nfav : 1;
    int n = dyn_n(pg, arg);
    if (n >= 0) return n > MAXR ? MAXR : n;
    return PAGES[pg].n + ext_n(PAGES[pg].ext);
}
static void row_of(int pg, int arg, int i, row *r, char *buf, const char **help)
{
    memset(r, 0, sizeof *r); if (help) *help = 0;
    if (pg == PG_FAV) {
        if (!g_nfav) { r->t = KI_ACTION; r->l = "Aucun favori"; if (help) *help = "Appuie sur carré sur une ligne du menu pour la garder ici."; return; }
        fav f = g_fav[i]; if (f.pg != PG_FAV) row_of(f.pg, f.arg, f.i, r, buf, help); return;
    }
    if (dyn_n(pg, arg) >= 0) { dyn_row(pg, arg, i, r, buf); if (help) *help = dyn_help(pg, arg); return; }
    const pagedef *P = &PAGES[pg];
    if (i >= P->n) {                                    /* items du runtime (format Champions 64 octets) */
        u8 it[64] __attribute__((aligned(16))); memset(it, 0, sizeof it);
        if (!S.ext_get || !S.ext_get(P->ext, i - P->n, it)) { r->t = KI_SECTION; r->l = ""; return; }
        static const u8 MAP[7] = { KI_ACTION, KI_PAGE, KI_TOGGLE, KI_SLIDER, KI_LIST, KI_SLIDER, KI_SECTION };
        r->t = it[0] < 7 ? MAP[it[0]] : KI_ACTION;
        r->l = *(const char **)(it + 8); r->v = *(int **)(it + 0x10);
        r->mn = *(int *)(it + 0x18); r->mx = *(int *)(it + 0x1c); r->hint = 0; r->arg = *(int *)(it + 0x20);
        *(const void **)buf = *(const void **)(it + 0x28);   /* opts, recupere par l'appelant */
        r->page = -2;
        if (r->t == KI_LIST && !*(void **)(it + 0x28)) r->t = KI_SLIDER;
        if (r->t == KI_TOGGLE && !r->v) r->t = KI_ACTION;
        if ((r->t == KI_SLIDER || r->t == KI_LIST) && (!r->v || r->mx < r->mn)) r->t = KI_ACTION;
        return;
    }
    const mi *m = &P->it[i];
    static const u8 MT[] = { KI_SECTION, KI_PAGE, KI_TOGGLE, KI_SLIDER, KI_LIST, KI_LIST, KI_ACTION, KI_ACTION };
    r->t = MT[m->t]; r->l = m->l; r->v = m->v; r->mn = m->mn; r->mx = m->mx; r->page = m->t == T_PAGE ? m->page : -1; r->arg = m->arg;
    if (m->t == T_INFO) r->hint = (const char *)m->o;
    if (help) *help = m->help;
}
static int is_sec(int pg, int arg, int i) { row r; char b[72]; row_of(pg, arg, i, &r, b, 0); return r.t == KI_SECTION; }

static void lvl_fix(lvl *L, int dir)
{
    int n = page_n(L->pg, L->arg);
    if (n <= 0) { L->sel = L->top = 0; return; }
    if (L->sel >= n) L->sel = n - 1;
    if (L->sel < 0) L->sel = 0;
    for (int k = 0; k < n && is_sec(L->pg, L->arg, L->sel); k++) L->sel = (L->sel + dir + n) % n;
    if (L->sel < L->top) L->top = L->sel;
    if (L->sel >= L->top + VIS) L->top = L->sel - VIS + 1;
    if (L->top > n - VIS) L->top = n > VIS ? n - VIS : 0;
    if (L->top > 0 && L->sel - (L->top - 1) < VIS && is_sec(L->pg, L->arg, L->top - 1)) L->top--;
}
static void go_page(int pg, int arg, const char *title)
{
    if (g_sp >= 7) return;
    page_enter(pg, arg);
    lvl *L = &g_st[++g_sp]; memset(L, 0, sizeof *L);
    L->pg = (i16)pg; L->arg = arg; scpy(L->title, sizeof L->title, title ? title : "");
    lvl_fix(L, 1);
}
#define NCAT 10
extern const i16 CATPAGE[NCAT]; extern const char *const CATNAME[NCAT];
static lvl g_root[NCAT];
static void go_cat(int c)
{
    g_root[g_cat] = g_st[0]; g_cat = (c + NCAT) % NCAT; g_sp = 0;
    g_st[0] = g_root[g_cat]; g_st[0].pg = CATPAGE[g_cat]; page_enter(CATPAGE[g_cat], 0); lvl_fix(&g_st[0], 1);
}

/* croix (dir 0) ou gauche/droite (dir +-1, step multiplicateur) */
static H ME;
static void item_do(int pg, int arg, int i, int dir, int fast)
{
    if (!ok(ME)) return;                                 /* pas de joueur (chargement) : rien */
    if (pg == PG_FAV) { if (i < g_nfav) { fav f = g_fav[i]; if (f.pg != PG_FAV) item_do(f.pg, f.arg, f.i, dir, fast); } return; }
    row r; char b[72] = { 0 }; row_of(pg, arg, i, &r, b, 0);
    if (r.t == KI_SECTION) return;
    { static u32 na; S.act = ++na << 24 | (u32)(pg & 255) << 16 | (u32)(arg & 255) << 8 | (u32)(i & 255); }
    if (dyn_n(pg, arg) >= 0) {
        if (r.t == KI_PAGE) { if (!dir) { snd(3); go_page(r.page, r.arg, r.l); } return; }
        dyn_do(pg, arg, i, dir); return;
    }
    if (r.t == KI_PAGE && r.page >= 0) { if (!dir) { snd(3); go_page(r.page, r.arg, r.l); } return; }
    int st = 1; void (*fn)(int) = 0; int lact = 0;
    if (r.page == -2) { st = r.arg > 0 ? r.arg : 1; }
    else { const mi *m = &PAGES[pg].it[i]; st = m->st ? m->st : 1; fn = m->fn; lact = m->t == T_LACT; if (m->t == T_INFO) return; }
    switch (r.t) {
    case KI_TOGGLE: if (dir) return; *r.v = !*r.v; snd(5); if (fn) fn(*r.v); return;
    case KI_SLIDER: case KI_LIST:
        if (!dir) { if (lact && fn) { fn(r.arg); return; } if (r.t == KI_SLIDER) return; dir = 1; }
        {
            int v = *r.v + dir * st * (r.t == KI_SLIDER ? fast : 1);
            if (r.t == KI_LIST) { if (v > r.mx) v = r.mn; if (v < r.mn) v = r.mx; }
            else { if (v > r.mx) v = r.mx; if (v < r.mn) v = r.mn; }
            if (v != *r.v) { *r.v = v; snd(5); if (fn && !lact) fn(v); }
        }
        return;
    default: if (!dir && fn) fn(r.arg); else if (!dir && r.page == -2 && r.v) *r.v ^= 1; return;
    }
}

/* ---- navigation ---- */
static u32 g_nprev; static u64 g_rep; static int g_repn; static volatile u32 g_edge; static volatile int g_reqtog;
static u32 g_vu[32], g_tg, g_tour = 8;     /* dernier tour ou chaque touche a ete vue tenue ; dernier tour ou L1 + Droite a servi */
static void menu_input(void)
{
    u32 ed = __atomic_exchange_n(&g_edge, 0, __ATOMIC_ACQ_REL), b = S.btn; g_tour++;
    /* ceinture : 1 appui = 1 action. une touche vue au tour precedent est encore tenue, meme si la manette semble l'avoir lachee entre deux lectures (26/12 : menu x10) */
    { u32 v = ed | b, neuf = 0; for (int i = 0; i < 32; i++) if (v >> i & 1) { if (g_tour - g_vu[i] > 1) neuf |= 1u << i; g_vu[i] = g_tour; } ed &= neuf; b = v; g_nprev |= v & ~neuf; }
    if (__atomic_exchange_n(&g_reqtog, 0, __ATOMIC_ACQ_REL)) {
        if (g_tg && g_tour - g_tg < 3) { g_tg = g_tour; return; } g_tg = g_tour;
        S.open ^= 1; snd(3); ed = 0; g_nprev = b;
        if (S.open) { if (!g_st[0].pg) { g_st[0].pg = CATPAGE[g_cat]; } page_enter(g_st[g_sp].pg, g_st[g_sp].arg); lvl_fix(&g_st[g_sp], 1); }
        return;
    }
    if (!S.open) return;
    lvl *L = &g_st[g_sp];
    u32 dp = b & 0xf0, pr = ed | (b & ~g_nprev); g_nprev = b;
    int fast = 1; u32 act = pr;
    if (pr & 0xf0) { g_rep = g_now + 330000; g_repn = 0; }
    else if (dp && g_now >= g_rep) { act |= dp; g_repn++; g_rep = g_now + (g_repn > 24 ? 28000 : g_repn > 8 ? 50000 : 85000); }
    if (dp && g_repn > 60) fast = 5; else if (dp && g_repn > 30) fast = 2;
    int n = page_n(L->pg, L->arg);
    if (act & 0x10) { L->sel = L->sel > 0 ? L->sel - 1 : (pr & 0x10) ? n - 1 : 0; lvl_fix(L, L->sel || (pr & 0x10) ? -1 : 1); snd(5); }
    if (act & 0x40) { L->sel = L->sel + 1 < n ? L->sel + 1 : (pr & 0x40) ? 0 : n - 1; lvl_fix(L, L->sel == n - 1 && !(pr & 0x40) ? -1 : 1); snd(5); }
    if (pr & 0x400) { snd(5); go_cat(g_cat - 1); return; }
    if (pr & 0x800) { snd(5); go_cat(g_cat + 1); return; }
    if ((act & 0x80) && n) item_do(L->pg, L->arg, L->sel, -1, fast);
    if ((act & 0x20) && n && !(b & 0x400)) item_do(L->pg, L->arg, L->sel, 1, fast);
    if ((pr & 0x4000) && n) item_do(L->pg, L->arg, L->sel, 0, 1);
    if (pr & 0x8000) {
        int k = L->pg == PG_FAV ? (L->sel < g_nfav ? L->sel : -1) : fav_find(L->pg, L->arg, L->sel);
        if (k >= 0) { for (; k + 1 < g_nfav; k++) g_fav[k] = g_fav[k + 1]; g_nfav--; good("Retiré des favoris"); lvl_fix(L, -1); }
        else if (no_fav(L->pg)) bad("Pas de favori sur cette liste");
        else if (L->pg != PG_FAV && g_nfav < NEL(g_fav)) { g_fav[g_nfav++] = (fav){ L->pg, (i16)L->sel, L->arg }; good("Ajouté aux favoris (Réglages)"); }
    }
    if (pr & 0x2000) { snd(5); if (g_sp > 0) g_sp--; else S.open = 0; }
}

/* ---- vue ---- */
static const u8 CATICON[NCAT];
static int g_stars_ui; static char g_status[24];
static int ht_find(const ch_ht *t, int n, u32 h) { int lo = 0, hi = n - 1; while (lo <= hi) { int m = (lo + hi) >> 1; if (t[m].h == h) return (int)t[m].t; if (t[m].h < h) lo = m + 1; else hi = m - 1; } return -1; }
#include "ch_fr.h"
static void view_build(void)
{
    int k = (int)(g_front ^ 1); ch_viewd *V = &g_vw[k];
    memset(V, 0, sizeof *V);
    V->open = (int)S.open; S.fgkeep = (u32)c_fgkeep; S.film_off = (u32)!c_film | (u32)c_head << 8;
    { static int lu; if (!lu) { lu = 1; u32 p = S.pref; if (p >> 16 == 1) { if ((p & 255) < N_THEME) c_theme = (int)(p & 255); c_head = (int)(p >> 8 & 3); } } S.pref = 1u << 16 | (u32)c_head << 8 | (u32)c_theme; }   /* gardes par le chargeur */
    V->theme = c_theme;
    V->hour = (float)(i32)G32(0xe0ec6e0) + (float)(i32)G32(0xe0ec6e4) / 60.f;
    if (V->open) {
        lvl *L = &g_st[g_sp]; lvl_fix(L, 1);
        int n = page_n(L->pg, L->arg); g_frn = 0;
        for (int i = 0; i < n; i++) {
            ch_item *it = &g_rows[k][i]; memset(it, 0, sizeof *it);
            int vis = i - L->top; char tmp[72]; char *b = vis >= 0 && vis < VIS ? g_buf[k][vis] : tmp; b[0] = 0;
            row r; const char *h; g_novis = b == tmp; row_of(L->pg, L->arg, i, &r, b, &h); g_novis = 0;
            it->type = r.t; it->label = b == tmp || !r.l ? "" : r.l; it->hint = b == tmp || !r.hint ? "" : r.hint; it->min = r.mn; it->max = r.mx;
            int pg = L->pg, ii = i; if (pg == PG_FAV && g_nfav) { pg = g_fav[i].pg; ii = g_fav[i].i; }
            const char *const *xo = r.page == -2 ? *(const char *const **)b : 0;
            if (r.page != -2 && r.t == KI_LIST && r.v && pg != PG_FAV && dyn_n(pg, 0) < 0) it->opts = PAGES[pg].it[ii].o;
            int v = r.v ? *(volatile int *)r.v : 0;
            if (r.t == KI_SLIDER || r.t == KI_LIST) v = v < r.mn ? r.mn : v > r.mx ? r.mx : v;
            if (r.page == -2 && b != tmp) {                  /* lignes du runtime : affichees en francais */
                it->label = fr_lab(k, vis, r.l);
                if (xo) it->opts = r.t == KI_LIST ? fr_opts(k, vis, xo, v - r.mn, r.mx - r.mn + 1) : xo;
            } else if (xo) it->opts = xo;
            g_vals[k][i] = v; it->val = r.v || r.t == KI_TOGGLE ? &g_vals[k][i] : 0;
            if (i == L->sel) V->help = h && h[0] ? h : "Croix valider   Rond retour   L1 / R1 catégorie   Carré favori";
        }
        V->n = n; V->sel = L->sel; V->top = L->top; V->it = g_rows[k];
        V->ncat = NCAT; V->cat = g_cat; V->icons = CATICON; V->cat_name = CATNAME[g_cat]; V->crumb = g_sp ? L->title : 0;
        V->stars = g_stars_ui; V->status = g_status; V->rain = c_rain;
        if (g_now < g_note_t) V->note = g_note;
    }
    __atomic_store_n(&g_front, (u32)k, __ATOMIC_RELEASE);
}
__attribute__((used)) const ch_viewd *ch_view(void) { return &g_vw[__atomic_load_n(&g_front, __ATOMIC_ACQUIRE)]; }

/* ---- manette (thread jeu) ---- */
static volatile int tl_seul;     /* lectures manette encore reservees a Toile : renouvele par tl_arme, s'eteint seul (pause, plugin arrete, voiture) */
static volatile int bk_req, bk_on;   /* banc : 1 = L1 + Bas (s'asseoir, puis dossier), 2 = rond (se lever) ; assis */
__attribute__((used)) int ch_pad(int h, void *data)
{
    int rc = S.real_pad ? S.real_pad(h, data) : -1;
    if (rc || !data) return rc;
    u8 *d = data; u32 b = *(volatile u32 *)data; static struct { int h; u32 prev, eat; } pd[4]; static int np, act = -1;
    if (b & 0x80000000u) return rc;                      /* intercepte par le systeme */
    /* une memoire par manette : avec 2 profils ouverts le jeu lit 2 manettes a chaque image, et une seule memoire faisait un nouvel appui a chaque image */
    int i = 0; while (i < np && pd[i].h != h) i++; if (i == np) { if (np < 4) np++; else i = 3; pd[i].h = h; pd[i].prev = pd[i].eat = 0; }
    u32 pr = b & ~pd[i].prev, eat = pd[i].eat; pd[i].prev = b;
    if (act != i && (pr || act < 0)) act = i;            /* le menu suit la derniere manette ou on a appuye */
    if (act != i) { eat &= b; pd[i].eat = eat; if (eat) *(volatile u32 *)data = b & ~eat; return rc; }
    S.lx = d[4]; S.ly = d[5]; S.rx = d[6]; S.ry = d[7]; S.l2 = d[8]; S.r2 = d[9]; S.btn = b;
    if ((b & 0x420) == 0x420 && (pr & 0x420)) { g_reqtog = 1; eat |= 0x420; }
    else if (!S.open && tl_seul <= 0 && (b & 0x440) == 0x440 && (pr & 0x440)) { bk_req = 1; eat |= 0x440; }
    else if (S.open) __atomic_or_fetch(&g_edge, pr, __ATOMIC_ACQ_REL);
    /* menu ouvert : croix directionnelle, L1/R1, croix, rond, carre pour le menu ; sticks, L2/R2, triangle restent au jeu */
    if (S.open) eat |= b & 0xecf0u;
    else if (bk_on) { if (pr & 0x2000) bk_req = 2; eat |= b & 0xe000u; }      /* assis : rond, croix, carre ne vont pas au jeu */
    int tp = tl_seul > 0; if (tp) { tl_seul--; eat |= b & 0x700u; }      /* Toile active : L1, L2, R2 sont a elle, le jeu ne vise pas, ne tire pas, n'ouvre pas la roue */
    eat &= b; pd[i].eat = eat;                           /* apres fermeture : touches cachees jusqu'au relachement */
    if (tp || eat & 0x100u) d[8] = 0; if (tp || eat & 0x200u) d[9] = 0;
    if (S.open || eat) *(volatile u32 *)data = b & ~(eat | (S.open ? 0xecf0u : 0));
    return rc;
}
