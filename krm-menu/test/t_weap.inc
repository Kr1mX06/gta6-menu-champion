/* mode 8 : armes. Faux inventaire avec les regles du jeu : places limitees par genre, munitions plafonnees, arrivee en retard, refus dans les 10 images apres un retrait */
static u64 ws_comp[8]; static u8 ws_inv[0x400] __attribute__((aligned(16))), ws_it[0x400][0x80] __attribute__((aligned(16))), ws_df[0x400][0x10] __attribute__((aligned(16))), *ws_ar[0x400]; static u32 ws_n;
static struct { u32 h; int t; } ws_pend[4]; static int ws_fr, ws_rm = -100, ws_nrm, ws_ref, ws_ngive, ws_lim[4] = { 1 << 20, 1, 3, 2 }; static int ws_have[64], ws_cap[64]; static u8 ws_obj[0x40] __attribute__((aligned(16)));
static int ws_am(int i) { const char *c = W_CAT; return c[i] == '1' || c[i] == '0' ? 0 : 1 + i % 23; }
static int ws_cnt(int cat) { int k = 0; for (u32 i = 0; i < ws_n; i++) if (!*(u32 *)(ws_ar[i] + 0x5c) && W_CAT[w_row(*(u32 *)(*(u8 **)(ws_ar[i] + 0x38) + 8))] - '0' == cat) k++; for (int i = 0; i < 4; i++) if (ws_pend[i].h && W_CAT[w_row(ws_pend[i].h)] - '0' == cat) k++; return k; }
static int ws_has(u32 h) { for (u32 i = 0; i < ws_n; i++) if (!*(u32 *)(ws_ar[i] + 0x5c) && *(u32 *)(*(u8 **)(ws_ar[i] + 0x38) + 8) == h) return 1; return 0; }
static void ws_add(u32 h, int where) { static u32 g = 0x1000; u32 s = 0; for (; s < 0x400; s++) { int u = 0; for (u32 i = 0; i < ws_n; i++) u |= ws_ar[i] == ws_it[s]; if (!u) break; } u8 *t = ws_it[s]; memset(t, 0, 0x80); *(u32 *)(ws_df[s] + 8) = h; *(u8 **)(t + 0x38) = ws_df[s]; *(u64 *)(t + 0x48) = 0xa7685f0; *(u32 *)(t + 0x58) = 7; *(u32 *)(t + 0x5c) = (u32)where; for (int k = 0; k < 4; k++) ((u32 *)(t + 0x20))[k] = g++; ws_ar[ws_n++] = t; *(u32 *)(ws_inv + 0x3b4) = ws_n; }
static void ws_del(const u32 *g, u32 why) { ws_nrm++; if (why != 0x3b8f078au) { printf("raison du retrait fausse\n"); bad_args++; } for (u32 i = 0; i < ws_n; i++) { u32 *q = (u32 *)(ws_ar[i] + 0x20); if (g[0] == q[1] && g[1] == q[0] && g[2] == q[3] && g[3] == q[2]) { ws_ar[i] = ws_ar[--ws_n]; *(u32 *)(ws_inv + 0x3b4) = ws_n; ws_rm = ws_fr; return; } } printf("RETRAIT : arme inconnue\n"); bad_args++; }
static u8 *f_wsc(u32 id) { (void)id; return (u8 *)ws_comp; }
static void *f_wsg(u32 *out, u8 *p, u32 h, u32 why, int a, int b, u8 *c1, u8 *c2, u8 *c3)
{
    (void)p; (void)why; (void)a; (void)b; (void)c1; (void)c2; (void)c3; *out = 0; ws_ngive++; if (h != 0x8171d92u) { printf("DON : mauvais modele\n"); bad_args++; return out; }
    u32 w = *(u32 *)(ws_obj + 0x18), q = (u32)*(u64 *)(ws_obj + 0x24); int r = w_row(w), am; if (r < 0 || *(u32 *)(ws_obj + 0x1c) != D_WEAP[r].pre) { printf("DON : arme inconnue\n"); bad_args++; return out; }
    if (ws_has(w)) { printf("DON : deja portee\n"); bad_args++; return out; } int cat = W_CAT[r] - '0'; am = ws_am(r);
    if (ws_cnt(cat) >= ws_lim[cat] || ws_fr - ws_rm < 10 || (am && ws_have[am] + (int)q > ws_cap[am] && ws_cap[am] >= 0)) { ws_ref++; return out; }
    if (am) ws_have[am] += (int)q; for (int i = 0; i < 4; i++) if (!ws_pend[i].h) { ws_pend[i].h = w; ws_pend[i].t = 2 + (int)(rr() % 9); break; } *out = 0x99; return out;
}
static u8 *f_wsd(u32 h) { static u8 d[0x40] __attribute__((aligned(16))), r[0x120] __attribute__((aligned(16))), q[0x40] __attribute__((aligned(16))), q2[0x40] __attribute__((aligned(16))); static u8 *l[1]; int i = w_row(h), am = i < 0 ? 0 : ws_am(i); *(u8 **)(d + 0x28) = r; *(u16 *)(r + 0x110) = am ? 1 : 0; *(u8 ***)(r + 0x108) = l; l[0] = q; *(u8 **)(q + 0x28) = q2; *(u32 *)(q2 + 0x1c) = (u32)am; return d; }
static i64 f_wscap(void *k, u32 am, int z) { (void)z; if (k != (void *)(ws_inv + 0x300) || !am || am > 63) { printf("plafond : mauvais appel\n"); bad_args++; return 0; } return ws_cap[am]; }
static int f_wshave(void *k, u32 am) { if (k != (void *)(ws_inv + 0x190) || !am || am > 63) { printf("stock : mauvais appel\n"); bad_args++; return 0; } return ws_have[am]; }
static void ws_frame(void) { ws_fr++; for (int i = 0; i < 4; i++) if (ws_pend[i].h && --ws_pend[i].t <= 0) { ws_add(ws_pend[i].h, 0); ws_pend[i].h = 0; } frame(0); }
#undef CT
#define CT(c, ...) do { int o_ = !!(c); er += !o_; printf(__VA_ARGS__); printf(" %s\n", o_ ? "ok" : "FAUX"); } while (0)
static int weap_test(void)
{
    int er = 0; in_car = 0; S.open = 0; for (int i = 0; i < 64; i++) { ws_cap[i] = i % 9 == 0 ? -1 : 120 + i * 20; ws_have[i] = 0; }
    ws_comp[3] = (u64)(uintptr_t)ws_inv; *(u32 *)(ws_inv + 8) = 7; *(u64 *)ws_inv = 0x1111; *(u8 ***)(ws_inv + 0x3b8) = ws_ar; *(u8 **)(ws_inv + 0x198) = ws_inv + 0x300; *(u64 *)ws_obj = 0xa72fa80;
    static u8 tb[24] __attribute__((aligned(8))); static u8 *pp[1]; pp[0] = ws_obj; *(u32 *)tb = 0x8171d92u; *(u8 ***)(tb + 8) = pp; *(u16 *)(tb + 16) = 1; *(u8 **)0xc71ee78 = tb; *(u16 *)0xc71ee80 = 1; G32(0xdb96260) = 0xffffffffu;
    patch(0x1edff60, f_wsc); patch(0x1edc2b0, f_wsg); patch(0x1ed7be0, f_wsd); patch(0x42b0080, f_wscap); patch(0x834a90, f_wshave); ws_on = 1;
    { u32 h; int c, n = 0, k = 0, nl = 0; FILE *f = fopen("/tmp/ct.txt", "r"); char ln[200]; while (f && fgets(ln, sizeof ln, f)) if (sscanf(ln, "%x %d", &h, &c) == 2) { int r = w_row(h); n++; if (r < 0) { nl++; continue; } if (W_CAT[r] - '0' != c) { k++; printf("place %08x : %d ici, %d dans 0.7.1\n", h, r < 0 ? -1 : W_CAT[r] - '0', c); } } CT(f && n == 111 && !k && nl == 5, "places comme Leonida 0.7.1 : %d armes, %d ecarts, %d hors liste", n, k, nl); if (f) fclose(f); }
    /* sac deja plein, chaque arme demandee une par une : toutes doivent arriver, dans n'importe quel ordre */
    ws_add(D_WEAP[25].h, 0); ws_add(D_WEAP[33].h, 0); ws_add(D_WEAP[0].h, 0); ws_add(D_WEAP[1].h, 0); ws_add(D_WEAP[2].h, 0); ws_add(D_WEAP[70].h, 0);
    for (int tour = 0; tour < 3; tour++) { int ok = 0, mx = 0, over = 0; for (int k = 0; k < NEL(D_WEAP); k++) { int i = tour == 0 ? k : tour == 1 ? NEL(D_WEAP) - 1 - k : (k * 37 + 11) % NEL(D_WEAP), f = 0; w_hand = D_WEAP[i ? i - 1 : 0].h; a_wgive(i); for (; f < 300 && wg_i >= 0; f++) ws_frame(); ok += ws_has(D_WEAP[i].h); if (!ws_has(D_WEAP[i].h)) printf("  pas arrivee : %d %s\n", i, DT(D_WEAP[i].t)); if (f > mx) mx = f; for (int c = 1; c < 4; c++) over += ws_cnt(c) > ws_lim[c]; } CT(ok == NEL(D_WEAP) && !over, "tour %d : %d armes sur %d en main, %d images au pire, %d refus, %d retraits", tour, ok, NEL(D_WEAP), mx, ws_ref, ws_nrm); }
    /* l'arme en main reste si une autre du meme genre peut partir */
    { ws_n = 0; ws_add(D_WEAP[25].h, 0); ws_add(D_WEAP[33].h, 0); w_hand = D_WEAP[25].h; a_wgive(40); for (int f = 0; f < 300 && wg_i >= 0; f++) ws_frame(); CT(ws_has(D_WEAP[25].h) && !ws_has(D_WEAP[33].h) && ws_has(D_WEAP[40].h), "l'arme en main est gardee"); int r0 = ws_nrm, g0 = ws_ngive; a_wgive(25); for (int f = 0; f < 300 && wg_i >= 0; f++) ws_frame(); CT(ws_nrm == r0 && ws_ngive == g0, "deja portee : ni don ni retrait"); }
    { for (u32 i = 0; i < ws_n; i++) *(u32 *)(ws_ar[i] + 0x5c) = 0; ws_n = 0; ws_add(D_WEAP[30].h, 3); int r0 = ws_nrm; a_wgive(31); for (int f = 0; f < 300 && wg_i >= 0; f++) ws_frame(); CT(ws_nrm == r0 && ws_has(D_WEAP[31].h), "arme rangee au coffre : jamais enlevee"); }
    { ws_n = 0; int r0 = ws_nrm, f = 0; a_wall(0); for (; f < 9000 && wg_i >= 0; f++) ws_frame(); int c1 = ws_cnt(1), c2 = ws_cnt(2), c3 = ws_cnt(3), c0 = ws_cnt(0); CT(wg_i < 0 && c1 == 1 && c2 == 3 && c3 == 2 && c0 == 10 && ws_nrm == r0, "remplir les places : melee %d, courtes %d, longues %d, sans limite %d en %d images", c1, c2, c3, c0, f); }
    { int h0 = hits_of(0x717a720); a_wammo(0); CT(hits_of(0x717a720) > h0, "munitions au maximum : %d armes remplies", hits_of(0x717a720) - h0); }
    /* clics rapides comme au journal du 2026-12-23 : la derniere arme demandee doit arriver */
    { int bad_ = 0; for (int t = 0; t < 200; t++) { int l = 0; for (int k = 0; k < 6; k++) { l = 32 + (int)(rr() % 6); a_wgive(l); for (int f = 0, n = 1 + (int)(rr() % 16); f < n; f++) ws_frame(); } for (int f = 0; f < 900 && (wg_i >= 0 || wg_q >= 0); f++) ws_frame(); bad_ += !ws_has(D_WEAP[l].h) || ws_cnt(3) > 2; } CT(!bad_, "clics rapides sur les fusils d'assaut : %d perdus sur 200", bad_); }
    /* inventaire absent ou abime : jamais de plantage */
    { u64 sv = ws_comp[3]; ws_comp[3] = 0; a_wgive(20); for (int f = 0; f < 300 && wg_i >= 0; f++) ws_frame(); CT(wg_i < 0, "inventaire absent"); ws_comp[3] = sv; ws_n = 0; *(u32 *)(ws_inv + 0x3b4) = 5; ws_ar[0] = (u8 *)3; ws_ar[1] = 0; ws_ar[2] = ws_it[9]; *(u64 *)(ws_it[9] + 0x48) = 1; ws_ar[3] = ws_it[10]; *(u8 **)(ws_it[10] + 0x38) = 0; ws_ar[4] = 0; int fl; w_item(3, 0, &fl); CT(!fl, "inventaire abime : rien touche"); *(u8 ***)(ws_inv + 0x3b8) = 0; w_item(3, 0, &fl); *(u8 ***)(ws_inv + 0x3b8) = ws_ar; *(u32 *)(ws_inv + 0x3b4) = 0; }
    printf("armes : %d erreurs, %d mauvais appels\n", er, bad_args); return er || bad_args;
}
