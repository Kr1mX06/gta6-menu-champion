/* ch_banc.h - s'asseoir sur un banc, en haut de son dossier (pieds sur l'assise) ou au bord d'un muret.
 * Le banc est trouve par sa forme (rayons), pas par son nom : assise, dossier, sens. Animations de Jason assis, deja dans le jeu.
 * La place du bassin est mesuree sur le squelette puis corrigee : pas besoin de connaitre l'origine de l'animation. */
#pragma clang attribute push(__attribute__((minsize)), apply_to = function)     /* menu presque plein : 1 Mo au plus */
#define BK_G 15
#define BK_PAS .2f
#define BK_ECART .25f        /* vu en jeu le 27/12 (2 captures) : le corps affiche est 25 cm plus haut que les os mesures */
static const u32 BK_D[] = { 0x3c19b644u, 0x9bacfca1u, 0xd61c2178u };      /* banc penche en avant, banc mains sur cuisses, rebord */
static int bk_st, bk_i, bk_dn, bk_dos, bk_fait, bk_neutre, bk_mal, bk_tour; static float bk_sol;
static u8 bk_h[BK_G * BK_G], bk_c[BK_G * BK_G];       /* hauteurs en cm, 0 = rien ; cases du banc choisi */ static u64 bk_t, bk_tv; static H bk_me;
static V3 bk_o, bk_g, bk_f, bk_s, bk_top, bk_off, bk_cur; static float bk_cap, bk_drop; static u32 bk_arme; static u8 bk_par[0x98] __attribute__((aligned(16)));
static V3 bk_xy(V3 a, V3 d, float k, float z) { return (V3){ a.x + d.x * k, a.y + d.y * k, z }; }
/* hauteur touchee en tombant de haut a bas (au-dessus du sol) ; -1 = rien de plat */
static NOI float bk_bas(V3 p, float haut, float bas) { V3 h; if (!los(((V3){ p.x, p.y, bk_sol + haut }), ((V3){ p.x, p.y, bk_sol + bas }), 0x11, ME, &h, 0) || los_n.z < .7f) return -1.f; return h.z - bk_sol; }
static float bk_assise(V3 p, float z) { float h = bk_bas(p, z + .12f, z - .12f); return h > 0.f && f_abs(h - z) < .09f ? h : -1.f; }
static void bk_lache(int fondu)
{
    if (bk_st >= 3 && he(bk_me)) {
        NC(0x711db30ull, bk_me, 0, 0); V3 p = bk_o;
        if (fondu) { V3 q = bk_xy(bk_s, bk_f, .62f, 0), a = bk_xy(bk_s, bk_f, .1f, bk_sol + bk_s.z + .35f), h; if (!los(a, ((V3){ q.x, q.y, a.z }), 0x13, ME, 0, 0) && los(((V3){ q.x, q.y, a.z }), ((V3){ q.x, q.y, bk_sol - .5f }), 0x11, ME, &h, 0) && f_abs(h.z - bk_sol) < .25f) p = ((V3){ q.x, q.y, h.z + bk_o.z - bk_sol }); NC(N_SETPOSN, bk_me, p, 1, 1, 1, 0.f); }
        NC(N_FREEZE, bk_me, 0); if (bk_arme && fondu) NC(0x717ebc0ull, bk_me, bk_arme, 1, 0, 1, 1, 0); bk_arme = 0;
    }
    if (bk_st >= 2 && bk_dn < NEL(BK_D)) NC(0x70d0d30ull, BK_D[bk_dn]);
    bk_st = 0; bk_on = 0;
}
static void bk_rate(const char *s) { bk_lache(1); bad(s); }
static int bk_libre(void)
{
    if (drv()) { bad("Descends d'abord du véhicule"); return 0; } if (f_nc) { bad("Coupe d'abord le noclip"); return 0; }
    if (tl_seul > 0 || c_toile || tl_left) { bad("Pose-toi d'abord, la Toile est active"); return 0; } if (vlen(MV) > 4.f || tp.st || pm.st) { say("Arrête-toi près du banc"); return 0; }
    return 1;
}
static void a_banc(int m)
{
    if (m == 2) { if (bk_st) bk_lache(1); return; }
    if (bk_st >= 3) { if (m == 1 && !bk_dos) { bad("Pas de dossier ici"); return; } if (bk_mode != m) { bk_mode = m; bk_fait = 0; bk_t = g_now; } return; }
    if (bk_st || !bk_libre()) return; V3 h; if (!los(MP, vadd(MP, ((V3){ 0, 0, -1.6f })), 0x11, ME, &h, 0)) { bad("Pose les pieds par terre"); return; }
    V3 f = efwd(MEe); f.z = 0; f = vnorm(f); bk_sol = h.z; bk_o = MP; bk_g = vadd(MP, vmul(f, .5f)); bk_mode = m; bk_me = ME; bk_i = 0; bk_st = 1;
}
/* les cases trouvees : garde l'assise la plus proche, son axe long, puis cherche le dossier */
static int bk_ec(int a, int b) { int d = bk_h[a] - bk_h[b]; return d < 8 && d > -8; }
static V3 bk_case(int i) { return (V3){ bk_g.x + (float)(i % BK_G - BK_G / 2) * BK_PAS, bk_g.y + (float)(i / BK_G - BK_G / 2) * BK_PAS, 0 }; }
static int bk_trouve(void)
{
    int b = -1; float bd = 9e9f;
    for (int e = 70; e < 126 && b < 0; e += 55) for (int i = 0; i < BK_G * BK_G; i++) {
        if (!bk_h[i] || bk_h[i] > e) continue; int x = i % BK_G, y = i / BK_G, v = 0;
        for (int k = 0; k < 4; k++) { int u = x + (int[]){ 1, -1, 0, 0 }[k], w = y + (int[]){ 0, 0, 1, -1 }[k]; if (u >= 0 && u < BK_G && w >= 0 && w < BK_G && bk_h[w * BK_G + u] && bk_ec(w * BK_G + u, i)) v++; }
        V3 p = bk_case(i); p.z = MP.z; float d = dist(p, bk_xy(MP, vsub(bk_g, MP), .5f, MP.z)); if (v && d < bd) { bd = d; b = i; }
    }
    if (b < 0) return 0; memset(bk_c, 0, sizeof bk_c); bk_c[b] = 1; float z = bk_bas(bk_case(b), .01f * bk_h[b] + .1f, .01f * bk_h[b] - .1f), n = 0, mx = 0, my = 0, xx = 0, yy = 0, xy = 0;
    if (z < 0.f) return 0; for (int go = 1; go;) { go = 0; for (int i = 0; i < BK_G * BK_G; i++) { if (bk_c[i] || !bk_h[i] || !bk_ec(i, b)) continue; int x = i % BK_G, y = i / BK_G; if ((x && bk_c[i - 1]) || (x < BK_G - 1 && bk_c[i + 1]) || (y && bk_c[i - BK_G]) || (y < BK_G - 1 && bk_c[i + BK_G])) bk_c[i] = 1, go = 1; } }
    for (int i = 0; i < BK_G * BK_G; i++) if (bk_c[i]) { float x = (float)(i % BK_G - BK_G / 2) * BK_PAS, y = (float)(i / BK_G - BK_G / 2) * BK_PAS; n++; mx += x; my += y; xx += x * x; yy += y * y; xy += x * y; }
    mx /= n; my /= n; xx = xx / n - mx * mx; yy = yy / n - my * my; xy = xy / n - mx * my; float r = f_sqrt((xx - yy) * (xx - yy) + 4.f * xy * xy), g1 = (xx + yy + r) * .5f, g2 = (xx + yy - r) * .5f, a = .5f * f_atan2(2.f * xy, xx - yy);
    int lg = g1 > 2.2f * g2 + .01f; V3 L = { f_cos(a), f_sin(a), 0 }, c = bk_case(b), hp = { 0, 0, 0 }; float best = 9.f; bk_dos = 0;
    /* dossier : mur le plus proche a 30 puis 18 cm au-dessus de l'assise ; un accoudoir regarde dans la longueur, refuse */
    for (int e = 0; e < 2 && best > 8.f; e++) for (int k = 0; k < 24; k++) {
        V3 d = { f_cos((float)k * .2617994f), f_sin((float)k * .2617994f), 0 }, o = { c.x, c.y, bk_sol + z + (e ? .18f : .30f) }, h; if (!los(o, vadd(o, vmul(d, 1.f)), 0x11, ME, &h, 0)) continue;
        V3 q = los_n; if (f_abs(q.z) > .6f) continue; q.z = 0; q = vnorm(q); float l = dist(h, o); if (vdot(q, d) > -.3f || (lg && f_abs(vdot(q, L)) > .5f) || l >= best) continue; best = l; hp = h; bk_f = q;
    }
    V3 T; int dos = best < 8.f; if (dos && bk_assise(bk_xy(hp, bk_f, .68f, 0), z) > 0.f) dos = 0;      /* plus de 68 cm de fond : mur derriere un muret, pas un dossier */
    if (!dos) {        /* sens : la face du muret vue par le joueur ; sinon l'axe long du banc */
        V3 m = vsub(MP, c), o = { MP.x, MP.y, bk_sol + z - .12f }, h; m.z = 0; bk_f = lg ? (V3){ -L.y, L.x, 0 } : vnorm(m); hp = c;
        if (los(o, bk_xy(o, vsub(c, MP), 1.f, o.z), 0x11, ME, &h, 0) && f_abs(los_n.z) < .5f) { V3 q = los_n; q.z = 0; q = vnorm(q); if (!lg || f_abs(vdot(q, L)) < .5f) bk_f = q; }
        if (vdot(bk_f, m) < 0.f) bk_f = vmul(bk_f, -1.f);
    }
    T = (V3){ -bk_f.y, bk_f.x, 0 }; float s = vdot(vsub(MP, c), T), ok = 0; s = f_clamp(s, -1.2f, 1.2f);
    /* place la plus proche du joueur avec 25 cm d'assise de chaque cote ; a defaut (bloc etroit), la place seule */
    for (int e = 0; e < 2 && !ok; e++) for (int k = 0; k < 20 && !ok; k++) { V3 p = bk_xy(c, T, s + (k & 1 ? .1f : -.1f) * (float)((k + 1) / 2), 0); if (bk_assise(p, z) > 0.f && (e || (bk_assise(bk_xy(p, T, .25f, 0), z) > 0.f && bk_assise(bk_xy(p, T, -.25f, 0), z) > 0.f))) { c = p; ok = 1; } }
    if (!ok) return 0; float av = 0, ar = 0; for (int k = 1; k <= 8; k++) { if (av > (float)(k - 1) * .08f - .01f && bk_assise(bk_xy(c, bk_f, (float)k * .08f, 0), z) > 0.f) av = (float)k * .08f; if (ar > (float)(k - 1) * .08f - .01f && bk_assise(bk_xy(c, bk_f, (float)-k * .08f, 0), z) > 0.f) ar = (float)k * .08f; }
    if (z > .72f && av + ar < .15f) return 0;       /* rambarde trop fine */
    float w = (av + ar) * .5f; if (!dos) { bk_s = bk_xy(c, bk_f, av - (w < .25f ? w : .25f), z); return 1; }
    V3 o = { c.x, c.y, bk_sol + z + .2f }, h; if (los(o, bk_xy(o, bk_f, -1.f, o.z), 0x11, ME, &h, 0)) hp = h;
    float l = vdot(vsub(c, hp), bk_f); bk_s = bk_xy(c, bk_f, f_clamp(.2f, 0.f, l + av) - l, z);
    float hm = 0; for (int k = 0; k < 8; k++) { V3 p = bk_xy(bk_xy(c, bk_f, -l, 0), bk_f, .01f - .035f * (float)k, 0); float t = bk_bas(p, z + 1.f, z + .15f); if (t > hm + .02f) { hm = t; bk_top = p; bk_top.z = t; } }
    bk_dos = hm > z + .18f && hm < z + .8f; return 1;
}
static void bk_joue(void)
{
    u32 d = BK_D[bk_dn], c = 0x44e21c90u, un = 1; float u = 1.f, b = .3f; i32 dur = -1; memset(bk_par, 0, sizeof bk_par);
    memcpy(bk_par + 8, &d, 4); memcpy(bk_par + 0xc, &c, 4); memcpy(bk_par + 0x14, &u, 4); memcpy(bk_par + 0x18, &u, 4); memcpy(bk_par + 0x20, &b, 4); memcpy(bk_par + 0x24, &b, 4); memcpy(bk_par + 0x28, &dur, 4); memcpy(bk_par + 0x38, &un, 4); memcpy(bk_par + 0x50, &b, 4);
    NC(0x713e140ull, ME, bk_par);
}
static V3 bk_os(u32 n) { V3 z = { 0, 0, 0 }; return NV(N_BONE, ME, (int)n, z); }
/* bassin voulu dans le monde. dossier : au moins la longueur de jambe au-dessus de l'assise, sinon les pieds la traversent */
static V3 bk_but(void)
{
    V3 p = bk_mode ? bk_xy(bk_top, bk_f, .03f, bk_top.z + .09f) : (V3){ bk_s.x, bk_s.y, bk_s.z + .09f + (bk_s.z < .44f ? (.44f - bk_s.z) * .5f : 0) };
    if (bk_mode && p.z < bk_s.z + bk_drop + .08f) p.z = bk_s.z + bk_drop + .08f;
    p = bk_xy(p, bk_f, -.01f * (float)c_bkr[bk_mode], p.z + bk_sol - BK_ECART + .01f * (float)c_bkh[bk_mode]); return p;
}
static V3 bk_place(void) { V3 p = bk_but(); p = bk_xy(p, bk_f, -bk_off.y, p.z - bk_off.z); p.x -= bk_f.y * bk_off.x; p.y += bk_f.x * bk_off.x; return p; }      /* off : bassin - origine, repere droite / avant / haut */
static void bk_tick(void)
{
    int rq = __atomic_exchange_n(&bk_req, 0, __ATOMIC_ACQ_REL); if (bk_st && !same(bk_me, ME)) { bk_lache(0); return; }
    if (rq) { if (rq == 2) { if (bk_st >= 3) { bk_lache(1); return; } } else if (bk_st >= 3) { if (bk_dos) a_banc(!bk_mode); else bad("Pas de dossier ici"); } else a_banc(0); }
    if (!bk_st) return; if (bk_st < 3 && (dist(MP, bk_o) > 2.5f || drv())) { bk_lache(0); return; }
    if (bk_st == 1) {
        for (int k = 0; k < 45 && bk_i < BK_G * BK_G; k++, bk_i++) { float h = bk_bas(bk_case(bk_i), 1.5f, .2f); bk_h[bk_i] = h >= .34f && h <= 1.25f ? (u8)(h * 100.f + .5f) : 0; }
        if (bk_i < BK_G * BK_G) return; if (!bk_trouve()) { bk_st = 0; say("Ni banc ni muret à côté de toi"); return; }
        if (bk_mode && !bk_dos) { bk_mode = 0; say("Pas de dossier ici : assis normalement"); } bk_dn = 0; bk_st = 2; bk_t = g_now; while (bk_dn < NEL(BK_D) && !NB(0x70d1830ull, BK_D[bk_dn])) bk_dn++;
    }
    if (bk_st == 2) {
        if (bk_dn >= NEL(BK_D)) { bk_rate("Animation absente du jeu"); return; }
        if (!NB(0x70d1940ull, BK_D[bk_dn])) { if (g_now - bk_t > 6000000) bk_rate("Animation pas chargée, réessaie"); else NC(0x70d12e0ull, BK_D[bk_dn]); return; }
        if (S.em_req && S.em_play && *S.em_play) *S.em_req = -1;
        bk_off = (V3){ 0, 0, .21f }; bk_drop = .6f; bk_cap = head_of(bk_f); bk_fait = bk_mal = bk_neutre = bk_tour = 0;
        bk_cur = bk_place(); NC(N_FREEZE, ME, 1); pos_set(ME, bk_cur, bk_cap); bk_joue(); bk_arme = w_cur(); if (w_unarmed(bk_arme)) bk_arme = 0; else NC(0x717ebc0ull, ME, 0xa2719263u, 1, 0, 1, 1, 0); bk_st = 3; bk_on = 1; bk_t = bk_tv = g_now; return;
    }
    /* se lever : stick, visee, vehicule, vol, teleport, mort */
    int sx = (int)S.lx - 128, sy = (int)S.ly - 128, pousse = sx * sx + sy * sy > 80 * 80; if (!pousse) bk_neutre = 1;
    if ((pousse && bk_neutre && g_now - bk_t > 700000) || S.l2 > 120 || S.r2 > 120) { bk_lache(1); return; }
    if (drv() || f_nc || tl_seul > 0 || tp.st || dist(MP, bk_cur) > 3.f || NI(N_HP, ME) <= 0) { bk_lache(0); return; }
    /* mesure du squelette, puis corrections espacees (les os datent de l'image d'avant) */
    if (g_now - bk_t > 550000 && g_now - bk_tv > (bk_fait < 3 ? 300000u : 700000u)) {
        bk_tv = g_now; V3 b = bk_os(0x8133de19u), l = bk_os(0x3ec3bb37u), r = bk_os(0xafce3373u), e = epos(MEe), v = vsub(b, e), j = vsub(vmul(vadd(l, r), .5f), b); float dr = b.z - (l.z < r.z ? l.z : r.z);
        if (vlen(v) > 2.f || vlen(j) > 1.6f || dr > .74f) {        /* debout ou illisible : autre animation, sinon on rend la main */
            if (++bk_mal < 2) return; if (bk_fait) { bk_lache(1); return; } int n = bk_dn + 1; while (n < NEL(BK_D) && !NB(0x70d1830ull, BK_D[n])) n++;
            if (n >= NEL(BK_D)) { sp_dit(233, 0, (u32)(int)(f_clamp(dr, 0.f, 2.f) * 100.f)); bk_rate("Le jeu a refusé l'animation"); return; } bk_lache(1); bk_dn = n; bk_st = 2; bk_t = g_now; return;
        }
        bk_mal = 0;
        if (bk_fait < 3) {
            j.z = 0; if (!bk_fait && !bk_tour && vlen(j) > .15f) { j = vnorm(j); float cs = vdot(j, bk_f), sn = bk_f.x * j.y - bk_f.y * j.x; if (cs < .87f) { bk_tour = 1; bk_cap -= f_atan2(sn, cs); NC(0x6f5fa60ull, ME, bk_cap); return; } }       /* animation tournee : pieds vers l'avant du banc */
            bk_drop = f_clamp(dr, .2f, .65f); bk_off = (V3){ v.x * bk_f.y - v.y * bk_f.x, vdot(v, bk_f), v.z };
            if (++bk_fait == 3) { sp_dit(230 + bk_mode, (u32)bk_dn | (u32)bk_dos << 2 | (u32)bk_tour << 3, (u32)(int)(bk_s.z * 100.f)); sp_dit(232, (u32)(int)(f_clamp(v.z, -1.2f, 1.2f) * 100.f + 128.f), (u32)(int)(dr * 100.f)); V3 q = bk_os(0x6686685cu); sp_dit(234, (u32)(int)(f_clamp(e.z - bk_cur.z, -1.2f, 1.2f) * 100.f + 128.f), (u32)(int)(f_clamp(q.z - e.z, -1.2f, 1.2f) * 100.f + 128.f)); }
        }
    }
    V3 p = bk_place(), d = vsub(p, bk_cur); if (vdot(d, d) > 1e-6f) { bk_cur = vlen(d) < .01f ? p : vadd(bk_cur, vmul(d, .2f)); NC(N_SETPOSN, ME, bk_cur, 1, 1, 1, 0.f); }
}
#pragma clang attribute pop
