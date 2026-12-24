/* ch_look.h - modeles de perso, tenues, gardes du corps, animaux */
typedef struct { u64 a; u32 d, pad; } rq;                    /* requete tenue : rax, edx */
typedef struct { u64 q[8]; } z64;
typedef struct { u64 a, d; } r2;
static rq of_req(u64 key, u32 hash) { r2 r = FC(r2, 0x2ec0430ull, u64, u32)(key, hash); return (rq){ (u32)r.a ? r.a : 0, (u32)r.d, 0 }; }
static void of_load(rq *r) { static u8 z[32] __attribute__((aligned(32))); z64 s; memset(&s, 0, sizeof s); memset(z, 0, sizeof z); FC(void, 0x1d07e80ull, rq *, u64, void *, z64)(r, 0, z, s); }
static int of_ready(rq *r) { return NB(0x6fadd30ull, r->a, r->d); }
static void of_free(rq *r) { FC(void, 0x2eee7d0ull, rq *)(r); }
enum { PM_ME, PM_GUARD, PM_FOE, PM_PET, PM_ZOMB, PM_ECHO }; static int z_bad; static void z_init(H h, u64 key);   /* zombies : ch_new.h */
static void ec_init(H h); static void ec_fail(void);          /* double : ch_echo.h */
static struct { int st, t, mode, wait, tries; u64 key; rq q; V3 p; float hd; u8 has; } pm; static H pm_hero, pm_old, pm_cur; static u8 pm_c[0x400] __attribute__((aligned(64)));
static struct { H h; u8 k; } gd[24]; static int gd_n, gd_q, gd_mode; static u64 gd_key; static H gd_grp;
static int c_gn = 1, c_gwp = 2, f_ggod = 1, c_foes = 3, f_grand;
static const char *const O_GWP[] = { "Sans arme", "Pistolet", "Arme auto", "Lourde" };
static void ped_del(H h) { u8 *e = he(h); if (!e || etype(e) != 3 || e == GP(G_PL)) return; ped_kill(e); }
static H pm_dead; static int pm_dt;
static int become(H h, int spawned)
{
    H old = ME; NC(0x707c7a0ull, 0, h, 0, 0, 0); if (!nR[0]) return 0; if (!ok(pm_hero) || !he(pm_hero)) if (!same(old, pm_cur)) pm_hero = old;
    pos_set(h, pm.p, pm.hd); if (ok(pm_old) && !same(pm_old, h) && !same(pm_old, pm_hero)) { pm_dead = pm_old; pm_dt = 0; }   /* ancien corps efface 1,5 s plus tard : le jeu finit d'abord le changement */
    if (!same(old, h) && he(old)) pos_set(old, ((V3){ pm.p.x + 1.5f, pm.p.y + 1.5f, pm.p.z }), pm.hd);
    pm_old = spawned ? h : (H){ 0, 0 }; pm_cur = h; return 1;
}
static void pm_end(int bad_) { if (pm.has) of_free(&pm.q); if (pm.key) NC(0x70d6590ull, pm.key, 0); pm.st = 0; pm.has = 0; if (bad_) { bad("Personnage pas chargé"); if (pm.mode == PM_ZOMB) z_bad = 1; else if (pm.mode == PM_ECHO) ec_fail(); else gd_q = 0; } }
/* un zombie en cours de chargement laisse la place a une vraie demande */
static void pm_yield(void) { if (pm.st && pm.mode == PM_ZOMB) pm_end(0); }
static int pm_start(u64 key, int mode)
{
    if (pm.st || !key || !MEe) return 0; if (!NB(0x70d1c90ull, key, 0) || !NB(0x70d2250ull, key, 0)) { bad("Modèle absent du jeu"); return 0; }
    memset(&pm, 0, sizeof pm); pm.key = key; pm.mode = mode; pm.st = 1; V3 f = efwd(MEe); pm.hd = head_of(f); pm.p = MP; NC(0x70d1e10ull, key, 0); return 1;
}
static int ps_on;   /* Possession : ch_poss.h */
static void a_model(int i)
{
    if (ps_on) { bad("Reviens d'abord dans ton corps"); return; } if (drv()) { bad("Descends d'abord du véhicule"); return; } u64 k = D_MODEL[i].k; if (ekey(MEe) == k) { say("C'est déjà toi"); return; }
    if (ok(pm_hero) && he(pm_hero) && ekey(he(pm_hero)) == k) { pm.p = MP; pm.hd = head_of(efwd(MEe)); if (become(pm_hero, 0)) good("Te revoilà"); return; }
    H p = NH(N_PARTNER); u8 *e = he(p); if (e && ekey(e) == k) { pm.p = MP; pm.hd = head_of(efwd(MEe)); if (become(p, 0)) good("Changement fait"); return; }
    pm_yield(); if (pm_start(k, PM_ME)) say("Chargement du personnage...");
}
static void a_hero(int a) { (void)a; if (ps_on) { bad("Reviens d'abord dans ton corps"); return; } if (!ok(pm_hero) || !he(pm_hero) || same(pm_hero, ME)) { say("Tu es déjà ton personnage"); return; } if (drv()) { bad("Descends d'abord du véhicule"); return; } pm.p = MP; pm.hd = head_of(efwd(MEe)); if (become(pm_hero, 0)) { good("Te revoilà"); pm_hero = (H){ 0, 0 }; } }
static void guard_init(H h, int mode)
{
    static const u32 LO[4] = { 0, 0x07f64b53u, 0x037fd086u, 0x07ec6102u };
    if (mode != PM_PET && c_gwp) NC(0x717a0b0ull, h, LO[c_gwp], 0x66532ddu);
    if (mode == PM_FOE) { NC(0x6f2fda0ull, h, 46, 1); NC(0x6f2fda0ull, h, 5, 1); NC(N_SREL, h, GRP_RIOT); NC(N_ATTACK, h, ME, 0, 0, ~0ull, 0); }
    else if (mode == PM_GUARD) {
        if (!ok(gd_grp)) { gd_grp = NH(0x703dc40ull, ME); }           /* groupe du joueur, comme la 0.7 */
        NC(N_SREL, h, (u32)NI(N_GREL, ME)); if (ok(gd_grp)) NC(0x7045990ull, h, gd_grp); NC(0x6f2fda0ull, h, 46, 1); NC(0x6f2fda0ull, h, 5, 1); NC(0x703b740ull, h, 75); if (f_ggod) NC(N_INV, h, 1);
    }
    if (gd_n < NEL(gd)) { gd[gd_n].h = h; gd[gd_n++].k = (u8)mode; }
}
static void a_guard(int a) { pm_yield(); if (pm.st || gd_q) { bad("Attends les précédents"); return; } gd_mode = a; gd_q = a == PM_GUARD ? c_gn : a == PM_FOE ? c_foes : 1; if (a == PM_FOE) gd_key = D_MODEL[819 + rnd() % 62].k; else if (a == PM_GUARD && !gd_key) gd_key = ekey(MEe); say("Ils arrivent..."); }
static void a_gmodel(int i) { gd_key = D_MODEL[i].k; good("Modèle choisi pour les gardes"); }
static void a_pet(int i) { pm_yield(); if (pm.st || gd_q) { bad("Attends le précédent"); return; } gd_mode = PM_PET; gd_q = 1; gd_key = D_MODEL[i].k; say("Il arrive..."); }
static void a_gdel(int a) { (void)a; for (int i = 0; i < gd_n; i++) ped_del(gd[i].h); gd_n = 0; gd_q = 0; good("Tout le monde est parti"); }
static void a_gdel1(int a) { (void)a; while (gd_n) { H h = gd[--gd_n].h; if (he(h)) { ped_del(h); good("Le dernier arrivé est parti"); return; } } bad("Personne à renvoyer"); }
static void a_gcall(int a) { (void)a; int n = 0; for (int i = 0; i < gd_n; i++) if (gd[i].k == PM_GUARD && he(gd[i].h)) { V3 p = MP; p.x += rndf(-2.5f, 2.5f); p.y += rndf(-2.5f, 2.5f); pos_set(gd[i].h, p, 0); n++; } if (n) good("Tes gardes sont là"); else bad("Aucun garde"); }
static void a_gcar(int a) { (void)a; VNEED int s = 0, n = 0; for (int i = 0; i < gd_n && s < 6; i++) if (gd[i].k == PM_GUARD && he(gd[i].h)) { while (s < 6 && !NB(0x7197c60ull, VEH, s)) s++; if (s < 6) { NC(N_INTOVEH, gd[i].h, VEH, s++); n++; } } if (n) good("Ils montent"); else bad("Aucun garde ou plus de place"); }
static void pm_tick(void)
{
    if (ok(pm_dead) && ++pm_dt > 90) { if (!same(pm_dead, ME) && !same(pm_dead, pm_hero) && !same(pm_dead, pm_cur)) ped_del(pm_dead); pm_dead = (H){ 0, 0 }; }
    if (EVERY(90) && gd_n) { int k = 0; for (int i = 0; i < gd_n; i++) if (he(gd[i].h)) gd[k++] = gd[i]; gd_n = k; }
    if (gd_q > 0 && !pm.st) { if (gd_n >= NEL(gd) || !pm_start(f_grand && gd_mode == PM_GUARD ? D_MODEL[652 + rnd() % 1012].k : gd_key, gd_mode)) { gd_q = 0; if (gd_n >= NEL(gd)) bad("24 au maximum"); } else { V3 f = efwd(MEe); float an = rndf(-.9f, .9f), r = gd_mode == PM_FOE ? 24.f : 3.f; pm.p = vadd(MP, ((V3){ f.x * r + f_sin(an) * 3.f, f.y * r + f_cos(an) * 3.f, 0 })); if (pm.st) gd_q--; } }
    if (!pm.st) return;
    if (pm.st == 1) { if (NB(0x70d0cd0ull, pm.key, 0)) { pm.q = of_req(pm.key, 0); if (!pm.q.a) { pm_end(1); return; } of_load(&pm.q); pm.has = 1; pm.st = 2; pm.t = 0; } else if (++pm.t > 300) pm_end(1); else if (pm.t % 30 == 0) NC(0x70d1e10ull, pm.key, 0); return; }
    if (pm.st == 2) { if (of_ready(&pm.q)) { pm.st = 3; pm.t = 0; } else if (++pm.t > 300) pm_end(1); return; }
    u32 n = G32(0xe961804ull), g = 0x3fffff; if (n) { u64 b = (pm.key % n) * 0x58; u64 *ks = *(u64 **)(uintptr_t)(0xe961810ull + b); u32 *vs_ = *(u32 **)(uintptr_t)(0xe961820ull + b), c = G32(0xe96180cull + b); if (ks && vs_) for (u32 i = 0; i < c; i++) if (ks[i] == pm.key) { g = vs_[i] & 0x3fffff; u32 *av = *(u32 **)(uintptr_t)(0xe961830ull + b), ac = G32(0xe96182cull + b); for (u32 k = 0; av && k < ac; k++) if ((av[k] & 0x3fffff) == g) g = 0x3fffff; break; } }
    if (g == 0x3fffff || !g) { if (++pm.t > 60) pm_end(1); return; }
    u8 *c = pm_c, *pl = GP(G_PL); if (!pl) return; memset(c, 0, 0x400);
    *(u16 *)c = 1; *(u32 *)(c + 4) = 7; *(u16 *)(c + 8) = 6; *(u32 *)(c + 0xc) = g; memcpy(c + 0x10, pl + 0x40, 16); memcpy(c + 0x20, pl + 0x50, 32);
    *(float *)(c + 0x40) = pm.p.x + (pm.mode == PM_ME ? 1.5f : 0.f); *(float *)(c + 0x44) = pm.p.y; *(float *)(c + 0x48) = pm.p.z; *(u32 *)(c + 0x4c) = 0; *(u64 *)(c + 0x54) = pm.q.a; *(u32 *)(c + 0x5c) = pm.q.d; c[0x60] = 0; c[0x64] = 1; c[0x69] = 1;
    *(u64 *)(c + 0x78) = 0xdffffffffull; *(u32 *)(c + 0xa4) = 0x10; *(u32 *)(c + 0x10c) = 0x1ffff; *(u64 *)(c + 0x128) = 0xffffffff0001ffffull; *(u32 *)(c + 0x15c) = 0x1ffff; *(u32 *)(c + 0x164) = 0x1ffff; *(u32 *)(c + 0x168) = 0xffffffffu;
    u8 *e = FC(u8 *, 0x57a8970ull, void *)(c); if (e) FC(void, 0x23cd9a0ull, u8 *, int, int)(e, 0, 0); if (*(u64 *)(c + 0x130)) FC(void, 0x1c32910ull, u64, void *)(*(u64 *)(c + 0x130), c + 0x130);
    u64 ob = *(u64 *)(c + 0x110); if (ob >= 0x100001 && !(ob >> 39)) (*(void (**)(u64))(*(u64 *)ob + 0x10))(ob);
    if (!e) { if (++pm.tries >= 10) pm_end(1); return; }
    H h = eh(e); int m = pm.mode; u64 mk = pm.key; V3 kp = pm.p; float kh = pm.hd; pm_end(0); pm.p = kp; pm.hd = kh;
    if (m == PM_ME) { if (become(h, 1)) good("Tu as changé de peau"); else { ped_del(h); bad("Changement refusé"); } } else if (m == PM_ZOMB) z_init(h, mk); else if (m == PM_ECHO) ec_init(h); else { guard_init(h, m); snd(3); }
}
/* tenues du modele courant (table du jeu) */
static struct { u32 h; int t; } of_l[MAXR]; static int of_n, of_st, of_t; static rq of_q; static H of_ped; static u32 of_cur;
static int of_name(u32 h) { int lo = 0, hi = NEL(D_OUTF) - 1; while (lo <= hi) { int m = (lo + hi) >> 1; if (D_OUTF[m].h == h) return (int)D_OUTF[m].t; if (D_OUTF[m].h < h) lo = m + 1; else hi = m - 1; } return -1; }
static void of_scan(void)
{
    of_n = 0; u8 *T = GP(0xb50c730ull), *m = MEe ? *(u8 **)(MEe + 0x20) : 0; if (!T || !m) return; u32 cap = *(u32 *)T, k = *(u32 *)(m + 0x68); u8 *a = *(u8 **)(T + 8); if (!a || !cap || (cap & (cap - 1)) || cap > 0x100000) return;
    for (u32 i = k & (cap - 1), c = 0; c < cap; c++, i = (i + 1) & (cap - 1)) { u8 *s = a + i * 24; if (!*(u64 *)s && !*(u64 *)(s + 16)) return; if (*(u32 *)s != k) continue; u32 n = *(u32 *)(s + 0xc); u8 *it = *(u8 **)(s + 0x10); for (u32 j = 0; it && j < n && of_n < NEL(of_l); j++) { of_l[of_n].h = *(u32 *)(it + j * 32); of_l[of_n].t = of_name(of_l[of_n].h); of_n++; } break; }
    int w = 0; for (int i = 0; i < of_n; i++) if (of_l[i].t >= 0) { __typeof__(of_l[0]) x = of_l[i]; for (int j = i; j > w; j--) of_l[j] = of_l[j - 1]; of_l[w++] = x; }   /* nommees d'abord */
}
static void a_outfit(int i) { if (i >= of_n || of_st) return; of_cur = of_l[i].h; of_ped = ME; of_q = of_req(ekey(MEe), of_cur); if (!of_q.a) { bad("Tenue refusée"); return; } of_load(&of_q); of_st = 1; of_t = 0; say("Tenue en route..."); }
static void a_ofrand(int a) { (void)a; of_scan(); if (of_n) a_outfit((int)(rnd() % (u32)of_n)); else bad("Pas de tenue pour ce modèle"); }
static void of_tick(void) { if (!of_st) return; if (of_ready(&of_q)) { if (he(of_ped)) NC(0x6facbf0ull, of_ped, of_q.a, of_q.d, 0); of_free(&of_q); of_st = 0; good("Tenue mise"); } else if (++of_t > 300) { of_free(&of_q); of_st = 0; bad("Tenue pas chargée"); } }
