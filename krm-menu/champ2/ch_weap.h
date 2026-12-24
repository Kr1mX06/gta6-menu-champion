/* ch_weap.h - armes : donner, munitions, balles speciales */
static int f_winf, f_wnr, c_wexp, f_w1, f_wrap, f_wtp, f_wcar, c_wcar, f_wx10, f_wgrav, f_wfreeze, f_wbolt, f_wstrike, f_wfw, f_wpush;
static const char *const O_EXP[] = { "Non", "Grenade", "Bombe collante", "Molotov", "Gros feu", "Super carburant", "Voiture", "Avion", "Pompe essence", "Train", "Citerne", "Camion", "Hélico", "Bateau", "Roquette", "Torpille", "Dynamite", "Pile dynamite", "Foudre", "Feu d'artifice", "Bonbonne gaz", "Lanterne", "Fumée", "Lacrymo", "Vapeur", "Lance-flammes", "Jet d'eau", "Extincteur", "Fiente" };
static const char *const O_WCAR[] = { "Au hasard", "Bus", "Moto", "Avion", "Bateau" };
static int okp(const u8 *p) { u64 v = (u64)(uintptr_t)p; return v >= 0x10000 && v < 0x800000000000ull && !(v & 7); }
static u8 *g_winv; static u32 g_winvid;
static void cb_noop(void) { }
static void cb_rest(void) { if (g_winv) *(u32 *)(g_winv + 8) = g_winvid; }
static u8 *inv_of(void) { u8 *p = GP(G_PL); return p ? FC(u8 *, 0x1edff60ull, u32)(eid(p)) : 0; }
static int wpn_give(u32 hash)
{
    static u8 cb[0x1e0] __attribute__((aligned(32))); u8 *p = GP(G_PL), *q = inv_of(); if (!q || !*(u8 **)(q + 0x18)) return 0;
    u8 *in = *(u8 **)(q + 0x18); u32 id = *(u32 *)(in + 8), out = 0; void *r = FC(void *, 0x1edcdb0ull, u64, u32)(*(u64 *)in, id); memset(cb, 0, sizeof cb);
    typedef void (*gv)(u32 *, u8 *, u32, u32, int, int, u8 *, u8 *, u8 *); gv G = (gv)0x1edc2b0ull;
    if (r) G(&out, p, hash, 0x66532ddu, 1, 0, cb, cb + 0xa0, cb + 0x140);
    else {
        g_winv = in; g_winvid = id; *(void **)(cb + 0x50) = (void *)cb_noop; *(void **)(cb + 0x58) = (void *)cb_rest; *(void **)(cb + 0x60) = (void *)cb_noop;
        *(u32 *)(in + 8) = 0xc0000001u; G(&out, p, hash, 0x66532ddu, 0, 0, cb, cb + 0xa0, cb + 0x140); *(u32 *)(in + 8) = id; g_winv = 0;
    }
    return out && out != G32(0xdb96260ull);
}
static u8 *item_obj(u32 h) { u8 *t = GP(0xc71ee78ull); u32 n = G16(0xc71ee80ull); if (!t || n > 0xfff) return 0; for (u32 i = 0; i < n; i++, t += 24) if (*(u32 *)t == h && *(u16 *)(t + 16) == 1) return *(u8 **)(t + 8) ? **(u8 ***)(t + 8) : 0; return 0; }
/* places d'armes (Leonida 0.7.1) : 1 melee et sport, 2 armes courtes, 3 armes longues, 0 sans limite. Une place pleine = le jeu refuse l'arme (v1 a v12 : "ne marche pas") */
static const char W_CAT[] = "2222222222222" "33233322" "33333333333" "333333" "33333" "33333" "33" "3333" "0000" "22" "1111111111111111111111111111" "111111111111" "000000";
_Static_assert(sizeof W_CAT == NEL(D_WEAP) + 1, "places d'armes");
static int w_row(u32 h) { for (int i = 0; i < NEL(D_WEAP); i++) if (D_WEAP[i].h == h) return i; return -1; }
static u8 *w_inv(void) { u8 *c = inv_of(); if (!okp(c)) return 0; c = *(u8 **)(c + 0x18); return okp(c) ? c : 0; }
static u32 w_cur(void);
/* arme portee dans la place cat (pas celle en main si possible), ou l'arme h (cat < 0). fl : 1 = sur toi, 2 = rangee ailleurs */
static u8 *w_item(int cat, u32 h, int *fl)
{
    u8 *q = w_inv(), *best = 0, **a; *fl = 0; if (!q || !okp((u8 *)(a = *(u8 ***)(q + 0x3b8)))) return 0;
    u32 n = *(u32 *)(q + 0x3b4), id = *(u32 *)(q + 8), cur = w_cur(), bh = 0; if (n > 0x400) n = 0x400;
    for (u32 i = 0; i < n; i++) {
        u8 *t = a[i], *d; if (!okp(t) || *(u64 *)(t + 0x48) != 0xa7685f0ull || *(u32 *)(t + 0x58) != id || !okp(d = *(u8 **)(t + 0x38))) continue;
        u32 w = *(u32 *)(d + 8); int r = w_row(w), c = r >= 0 ? W_CAT[r] - '0' : w == 0x5ddf8e20u ? 3 : 0; if (cat < 0 ? w != h : c != cat) continue;   /* 5ddf8e20 : lance-roquettes a tete chercheuse, absent de la liste */
        if (*(u32 *)(t + 0x5c)) { *fl |= 2; continue; }
        *fl |= 1; if (!best || bh == cur) { best = t; bh = w; }
    }
    return best;
}
static void w_drop(const u8 *t) { static u32 g[4] __attribute__((aligned(32))); g[0] = *(u32 *)(t + 0x24); g[1] = *(u32 *)(t + 0x20); g[2] = *(u32 *)(t + 0x2c); g[3] = *(u32 *)(t + 0x28); NC(0x7188ca0ull, ME, g, 0x3b8f078au); }
/* munitions livrees avec l'arme : jamais plus que la place restante, sinon le jeu refuse tout (Leonida 0.7.1) */
static u32 w_qty(int i)
{
    if (D_WEAP[i].f & 2) return 5;
    u8 *q = w_inv(), *p = FC(u8 *, 0x1ed7be0ull, u32)(D_WEAP[i].h); if (!q || !okp(p) || !okp(p = *(u8 **)(p + 0x28)) || !G16((u64)(uintptr_t)p + 0x110)) return 0;
    if (!okp(p = *(u8 **)(p + 0x108)) || !okp(p = *(u8 **)p) || !okp(p = *(u8 **)(p + 0x28))) return 0;
    u32 am = *(u32 *)(p + 0x1c); u8 *k = *(u8 **)(q + 0x198); if (!am || !okp(k)) return 0;
    i64 cap = FC(i64, 0x42b0080ull, void *, u32, int)(k, am, 0); if (cap == -1) return 0xfa;
    cap -= FC(int, 0x834a90ull, void *, u32)(q + 0x190, am); return cap <= 0 ? 0 : cap < 0xfa ? (u32)cap : 0xfa;
}
static int wg_i = -1, wg_st, wg_t, wg_all, wg_try; static u32 wg_h, wg_old;
static int wg_do(int i)
{
    const ch_weapd *d = &D_WEAP[i]; u8 *o = item_obj(0x8171d92u), sv[0x14]; if (!o || *(u64 *)o != 0xa72fa80ull) return 0;    /* modele d'arme emprunte le temps de l'appel */
    u32 n = w_qty(i); memcpy(sv, o + 0x18, 0x14); *(u32 *)(o + 0x18) = d->h; *(u32 *)(o + 0x1c) = d->pre; *(u32 *)(o + 0x20) = 0; *(u64 *)(o + 0x24) = n; int r = wpn_give(0x8171d92u); memcpy(o + 0x18, sv, 0x14); return r;
}
static int wg_q = -1;             /* arme demandee pendant qu'une autre arrive : la derniere gagne (Krimo 2026-12-23 : clics rapides perdus) */
static void a_wgive(int i) { if (wg_i >= 0) { if (wg_all) { bad("Une seconde..."); return; } wg_q = i == wg_i ? -1 : i; say("Elle arrive juste après"); return; } wg_i = i; wg_st = wg_all = wg_try = 0; wg_q = -1; }
static void a_wall(int a) { (void)a; if (wg_i >= 0) return; wg_i = wg_st = wg_try = 0; wg_all = 1; say("Les armes arrivent..."); }
static void w_max(u32 h) { static u32 o[8] __attribute__((aligned(32))); o[0] = 0; u32 ty = (u32)NI(0x7186020ull, ME, h); if (!ty || !NB(0x7177200ull, ME, o, h)) return; NC(0x717a720ull, ME, ty, o[0], 0); }
static int w_room(int i)          /* libere la place de l'arme i : enleve une arme du meme genre */
{
    int fl; u8 *t = W_CAT[i] == '0' ? 0 : w_item(W_CAT[i] - '0', 0, &fl); if (!t) return 0;
    wg_old = *(u32 *)(*(u8 **)(t + 0x38) + 8); w_drop(t); wg_try++; wg_st = 2; wg_t = 0; return 1;
}
/* journal : "page 250 arg R ligne I" = arme I, R : 1 en main, 2 refusee, 3 au coffre, 4 pas arrivee */
static void wg_log(int res) { S.act = g_fr << 24 | 250u << 16 | (u32)res << 8 | (u32)(wg_i & 255); }
static void wg_tick(void)
{
    if (wg_i < 0) { if (wg_q < 0) return; a_wgive(wg_q); }
    if (wg_st == 2) { if (++wg_t >= 60 || (wg_t >= 10 && !NB(N_HASW, ME, wg_old, 0, 0))) wg_st = 0; return; }
    if (!wg_st) {
        if (wg_i >= NEL(D_WEAP)) { wg_i = -1; good("Tes places d'armes sont remplies"); return; }
        wg_h = D_WEAP[wg_i].h; int own = NB(N_HASW, ME, wg_h, 0, 0), fl;
        if (!own) {
            if (!wg_all && !wg_try && W_CAT[wg_i] == '1' && w_room(wg_i)) return;
            if (!wg_do(wg_i)) {
                if (wg_all) { wg_i++; return; }
                if (wg_try < 2 && w_room(wg_i)) return;
                w_item(-1, wg_h, &fl); wg_log(fl & 2 ? 3 : 2); wg_i = -1; bad(fl & 2 ? "Tu l'as déjà : elle est rangée dans un coffre" : "Le jeu refuse cette arme pour le moment"); return;
            }
        }
        wg_st = 1; wg_t = 0; return;
    }
    if (NB(N_HASW, ME, wg_h, 0, 0)) {
        if (!wg_all) { NC(0x7181b10ull, ME, 1); NC(0x717ebc0ull, ME, wg_h, 1, 0, 0, 1, 0); }
        w_max(wg_h); if (wg_all) { wg_i++; wg_st = 0; } else { wg_log(1); wg_i = -1; good(wg_try ? "Arme en main, à la place d'une ancienne" : "Arme en main"); }
    } else if (++wg_t > (wg_all ? 40 : wg_q >= 0 ? 60 : 240)) { if (wg_all) { wg_i++; wg_st = 0; } else { wg_log(4); wg_i = -1; bad("Arme pas arrivée"); } }
}
static u32 w_cur(void) { static u32 o[8] __attribute__((aligned(32))); o[0] = 0; NC(N_CURW, ME, o, 0, 0); return o[0]; }
static int w_unarmed(u32 h) { return !h || h == 0xa2719263u || h == 0x5595784fu; }
static void a_wammo(int a)
{
    if (a) { NC(0x717eb00ull, ME); good("Chargeur plein"); return; }
    for (int i = 0; i < NEL(D_WEAP); i++) if (NB(N_HASW, ME, D_WEAP[i].h, 0, 0)) w_max(D_WEAP[i].h);
    good("Munitions au maximum");
}
static void strike_add(V3 p, int n);
static void weap_tick(void)
{
    static int inf, nr; static H ip; static u32 shp; wg_tick();
    if ((inf || nr) && !same(ip, ME)) { if (inf) NC(0x717cbc0ull, ip, 0); if (nr) NC(0x7183800ull, ip, 0); inf = nr = 0; }
    if (f_winf != inf || (f_winf && EVERY(60))) { NC(0x717cbc0ull, ME, f_winf); inf = f_winf; ip = ME; }
    if (f_wnr != nr || (f_wnr && EVERY(60))) { NC(0x7183800ull, ME, f_wnr); nr = f_wnr; ip = ME; }
    if (f_wnr && EVERY(10)) NC(0x717eb00ull, ME);
    int any = c_wexp | f_w1 | f_wrap | f_wtp | f_wcar | f_wx10 | f_wgrav | f_wfreeze | f_wbolt | f_wstrike | f_wpush; if (!any || drv()) return;
    int r2 = S.r2 > 60 && !S.open, sh = NB(N_SHOOT, ME), first = sh && !(shp & 1); shp = shp << 1 | (u32)sh; if (!sh && !(f_wrap && r2)) return;
    u32 w = w_cur(); if (w_unarmed(w)) return;
    V3 hit; H ent = { 0, 0 }; int h = aim(&hit, &ent), fl = 0; for (int i = 0; i < NEL(D_WEAP); i++) if (D_WEAP[i].h == w) { fl = D_WEAP[i].f; break; }
    if (f_wrap && r2 && !(fl & 0x11) && EVERY(fl & 6 ? 6 : 2)) {
        V3 d = vnorm(vsub(hit, cam_pos())), a = vadd(MP, ((V3){ d.x * .9f, d.y * .9f, .55f + d.z * .9f }));
        for (int k = 0; k < (f_wx10 ? 5 : 1); k++) { V3 b = hit; if (k) { float s = dist(a, hit) * .03f; b.x += rndf(-s, s); b.y += rndf(-s, s); b.z += rndf(-s, s); } NC(N_BULLET, a, b, 0x1e, 1, w, ME, 1, -1.f, 1); }
    } else if (f_wx10 && first && !(fl & 0x17)) {
        V3 d = vnorm(vsub(hit, cam_pos())), a = vadd(MP, ((V3){ d.x * .9f, d.y * .9f, .55f + d.z * .9f })); float s = dist(a, hit) * .035f;
        for (int k = 0; k < 9; k++) NC(N_BULLET, a, ((V3){ hit.x + rndf(-s, s), hit.y + rndf(-s, s), hit.z + rndf(-s, s) }), 0x1e, 1, w, ME, 1, -1.f, 1);
    }
    if (!sh) return;
    u8 *e = he(ent);
    if (h && e && e != MEe) {
        int t = etype(e);
        if (f_w1 && t == 3) NC(N_SETHP, ent, 0, 0ull, 0ull, 0, 0); else if (f_w1 && t == 2) NC(0x7192a70ull, ent, 1, 0, ME);
        if (f_wgrav && (t == 2 || t == 3)) { if (t == 3) NC(N_RAGNOW, ent); V3 v = vel_of(ent); v.z = 16.f; vel_set(ent, v); }
        if (f_wpush && (t == 2 || t == 3)) { if (t == 3) NC(N_RAGNOW, ent); V3 v = vmul(cam_dir(), 38.f); v.z += 6.f; vel_set(ent, v); }
        if (f_wfreeze && (t == 2 || t == 3)) NC(N_FREEZE, ent, 1);
    }
    if (h && c_wexp > 0 && dist(hit, MP) > (float)D_EXR[c_wexp] && (first || EVERY(4))) boom(hit, D_EXT[c_wexp], .3f);
    if (!first) return;
    if (h && f_wbolt) bolt_at(hit);
    if (f_wstrike) strike_add(hit, 6);
    if (f_wtp && h && dist(hit, MP) > 2.f) { V3 b = vsub(hit, vmul(cam_dir(), .8f)); b.z += 1.f; vel_set(ME, ((V3){ 0, 0, 0 })); NC(N_SETPOSN, ME, b, 1, 1, 1, 0.f); }
    if (f_wcar) {
        int i = -1; for (int k = 0; k < 90 && i < 0; k++) { int j = (int)(rnd() % NEL(D_VEH)), kd = veh_kind(D_VEH[j].k); if (c_wcar == 2 ? kd == 2 : c_wcar == 3 ? kd == 3 : c_wcar == 4 ? kd == 4 : kd == 1) i = j; }
        if (c_wcar == 1) for (int j = 0, ok = 0; j < NEL(D_VEH) && !ok; j++) { const char *n = DT(D_VEH[j].t); for (int k = 0; n[k] && !ok; k++) if ((n[k] | 32) == 'b' && (n[k + 1] | 32) == 'u' && (n[k + 2] | 32) == 's') { i = j; ok = 1; } }
        if (i >= 0) spawn_req(D_VEH[i].k, 6.f, 1, cam_dir());
    }
}
/* frappe aerienne : obus qui tombent autour du point */
static struct { V3 p; int n, t; } stk; static void strike_add(V3 p, int n) { stk.p = p; stk.n = n; stk.t = 0; }
static void strike_tick(void) { if (stk.n <= 0 || ++stk.t % 14) return; stk.n--; float r = stk.n ? 7.f : 0.f; boom(((V3){ stk.p.x + rndf(-r, r), stk.p.y + rndf(-r, r), stk.p.z + .5f }), 0x11, .5f); }

/* ---- argent, relation, fiches ---- */
static const char *const O_CASH[] = { "1 000 $", "10 000 $", "100 000 $", "1 000 000 $", "10 000 000 $" }; static const int CASHV[] = { 1000, 10000, 100000, 1000000, 10000000 };
static int c_cash = 2, f_lockc; static i64 m_left; static int m_kind, m_slot; static u8 m_buf[16][0x180] __attribute__((aligned(32)));
#define INVQ 0x7c407083u
static u8 *m_new(void) { u8 *s = m_buf[m_slot++ & 15]; memset(s, 0, 0x180); return s; }
#define BANK_MAX 2000000ll       /* plafond du compte en banque (Leonida 0.7.1 : "The bank account is full") */
/* inventaire du joueur = champ +0x18 du composant rendu par 0x1edff60 ; le composant lui-meme donne au jeu = plantage (v1 a v4) */
static u8 *m_inv(void) { u8 *c = inv_of(); if (!okp(c)) return 0; c = *(u8 **)(c + 0x18); return okp(c) ? c : 0; }
static i64 m_bal(int bank) { u8 *q = m_inv(); return q ? FC(i64, 0x1eddb30ull, void *, u32, u32)(q, INVQ, bank ? 0x545aa73au : 0x96f2de61u) : -1; }
static int m_add(int bank, i64 v)
{
    u8 *q = m_inv(), *s; if (!q) return 0; s = m_new();
    *(u32 *)s = 0x0a647ff0; *(u32 *)(s + 0x10) = 0xbc9403c8u; *(u64 *)(s + 0x18) = bank ? 0x42b5aa6au : 0xe9458527u; *(u32 *)(s + 0x20) = 1; *(u32 *)(s + 0x24) = 1; *(void **)(s + 0x28) = s + 0x40;
    *(u32 *)(s + 0x40) = bank ? 0x5a4bcfc9u : 0x64c35a35u; *(float *)(s + 0x44) = (float)v; FC(void *, 0x24d8e20ull, void *, void *, void *, int)(s + 0x4c, q, s, 2); u32 r = *(u32 *)(s + 0x4c); return r && r != G32(0xdb96260ull);
}
static int m_take(i64 v)          /* liquide seulement : file de l'inventaire du jeu */
{
    u8 *q = m_inv(), *I = GP(0xe0edb10ull), *it = 0; if (!q || !I || !*(u8 **)(I + 0xb0)) return 0; u8 *t = *(u8 **)(I + 0xb0); for (u32 i = 0, n = *(u16 *)(I + 0xb8); i < n; i++, t += 0x20) if (*(u32 *)t == 0x96f2de61u) { it = t + 8; break; } if (!it) return 0;
    i64 have = m_bal(0); if (have <= 0) return 0; if (v > have) v = have;
    u8 *s = m_new(); *(u64 *)(s + 0x50) = 4; *(void **)(s + 0x58) = s + 0x60; int okk = 0;
    if (FC(u8, 0x5ac4210ull, void *, u32, i64, void *, void *, int)(q, INVQ, v, s + 0x50, it, 0)) {
        u8 *x = FC(u8 *, 0x24d84b0ull, void *, int, u32, int)(q, 0, 0x518e5c1cu, 0);
        if (x) {
            for (u32 i = 0; i < *(u32 *)(s + 0x54); i++) { u64 *c = (u64 *)(*(u8 **)(s + 0x58) + i * 0x38); if (!*(u32 *)((u8 *)c + 0x30) || !c[0] || !c[1] || (i64)c[4] <= 0 || !c[2] || !c[3]) continue; u64 *o = (u64 *)(s + 0x140); o[0] = 0xa65d680; o[1] = 0; o[2] = 0x518e5c1c; o[3] = c[2]; o[4] = c[3]; o[5] = c[4]; o[6] = INVQ; FC(void, 0x5ac4680ull, void *, void *, int)(x, o, 0); }
            if (*(i32 *)(x + 0x16c) > 0 && FC(u8, 0x22c3c60ull, void *, void *)(q, x)) okk = 1; else { FC(void, 0x3e19ea0ull, void *)(x); FC(void, 0x24d4ff0ull, void *)(x); }
        }
    }
    u8 *l = *(u8 **)(s + 0x58); if (l && l != s + 0x60) FC(void, 0x7a4ca0ull, void *)(l); return okk;
}
static void a_cash(int k)          /* 0 liquide + ; 1 banque + ; 2 liquide - ; 3 banque - */
{
    i64 v = CASHV[c_cash]; if (k < 2) {
        if (m_left > 0) { bad("Versement en cours"); return; }
        i64 b = m_bal(k); if (b < 0) { bad("Argent illisible pour le moment"); return; }
        if (k && b >= BANK_MAX) { bad("Compte plein : 2 000 000 $ au maximum"); return; }
        if (k && v > BANK_MAX - b) v = BANK_MAX - b;
        m_left = v; m_kind = k; return;
    }
    if (k == 2) { if (f_lockc) { bad("Coupe d'abord « Liquide bloqué »"); return; } if (m_take(v)) good("Liquide retiré"); else bad("Pas de liquide"); return; }
    i64 h = S.bank ? S.bank(0) : -1; if (h <= 0) { bad("Compte illisible ou vide"); return; } if (v > h) v = h; if (S.bank(-v) >= 0) good("Banque débitée"); else bad("Refusé");
}
static void money_tick(void)
{
    if (m_left <= 0 || g_fr % 4) return; i64 c = m_kind ? 300000 : 100000; if (c > m_left) c = m_left;
    if (!m_add(m_kind, c)) { m_left = 0; bad("Le jeu a refusé l'argent"); return; } m_left -= c; if (!m_left) good(m_kind ? "Banque créditée" : "Liquide ajouté");
}
static const char *const O_REL[] = { "À sec", "Complices", "Fous amoureux", "Brûlants" }, *const O_TEMP[] = { "Psychopathe", "Impitoyable", "Endurci", "Pro" };
static const u32 CHK[2] = { 0x2fe5af54u, 0x257e5bacu }, CHS[2] = { 0xb3634b85u, 0x25350e5cu }, STI[4] = { 0x9dcaff51u, 0xbce54899u, 0x5370ce85u, 0x3fcf821au };
static int c_rel = 1, c_relv = 50, c_temp[2] = { 3, 3 }, c_st[8], rel_l = -1; static u32 rel_at;
static void rel_set(int v)
{
    u8 *R = GP(0xc71f340ull); if (!R) { bad("Pas encore disponible"); return; } int lo = *(i32 *)(R + 0x18c), hi = *(i32 *)(R + 0x188), ob = v < lo || v > hi;
    if (ob) { NC(0x70af240ull, 100); NC(0x70af1e0ull, 0); } u8 sv = R[0x191]; R[0x191] = 0; NC(0x70afbc0ull, v, 0); R[0x191] = sv; rel_l = v < 21 ? 0 : v < 61 ? 1 : v < 86 ? 2 : 3; rel_at = g_fr + 10; if (ob) { NC(0x70af240ull, hi); NC(0x70af1e0ull, lo); } c_relv = v; c_rel = rel_l;
}
static void a_rel(int v) { static const u8 L[4] = { 10, 40, 73, 100 }; rel_set(L[v & 3]); } static void a_relv(int v) { rel_set(v); }
static void st_set(int ch, int i, int v)
{
    static u32 a[8] __attribute__((aligned(32))); NC(0x6ee56a0ull, CHK[ch], i, v); NC(0x6ee56a0ull, CHK[ch], i + 0x1e, v);
    for (int k = 0; k < 2; k++) { a[0] = k ? 0x87f41b44u : 0xe118b47eu; a[1] = STI[i]; a[2] = CHS[ch]; a[3] = ~0u; NC(0x70bc4d0ull, a, v); }
}
#define STF(n) static void a_st##n(int v) { st_set((n) >> 2, (n) & 3, v); }
STF(0) STF(1) STF(2) STF(3) STF(4) STF(5) STF(6) STF(7)
static void a_stmax(int ch) { for (int i = 0; i < 4; i++) { st_set(ch, i, 100); c_st[ch * 4 + i] = 100; } good("Capacités au maximum"); }
static void a_temp0(int v) { static const float K[4] = { -85.f, -56.f, -26.f, 0.f }; NC(0x70b1af0ull, CHK[0], 0); NC(0x70add50ull, CHK[0], K[v & 3]); }
static void a_temp1(int v) { static const float K[4] = { -85.f, -56.f, -26.f, 0.f }; NC(0x70b1af0ull, CHK[1], 0); NC(0x70add50ull, CHK[1], K[v & 3]); }
/* Réinitialiser profil (ancien menu, id 44) : condition 0 puis valeur -25 */
static void a_treset(int ch) { NC(0x70b1af0ull, CHK[ch], 0); NC(0x70add50ull, CHK[ch], -25.f); good("Profil réinitialisé"); }
static void stats_read(void) { for (int c = 0; c < 2; c++) for (int i = 0; i < 4; i++) { int v = NI(0x6ee5550ull, CHK[c], i); if (v >= 0 && v <= 100) c_st[c * 4 + i] = v; } if (GP(0xc71f340ull)) { float r = NF(0x70ae7b0ull); if (r >= 0 && r <= 100.f) { c_relv = (int)(r + .5f); c_rel = c_relv < 21 ? 0 : c_relv < 61 ? 1 : c_relv < 86 ? 2 : 3; } } }
static void rel_tick(void) { if (rel_l < 0 || g_fr < rel_at) return; u8 *R = GP(0xc71f340ull); if (R) { u8 sv = R[0x191]; R[0x191] = 0; NC(0x70ae8e0ull, rel_l); R[0x191] = sv; } rel_l = -1; }
