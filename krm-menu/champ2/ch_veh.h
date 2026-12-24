/* ch_veh.h - vehicule : liste, reparations, conduite, peinture, pieces */
static int f_vgod, f_vtyre, f_vtrk = 1, f_vlock, f_vflip, f_vnit, f_vninf, f_vjump, f_vstick, f_vfly, f_vwater, c_vdirt, c_vlight, f_vdoor, f_valarm, c_vtop, c_vmax, f_vmag, f_vdrift, c_vsiren, c_vblink, f_vsteal, f_vscorch;
static int f_vautodrive, f_vrain, c_vboost = 25;
static const char *const O_LIGHT[] = { "Auto", "Non", "Oui" }, *const O_BLINK[] = { "Non", "Gauche", "Droite", "Warnings" }, *const O_SIREN[] = { "Jeu", "Sirène", "Lumières seules", "Coupée" };
static const char *const O_SEAT[] = { "Conducteur", "Passager" }, *const O_NEAR[] = { "Tous", "Voitures", "Motos", "Avions", "Bateaux" };
#define VNEED if (!drv()) { bad("Monte d'abord dans un véhicule"); return; }
static u8 *v_wheels(u8 *e, int *n) { u8 *w = FC(u8 *, 0x68bdb0ull, u32)(eid(e)); if (!w) return 0; *n = (int)*(u32 *)(w + 0xec); if (*n > 8) *n = 8; return *(u8 **)(w + 0xf0); }
static void v_fix(H v, int full)
{
    u8 *e = he(v); if (!e || etype(e) != 2) return;
    NC(0x71a6780ull, v, 1000.f);
    if (full) { NC(0x71a1450ull, v, 1000.f); NC(0x71b2700ull, v, 1000.f); for (int i = 0; i < 8; i++) NC(0x719ea20ull, v, i); }
    NC(0x71a3fa0ull, v, 0);
    if (full) {
        NC(0x7195430ull, v); u8 *d = FC(u8 *, 0x4029d0ull, u32)(eid(e)); (void)d; int n = 0; u8 *w = v_wheels(e, &n); for (int i = 0; w && i < n; i++) w[i * 0x120 + 0xed] = 0;
        NC(0x7191510ull, v);
    }
    NC(0x719abf0ull, v, 1, 1, 0);
}
static void a_vfix(int a) { VNEED v_fix(VEH, a); good(a ? "Véhicule comme neuf" : "Moteur réparé"); }
static void a_vfuel(int a) { (void)a; VNEED NC(0x719a840ull, VEH, 1.f); good("Plein fait"); }
static void a_vup(int a) { (void)a; VNEED NC(N_GROUNDED, VEH, 1, 0, 0); snd(3); }
static void a_vwash(int a) { (void)a; VNEED NC(0x7191510ull, VEH); c_vdirt = 0; good("Propre"); }
static void a_vdirt(int v) { if (drv()) NC(0x719e2b0ull, VEH, (float)v * .01f); }
static void a_vboost(int a) { (void)a; VNEED vel_set(VEH, vadd(MV, vmul(efwd(VEHe), (float)c_vboost))); snd(3); }
static void a_vbreak(int a)
{
    VNEED
    switch (a) {
    case 0: NC(0x719abf0ull, VEH, 0, 1, 0); break;
    case 1: NC(0x719a840ull, VEH, 0.f); break;
    case 2: { int n = 0; u8 *w = v_wheels(VEHe, &n); if (!w) return; NC(0x52f2620ull, VEH, 0x85be39beu, 1.f, 1, 0, 0, 0, 0); break; }
    case 3: { static const u32 P[4] = { 0xdd48ef5eu, 0x87c4912bu, 0xbf7dcc43u, 0x7570e9f7u }; for (int i = 0; i < 4; i++) NC(0x52f2620ull, VEH, P[i], 1.f, 1, 0, 0, 0, 0); break; }
    default: NC(0x7192a70ull, VEH, 1, 0, ME);
    }
    snd(3);
}
static void a_vdel(int a) { (void)a; if (veh_del(vs_last)) { vs_last = (H){ 0, 0 }; good("Véhicule retiré"); } else bad("Rien à retirer (ou tu es dedans)"); }
static void a_spawn(int i) { const ch_vehd *d = &D_VEH[i]; if (spawn_req(d->k, d->f & 0x16 ? 14.f : 6.5f, 0, ((V3){ 0, 0, 0 }))) say("Chargement..."); else bad("Attends le véhicule en cours"); }
static void a_vrand(int a) { (void)a; for (int k = 0; k < 40; k++) { int i = (int)(rnd() % 218); if (!(D_VEH[i].f & 0x1f)) { a_spawn(i); return; } } }
static void a_vtrick(int a)
{
    VNEED V3 v = MV; V3 f = efwd(VEHe); float up = 11.f;
    V3 w = a == 0 ? ((V3){ f.y * 7.f, -f.x * 7.f, 0 }) : a == 1 ? vmul(f, 7.f) : ((V3){ 0, 0, 9.f });
    v.z += up; vel_set(VEH, v); NC(0x6f64820ull, VEH, w); snd(3);
}
static void a_vdrive(int a)
{
    (void)a; VNEED V3 p; if (!waypoint(&p)) { bad("Pose d'abord un marqueur sur la carte"); return; }
    static u8 o[32] __attribute__((aligned(32))), h[32] __attribute__((aligned(32))); if (NB(0x70dc760ull, p, o, h, 1, 3.f, 0)) p = *(V3 *)o;
    NC(0x7144460ull, ME, VEH, p, 50.f, 0x104083, 1, 10.f, 10.f, 0.f, 0);    /* memes valeurs que la 0.7 (0x652c7) */ f_vautodrive = 1; good("Pilote auto : appuie sur une gâchette pour reprendre");
}
static u32 v_part(u8 *e, u32 cat, u32 *hash)
{
    u8 *v = FC(u8 *, 0xa9cb50ull, u32)(eid(e)); if (!v) return 0; u32 n = *(u32 *)(v + 0x304); u8 **L = *(u8 ***)(v + 0x308); if (!L || n - 1 > 0x3fe) return 0;
    for (u32 i = 0; i < n; i++) { u8 *d = L[i] ? *(u8 **)(L[i] + 0x10) : 0; if (d && *(u32 *)(d + 0xc) == cat) { u32 id = *(u32 *)(L[i] + 0x1c); if (hash) *hash = id; return id; } }
    return 0;
}
static void nitro_full(u8 *e)
{
    u32 id = eid(e); if ((id & 0x3e0000) != 0x40000) return; u8 *t = GP(0xe0dbc80ull), *p = GP(0xe0dbc90ull); u32 st = G32(0xe0dbc74ull); if (!t || !p || st < 0x13) return;
    u32 k = *(u16 *)(t + ((id & 0x1ffff) * st + 0x12) * 2); if (k == 0xffff) return; u8 *c = *(u8 **)(p + 0x120) + (u64)k * *(u64 *)(p + 0x128); if (*(float *)(c + 0xa8) > *(float *)(c + 0xa4)) *(float *)(c + 0xa4) = *(float *)(c + 0xa8);
}
static void near_vehs(float R, int fr, void (*f)(H, u8 *, float)) { if (!EVERY(fr)) return; u32 i = 0; POOL(G_VEHP, e, i) { if (e == VEHe || !ekey(e)) continue; float d = dist(epos(e), MP); if (d < R) f(eh(e), e, d); } }
static void cb_steal(H v, u8 *e, float d) { (void)e; (void)d; NC(0x71a3c20ull, v, 1); NC(0x71bd200ull, v, 1); }
static void cb_magnet(H v, u8 *e, float d) { if (d < 5.f) return; V3 t = vmul(vnorm(vsub(MP, epos(e))), 14.f); t.z += 1.f; vel_set(v, t); }

/* ---- pieces du vehicule (catalogue du jeu) ---- */
#define CAT_BASE 0xea7dac0ull
static u32 vc_id[2560]; static u8 vc_ct[2560]; static int vc_n; static u64 vc_key; static int vc_cnt[111], vc_val[111], vc_rows[111], vc_nr;
static u8 *vc_def(u32 id)
{
    u8 *a = GP(0xd065280ull), *b = GP(CAT_BASE); if (!a || !b || !*(u32 **)(a + 0x18)) return 0; const u32 *t = *(u32 **)(a + 0x18); int lo = 0, hi = *(i32 *)(a + 0x14) - 1;
    while (lo <= hi) { int m = (lo + hi) >> 1; u8 *d = t[m] ? b + t[m] : 0; u32 v = d ? *(u32 *)(d + 0x1c) : 0; if (v == id) return d && *(u64 *)d == 0xa515b30ull ? d : 0; if (v < id) lo = m + 1; else hi = m - 1; }
    return 0;
}
static u32 vc_cat(u8 *d) { u8 *q = d ? *(u8 **)(d + 0x10) : 0; return q ? *(u32 *)(q + 0xc) : 0; }
static void vc_add(const u32 *l, u32 n)
{
    if (!l || n - 1 > 0xffe) return;
    for (u32 i = 0; i < n && vc_n < NEL(vc_id); i++) {
        int dup = 0; for (int k = 0; k < vc_n; k++) if (vc_id[k] == l[i]) { dup = 1; break; } if (dup) continue;
        u8 *d = vc_def(l[i]); if (!d || d[0x19] != 1) continue; u32 c = vc_cat(d); if (!c) continue;
        for (int k = 0; k < NEL(D_VCAT); k++) if (D_VCAT[k].h == c) { vc_id[vc_n] = l[i]; vc_ct[vc_n++] = (u8)k; vc_cnt[k]++; break; }
    }
}
static void vc_scan(void)
{
    memset(vc_cnt, 0, sizeof vc_cnt); vc_n = vc_nr = 0; vc_key = 0; if (!drv()) return;
    u8 *a = GP(0xd065208ull), *b = GP(CAT_BASE); if (!a || !b || !*(u32 **)(a + 0x18)) return;
    const u32 *t = *(u32 **)(a + 0x18); u32 n = *(u32 *)(a + 0x14); u64 k = ekey(VEHe); if (n > 100000 || !k) return;
    u8 *m = *(u8 **)(VEHe + 0x20); u32 kit = *(u32 *)(m + 0x2e0); u8 *g = GP(0xe0ecdd8ull);
    if (g && kit && *(u32 **)(g + 0x18) && *(u32 *)(g + 0x14) < 0x2710) { const u32 *q = *(u32 **)(g + 0x18); for (u32 i = 0; i < *(u32 *)(g + 0x14); i++) { u8 *d = q[i] ? b + q[i] : 0; if (d && *(u64 *)d == 0xa5167a0ull && *(u32 *)(d + 0x1c) == kit && *(u8 **)(d + 0x10)) { u8 *x = *(u8 **)(d + 0x10); vc_add(*(u32 **)(x + 0x30), *(u32 *)(x + 0x28)); break; } } }
    for (u32 i = 0; i < n; i++) { u8 *d = t[i] ? b + t[i] : 0; if (!d || *(u64 *)d != 0xa516330ull || d[0x19] != 1 || *(u64 *)(d + 0x28) != k) continue; u8 *x = *(u8 **)(d + 0x10); if (x) vc_add(*(u32 **)(x + 0x28), *(u32 *)(x + 0x20)); }
    for (int c = 0; c < NEL(D_VCAT); c++) if (vc_cnt[c]) {
        vc_rows[vc_nr++] = c; u32 f = v_part(VEHe, D_VCAT[c].h, 0); int o = 0; vc_val[c] = 0;
        for (int i = 0; i < vc_n; i++) if (vc_ct[i] == c) { o++; if (f && vc_id[i] == f) vc_val[c] = o; }
    }
    vc_key = k;
}
static void vc_apply(int c)
{
    if (!drv() || ekey(VEHe) != vc_key) { bad("Remonte dans le véhicule"); return; }
    if (!vc_val[c]) { u32 f = v_part(VEHe, D_VCAT[c].h, 0); if (f) NC(N_MODDEL, VEH, f); return; }
    int o = 0; for (int i = 0; i < vc_n; i++) if (vc_ct[i] == c && ++o == vc_val[c]) { NC(N_MODADD, VEH, vc_id[i]); return; }
}
static void a_vcrand(int a)
{
    (void)a; VNEED if (vc_key != ekey(VEHe)) vc_scan(); if (!vc_nr) { bad("Pas de pièces pour ce véhicule"); return; }
    for (int r = 0; r < vc_nr; r++) { int c = vc_rows[r]; u32 h = D_VCAT[c].h; if (h == 0xf225a922u || h == 0x7570e9f7u || (c >= 1 && c <= 11)) continue; vc_val[c] = 1 + (int)(rnd() % (u32)vc_cnt[c]); vc_apply(c); }
    good("Nouveau style");
}
static void a_vcmax(int a) { (void)a; VNEED if (vc_key != ekey(VEHe)) vc_scan(); int n = 0; for (int r = 0; r < vc_nr; r++) { int c = vc_rows[r]; if (c >= 94 && c <= 100) { vc_val[c] = vc_cnt[c]; vc_apply(c); n++; } } if (n) good("Performances au maximum"); else bad("Pas de pièces de performance ici"); }

/* ---- peinture ---- */
static struct { u32 id, ph, rgb; u8 z; } pt[2560]; static int pt_n, pt_done, pt_ring[512], pt_nr; static int c_pzone, c_pcol, f_rainbow, c_rspd = 4, c_pfin;
static const char *const O_ZONE[] = { "Carrosserie", "Secondaire", "Zone 3", "Zone 4", "Zone 5", "Tout" };
static const char *const O_FIN[] = { "Brillant", "Métallisé", "Mat", "Satiné", "Mat métallisé", "Satiné métallisé", "Spécial" };
static u32 paint_hash(u8 *d) { u8 **l = *(u8 ***)(d + 0x30); if (!l) return 0; u8 *q = l[d[0x70]]; q = q ? *(u8 **)(q + 0x10) : 0; if (!q) return 0; u64 v = *(u64 *)q; return v == 0xa514238ull || v == 0xa5141b8ull ? *(u32 *)(q + 0x10) : 0; }
static u32 paint_rgb(u32 h)
{
    u8 *a = GP(0xd065210ull), *b = GP(CAT_BASE); if (!a || !b || !*(u32 **)(a + 0x18)) return ~0u; const u32 *t = *(u32 **)(a + 0x18); u32 n = *(u32 *)(a + 0x14); if (n > 10000) return ~0u;
    for (u32 i = 0; i < n; i++) { u8 *d = t[i] ? b + t[i] : 0; if (d && *(u32 *)(d + 0x1c) == h && *(u64 *)d == 0xa515be0ull && *(u8 **)(d + 0x10)) { u8 *q = *(u8 **)(d + 0x10); return (u32)q[0x14] << 16 | (u32)q[0x15] << 8 | q[0x16]; } }
    return ~0u;
}
static int hue_key(u32 c)
{
    int r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255, mx = r > g ? (r > b ? r : b) : (g > b ? g : b), mn = r < g ? (r < b ? r : b) : (g < b ? g : b), d = mx - mn;
    if (d < 28) return mx;                                /* gris d'abord, du noir au blanc */
    int h = mx == r ? ((g - b) * 256 / d + 1536) % 1536 : mx == g ? 512 + (b - r) * 256 / d : 1024 + (r - g) * 256 / d; return 1000 + h * 4 + (255 - mx) / 64;
}
static void pt_scan(void)
{
    if (pt_done) return; u8 *a = GP(0xd065280ull), *b = GP(CAT_BASE); if (!a || !b || !*(u32 **)(a + 0x18)) return; const u32 *t = *(u32 **)(a + 0x18); u32 n = *(u32 *)(a + 0x14); if (n > 200000) return;
    pt_n = pt_nr = 0;
    for (u32 i = 0; i < n && pt_n < NEL(pt); i++) {
        u8 *d = t[i] ? b + t[i] : 0; if (!d || *(u64 *)d != 0xa515b30ull || d[0x19] != 1) continue; u32 c = vc_cat(d); if (!c) continue; int z = -1;
        for (int k = 0; k < 5; k++) { if (D_PCAT[k] == c) z = k; else if (D_PLAY[k] == c) z = 8 + k; } if (z < 0) continue;
        u32 h = paint_hash(d); if (!h) continue; pt[pt_n].id = *(u32 *)(d + 0x1c); pt[pt_n].ph = h; pt[pt_n].z = (u8)z; pt[pt_n].rgb = z ? 0 : paint_rgb(h); pt_n++;
    }
    for (int i = 0; i < pt_n && pt_nr < NEL(pt_ring); i++) if (!pt[i].z && pt[i].rgb != ~0u) { int k = hue_key(pt[i].rgb), j = pt_nr++; while (j > 0 && hue_key(pt[pt_ring[j - 1]].rgb) > k) { pt_ring[j] = pt_ring[j - 1]; j--; } pt_ring[j] = i; }
    pt_done = pt_nr > 0;
}
static void pt_apply(int ring, int zone)
{
    if (!drv() || ring < 0 || ring >= pt_nr) return; u32 h = pt[pt_ring[ring]].ph;
    for (int i = 0; i < pt_n; i++) if (pt[i].ph == h) { int z = pt[i].z & 7; if (zone == 5 ? 1 : z == zone && (zone || pt[i].z < 8)) NC(N_MODADD, VEH, pt[i].id); }
}
static void a_pcol(int v) { VNEED pt_scan(); pt_apply(v, c_pzone); }
static void a_pfin(int v)
{
    VNEED for (int i = 0; i < 3; i++) { u32 f = v_part(VEHe, D_PTYPE[i], 0), w = D_FIN[v * 3 + i]; if (f == w) continue; if (f) NC(N_MODDEL, VEH, f); if (w) NC(N_MODADD, VEH, w); }
}

/* ---- maniabilite (valeurs de l'exemplaire conduit, remises a la sortie) ---- */
static int h_v[8] = { 100, 100, 100, 100, 100, 100, 0, 100 }; static float h_o[8][4]; static H h_veh; static u8 h_on, h_dr;
static float *hf_at(u8 *comp, int f, int i, int *n)
{
    const ch_hf *D = &D_HF[f]; *n = 1; if (!D->lst) return i ? 0 : (float *)(comp + D->off);
    u8 *l = *(u8 **)(comp + D->lst); int c = *(u16 *)(comp + D->lst + 8); *n = !l ? 0 : c > 4 ? 4 : c; return i < *n ? (float *)(l + i * D->stp + D->off) : 0;
}
static u8 *h_comp(u8 *e, u32 cls) { u8 *c = FC(u8 *, 0xa5a6c0ull, u32)(eid(e)); if (!c) return 0; u32 n = *(u32 *)(c + 0x24); u64 **l = *(u64 ***)(c + 0x28); if (!l || n - 1 > 0x3f) return 0; for (u32 i = 0; i < n; i++) if (l[i] && *l[i] == cls) return (u8 *)l[i]; return 0; }
static void h_write(u8 *e, int reset)
{
    for (int f = 0; f < 8; f++) {
        u8 *c = h_comp(e, D_HF[f].cls); if (!c) continue; int n; float k = (float)h_v[f] * .01f;
        for (int i = 0; i < 4; i++) { float *p = hf_at(c, f, i, &n); if (!p) break; if (!(h_on & 1)) h_o[f][i] = *p; float v = reset ? h_o[f][i] : f == 6 ? h_o[f][i] + k : h_o[f][i] * k * (!h_dr || (f != 3 && f != 4) ? 1.f : f == 3 ? .6f : .4f); *p = v; if (f == 7 && v > .001f) p[1] = 1.f / v; }
    }
}
static void a_hand(int v) { (void)v; VNEED if (h_on && !same(h_veh, VEH)) { u8 *o = he(h_veh); if (o) h_write(o, 1); h_on = 0; } h_write(VEHe, 0); h_veh = VEH; h_on = 1; }
static void a_hreset(int a) { (void)a; for (int i = 0; i < 8; i++) h_v[i] = i == 6 ? 0 : 100; u8 *o = he(h_veh); if (h_on && o) h_write(o, 1); h_on = 0; good("Conduite d'origine"); }
static void a_hdrift(int a) { (void)a; VNEED h_v[3] = 75; h_v[4] = 60; h_v[7] = 135; h_v[0] = 180; a_hand(0); good("Réglage drift"); }
static void a_hrace(int a) { (void)a; VNEED h_v[0] = 220; h_v[1] = 200; h_v[3] = 150; h_v[4] = 150; a_hand(0); good("Réglage course"); }

static void veh_tick(void)
{
    static H last, gv; static int god, tyre, lock, door, light, alarm, nit, stick, blink, siren, top, nogv; static u32 onit, pb; static float fly;
    u32 b = S.open ? 0 : S.btn, ed = b & ~pb; pb = b; int in = drv();
    if (god && (!f_vgod || !same(gv, VEH))) { if (he(gv)) NC(N_INV, gv, 0); god = 0; }
    if (tyre && (!f_vtyre || !same(last, VEH))) { if (he(last)) NC(0x71aa5b0ull, last, 1); tyre = 0; }
    if (!same(last, VEH)) { light = blink = siren = top = 0; if (stick && he(last)) { NC(N_GRAV, last, 1); } stick = 0; nit = 0; if (nogv && he(last)) NC(N_GRAV, last, 1); nogv = 0; alarm = 0; last = VEH; }
    if (h_on && !same(h_veh, VEH) && EVERY(30) && !he(h_veh)) h_on = 0;
    if (f_vsteal) near_vehs(18.f, 40, cb_steal);
    if (EVERY(12) && f_vtrk) { u32 t; if (in && (t = v_part(VEHe, 0x8c570222u, 0))) NC(N_MODDEL, VEH, t); u8 *e = he(vs_last); if (e && e != VEHe && (t = v_part(e, 0x8c570222u, 0))) NC(N_MODDEL, vs_last, t); }
    if (f_vlock != lock || (f_vlock && EVERY(60))) { H v = NH(N_LASTVEH); if (he(v)) NC(0x71a3c20ull, v, f_vlock ? 2 : 1); lock = f_vlock; }
    if (f_vdoor != door || (f_vdoor && EVERY(20))) {
        H v = NH(N_LASTVEH); u8 *e = he(v);
        if (e) { if (f_vdoor) { u8 *d = FC(u8 *, 0x411310ull, u32)(eid(e)); int n = d ? *(i32 *)(d + 0x24) : 0; u8 *l = d ? *(u8 **)(d + 0x30) : 0; if (n > 16) n = 16; for (int i = 0; l && i < n; i++) NC(0x719aa50ull, v, *(int *)(l + i * 0xc0 + 0x60), 0, 0); } else NC(0x719e3b0ull, v, 1); }
        door = f_vdoor;
    }
    if (!in) return;
    if (f_vgod && (!god || EVERY(30))) { NC(N_INV, VEH, 1); god = 1; gv = VEH; }
    if (f_vtyre && (!tyre || EVERY(30))) { NC(0x71aa5b0ull, VEH, 0); tyre = 1; }
    if (c_vlight != light) { NC(0x7196ba0ull, VEH, c_vlight); light = c_vlight; }
    if (f_valarm != alarm) { if (f_valarm) NC(0x7198850ull, VEH); else NC(0x71a9ec0ull, VEH, 0); alarm = f_valarm; }
    if (f_vflip && EVERY(20) && NB(0x6f62940ull, VEH) && NF(N_SPEED, VEH) < 3.f) NC(N_GROUNDED, VEH, 1, 0, 0);
    if (f_vnit != nit) {
        if (f_vnit) { onit = v_part(VEHe, 0xcf237743u, 0); if (onit != 0x587b20f4u) { if (onit) NC(N_MODDEL, VEH, onit); NC(N_MODADD, VEH, 0x587b20f4u); } nitro_full(VEHe); }
        else if (v_part(VEHe, 0xcf237743u, 0) == 0x587b20f4u && onit != 0x587b20f4u) { NC(N_MODDEL, VEH, 0x587b20f4u); if (onit) NC(N_MODADD, VEH, onit); }
        nit = f_vnit;
    }
    if (f_vninf) nitro_full(VEHe);
    if (c_vblink != blink || (c_vblink && EVERY(40))) { NC(0x71b07f0ull, VEH, 1, c_vblink & 1); NC(0x71b07f0ull, VEH, 0, c_vblink >> 1 & 1); blink = c_vblink; }
    if (c_vsiren != siren) { NC(0x71c8720ull, VEH, c_vsiren == 1 || c_vsiren == 2); NC(0x71ade20ull, VEH, c_vsiren >= 2); siren = c_vsiren; }
    if (c_vtop != top) { NC(0x71a3360ull, VEH, (float)c_vtop); top = c_vtop; }
    { int d = f_vdrift && (b & 0x800); if (d != h_dr) { h_dr = (u8)d; a_hand(0); } }        /* R1 tenu : adherence 60 / 40 % (valeurs de la 0.7) */
    if (f_vmag) near_vehs(35.f, 4, cb_magnet);
    if (f_vjump && (ed & 2)) { V3 v = MV; v.z += 8.f; vel_set(VEH, v); }
    V3 f = efwd(VEHe); int set = 0; V3 v = MV;
    if (c_vmax) { float s = vlen(v), m = (float)c_vmax / 3.6f; if (s > m) { v = vmul(v, m / s); set = 1; } }
    if (f_vstick && !f_vfly) {                          /* colle a la route : pousse vers le sol quand les roues decollent */
        float h = NF(N_HAG, VEH, 0); if (h < 4.f && h > .9f && v.z > -12.f) { v.z -= 1.1f; set = 1; } stick = 0;
    }
    if (f_vfly) {                                       /* voiture volante : R2 avance, L2 freine, camera = direction */
        if (!nogv) { NC(N_GRAV, VEH, 0); nogv = 1; fly = vlen(v); }
        V3 d = cam_dir(); if (S.open) d = vnorm(vlen(v) > 3.f ? v : f);
        fly += (float)S.r2 * .0028f - (float)S.l2 * .0045f - fly * .0022f; fly = f_clamp(fly, 0.f, 130.f);
        V3 w = vmul(d, fly); v.x += (w.x - v.x) * .10f; v.y += (w.y - v.y) * .10f; v.z += (w.z - v.z) * .10f; set = 1;
        if (fly > 2.f && !S.open) { NC(0x6f61090ull, VEH, ((V3){ pitch_of(d), 0.f, head_of(d) * 57.29578f }), 2, 1); }
    } else if (nogv) { NC(N_GRAV, VEH, 1); nogv = 0; }
    if (f_vwater && !f_vfly) {
        static u8 o[32] __attribute__((aligned(32))); memset(o, 0, 32); V3 p = epos(VEHe); p.z += 2.f; int r = NI(N_WATERP, p, 1, o);
        if (r == 1) { float w = *(float *)o + .75f, z = epos(VEHe).z; if (z < w + .25f) { float k = f_clamp((w - z) * 6.f, 0.f, 9.f); if (v.z < k) { v.z = k; set = 1; } if (z < w && vlen(v) < 60.f && S.r2 > 20 && !S.open) { v = vadd(v, vmul(f, (float)S.r2 * .0016f)); set = 1; } } }
    }
    if (set) vel_set(VEH, v);
    if (f_vautodrive && (S.r2 > 60 || S.l2 > 60) && !S.open) { f_vautodrive = 0; NC(0x711db30ull, ME, 0, 0); say("Tu reprends le volant"); }
    if (f_rainbow && EVERY(3 + (10 - c_rspd) * 3)) { static int k; pt_scan(); if (pt_nr > 8) { do k = (k + 1 + pt_nr / 60) % pt_nr; while (hue_key(pt[pt_ring[k]].rgb) < 1000 && rnd() % 200); pt_apply(k, 0); } }
}
