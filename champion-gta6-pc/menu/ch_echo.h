/* ch_echo.h - « Mon double » (Joueur > Mon double, eteint au depart, plus aucune touche : Krimo 23/12) : un double refait tes 10 dernieres secondes, en boucle.
 * Le menu note ton trajet en continu (20 fois par seconde). Le double est un vrai personnage, conduit par les taches du jeu.
 * Seuils de conduite (avance, relance, recalage, allure) : ceux des personnages suiveurs de Leonida 0.7, relus dans son code. */
#define EC_N 3
#define EC_S 200                                         /* 10 s */
#define EC_DT 50000ull
#define EC_SH 48
enum { EF_JUMP = 1, EF_CLIMB = 2, EF_AIM = 4, EF_AIR = 8 };
typedef struct { V3 p; float h; u8 f; i8_ d[3]; } ec_s;    /* position, cap (radians), etat, direction de la camera */
typedef struct { V3 a; u32 k, us; } ec_sh;                 /* tir : point vise, numero de releve, reste en us */
static ec_s er_s[EC_S]; static ec_sh er_t[EC_SH]; static u32 er_k, er_n, er_tk; static u64 er_nx; static H er_me;   /* journal tournant */
static struct {
    int st, n, nt, i, loops; H h; u64 key, born, clk, last, tk, idle, hold, late; u32 w; int auto_; float bl, th, al; u8 task, fast, fresh; V3 aim, to; ec_s s[EC_S]; ec_sh t[EC_SH];
} ec[EC_N];                                              /* st : 0 libre, 1 attend, 2 modele en chargement, 3 tenue en chargement, 4 joue */
static struct { int st, t; u32 c, d; u8 *r; u64 a; } eo; static int ec_cur = -1;
static int f_ec, c_ecn = 3, c_ecs = 10, c_ecloop, c_eclook, f_ecsh = 1, f_eclt = 1;
static const char *const O_ECL[] = { "Sans fin", "1 fois", "3 fois" }, *const O_ECA[] = { "Comme toi", "Fantôme" };
static int ec_is(const u8 *e) { for (int i = 0; i < EC_N; i++) if (ec[i].st >= 3 && he(ec[i].h) == e) return 1; return 0; }
static void ec_free(int i) { if (ec[i].st >= 3) ped_del(ec[i].h); if (i == ec_cur && ec[i].st == 3 && eo.st) { FC(void, 0x2eee7d0ull, u8 *)(eo.r); NC(0x6faeea0ull, eo.c); eo.st = 0; } ec[i].st = 0; }
static int ec_off(void) { int n = 0; for (int i = 0; i < EC_N; i++) if (ec[i].st) { ec_free(i); n++; } return n; }
static void a_ecoff(int a) { (void)a; if (ec_off()) good("Plus de double"); else bad("Aucun double"); }
/* releve */
static void ec_rec(void)
{
    if (!f_ec) { er_n = 0; return; }
    if (drv() || !same(er_me, ME) || (S.nc_flag && *(volatile int *)S.nc_flag) || NB(0x6f5b5b0ull, ME)) { er_n = 0; er_me = ME; er_nx = g_now; return; }
    u32 w = 0; static u32 lw; static u64 lsh;
    if (NB(N_SHOOT, ME) && g_now - lsh > 80000 && !w_unarmed(w = w_cur())) { ec_sh *t = &er_t[er_tk++ % EC_SH]; aim(&t->a, 0); t->k = er_k; t->us = er_nx > g_now ? (u32)(EC_DT - (er_nx - g_now)) : (u32)EC_DT; lsh = g_now; lw = w; }
    if (g_now < er_nx) return;
    if (g_now - er_nx > 4 * EC_DT) er_n = 0;                                  /* pause, chargement */
    er_nx = er_n ? er_nx + EC_DT : g_now + EC_DT;
    if (er_n && dist(er_s[(er_k - 1) % EC_S].p, MP) > 12.f) er_n = 0;             /* teleport */
    ec_s *s = &er_s[er_k++ % EC_S]; V3 d = cam_dir(); s->p = MP; s->h = head_of(efwd(MEe)); s->d[0] = (i8_)(d.x * 127.f); s->d[1] = (i8_)(d.y * 127.f); s->d[2] = (i8_)(d.z * 127.f);
    s->f = (u8)((NB(N_JUMPING, ME) ? EF_JUMP : 0) | (NB(0x7039090ull, ME) ? EF_CLIMB : 0) | (NF(N_HAG, ME, 0) > 1.4f && !NB(N_SWIM, ME) ? EF_AIR : 0) | (S.l2 > 60 && !S.open && !w_unarmed(w_cur()) ? EF_AIM : 0));
    if (er_n < EC_S) er_n++; (void)lw;
}
/* les dernieres secondes deviennent un double */
static void a_ec(int a)
{
    (void)a; if (!f_ec) { bad("Allume d'abord « Mon double »"); return; } if (drv()) { bad("Descends d'abord du véhicule"); return; }
    int n = (int)er_n, mx = c_ecs * 20; if (n > mx) n = mx; if (n < 20) { bad("Bouge d'abord quelques secondes"); return; }
    u32 k0 = er_k - (u32)n; while (n > 30 && dist(er_s[k0 % EC_S].p, er_s[(k0 + 10) % EC_S].p) < .15f && !(er_tk && er_t[(er_tk - 1) % EC_SH].k < k0 + 10 && er_t[(er_tk - 1) % EC_SH].k >= k0)) { k0++; n--; }   /* debut immobile : coupe */
    float far = 0; for (int i = 1; i < n; i++) { float q = dist(er_s[k0 % EC_S].p, er_s[(k0 + (u32)i) % EC_S].p); if (q > far) far = q; }
    int ns = 0; for (u32 i = 0; i < EC_SH && i < er_tk; i++) if (er_t[(er_tk - 1 - i) % EC_SH].k - k0 < (u32)n) ns++; else break;
    if (far < .8f && !ns) { bad("Bouge d'abord quelques secondes"); return; }
    int b = -1, live = 0; u64 old = ~0ull; for (int i = 0; i < EC_N; i++) if (ec[i].st) live++;
    if (live < c_ecn) { for (int i = 0; i < EC_N; i++) if (!ec[i].st) { b = i; break; } } else { for (int i = 0; i < EC_N; i++) if (ec[i].st && ec[i].st != 2 && ec[i].born < old) { old = ec[i].born; b = i; } if (b >= 0) ec_free(b); }
    if (b < 0) { bad("Une seconde..."); return; }
    __typeof__(ec[0]) *d = &ec[b]; memset(d, 0, sizeof *d); d->n = n; d->key = ekey(MEe); d->born = g_now; d->w = w_cur(); if (w_unarmed(d->w)) d->w = 0;
    for (int i = 0; i < n; i++) d->s[i] = er_s[(k0 + (u32)i) % EC_S];
    for (int i = ns - 1; i >= 0; i--) { d->t[d->nt] = er_t[(er_tk - 1 - (u32)i) % EC_SH]; d->t[d->nt++].k -= k0; }
    for (int i = 1; i < d->nt; i++) if (d->t[i].k - d->t[i - 1].k < 5) d->auto_ = 1;
    d->st = 1; snd(3); say("Ton double arrive...");
}
/* apparition : rappels de pm_tick (ch_look.h) */
static void ec_fail(void) { if (ec_cur >= 0 && ec[ec_cur].st == 2) ec[ec_cur].st = 0; ec_cur = -1; }
static void ec_alpha(int i, float a) { a = f_clamp(a, 0.f, 1.f); if (a == ec[i].al) return; ec[i].al = a; float m = c_eclook ? 130.f : 255.f; if (a >= 1.f && !c_eclook) NC(0x6f5f860ull, ec[i].h); else NC(0x6f5ca20ull, ec[i].h, (int)(a * m), 0); }
static void ec_init(H h)
{
    if (ec_cur < 0 || ec[ec_cur].st != 2) { ped_del(h); return; } __typeof__(ec[0]) *d = &ec[ec_cur]; d->h = h; d->st = 3; d->al = -1.f; ec_alpha(ec_cur, 0.f);
    { u32 gr = (u32)NI(N_GREL, ME); NC(N_SREL, h, gr); }; NC(0x7064320ull, h, 1); NC(N_INV, h, 1); NC(N_RAGDOLL, h, 0);
    if (d->w) { int f = 0; for (int i = 0; i < NEL(D_WEAP); i++) if (D_WEAP[i].h == d->w) { f = D_WEAP[i].f; break; } NC(0x717a0b0ull, h, f & 6 ? 0x07ec6102u : d->auto_ ? 0x037fd086u : 0x07f64b53u, 0x66532ddu); NC(0x7181b10ull, h, 1); }
    memset(&eo, 0, sizeof eo); u32 c; u8 *r; if (wj.st || ekey(MEe) != d->key || !wd_coll(&c, &r)) return;       /* ta tenue du moment, comme la garde-robe */
    if (NB(0x6fb2990ull, ME, c) && FC(int, 0x60383b0ull, u8 *)(r)) {
        static u8 z[32] __attribute__((aligned(32))); z64 s; memset(&s, 0, sizeof s); memset(z, 0, sizeof z); FC(void, 0x1d07e80ull, void *, u64, void *, z64)(r, 6, z, s);
        eo.a = *(u64 *)r; eo.d = *(u32 *)(r + 8); eo.c = c; eo.r = r; eo.st = 1;
    } else NC(0x6faeea0ull, c);
}
static V3 ec_at(int i, float f)
{
    int n = ec[i].n; if (f <= 0.f) return ec[i].s[0].p; if (f >= (float)(n - 1)) return ec[i].s[n - 1].p;
    int k = (int)f; f -= (float)k; V3 a = ec[i].s[k].p, b = ec[i].s[k + 1].p; return vadd(a, vmul(vsub(b, a), f));
}
static float ec_blend(float v) { float b = v <= 1.7f ? (v - .6f) / 1.1f : v <= 4.f ? 1.f + (v - 1.7f) / 2.3f : 2.f + (v - 4.f) / 3.f; return f_clamp(b, .1f, 3.f); }   /* m/s -> allure du jeu */
static float ec_turn(float a) { while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; return a; }
static void ec_go(H h, V3 to, float bl, float hd) { u32 u; __builtin_memcpy(&u, &bl, 4); NC(0x71308a0ull, h, to, 0xffffffff00000000ull | u, 0x3e80000000000000ull, hd, 0, 0, 0, 0, 0); }
static void ec_snap(int i, float f, int k) { __typeof__(ec[0]) *d = &ec[i]; pos_set(d->h, ec_at(i, f), d->s[k].h); d->task = 0; d->late = 0; d->hold = 0; }
static void ec_play(int i)
{
    __typeof__(ec[0]) *d = &ec[i]; u8 *e = he(d->h); if (!e || etype(e) != 3 || NB(0x6f5b5b0ull, d->h)) { ec_free(i); return; }
    u64 dt = g_now - d->last; d->last = g_now; if (dt > 60000) dt = 60000; V3 q = epos(e);
    float f = (float)d->clk / (float)EC_DT; int k = (int)f; if (k > d->n - 1) k = d->n - 1; ec_s *s = &d->s[k];
    V3 p = ec_at(i, f), v = vmul(vsub(ec_at(i, f + 2.f), ec_at(i, f - 2.f)), 5.f), e3 = vsub(p, q), dir = { v.x, v.y, 0 }; float sp = vlen(dir), flat = vlen((V3){ e3.x, e3.y, 0 }), all = vlen(e3); dir = sp > .05f ? vmul(dir, 1.f / sp) : (V3){ 0, 0, 0 };
    float along = vdot(dir, e3); int fly = (s->f & EF_AIR) && (f_abs(v.z) > 3.f || e3.z > .8f);
    /* l'horloge attend un double en retard, et le rattrape s'il est en avance */
    float r = along < -.5f && sp > .3f ? 1.2f : all < 1.f || fly ? 1.f : all > 4.f ? .1f : 1.f - (all - 1.f) * .3f; u64 c0 = d->clk; d->clk += (u64)((float)dt * r);
    int bad_ = all > sp + 1.2f || f_abs(e3.z) > 3.f; if (!bad_) d->late = 0; else if (!d->late) d->late = g_now;
    float lim = 2.f * (sp + 1.2f); if (all > (lim < 8.f ? 8.f : lim) || (d->late && g_now - d->late > 2000000)) { ec_snap(i, f, k); return; }
    /* gestes : saut, escalade, tirs */
    for (; d->i < k; d->i++) { u8 a = d->s[d->i].f, b = d->s[d->i + 1].f; if (b & ~a & EF_CLIMB) { NC(0x711a570ull, d->h, 0); d->hold = g_now + 1200000; d->task = 0; } else if (b & ~a & EF_JUMP) { NC(0x711a130ull, d->h, 0); d->hold = g_now + 700000; d->task = 0; } }
    if (f_ecsh) for (int j = 0; j < d->nt; j++) {
        u64 w = d->t[j].k * EC_DT + d->t[j].us; if (w < c0 || w >= d->clk) continue; V3 g = vnorm(vsub(d->t[j].a, q)), a = vadd(q, ((V3){ g.x * .9f, g.y * .9f, .55f + g.z * .9f })), l = vsub(d->t[j].a, a), m = vsub(MP, a);
        float ll = vdot(l, l), u = ll > .01f ? f_clamp(vdot(m, l) / ll, 0.f, 1.f) : 0.f; if (vlen(vsub(m, vmul(l, u))) < .9f || !d->w) continue;      /* jamais sur toi */
        NC(N_BULLET, a, d->t[j].a, 0x1e, 1, d->w, d->h, 1, -1.f, 1);
    }
    /* conduite */
    u64 age = g_now - d->tk;
    if (fly) { V3 w = vadd(v, vmul(e3, 4.f)); float l = vlen(w); if (l > 60.f) w = vmul(w, 60.f / l); vel_set(d->h, w); d->task = 0; }
    else if (g_now < d->hold) ;
    else if ((s->f & EF_AIM) && d->w) {
        V3 ap = vadd(p, ((V3){ (float)s->d[0] * .1575f, (float)s->d[1] * .1575f, .6f + (float)s->d[2] * .1575f })), to = sp < .3f ? p : vadd(p, vmul(dir, 4.f));
        if (d->task != 3 || age > 3000000 || (age > 350000 && dist(ap, d->aim) > .6f)) { float b = ec_blend(sp); NC(0x7146230ull, d->h, to, ap, sp < .3f ? 0.f : b > 1.f ? b : 1.f, .5f, 1, 0x10, 0, 0, 0); d->task = 3; d->tk = g_now; d->aim = ap; }
    } else if (sp >= .3f || flat > .6f) {
        int m = 8; for (; m < 24; m += 4) { V3 a = vsub(ec_at(i, f + (float)(m + 4)), p), c = vsub(ec_at(i, f + (float)(m + 4) * .5f), p); float l = vlen((V3){ a.x, a.y, 0 }); if (l > .3f && f_abs(a.x * c.y - a.y * c.x) / l > .35f) break; }   /* point vise : 0,4 a 1,2 s devant, moins dans les virages */
        V3 to = ec_at(i, f + (float)m), g = vsub(to, q); g.z = 0; float b = ec_blend(sp), hd = 40000.f; if (sp < .3f) { to = p; g = e3; g.z = 0; b = flat > 3.f ? 2.f : 1.f; hd = s->h; } else if (vlen(g) < 1.5f) { to = vadd(p, vmul(dir, 1.5f)); g = dir; }
        float th = f_atan2(g.y, g.x); V3 rest = vsub(d->to, q); rest.z = 0;
        if (d->task != 1 || age > 1000000 || (age > 150000 && (f_abs(b - d->bl) > .2f || f_abs(ec_turn(th - d->th)) > .3f || (sp >= .3f && vlen(rest) < .3f * sp + .5f)))) { ec_go(d->h, to, b, hd); d->to = to; d->task = 1; d->tk = g_now; d->bl = b; d->th = th; }
    } else {
        float dh = f_abs(ec_turn(s->h - head_of(efwd(e)))); if (dh > .21f && (d->task != 2 || age > 1000000)) { NC(0x7129cd0ull, d->h, s->h, 1000); d->task = 2; d->tk = g_now; } else if (dh <= .21f && (d->task != 4 || age > 2000000)) { NC(0x7122410ull, d->h, 2600); d->task = 4; d->tk = g_now; }
    }
    if (sp > 4.f && along > .8f) { NC(0x7060ef0ull, d->h, 1.f + .15f * f_clamp((along - .8f) / 1.5f, 0.f, 1.f)); d->fast = 1; } else if (d->fast) { NC(0x7053c80ull, d->h); d->fast = 0; }
    if (dist(q, MP) < 3.f) NC(0x6f6d830ull, d->h, ME, 1); for (int j = 0; j < i; j++) if (ec[j].st == 4 && he(ec[j].h) && dist(epos(he(ec[j].h)), q) < 3.f) NC(0x6f6d830ull, d->h, ec[j].h, 1);
    /* boucle : si l'arrivee est loin du depart, il s'efface puis reapparait au debut */
    u64 end = (u64)(d->n - 1) * EC_DT; int gap = dist(d->s[0].p, d->s[d->n - 1].p) > 2.f, last = c_ecloop && d->loops + 1 >= (c_ecloop == 1 ? 1 : 3); float a = 1.f;
    if (gap || last) a = d->clk + 300000 > end ? (float)(end > d->clk ? end - d->clk : 0) / 300000.f : 1.f; if ((gap || !d->loops) && d->clk < 300000 && d->fresh) a = (float)d->clk / 300000.f; ec_alpha(i, a);
    if (f_eclt && a > .3f) { static const u8 C[EC_N][3] = { { 218, 26, 44 }, { 30, 90, 255 }, { 235, 240, 255 } }; V3 l = q; l.z += .4f; NC(0x6f80860ull, l, (int)C[i][0], (int)C[i][1], (int)C[i][2], 4.f, 3.f * a); }
    if (d->clk >= end) { if (last) { ec_free(i); return; } d->loops++; d->clk = 0; d->i = 0; d->fresh = (u8)gap; if (gap) ec_snap(i, 0.f, 0); }
}
static void ec_tick(void)
{
    if (!f_ec) ec_off(); ec_rec();
    for (int i = 0; i < EC_N; i++) {
        __typeof__(ec[0]) *d = &ec[i]; if (d->st == 4) { ec_play(i); continue; }
        if (d->st == 1 && ec_cur < 0) { pm_yield(); if (pm.st || gd_q > 0 || wj.st) continue; if (!z_room() || !pm_start(d->key, PM_ECHO)) { d->st = 0; snd(6); continue; } pm.p = d->s[0].p; pm.hd = d->s[0].h; ec_cur = i; d->st = 2; }
        else if (d->st == 3) {
            if (!he(d->h)) { ec_free(i); if (i == ec_cur) ec_cur = -1; continue; }
            if (eo.st) { int r = NB(0x6fadd30ull, eo.a, eo.d); if (!r && ++eo.t < 120) continue; if (r) NC(0x6facbf0ull, d->h, eo.a, eo.d, 0); FC(void, 0x2eee7d0ull, u8 *)(eo.r); NC(0x6faeea0ull, eo.c); eo.st = 0; }
            d->st = 4; d->last = g_now; d->fresh = 1; ec_cur = -1; ec_snap(i, 0.f, 0);
        }
    }
    if (ec_cur >= 0 && !ec[ec_cur].st) { if (!(pm.st && pm.mode == PM_ECHO)) ec_cur = -1; }
}
