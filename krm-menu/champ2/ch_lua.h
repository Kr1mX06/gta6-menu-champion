/* ch_lua.h - plugins Lua, cote jeu : etat pour les scripts, ordres, affichage, page du menu.
 * La machine Lua tourne dans le chargeur : un plugin en panne s'arrete sans toucher au jeu. Rien ne coute tant qu'aucun plugin ne tourne. */
#include "ch_lbr.h"
static lb_all LB __attribute__((aligned(64)));
static u64 lb_h(const char *s) { u64 h = 0xcbf29ce484222325ull; for (; *s; s++) { u8 c = (u8)*s; if (c >= 'A' && c <= 'Z') c += 32; h = (h ^ c) * 0x100000001b3ull; } return h; }
static int lb_find(u64 l, u64 pgl, int *pg, int *ix)      /* ligne d'une page fixe par son nom, et au besoin celui de sa page */
{
    for (int p = 1; p < PG_DYN; p++) {
        const pagedef *P = &PAGES[p]; if (pgl) {
            int in = P->title && P->title[0] && lb_h(P->title) == pgl;
            for (int q = 1; q < PG_DYN && !in; q++) for (int i = 0; i < PAGES[q].n && !in; i++) { const mi *m = &PAGES[q].it[i]; in = m->t == T_PAGE && m->page == p && lb_h(m->l) == pgl; }
            if (!in) continue;
        }
        for (int i = 0; i < P->n; i++) { const mi *m = &P->it[i]; if (m->t != T_SEC && m->t != T_PAGE && m->t != T_INFO && lb_h(m->l) == l) { *pg = p; *ix = i; return 1; } }
    }
    return 0;
}
INL float lb_f(u64 a) { float f; u32 u = (u32)a; memcpy(&f, &u, 4); return f; }
static int lb_run(const lb_cmd *c, u64 *r)
{
    const u64 *a = c->a; int pg, i; if (c->n > 16) return 0;
    switch (c->op) {
    case LB_ROW: {
        if (!lb_find(a[0], a[1], &pg, &i)) return 0; const mi *m = &PAGES[pg].it[i];
        if (a[2] == LB_CROSS) { if (m->t == T_ACT || m->t == T_LACT) { if (m->fn) m->fn(m->arg); } else if (m->t == T_TOG) item_do(pg, 0, i, 0, 1); else return 0; }
        else if (!m->v) return 0;
        else if (a[2] == LB_SET) { int v = (int)(i32)(u32)a[3]; if (v < m->mn) v = m->mn; if (v > m->mx) v = m->mx; if (v != *m->v) { *m->v = v; if (m->fn && m->t != T_LACT) m->fn(v); } }
        r[0] = m->v ? (u64)(i64)*m->v : 0; return 1; }
    case LB_NAT: {
        if (c->n < 1 || a[0] < 0x6ee0000ull || a[0] >= 0x7400000ull) return 0; nN = 0;
        for (int k = 1; k < c->n; k++) if (a[k] == LB_WHO && k + 1 < c->n) { H h = a[++k] == 2 ? VEH : ME; if (!ok(h)) return 0; nA[nN++] = h.a; nA[nN++] = h.b; } else nA[nN++] = a[k];
        ncx(a[0]); r[0] = nR[0]; r[1] = nR[1]; return 1; }
    case LB_TP: { V3 p = { lb_f(a[0]), lb_f(a[1]), lb_f(a[2]) }; if (tp.st || !(f_abs(p.x) < 16000.f && f_abs(p.y) < 16000.f && p.z > -200.f && p.z < 4000.f)) return 0; tp_go(p, head_of(efwd(MEe)), a[3] == 2, a[3] ? p.z + 60.f : p.z + 2.f); return 1; }
    case LB_CAR: for (int k = 0; k < NEL(D_VEH); k++) if (D_VEH[k].k == a[0] || (D_VEH[k].t && lb_h(DT(D_VEH[k].t)) == a[0])) { a_spawn(k); return 1; } return 0;
    case LB_ROPE: if (a[3] == 2) { hk_on = g_now; return 1; } if (a[3]) { V3 p = { lb_f(a[0]), lb_f(a[1]), lb_f(a[2]) }; if (!(dist(p, MP) < 200.f)) return 0; rp_set(p); } else rp_off(); return 1;
    case LB_VEL: { V3 v = { lb_f(a[0]), lb_f(a[1]), lb_f(a[2]) }; if (!(vdot(v, v) < 22500.f)) return 0; H h = me_veh_or_ped(); if (a[3]) v = vadd(v, vel_of(h)); else if (c_toile && !drv()) tl_hold(v); vel_set(h, v); return 1; }
    case LB_BOOM: { V3 p = { lb_f(a[0]), lb_f(a[1]), lb_f(a[2]) }; if (!(dist(p, MP) < 600.f)) return 0; boom(p, (int)(a[3] % 70), .4f); return 1; }
    case LB_SND: snd((int)(a[0] % NEL(D_SND))); return 1;
    }
    return 0;
}
__attribute__((unused)) static void lua_tick(void)
{
    lb_up *U = &LB.up; lb_dn *D = &LB.dn; static u32 beat, at; static int next, was; int neuf = !was; if (!S.lbr) { U->magic = LB_MAGIC; S.lbr = &LB; }
    if (D->beat != beat) { beat = D->beat; at = g_fr; }
    if (!D->run || g_fr - at > 300) { if (was) { was = 0; next = 0; } lua_hud = 0; return; } was = 1;        /* aucun plugin, ou chargeur parti depuis 5 s */
    u32 seq = __atomic_load_n(&D->seq, __ATOMIC_ACQUIRE);
    if (seq != U->done) {                                 /* 8 ordres par image au plus */
        int n = D->ncmd > LB_NCMD ? LB_NCMD : (int)D->ncmd; for (int k = 0; k < 8 && next < n; k++, next++) { lb_res *r = &U->res[next]; r->id = D->c[next].id; r->r[0] = r->r[1] = 0; r->ok = (u32)lb_run(&D->c[next], r->r); }
        if (next >= n) { next = 0; __atomic_store_n(&U->done, seq, __ATOMIC_RELEASE); }
    }
    static u32 b0, nl; u32 ap = S.btn & ~b0 & 0x300; if (ap && !S.open && !drv()) {       /* R2 ou L2 : point vise a l'image meme de l'appui ; L2 compte dans ahit >> 8 */
        V3 c = cam_pos(), d = cam_dir(), a = vadd(c, vmul(d, .5f)), h = vadd(c, vmul(d, 120.f)); U->ahit = (u32)los(a, h, 0x13, ME, &h, 0); if (hk_have()) { h = hk_p; U->ahit = 1; } if (ap & 0x100) nl++; U->ahit = !!U->ahit | nl << 8; U->ax = h.x; U->ay = h.y; U->az = h.z; if (ap & 0x200) U->z0++;
    }
    b0 = S.btn; U->btn = S.btn; U->lx = S.lx; U->ly = S.ly; U->rx = S.rx; U->ry = S.ry; U->l2 = S.l2; U->r2 = S.r2;
    if (neuf || g_fr % 2 == 0) {
        u8 *e = drv() ? VEHe : MEe; U->px = MP.x; U->py = MP.y; U->pz = MP.z; U->head = head_of(efwd(e)) * 57.29578f; V3 rv = tl_left ? tl_r : MV; U->vx = rv.x; U->vy = rv.y; U->vz = rv.z; U->food = hg_food; U->drink = hg_drink; U->veh = drv() ? ekey(VEHe) : 0; U->us = g_now;
        if (neuf || g_fr % 6 == 0) {
            float ag = NF(N_HAG, me_veh_or_ped(), 0); U->hag = ag; U->hp = NI(N_HP, ME); U->hpmax = NI(N_MAXHP, ME); U->stars = NI(N_WGET, ME); U->hour = G32(0xe0ec6e0ull); U->min = G32(0xe0ec6e4ull); U->weap = w_cur();
            U->fl = LF_PLAYER | (drv() ? LF_VEH : 0) | (NB(0x6f5b5b0ull, ME) ? LF_DEAD : 0) | (S.open ? LF_MENU : 0) | (S.nc_flag && *S.nc_flag ? LF_NOCLIP : 0) | (ag > 2.2f ? LF_AIR : 0) | (NB(N_SWIM, ME) ? LF_SWIM : 0);
        }
    }
    __atomic_store_n(&U->frame, g_fr, __ATOMIC_RELEASE);
    lua_hud = !S.open && D->hud[__atomic_load_n(&D->cur, __ATOMIC_ACQUIRE) & 1].n;
}
static void lua_draw(void)
{
    lb_dn *D = &LB.dn;
    if (lua_hud && !S.open) { u32 c = __atomic_load_n(&D->cur, __ATOMIC_ACQUIRE) & 1, n = D->hud[c].n; if (n > LB_NHUD) n = LB_NHUD;
        for (u32 i = 0; i < n; i++) { const lb_hud *h = &D->hud[c].i[i]; if (!(h->x > -1.f && h->x < 2.f && h->y > -1.f && h->y < 2.f && h->w > 0 && h->w < 2.f && h->h > 0 && h->h < 2.f)) continue; spr(h->tex ? h->tex : 0x8b6d5bbau, h->x, h->y, h->w, h->h, h->rgba >> 24, h->rgba >> 16 & 255, h->rgba >> 8 & 255, h->rgba & 255, h->tex ? 0.f : .46f); } }
}
/* ---- page ---- */
static int lp_n(void) { u32 n = LB.dn.npl; return S.lbr && LB.dn.beat ? (int)(n > LB_NPL ? LB_NPL : n) : -1; }
static int lua_rows(void) { int n = lp_n(); return n < 0 ? 2 : n + 5 + !n; }
static void lua_row(int i, row *r, char *b)
{
    int n = lp_n(); static int on[LB_NPL]; if (n < 0) { r->t = i ? KI_ACTION : KI_SECTION; r->l = i ? "Moteur Lua absent" : "PLUGINS LUA"; return; }
    if (!i) { r->t = KI_SECTION; r->l = "PLUGINS LUA"; return; } i--;
    if (!n) { if (!i) { r->t = KI_ACTION; r->l = "Aucun plugin"; r->hint = "/data/krm/plugins"; return; } i--; }
    if (i < n) { const lb_pl *p = &LB.dn.pl[i]; on[i] = p->st == 1; r->t = KI_TOGGLE; r->l = "Plugin"; if (!g_novis) { int k = 0; for (; k < 31 && p->name[k]; k++) b[k] = p->name[k]; b[k] = 0; r->l = b; } r->v = &on[i]; r->hint = p->st == 2 ? "En panne" : ""; return; } i -= n;
    static const char *const L[] = { "OUTILS", "Relire le dossier", "Tout arrêter", "Mode d'emploi" }; r->t = i ? KI_ACTION : KI_SECTION; r->l = L[i & 3]; if (i == 3) r->hint = "LISEZMOI.txt";
}
static void lua_do(int i)
{
    int n = lp_n(); if (n < 0 || !i) return; i--; if (!n) { if (!i) { say("Mets tes fichiers .lua dans /data/krm/plugins"); return; } i--; }
    if (i < n) { LB.up.tog[i]++; say(LB.dn.pl[i].st == 1 ? "Arrêt du plugin..." : "Démarrage du plugin..."); snd(5); return; } i -= n;
    if (i == 1) { LB.up.scan++; good("Dossier relu"); } else if (i == 2) { LB.up.stop++; good("Plugins arrêtés"); } else if (i == 3) say("Il est dans /data/krm/plugins, avec 3 exemples");
}
static const char *lua_help(int i) { int n = lp_n(); i--; if (n > 0 && i >= 0 && i < n) return LB.dn.pl[i].note[0] ? LB.dn.pl[i].note : "Croix pour lancer ou arrêter."; return "Tes scripts, dans /data/krm/plugins. Une erreur arrête le plugin, pas le jeu."; }
