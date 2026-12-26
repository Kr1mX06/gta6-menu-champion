/* krm_film.h - en-tete vivant du menu CHAMPION : un film 3D calcule en direct (Krimo 2026-12-22 : "un truc anime, limite une video").
 * La camera vole sans coupure : mer, plage, rues, tours, retour sur la mer. Ville infinie tiree d'une formule (aucune image stockee).
 * Titre CHAMPION pose sur l'eau, jets rouge / bleu / rouge derriere et devant. Suit l'heure, la meteo et les etoiles (KG_L, g_kx).
 * Methode : demi-definition, un rayon par colonne sur une grille d'immeubles, mer = reflet de la colonne deja faite ; tranches de
 * 32 colonnes agrandies x2 puis titre et textes a pleine definition. Inclus par krm_glass2.h sous KRM_FILM.
 * API : kv_tick(buf, ...) 1 fois par image, puis kv_draw(ws, buf, emit) ; meme buf = KV_BUFSZ octets, alignes 32. */
#pragma once
#define KV_IX ((int)KG_M + 4)                 /* interieur du bandeau, sous le lisere */
#define KV_IY ((int)(KG_M + KG_GY) + 4)
#define KV_OW ((int)KG_PW - 8)
#define KV_OH ((int)(KU_ART * KG) - 8)
#define KV_R (46.f * KG - 4.f)
#define KV_FW (KV_OW / 2)
#define KV_FH (KV_OH / 2 + 1)
#define KV_SC 32
#define KV_PX ((KV_SC + 1) * 4)               /* pas d'une ligne de la tranche (uint16) */
#define KV_PXSZ ((KV_SC + 1) * (KV_FH + 1) * 8)
#define KV_BUFSZ (KV_PXSZ + 64 * 64 + 512 * 16)   /* tranche + bruit + cache des immeubles : le tampon doit rester intact entre deux images */
#define KV_F 235.f                            /* focale (px demi-definition) */
#define KV_CELL 46.f
#define KV_WRAP (896 * KV_CELL)                       /* longueur du parcours avant de repasser au meme endroit (12 min) */
#define KV_SPD 54.f
#define KV_FAR 1450.f
#define KV_HMAX 185.f                         /* plus haut immeuble (la tour Eiffel fait 300) */
#define KV_NP 26                              /* points par fumee */
#define KV_TB 166                             /* pied du titre (px dans l'interieur) = ligne d'eau */

typedef __m128 kv4;
static inline kv4 kv_set(float r, float g, float b) { return _mm_setr_ps(r, g, b, 0.f); }
static inline kv4 kv_c(kc c) { return _mm_setr_ps(c.r / 255.f, c.g / 255.f, c.b / 255.f, 0.f); }
static inline kv4 kv_mul(kv4 a, float k) { return _mm_mul_ps(a, _mm_set1_ps(k)); }
static inline kv4 kv_mix(kv4 a, kv4 b, float t) { return _mm_add_ps(a, _mm_mul_ps(_mm_sub_ps(b, a), _mm_set1_ps(t))); }
static inline kv4 kv_add(kv4 a, kv4 b, float k) { return _mm_add_ps(a, _mm_mul_ps(b, _mm_set1_ps(k))); }
static inline int kv_fl(float x) { return _mm_cvttss_si32(_mm_floor_ss(_mm_setzero_ps(), _mm_set_ss(x))); }
static inline float kv_sin(float x)           /* x en tours */
{
    x -= (float)kv_fl(x + .5f);
    float y = x * (8.f - 16.f * fabsf(x));
    return y * (.775f + .225f * fabsf(y));
}
static inline uint32_t kv_h(uint32_t a, uint32_t b) { uint32_t h = a * 0x9e3779b1u ^ b * 0x85ebca77u; h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u; return h ^ h >> 15; }
static inline float kv_abs(float x) { return fabsf(x); }
static inline float kv_cl(float x) { return x < 0.f ? 0.f : x > 1.f ? 1.f : x; }
static inline float kv_ss(float x) { x = kv_cl(x); return x * x * (3.f - 2.f * x); }

typedef struct { float x, y, w, a; } kv_tp;
typedef struct { float x, y, ux, uy, s; int on; } kv_jet;
static uint8_t (*g_kvn)[64];                 /* bruit : nuages, vagues, fumee */
static struct {
    int init, pass, type, near_, cat, sel, nsea;
    float t, tp, topen, sweep, camx, camy, camz, fx, fz, hor, roll, sunx, suny, sea, fl, yaw;
    kv4 sky[KV_FH + 60], sun, lt, haze, deep, amb, dir; float dirl[4], night, wet, sung;
    float pz[128], pa[128];
    kv_tp tr[3][KV_NP]; kv_jet j[3];
    float hx, hy, ha, hb;                     /* helicoptere de police */
    int16_t in0[KV_OH];
    struct { float t, l; } ef[3]; int nef;    /* tours Eiffel visibles : distance, ecart a droite ; la plus loin d'abord */
    float pkx[2], pkz[2]; int npk;            /* Parc des Princes : centres */
    float efc, party;                         /* eclairage de la tour : 0 or, 1 bleu et rouge ; fete : confettis (temps restant) */
    float trx[3][2];                          /* fumee j : x mini, x maxi */
} KV;

static inline __attribute__((always_inline)) float kv_n(float x, float y)
{
    __m128 v = _mm_setr_ps(x, y, 0, 0), f = _mm_floor_ps(v); __m128i q = _mm_cvttps_epi32(f); f = _mm_sub_ps(v, f);
    f = _mm_mul_ps(_mm_mul_ps(f, f), _mm_sub_ps(_mm_set1_ps(3.f), _mm_add_ps(f, f)));
    int ix = _mm_cvtsi128_si32(q), iy = _mm_extract_epi32(q, 1), i0 = ix & 63, i1 = (ix + 1) & 63; const uint8_t *a = g_kvn[iy & 63], *b = g_kvn[(iy + 1) & 63];
    float fx = _mm_cvtss_f32(f), fy = _mm_cvtss_f32(_mm_movehdup_ps(f)), a0 = a[i0], b0 = b[i0];
    float u = a0 + ((float)a[i1] - a0) * fx, w = b0 + ((float)b[i1] - b0) * fx;
    return (u + (w - u) * fy) * (1.f / 255.f);
}
/* parcours de la camera, periodique sur KV_WRAP */
static inline float kv_pz(float x) { return 120.f + 330.f * kv_sin(x * (16.f / KV_WRAP)) + 70.f * kv_sin(x * (11.f / KV_WRAP) + .2f); }
static inline float kv_pa(float x) { return 78.f + 46.f * kv_sin(x * (16.f / KV_WRAP) + .03f) + 16.f * kv_sin(x * (27.f / KV_WRAP)); }

/* Paris : une tour Eiffel et un Parc des Princes tous les KV_PER metres, en alternance */
#define KV_PER (28 * KV_CELL)
static float kv_efz(float x) { float z = kv_pz(x) + 330.f; return z < 430.f ? 430.f : z; }
static float kv_pkz(float x) { float z = kv_pz(x) + 215.f; return z < 330.f ? 330.f : z; }
/* trajectoires des jets : bezier a 3 points (x, y, taille) dans l'image demi-definition */
static const float KV_BZ[4][9] = {
    { -30, 84, 15,  150, 40, 12,  440, 14, 6 },      /* derriere le titre, monte et s'eloigne */
    { 420, 20, 4,   250, 34, 12, -110, 88, 60 },     /* arrive du fond, passe devant */
    { 285, 104, 7,  292, 50, 8,   330, -30, 11 },    /* chandelle au-dessus de la ville */
    { -70, 98, 44,  150, 78, 22,  450, 8, 7 } };     /* rase l'eau devant le titre, repart au fond */
static void kv_path(int type, float u, float *x, float *y, float *s)
{
    const float *b = KV_BZ[type]; float v = 1.f - u, a = v * v, m = 2.f * u * v, c = u * u;
    *x = a * b[0] + m * b[3] + c * b[6]; *y = a * b[1] + m * b[4] + c * b[7]; *s = a * b[2] + m * b[5] + c * b[8];
}
static __attribute__((noinline, minsize)) void kv_jets(void)
{
    const float D = KV.type == 1 ? 3.4f : KV.type == 2 ? 3.2f : 4.2f;
    float tau = KV.t - KV.tp;
    for (int j = 0; j < 3; j++) {
        float off = (float)(j - 1); KV.trx[j][0] = 1e9f; KV.trx[j][1] = -1e9f;
        for (int i = 0; i < KV_NP; i++) {
            float te = tau - i * .095f, x, y, s, x2, y2, s2; kv_tp *p = &KV.tr[j][i];
            p->a = 0.f; p->x = -1e4f; p->y = p->w = 0.f;
            if (te < 0.f || KV.wet > 0.f) continue;
            float u = te / D; if (u > 1.25f) continue;
            kv_path(KV.type, u, &x, &y, &s); kv_path(KV.type, u + .01f, &x2, &y2, &s2);
            float dx = x2 - x, dy = y2 - y, l = 1.f / sqrtf(dx * dx + dy * dy + 1e-6f); dx *= l; dy *= l;
            float sp = s * (KV.type == 2 ? .55f + 2.2f * u * u : .62f), back = (off != 0.f ? .55f : 0.f) * s, age = i * .095f;
            x += -dy * off * sp - dx * back; y += dx * off * sp - dy * back;
            if (!i) { KV.j[j] = (kv_jet){ x, y, dx, dy, s, u < 1.2f }; }
            x -= dx * s * .9f; y -= dy * s * .9f;
            p->x = x + age * 1.5f; p->y = y + age * age * .8f; p->w = s * .10f + age * (.6f + s * .10f) + .6f;
            p->a = .95f * (1.f - age / (KV_NP * .095f)) * kv_cl(i * .9f + .3f);
            if (p->x - p->w * 1.5f < KV.trx[j][0]) KV.trx[j][0] = p->x - p->w * 1.5f; if (p->x + p->w * 1.5f > KV.trx[j][1]) KV.trx[j][1] = p->x + p->w * 1.5f;
        }
    }
    if (tau < 0.f || KV.wet > 0.f || tau > D * 1.25f) KV.j[0].on = KV.j[1].on = KV.j[2].on = 0;
}
static void kv_kick(int near_) { if (KV.t - KV.tp < 2.2f) return; if (near_) KV.party = 5.f; KV.tp = KV.t; KV.pass++; KV.type = near_ ? (KV.pass & 1 ? 1 : 3) : KV.pass & 3; }

typedef struct { uint32_t id; uint8_t kind, pal, crown; float h, h2, in; } kv_b;   /* kind 0 rien, 1 carre, 2 rond, 3 carre + etage en retrait, 4 bateau */
typedef struct { int32_t k; uint32_t id; uint16_t qh, qh2; uint8_t qin, kind, pal, crown; } kv_bc;
_Static_assert(sizeof(kv_bc) == 16, "kv_bc");
static kv_bc *g_kvb;
/* 1 fois par image ; dt en secondes ; open = le menu vient de s'ouvrir */
static __attribute__((noinline, minsize)) void kv_tick(void *buf, float dt, int open, int cat, int sel)
{
    if (!KV.init) {
        KV.init = 1; uint32_t h = 7; g_kvn = (void *)((uint8_t *)buf + KV_PXSZ); g_kvb = (void *)((uint8_t *)buf + KV_PXSZ + 64 * 64); memset((void *)g_kvb, 0, 512 * 16);
        for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) { h = kv_h(h, (uint32_t)(y * 64 + x)); g_kvn[y][x] = (uint8_t)(h >> 9); }
        for (int Y = 0; Y < KV_OH; Y++) {
            float yy = Y + .5f, d = yy < KV_R ? KV_R - yy : yy > KV_OH - KV_R ? yy - (KV_OH - KV_R) : 0.f; if (d > 0.f) d += .5f;
            float q = KV_R * KV_R - d * d; KV.in0[Y] = d > 0.f ? (int16_t)ceilf(KV_R - (q > 0.f ? sqrtf(q) : 0.f)) : 0;
        }
        KV.t = 14.f; KV.tp = 10.f; KV.sweep = -1.f;
    }
    if (open) { KV.topen = KV.t; KV.tp = KV.t - .15f; KV.type = 3; KV.pass = 1; KV.sweep = -.9f; KV.cat = cat; KV.sel = sel; KV.party = 6.f; }
    if (KV.party > 0.f) KV.party -= dt;
    if (dt > .1f) dt = .1f;
    KV.t += dt; if (KV.t > KV_WRAP / KV_SPD) { KV.t -= KV_WRAP / KV_SPD; KV.tp -= KV_WRAP / KV_SPD; KV.topen -= KV_WRAP / KV_SPD; }
    if (cat != KV.cat) { KV.cat = cat; kv_kick(1); KV.sweep = -.25f; }
    if (sel != KV.sel) { KV.sel = sel; if (KV.sweep > 1.3f) KV.sweep = -.25f; }
    KV.sweep += dt * 1.25f; if (KV.sweep > 5.f) KV.sweep = -.25f;
    if (KV.t - KV.tp > 8.5f) kv_kick(0);
    kv_jets();
    const kg_light *L = &KG_L; float t = KV.t;
    KV.night = L->night; KV.wet = g_kx.rain > 0 ? 1.f : 0.f;
    KV.camx = t * KV_SPD; KV.camz = kv_pz(KV.camx); KV.camy = kv_pa(KV.camx);
    float z2 = kv_pz(KV.camx + 170.f), a2 = kv_pa(KV.camx + 170.f), z3 = kv_pz(KV.camx + 340.f);
    float bias = 210.f * kv_ss((60.f - KV.camz) / 260.f), dx = 170.f, dz = z2 - KV.camz + bias, l = 1.f / sqrtf(dx * dx + dz * dz);
    KV.fx = dx * l; KV.fz = dz * l; KV.yaw = dz / 170.f;
    KV.roll = kv_cl(((z3 - z2) - (z2 - KV.camz)) / 170.f * .30f + .5f) * .16f - .08f;
    KV.hor = KV_FH * .50f - (a2 - KV.camy) * .28f + .8f * kv_sin(t * .21f);
    KV.sea = kv_ss((20.f - KV.camz) / 60.f);
    for (int k = 0; k < 128; k++) { int c = kv_fl(KV.camx / KV_CELL) - 64 + k; float x = (c + .5f) * KV_CELL; KV.pz[c & 127] = kv_pz(x); KV.pa[c & 127] = kv_pa(x); }
    KV.nef = KV.npk = 0;
    for (int k = 3; k >= 0; k--) {
        float x = (kv_fl(KV.camx / KV_PER) + k) * KV_PER + 400.f, z = kv_efz(x), dx_ = x - KV.camx, dz_ = z - KV.camz, tt = dx_ * KV.fx + dz_ * KV.fz;
        if (tt > 60.f && tt < 2600.f && KV.nef < 3) { KV.ef[KV.nef].t = tt; KV.ef[KV.nef++].l = dz_ * KV.fx - dx_ * KV.fz; }
        x += KV_PER * .5f; z = kv_pkz(x); dx_ = x - KV.camx; dz_ = z - KV.camz;
        if (k < 3 && dx_ * KV.fx + dz_ * KV.fz > -150.f && dx_ < 1500.f && KV.npk < 2) { KV.pkx[KV.npk] = x; KV.pkz[KV.npk++] = z; }
    }
    KV.efc = kv_ss(kv_sin(t * .045f) * 3.f + .5f);
    /* lumiere */
    kv4 s0 = kv_c(L->sky[0]), s1 = kv_c(L->sky[1]), s2 = kv_c(L->sky[2]);
    for (int e = 0; e < KV_FH + 60; e++) { float v = kv_cl(e / 62.f); KV.sky[e] = v < .42f ? kv_mix(s2, s1, kv_ss(v / .42f)) : kv_mix(s1, s0, (v - .42f) / .58f); }
    KV.sun = kv_c(L->sun); KV.lt = kv_c(L->lt); KV.haze = kv_mix(kv_mix(s2, s1, .45f), kv_mul(kv_set(.62f, .70f, .86f), .25f + .75f * L->day), .30f);
    KV.deep = kv_mul(kv_mix(kv_c(L->sea), s0, .35f), .62f);
    KV.amb = kv_add(kv_mul(kv_mix(s1, kv_set(1, 1, 1), .52f), .30f + .16f * L->day), kv_set(.02f, .03f, .07f), 1.f);
    KV.dir = kv_mul(KV.lt, .06f + .74f * L->day);
    KV.sunx = KV_FW * (.60f + .24f * L->side) - 60.f * KV.yaw * .35f; KV.suny = L->isun ? 46.f - 30.f * k_clamp01(1.f - L->gold) : 40.f;   /* hauteur au-dessus de l'horizon */
    if (L->isun) KV.suny = 34.f - 24.f * k_clamp01(L->gold); else KV.suny = 38.f;
    KV.sung = L->glow;
    float ld = L->side < .5f ? -1.f : 1.f;
    KV.dirl[0] = .55f + .45f * ld; KV.dirl[1] = .55f - .45f * ld; KV.dirl[2] = .78f - .35f * k_clamp01(L->gold); KV.dirl[3] = .30f;   /* faces -x, +x, -z, +z */
    KV.fl = 0.f;
    if (g_kx.rain > 1) { float q = kg_frac(t * .19f); KV.fl = q < .012f || (q > .024f && q < .034f) ? .85f : q < .07f ? (.07f - q) * 5.f : 0.f; }
    if (KV.fl > 0.f) { for (int e = 0; e < KV_FH + 60; e++) KV.sky[e] = kv_mix(KV.sky[e], kv_set(.8f, .86f, 1.f), KV.fl * .6f); KV.amb = kv_add(KV.amb, kv_set(.7f, .8f, 1.f), KV.fl * .6f); }
    KV.hx = 300.f + 60.f * kv_sin(t * .06f); KV.hy = 18.f + 5.f * kv_sin(t * .13f); KV.ha = .75f * kv_sin(t * .11f); KV.hb = -.6f * kv_sin(t * .083f + .3f);
}

static __attribute__((noinline)) int kv_bld(int ix, int iz, kv_b *b)
{
    uint32_t h = kv_h((uint32_t)((ix % 896 + 896) % 896), (uint32_t)(iz + 64));
    b->id = h; b->kind = 0;
    if (iz < 0) { if (iz > -3 || h % 23u) return 0; b->kind = 4; b->h = 5.f + (h >> 8 & 3); b->h2 = 0; b->in = 14.f; b->pal = 0; b->crown = 0; return 1; }
    if (iz < 2 || h % 13u == 0) return 0;
    {   float x = (ix + .5f) * KV_CELL, z = (iz + .5f) * KV_CELL, q = kv_fl((x - 400.f + KV_PER * .25f) / KV_PER * 2.f) * .5f, c = q * KV_PER + 400.f; int pk = kv_abs(q - kv_fl(q)) > .25f;
        float dx = x - c, dz = z - (pk ? kv_pkz(c) : kv_efz(c));
        if (pk ? dx * dx / (150.f * 150.f) + dz * dz / (120.f * 120.f) < 1.f : kv_abs(dx) < 88.f && kv_abs(dz) < 88.f) return 0;
        if (!pk && dx * dx + dz * dz < 230.f * 230.f) b->kind = 9;
        if (!pk && dz < 0.f && kv_abs(dx + dz * .8f) < 80.f && dz > -330.f) b->kind = 9; }   /* perspective degagee devant la tour */
    float r = (h >> 8 & 255) / 255.f, r2 = (h >> 16 & 255) / 255.f, d = (iz - 10) / 5.5f; d = 1.f / (1.f + d * d * d * d);
    float cl = .58f + .42f * kv_sin(ix * (1.f / 44.8f));
    b->h = 11.f + r * 17.f + d * cl * (24.f + 150.f * r2 * r2 * r + 62.f * r);
    if (b->h > KV_HMAX * .8f) b->h = KV_HMAX * .8f;
    b->in = 7.f + (h >> 24 & 3) * 1.6f;
    if (b->kind == 9 && b->h > 26.f) b->h = 26.f;
    b->kind = b->h > 60.f ? (h >> 5 & 7) < 2 ? 2 : (h >> 5 & 7) < 5 ? 3 : 1 : 1;
    b->pal = (uint8_t)(h >> 26 & 7); b->crown = (uint8_t)(h >> 13 & 7);
    /* couloir : rien ne depasse sur la route de la camera */
    float dz = kv_abs((iz + .5f) * KV_CELL - KV.pz[ix & 127]);
    if (dz < 95.f) { float m = KV.pa[ix & 127] - 34.f + (dz > 48.f ? (dz - 48.f) * 5.f : 0.f); if (b->h > m) b->h = m < 8.f ? 8.f : m; if (dz < 60.f && b->kind == 3) b->kind = 1; }
    b->h2 = b->kind == 3 ? b->h * (1.18f + .3f * r) : 0.f; if (b->h2 > KV_HMAX) b->h2 = KV_HMAX;
    return 1;
}
static inline int kv_bldc(int ix, int iz, kv_b *b)
{
    int k = (ix << 7 | (iz + 32)) + 1; kv_bc *e = &g_kvb[((unsigned)ix << 5 ^ (unsigned)(iz + 32)) & 511u];
    if (e->k != k) { e->k = k; if (!kv_bld(ix, iz, b)) { e->kind = 0; return 0; } e->id = b->id; e->qh = (uint16_t)(b->h * 64.f); e->qh2 = (uint16_t)(b->h2 * 64.f); e->qin = (uint8_t)(b->in * 8.f); e->kind = b->kind; e->pal = b->pal; e->crown = b->crown; }
    if (!e->kind) return 0;
    b->id = e->id; b->h = e->qh * (1.f / 64.f); b->h2 = e->qh2 * (1.f / 64.f); b->in = e->qin * .125f; b->kind = e->kind; b->pal = e->pal; b->crown = e->crown; return 1;
}
static const kc KV_PAL[8] = { KC(0xf4f1ea), KC(0x16305f), KC(0xdfe6f0), KC(0x24508c), KC(0xf0d9c8), KC(0x1a2440), KC(0xc9d6e6), KC(0xb8303c) };

/* etat d'une colonne pendant le parcours avant -> arriere */
typedef struct { kv4 *col; float *st; float hor, dx, dz; int yb; kv4 pc; float pa; int py; } kv_cs;
static inline void kv_pend(kv_cs *S, int y) { if (S->py == y && S->pa > 0.f) { S->col[y] = kv_mix(S->col[y], S->pc, S->pa); S->pa = 0.f; S->py = -1; } }

static void kv_ground(kv_cs *S, int y0)       /* sol visible de yb-1 jusqu'a y0 inclus */
{
    if (y0 < 0) y0 = 0;
    const float num = KV_F * KV.camy, nl = KV.night;
    for (int y = S->yb - 1; y >= y0; y--) {
        float e = y + .5f - S->hor; if (e < .35f) e = .35f;
        float t = num / e, x = KV.camx + S->dx * t, z = KV.camz + S->dz * t, gl = 0.f; kv4 c, lamp = _mm_setzero_ps();
        if (z < 0.f) { S->st[y] = t; S->yb = y; kv_pend(S, y); continue; }   /* mer : faite a la fin */
        float px = t / KV_F, fog = kv_cl(t / KV_FAR); fog *= fog * (3.f - 2.f * fog);
        if (z < 38.f) { float w = z - 5.f - 3.f * kv_n(x * .05f, KV.t * .5f); c = w < 0.f ? kv_set(.93f, .96f, 1.f) : kv_mix(kv_set(.93f, .83f, .66f), kv_set(.80f, .68f, .50f), kv_n(x * .4f, z * .4f) * .7f); }
        else {
            float cx = x / KV_CELL, cz = z / KV_CELL; int ix = kv_fl(cx), iz = kv_fl(cz); float u = (cx - ix) * KV_CELL, v = (cz - iz) * KV_CELL;
            float du = u < KV_CELL * .5f ? u : KV_CELL - u, dv = v < KV_CELL * .5f ? v : KV_CELL - v;
            int rx = dv < 6.f, rz = du < 6.f && z > 80.f;
            if (rx | rz) {
                c = kv_set(.20f, .22f, .27f);
                float al = rx ? x : z, la = rx ? (v < 6.f ? v : v - KV_CELL) : (u < 6.f ? u : u - KV_CELL);   /* le long, en travers */
                if (kv_abs(la) < .35f + px * .4f && ((int)(al * .25f) & 1)) c = kv_set(.75f, .76f, .78f);
                float s = la > 0.f ? 1.f : -1.f, q = (al - s * KV.t * 19.f) * (1.f / 17.f); int k = kv_fl(q); float f = (q - k) * 17.f, la2 = kv_abs(la) - 2.8f;
                if (kv_h((uint32_t)k, (uint32_t)(rx ? iz * 2 : ix * 2 + 1) + (la > 0.f ? 977u : 0u)) % 3u) {   /* voitures */
                    float hw = .9f + px * .5f, hl = 2.2f + px * .5f;
                    if (kv_abs(la2) < hw && kv_abs(f - 6.f) < hl) c = nl > .5f ? kv_set(.10f, .11f, .15f) : (k & 3) == 0 ? kv_set(.85f, .10f, .16f) : (k & 3) == 1 ? kv_set(.10f, .22f, .52f) : kv_set(.94f, .95f, .97f);
                    if (nl > .2f) { float w = (f - 6.f) * s, a = kv_cl(1.f - kv_abs(la2) / (hw + .6f)); if (w > 1.f && w < 9.f) gl = 1.f, lamp = kv_add(lamp, kv_set(1.f, .92f, .74f), nl * a * (1.f - (w - 1.f) / 8.f) * 1.5f); else if (w < -1.f && w > -3.f - px) gl = 1.f, lamp = kv_add(lamp, kv_set(1.f, .08f, .10f), nl * a * 1.3f); }
                }
                if (nl > .05f) { float m = kg_frac(al * (1.f / 23.f)) - .5f; gl = 1.f; lamp = kv_add(lamp, kv_set(1.f, .62f, .26f), nl * (.16f + .5f * kg_gauss(m * 5.f)) * .7f); }
            } else {
                uint32_t h = kv_h((uint32_t)ix, (uint32_t)iz + 5u); float n = kv_n(x * .13f, z * .13f);
                c = z < 80.f || !(h % 3u) ? kv_mix(kv_set(.16f, .36f, .20f), kv_set(.30f, .50f, .26f), n) : kv_mix(kv_set(.58f, .58f, .58f), kv_set(.70f, .68f, .66f), n);
            }
        }
        kv4 li = _mm_add_ps(KV.amb, kv_mul(KV.dir, .85f));
        c = _mm_mul_ps(c, li); if (gl > 0.f) c = kv_add(c, lamp, 1.f);
        S->col[y] = kv_mix(c, KV.haze, fog); S->yb = y; kv_pend(S, y);
    }
}
static void kv_flat(kv_cs *S, float ytop, kv4 c)   /* toit : uni jusqu'a ytop, bord doux */
{
    int y0 = kv_fl(ytop); if (y0 < -1) y0 = -1;
    for (int y = S->yb - 1; y > y0; y--) { S->col[y] = c; S->yb = y; kv_pend(S, y); }
    if (y0 >= 0 && y0 < S->yb && S->pa <= 0.f) { S->pc = c; S->pa = 1.f - (ytop - y0); S->py = y0; }
}
/* mur a la distance t, de la hauteur h ; u = position le long du mur, face 0..3 ou lumiere directe li */
static void kv_wall(kv_cs *S, const kv_b *b, float t, float h, float u, float li, float cosv)
{
    float it = KV_F / t, ytop = S->hor + (KV.camy - h) * it;
    if (ytop >= S->yb) return;
    int y0 = kv_fl(ytop); float cov = 1.f - (ytop - y0); if (y0 < -1) { y0 = -1; }
    const int jer = b->h > 44.f && b->kind != 2 && b->kind != 4 && b->id % 5u < 2u; int gls = !jer && b->pal & 1 && b->pal != 7; kc jc = KC(0x0b2f6e);
    if (jer) { float m = kv_abs(u - KV_CELL * .5f) / (KV_CELL * .5f - b->in - (h > b->h ? 6.f : 0.f)); jc = m < .30f ? KC(0xe0182c) : m < .42f ? KC(0xffffff) : jc; }   /* maillot : bande rouge bordee de blanc sur bleu */
    const float nl = KV.night, FH_ = 3.7f, FW_ = 4.4f; float fog = kv_cl(t / KV_FAR); fog *= fog * (3.f - 2.f * fog);
    kv4 base = kv_c(jer ? jc : KV_PAL[b->pal]), lit = _mm_add_ps(KV.amb, kv_mul(KV.dir, li)), wall = _mm_mul_ps(base, lit); if (jer) wall = kv_add(wall, base, nl * .50f + .10f);
    kv4 gl0 = gls ? kv_mix(_mm_mul_ps(kv_set(.10f, .20f, .38f), lit), KV.sky[18], .34f + .30f * li) : kv_mix(_mm_mul_ps(kv_set(.12f, .18f, .30f), lit), KV.sky[26], .28f);
    kv4 gl1 = gls ? kv_mix(gl0, KV.sky[4], .55f) : gl0;
    float pf = FH_ * it, pw = FW_ * it * cosv; int lod = 0; while (lod < 4 && ((pf * (1 << lod)) < 1.7f || (pw * (1 << lod)) < 1.3f)) lod++;
    float wd = kv_cl((pf < pw ? pf : pw) * .55f - .75f);
    int uj = kv_fl(u / FW_); float fu = u / FW_ - uj; int inw = gls ? fu > .07f : fu > .22f && fu < .84f;
    uint32_t hj = kv_h((uint32_t)(uj >> lod) + 31u, b->id); float litp = b->pal == 7 ? 90.f : 74.f, em = nl * (jer ? .55f : 1.f) * (lod ? lod > 1 ? .42f : .62f : 1.f);
    float v = KV.camy + (S->hor - (S->yb - .5f)) / it, dv = 1.f / it, ih = 1.f / h;   /* hauteur du pixel */
    kv4 avg = kv_mix(wall, gl0, gls ? .85f : jer ? .12f : .42f); if (jer) gl0 = kv_mix(gl0, wall, .55f);
    kv4 crown = b->crown == 0 ? kv_set(1.f, .10f, .18f) : b->crown == 1 ? kv_set(.18f, .42f, 1.f) : kv_set(.95f, .97f, 1.f);
    int cr = b->crown < 3 && h > 62.f && nl > .05f; float ch = 1.1f + .9f * dv;
    kv4 c = avg; uint32_t pi = 0xffffffffu; kv4 le = _mm_setzero_ps();
    for (int y = S->yb - 1; y > y0; y--, v += dv) {
        float q = v * (1.f / FH_); int i = (int)q; float fr = q - i;
        kv4 g = gls ? kv_mix(gl0, gl1, kv_cl(v * ih)) : gl0;
        c = gls ? kv_mix(wall, g, .85f) : avg;
        if (wd > 0.f) { int in = inw && (gls ? fr > .16f : fr > .26f && fr < .80f); c = kv_mix(c, in ? g : wall, wd); }
        if (em > 0.f) {
            uint32_t ii = (uint32_t)(i >> lod);
            if (ii != pi) { pi = ii; uint32_t hh = kv_h(ii, hj); le = (hh & 255u) < litp ? kv_mul((hh >> 8 & 15u) < 2 ? kv_set(1.f, .30f, .36f) : (hh >> 8 & 15u) < 6 ? kv_set(.62f, .80f, 1.f) : kv_set(1.f, .82f, .50f), em * (.55f + (hh >> 12 & 63u) / 130.f)) : _mm_setzero_ps(); }
            float m = lod ? 1.f : (inw && fr > .2f && fr < .84f) ? 1.f : .12f;
            c = kv_add(c, le, m);
        }
        if (cr && h - v < ch) c = kv_mix(c, crown, nl * .95f);
        if (b->kind != 4 && v < 5.f && nl > .05f) c = kv_add(c, kv_set(1.f, .6f, .3f), nl * .35f * (1.f - v * .2f));
        S->col[y] = c = kv_mix(c, KV.haze, fog); S->yb = y; kv_pend(S, y);
    }
    if (y0 >= 0 && y0 < S->yb && S->pa <= 0.f) { S->pc = c; S->pa = cov; S->py = y0; }
}
static int kv_box(const kv_cs *S, float x0, float x1, float z0, float z1, float *ta, float *tb, int *face)
{
    float a = 0.f, b = 1e9f, ox = KV.camx, oz = KV.camz; int f = 0;
    float ix = 1.f / (kv_abs(S->dx) < 1e-5f ? 1e-5f : S->dx), iz = 1.f / (kv_abs(S->dz) < 1e-5f ? 1e-5f : S->dz);
    float p = (x0 - ox) * ix, q = (x1 - ox) * ix; int fp = 0; if (p > q) { float w = p; p = q; q = w; fp = 1; }
    if (p > a) { a = p; f = fp; } if (q < b) b = q;
    p = (z0 - oz) * iz; q = (z1 - oz) * iz; fp = 2; if (p > q) { float w = p; p = q; q = w; fp = 3; }
    if (p > a) { a = p; f = fp; } if (q < b) b = q;
    *ta = a; *tb = b; *face = f; return a < b && a > .5f;
}
/* Parc des Princes : mur a lames de beton, anneau du toit, tribunes, pelouse */
static __attribute__((noinline)) int kv_park(kv_cs *S, int k, float tc)   /* 1 = fait (ou manque) */
{
    const float A = 128.f, B = 98.f, h = 42.f, q = .66f, H = KV.camy, nl = KV.night;
    float ox = (KV.camx - KV.pkx[k]) / A, oz = (KV.camz - KV.pkz[k]) / B, dx = S->dx / A, dz = S->dz / B, a = dx * dx + dz * dz, b = ox * dx + oz * dz, c = ox * ox + oz * oz, D = b * b - a * (c - 1.f);
    if (D <= 0.f) return 1; D = sqrtf(D); float t0 = (-b - D) / a, t1 = (-b + D) / a; if (t0 < 4.f) return 1; if (t0 > tc) return 0;
    kv4 li = _mm_add_ps(KV.amb, kv_mul(KV.dir, .9f)); float fog = kv_cl(t0 / KV_FAR) * .8f, nx = ox + dx * t0, nz = oz + dz * t0;
    kv_ground(S, kv_fl(S->hor + H * KV_F / t0));
    {   /* facade */
        float it = KV_F / t0, yt = S->hor + (H - h) * it, f = kg_frac((kv_abs(nx) < .7f ? nx : (nz > 0 ? 1.f : -1.f) * .7f + nz) * 17.f), ed = kv_cl(it * 1.2f - .6f); int fin = f < .34f, y0 = kv_fl(yt);
        kv4 w = _mm_mul_ps(kv_mix(kv_set(.70f, .72f, .76f), fin ? kv_set(.92f, .93f, .95f) : kv_set(.30f, .34f, .44f), ed), li); w = kv_mix(kv_add(w, fin ? kv_set(.10f, .28f, .85f) : kv_set(.95f, .10f, .20f), nl * .55f), KV.haze, fog);
        float v = H + (S->hor - (S->yb - .5f)) / it, dv = 1.f / it;
        for (int y = S->yb - 1; y > y0 && y >= 0; y--, v += dv) { S->col[y] = v > h - 5.f ? kv_mix(kv_mul(kv_set(.90f, .10f, .18f), .55f + .45f * (1.f - nl) + nl * .5f), KV.haze, fog) : v > h - 8.f ? kv_mix(kv_set(.95f, .96f, 1.f), KV.haze, fog) : w; S->yb = y; kv_pend(S, y); }
        if (y0 >= 0 && y0 < S->yb && S->pa <= 0.f) { S->pc = kv_mix(kv_set(.90f, .10f, .18f), KV.haze, fog); S->pa = 1.f - (yt - y0); S->py = y0; }
    }
    if (H <= h) return 1;
    kv4 roof = kv_mix(_mm_mul_ps(kv_set(.86f, .88f, .92f), li), KV.haze, fog); D = b * b - a * (c - q * q);
    if (D > 0.f) {
        D = sqrtf(D); float i0 = (-b - D) / a, i1 = (-b + D) / a, s = (H - h) * KV_F;
        kv_flat(S, S->hor + s / i0, roof);
        int yp = kv_fl(S->hor + H * KV_F / i1), yw = kv_fl(S->hor + s / i1); kv4 gl = kv_add(li, kv_set(1.f, 1.f, .95f), nl * .85f);
        for (int y = S->yb - 1; y > yw && y >= 0; y--) {
            kv4 g; if (y >= yp) { float t = KV_F * H / (y + .5f - S->hor), px = ox + dx * t, pz = oz + dz * t;   /* pelouse */
                g = kv_fl(px * 11.f + 40.f) & 1 ? kv_set(.16f, .52f, .20f) : kv_set(.22f, .62f, .26f);
                if (px * px * 1.3f + pz * pz * 2.f > q * q * .74f) g = kv_set(.10f, .20f, .52f); else if (kv_abs(px) < .008f + t * .00001f || kv_abs(px * px * 1.7f + pz * pz - .018f) < .003f) g = kv_set(.95f, .97f, .95f); }
            else { float u = nx + dx * (i1 - t0); uint32_t hh = kv_h((uint32_t)(int)(u * 90.f + 500.f), (uint32_t)y + (uint32_t)(KV.t * 3.f) * 64u); g = kv_abs(u) < .17f ? kv_set(.88f, .10f, .18f) : kv_abs(u) < .22f ? kv_set(.94f, .95f, .98f) : kv_set(.08f, .20f, .55f); g = kv_mul(g, .75f + (hh & 63u) / 160.f); if ((hh >> 8 & 127u) == 0) g = kv_set(1.2f, 1.2f, 1.2f); }
            S->col[y] = kv_mix(_mm_mul_ps(g, gl), KV.haze, fog); S->yb = y; kv_pend(S, y);
        }
    }
    kv_flat(S, S->hor + (H - h) * KV_F / t1, roof);
    return 1;
}
/* tour Eiffel : posee sur la colonne finie, derriere ce qui est plus pres (lim = haut du decor a sa distance) */
static __attribute__((noinline)) void kv_eiffel(kv4 *col, float x, float hor, int e, int lim)
{
    const float HT = 300.f, nl = KV.night; float t = KV.ef[e].t, it = KV_F / t, d = (x - KV_FW * .5f) / it - KV.ef[e].l, ad = kv_abs(d), yb = hor + KV.camy * it, ytop = hor + (KV.camy - HT - 18.f) * it, fog = kv_cl(t / 3000.f); fog *= .75f;
    if (nl > .3f) {   /* phare du sommet */
        float a = kv_sin(KV.t * .11f + e * .3f), dx = d * it, len = (60.f + 170.f * kv_abs(a)), u = dx / (a > 0 ? len : -len), sl = kv_sin(KV.t * .11f + e * .3f + .25f) * .12f;
        if (u > 0.f && u < 1.f) { float yc = hor + (KV.camy - 288.f) * it + kv_abs(dx) * sl, w = 1.2f + kv_abs(dx) * .055f; for (int y = kv_fl(yc - w); y <= yc + w; y++) if (y >= 0 && y < lim) { float q = 1.f - kv_abs(y + .5f - yc) / w; if (q > 0.f) col[y] = kv_add(col[y], kv_set(.80f, .88f, 1.f), q * (1.f - u) * .75f * nl); } }
    }
    if (ad > 68.f + 1.f / it) return;
    int y1 = kv_fl(yb); if (y1 >= lim) y1 = lim - 1; if (y1 > KV_FH) y1 = KV_FH; int y0 = kv_fl(ytop); if (y0 < 0) y0 = 0;
    float px = 1.f / it, lod = kv_cl(it * 5.f - .8f); kv4 li = _mm_add_ps(KV.amb, kv_mul(KV.dir, .9f)), day = _mm_mul_ps(kv_set(.50f, .38f, .30f), li);
    for (int y = y0; y <= y1; y++) {
        float h = (yb - y - .5f) * px, v = h / HT, o, w, in = 0.f; if (h < 0.f) continue;
        if (h > HT - 24.f) w = h > HT ? .8f : 3.5f - (h - HT + 24.f) * .08f; else { float r = 1.f - v; w = 3.f + 60.f * r * r * (.40f + .60f * r); }
        int pl = kv_abs(h - 57.f) < 3.2f || kv_abs(h - 115.f) < 3.f || kv_abs(h - 276.f) < 3.2f; if (pl) w += 3.5f;
        else if (h < 57.f) { in = w - 25.f + h * .16f; float ar = 1.f - h * h / (44.f * 44.f), a2 = ar > 0.f ? 39.f * sqrtf(ar) : 0.f; if (h > 44.f) in = 0.f; else if (a2 < in) in = a2; }
        else if (h < 109.f) in = w - 15.f;
        o = kv_cl((w - ad) * it + .5f); if (in > 0.f) o *= kv_cl((ad - in) * it + .5f); if (o <= 0.f) continue;
        float cr = 1.f; if (!pl && h < 280.f) { float f = h < 115.f ? .085f : .16f, m = kv_abs(kg_frac((h + d) * f) - .5f), n = kv_abs(kg_frac((h - d) * f) - .5f); m = m < n ? m : n; cr = 1.f - lod * .55f * kv_cl(m * 6.f - .7f); }
        kv4 c = kv_mul(day, (d < 0.f ? 1.08f : .86f) * (pl ? 1.15f : 1.f)); c = kv_mix(c, KV.haze, fog);
        if (nl > .05f) {
            kv4 g = kv_mix(kv_set(1.10f, .72f, .28f), h < 57.f ? kv_set(.16f, .36f, 1.10f) : h < 115.f ? kv_set(1.f, 1.f, 1.05f) : kv_set(1.10f, .12f, .22f), KV.efc);   /* or, puis bleu, blanc, rouge */
            c = kv_mix(c, kv_mul(g, (.62f + .38f * cr) * (pl ? 1.15f : .88f)), nl * (1.f - fog * .45f));
            uint32_t q = kv_h((uint32_t)(int)(d * .5f + 200.f), (uint32_t)(int)(h * .4f) * 131u + (uint32_t)(KV.t * 11.f)); if ((q & 31u) == 0) c = kv_set(1.3f, 1.3f, 1.25f);   /* scintillement */
        }
        col[y] = kv_mix(col[y], c, o * cr);
    }
}
static void kv_city(kv_cs *S, int *elim)
{
    float ox = KV.camx / KV_CELL, oz = KV.camz / KV_CELL; int ix = kv_fl(ox), iz = kv_fl(oz), sx = S->dx > 0 ? 1 : -1, sz = S->dz > 0 ? 1 : -1;
    float adx = kv_abs(S->dx) < 1e-5f ? 1e-5f : kv_abs(S->dx), adz = kv_abs(S->dz) < 1e-5f ? 1e-5f : kv_abs(S->dz);
    float ddx = KV_CELL / adx, ddz = KV_CELL / adz, nx = (sx > 0 ? ix + 1 - ox : ox - ix) * ddx, nz = (sz > 0 ? iz + 1 - oz : oz - iz) * ddz, H = KV.camy;
    float cv0 = 1.f / sqrtf(S->dx * S->dx + S->dz * S->dz), cx_ = kv_abs(S->dx) * cv0, cz_ = kv_abs(S->dz) * cv0;
    float tc = 0.f; int pkd = (1 << KV.npk) - 1;
    for (int n = 0; n < 72 && S->yb > 0; n++) {
        kv_b b; float te = nx < nz ? nx : nz;
        for (int k = 0; k < KV.nef; k++) if (elim[k] < 0 && tc > KV.ef[k].t) elim[k] = S->yb;
        for (int k = 0; k < KV.npk; k++) if (pkd >> k & 1) if (kv_park(S, k, te)) pkd &= ~(1 << k);
        if (iz < 26 && kv_bldc(ix, iz, &b)) {
            float x0 = ix * KV_CELL, z0 = iz * KV_CELL, in = b.in, ta, tb; int f;
            if (b.kind == 2) {
                float cx = x0 + KV_CELL * .5f - KV.camx, cz = z0 + KV_CELL * .5f - KV.camz, r = KV_CELL * .5f - in, A = S->dx * S->dx + S->dz * S->dz, B = S->dx * cx + S->dz * cz, C = cx * cx + cz * cz - r * r, D = B * B - A * C;
                if (D > 0.f) { D = sqrtf(D); ta = (B - D) / A; tb = (B + D) / A;
                    if (ta > .5f) { float nx_ = (S->dx * ta - cx) / r, nz_ = (S->dz * ta - cz) / r, li = nx_ * nx_ * KV.dirl[nx_ < 0 ? 0 : 1] + nz_ * nz_ * KV.dirl[nz_ < 0 ? 2 : 3];
                        kv_ground(S, kv_fl(S->hor + H * KV_F / ta)); float u = (kv_abs(nx_) < kv_abs(nz_) ? nx_ : nx_ > 0 ? 2.f - nz_ : nz_ - 2.f) * r * .8f + 60.f;
                        kv_wall(S, &b, ta, b.h, u, li, kv_abs(nx_ * S->dx + nz_ * S->dz) * cv0 + .15f);
                        if (H > b.h) kv_flat(S, S->hor + (H - b.h) * KV_F / tb, kv_mix(_mm_mul_ps(kv_set(.60f, .62f, .66f), _mm_add_ps(KV.amb, KV.dir)), KV.haze, kv_cl(ta / KV_FAR) * .8f)); } }
            } else {
                float iz_ = b.kind == 4 ? 19.f : in;
                if (kv_box(S, x0 + in, x0 + KV_CELL - in, z0 + iz_, z0 + KV_CELL - iz_, &ta, &tb, &f)) {
                    kv_ground(S, kv_fl(S->hor + H * KV_F / ta));
                    float u = (f < 2 ? KV.camz + S->dz * ta - z0 : KV.camx + S->dx * ta - x0);
                    kv_wall(S, &b, ta, b.h, u, KV.dirl[f], f < 2 ? cx_ : cz_);
                    kv4 rc = kv_mix(_mm_mul_ps(b.pal & 1 ? kv_set(.42f, .46f, .54f) : kv_set(.72f, .71f, .70f), _mm_add_ps(KV.amb, KV.dir)), KV.haze, kv_cl(ta / KV_FAR) * .8f);
                    float a2, b2; int f2; if (b.kind == 3 && kv_box(S, x0 + in + 6.f, x0 + KV_CELL - in - 6.f, z0 + in + 6.f, z0 + KV_CELL - in - 6.f, &a2, &b2, &f2)) {
                        if (H > b.h) kv_flat(S, S->hor + (H - b.h) * KV_F / a2, rc);
                        kv_wall(S, &b, a2, b.h2, f2 < 2 ? KV.camz + S->dz * a2 - z0 : KV.camx + S->dx * a2 - x0, KV.dirl[f2], f2 < 2 ? cx_ : cz_);
                        if (H > b.h2) kv_flat(S, S->hor + (H - b.h2) * KV_F / b2, rc);
                    }
                    if (H > b.h) kv_flat(S, S->hor + (H - b.h) * KV_F / tb, rc);
                }
            }
        }
        tc = te; if (te > KV_FAR || (S->yb <= S->hor && S->hor + (H - KV_HMAX) * KV_F / te >= S->yb)) break;   /* plus rien ne peut depasser */
        if (nx < nz) { ix += sx; nx += ddx; } else { iz += sz; nz += ddz; }
        if ((iz > 26 && sz > 0) || (iz < -14 && sz < 0)) break;
    }
    kv_ground(S, kv_fl(S->hor));
    for (int k = 0; k < KV.nef; k++) if (elim[k] < 0) elim[k] = S->yb;
}

static const float KV_TC[3][3] = { { .95f, .09f, .17f }, { .10f, .28f, .86f }, { .95f, .09f, .17f } };
static void kv_smoke(kv4 *col, float x, int front, int lim)
{
    for (int j = 0; j < 3; j++) if (x >= KV.trx[j][0] && x <= KV.trx[j][1]) for (int i = 0; i < KV_NP - 1; i++) {
        const kv_tp *a = &KV.tr[j][i], *b = a + 1; if (a->a <= 0.f || b->a <= 0.f) continue;
        float d = b->x - a->x; if (KV.type == 2) {   /* presque vertical : pastilles */
            float w = a->w * 1.3f, dx = (x - a->x) / w; if (dx * dx >= 1.f) continue;
            int y0 = kv_fl(a->y - w * 1.6f), y1 = kv_fl(a->y + w * 1.6f); if (y0 < 0) y0 = 0; if (y1 > lim) y1 = lim;
            for (int y = y0; y <= y1; y++) { float dy = (y + .5f - a->y) / (w * 1.5f), q = 1.f - dx * dx - dy * dy; if (q > 0.f) col[y] = kv_mix(col[y], kv_mul(_mm_add_ps(kv_set(KV_TC[j][0], KV_TC[j][1], KV_TC[j][2]), _mm_setzero_ps()), .45f + .65f * (1.f - KV.night * .4f)), q * a->a * .8f); }
            continue;
        }
        if (!((x >= a->x && x < b->x) || (x >= b->x && x < a->x))) continue;
        float u = (x - a->x) / d, y = a->y + (b->y - a->y) * u, w = a->w + (b->w - a->w) * u, al = a->a + (b->a - a->a) * u;
        float nz = kv_n(x * .22f + KV.t * .6f + j * 9.f, KV.t * .35f + j * 5.f); w *= .78f + .5f * nz;
        int y0 = kv_fl(y - w), y1 = kv_fl(y + w); if (y0 < 0) y0 = 0; if (y1 > lim) y1 = lim;
        float br = .62f + .42f * (1.f - KV.night * .35f), iw = 1.f / w;
        for (int k = y0; k <= y1; k++) {
            float e = (k + .5f - y) * iw, q = 1.f - e * e; if (q <= 0.f) continue; q = q * (2.f - q) * al; if (w < 1.f) q *= w;
            float sh = br * (1.f - .28f * e) + .16f * (nz - .5f); kv4 c = kv_mix(kv_mul(kv_set(KV_TC[j][0], KV_TC[j][1], KV_TC[j][2]), sh), KV.lt, .10f);
            kv4 o = col[k], r = kv_mix(o, c, q); if (front) { float f = _mm_cvtss_f32(_mm_shuffle_ps(o, o, 0xff)); r = _mm_blend_ps(r, _mm_set1_ps(f + (1.f - f) * q), 8); } else r = _mm_blend_ps(r, o, 8);
            col[k] = r;
        }
    }
    for (int j = 0; j < 3; j++) {   /* avions : aile delta blanche */
        const kv_jet *J = &KV.j[j]; if (!J->on) continue;
        float s = J->s, dx = x - J->x; if (dx > s * 1.1f || dx < -s * 1.1f) continue;
        int y0 = kv_fl(J->y - s), y1 = kv_fl(J->y + s); if (y0 < 0) y0 = 0; if (y1 > lim) y1 = lim;
        for (int y = y0; y <= y1; y++) {
            float dy = y + .5f - J->y, lx = -(dx * J->ux + dy * J->uy), ly = -dx * J->uy + dy * J->ux, al = kv_abs(ly);   /* lx : 0 nez .. s queue */
            float body = s * .085f * kv_cl(lx / (s * .25f)) - al, wing = lx > s * .28f && lx < s * .86f ? (lx - s * .28f) * .62f - al : -9.f, tail = lx > s * .78f && lx < s * 1.02f ? (lx - s * .74f) * .9f - al : -9.f;
            float m = body > wing ? body : wing; if (tail > m) m = tail; if (lx < 0.f || lx > s * 1.02f) continue;
            m = kv_cl(m + .55f); if (m <= 0.f) continue;
            kv4 c = kv_mix(kv_set(.14f, .30f, .66f), kv_set(.04f, .11f, .34f), kv_cl(ly / (s * .3f) + .35f));   /* bleu, bande rouge bordee de blanc */
            if (body > -.3f) c = kv_set(.92f, .09f, .17f); else if (wing > 0.f && wing < s * .07f + .3f && lx > s * .62f) c = kv_set(.95f, .96f, 1.f);
            if (al < s * .045f && lx > s * .14f && lx < s * .30f) c = kv_set(.03f, .06f, .16f);
            c = kv_mul(c, .74f + .30f * (1.f - KV.night)); if (lx > s * .94f && al < s * .08f) c = kv_set(1.f, .75f, .45f);
            kv4 r = kv_mix(col[y], c, m); if (front) { float f = _mm_cvtss_f32(_mm_shuffle_ps(col[y], col[y], 0xff)); r = _mm_blend_ps(r, _mm_set1_ps(f + (1.f - f) * m), 8); } else r = _mm_blend_ps(r, col[y], 8);
            col[y] = r;
        }
    }
}

#ifdef KV_PROF
#define KV_T(k) { unsigned long long q = __rdtsc(); g_kvp[k] += q - g_kvp0; g_kvp0 = q; }
static unsigned long long g_kvp[12], g_kvp0;
#else
#define KV_T(k)
#endif
static void kv_col(int c, uint16_t *out)   /* out : colonne de la tranche, pas KV_PX */
{
    KV_T(9)
    kv4 col[KV_FH + 1]; float st[KV_FH + 1]; kv_cs S;
    float x = c + .5f, k = (x - KV_FW * .5f) / KV_F, hor = KV.hor + KV.roll * (x - KV_FW * .5f);
    S.col = col; S.st = st; S.hor = hor; S.dx = KV.fx - KV.fz * k; S.dz = KV.fz + KV.fx * k; S.yb = KV_FH + 1; S.pa = 0.f; S.py = -1;
    /* le cote +z est a gauche ou a droite selon ce signe : ville a droite */
    for (int y = 0; y <= KV_FH; y++) st[y] = 0.f;
    int elim[3] = { -1, -1, -1 }; kv_city(&S, elim);
    KV_T(0)
    /* ciel : seulement la partie non cachee par la ville */
    int yh = S.yb;
    float sx = x - KV.sunx, sr = KG_L.isun ? 9.5f : 7.f, wx = KV.wet, sky_x = sx * .021f + KV.yaw * 2.4f + KV.t * .012f; const float cld = .80f * KG_L.day + .30f + .2f * wx, cth = .56f - .20f * wx; uint32_t sc = (uint32_t)(c + kv_fl(KV.yaw * 150.f) + 4096), sh = kv_h(sc, 77u);
    int sty = (int)(sh >> 8 & 127); float n0 = 0.f, n1_ = 0.f; int ny = -9;
    kv4 cb = kv_mix(kv_mix(KV.sky[4], kv_set(1, 1, 1), .66f * KG_L.day + .05f), KV.sun, .30f * (1.f - wx)), cs = kv_mix(kv_mix(KV.sky[14], KV.sky[2], .4f), kv_set(.45f, .52f, .66f), .3f * KG_L.day);
    if (wx > 0.f) { cb = kv_mix(cb, kv_set(.40f, .45f, .54f), .72f); cs = kv_mix(cs, kv_set(.20f, .24f, .32f), .7f); }
    #define KV_SKY(y, D) { float e = hor - (y) - .5f; int ei = (int)e; if (ei < 0) ei = 0; if (ei > KV_FH + 58) ei = KV_FH + 58; \
        float dy = e - KV.suny, d2 = sx * sx + dy * dy, g = KV.sung * (1.f - wx) * (.36f / (1.f + d2 * .0014f) + .55f / (1.f + d2 * .014f)); \
        D = kv_add(kv_mul(KV.sky[ei], 1.f - .35f * g), KV.sun, g); \
        float n = n0 + (n1_ - n0) * (((y) - ny) * .25f), a = (n - cth) * 6.5f; a = kv_ss(a) * cld * kv_cl(e * .07f + .1f); \
        if (a > 0.f) D = kv_mix(D, kv_mix(cs, cb, kv_cl(.52f + (n - cth) * 2.6f - e * .002f)), a); }
    #define KV_CLD(e) (.60f * kv_n(sky_x, (e) * .062f) + .28f * kv_n(sky_x * 2.3f + 9.f, (e) * .1302f + KV.t * .05f) + .12f * kv_n(sky_x * 5.1f, (e) * .2914f))
    kv4 s0 = _mm_setzero_ps(), s1;
    for (int y = 0; y < yh; y += 2) {
        if (!(y & 3)) { ny = y; n0 = y ? n1_ : KV_CLD(hor - .5f); n1_ = KV_CLD(hor - y - 4.5f); }
        if (!y) KV_SKY(0, s0)
        if (y + 1 >= yh) { col[y] = s0; break; }
        if (!(y + 2 & 3)) { float m0 = n0; n0 = n1_; ny = y + 2; KV_SKY(y + 2, s1) n0 = m0; ny = y; } else KV_SKY(y + 2, s1)
        col[y] = s0; col[y + 1] = kv_mix(s0, s1, .5f); s0 = s1;
    }
    if (sty < yh && KV.night > .1f && wx <= 0.f && (sh & 7u) < 3u) col[sty] = kv_add(col[sty], kv_set(1, 1, 1), KV.night * (.3f + .7f * kg_frac(KV.t * .5f + (sh >> 16 & 255) / 255.f)));
    if (sx * sx < (sr + 1.f) * (sr + 1.f)) for (int y = 0; y < yh; y++) { float dy = hor - y - .5f - KV.suny, d2 = sx * sx + dy * dy; if (d2 < (sr + 1.f) * (sr + 1.f)) col[y] = kv_mix(col[y], kv_mix(KV.sun, kv_set(1.15f, 1.12f, 1.05f), .55f), kv_cl(sr + .5f - sqrtf(d2)) * (1.f - .8f * wx)); }
    KV_T(1)
    /* feu d'artifice a minuit */
    float hr = g_kx.hour; if ((hr > 23.2f || (hr >= 0.f && hr < .8f)) && wx <= 0.f) for (int f = 0; f < 4; f++) {
        float q = KV.t * .42f + f * .27f; int n = kv_fl(q); float a = q - n; uint32_t h = kv_h((uint32_t)n, (uint32_t)f + 90u); float cx = 150.f + (h & 255), cy = hor - 24.f - (h >> 8 & 15), R = (13.f + (h >> 12 & 7)) * (1.f - (1.f - a) * (1.f - a) * (1.f - a)) * 1.5f, dx = x - cx;
        if (dx * dx > 90.f * 90.f) continue;
        kv4 fc = (n + f) % 3 == 0 ? kv_set(1.f, .16f, .25f) : (n + f) % 3 == 1 ? kv_set(1.f, 1.f, 1.f) : kv_set(.25f, .5f, 1.f); float fa = (1.f - a) * (1.f - a);
        if (dx * dx < (R + 2.f) * (R + 2.f)) for (int p = 0; p < 44; p++) { float an = p * (1.f / 44.f), rr = R * (p % 3 == 0 ? 1.f : p % 3 == 1 ? .72f : .42f);
            for (int z = 0; z < 3; z++) { float r3 = rr * (1.f - z * .12f), px = cx + r3 * kv_sin(an + .25f), py = cy + r3 * kv_sin(an) + a * a * 9.f; float ddx = kv_abs(x - px); if (ddx < 1.2f) { int yy = kv_fl(py); if (yy >= 0 && yy < yh) col[yy] = kv_add(col[yy], fc, fa * (1.2f - ddx) * (1.3f - z * .4f)); } } }
        for (int y = 0; y < yh; y++) { float dy = y - cy; col[y] = kv_add(col[y], fc, .30f * fa * kg_gauss(sqrtf(dx * dx + dy * dy) * (1.f / 30.f))); }
    }
    int front = KV.type == 1 || KV.type == 3;
    if (!front && yh > 0) kv_smoke(col, x, 0, yh - 1);
    if (g_kx.stars > 0) {   /* police : helicoptere, 2 faisceaux, lueur rouge et bleue sur la ville */
        int ph = kg_frac(KV.t * 1.7f) < .5f; float q0 = kv_ss((x - 200.f) / 140.f); kv4 rb[2] = { kv_set(1.f, .08f, .14f), kv_set(.12f, .30f, 1.f) };
        for (int y = 0; y < yh; y++) { float e = hor - y; col[y] = kv_add(col[y], rb[ph], q0 * .42f / (1.f + e * e * .006f)); col[y] = kv_add(col[y], rb[!ph], (1.f - q0) * .42f / (1.f + e * e * .006f)); }
    }
    for (int k = 0; k < KV.nef; k++) kv_eiffel(col, x, hor, k, elim[k]);
    if (S.pa > 0.f && S.py >= 0) kv_pend(&S, S.py);   /* bord du toit sur le ciel */
    KV_T(2)
    /* mer : reflet de ce qui est au-dessus, tordu par les vagues */
    int ys = -1; float wn1 = .5f, wn2 = .5f, gx = 1.f / (10.f + 26.f * KV.sung);
    for (int y = 0; y <= KV_FH; y++) {
        if (st[y] <= 0.f) { ys = -1; continue; }
        if (ys < 0) ys = y;
        float t = st[y], wxx = KV.camx + S.dx * t, wz = KV.camz + S.dz * t, e = y + .5f - hor, sc2 = 1.f / (1.f + t * .012f);
        if (!(y & 1) || y == ys || e < 6.f) { wn1 = kv_n(wxx * .045f + KV.t * .35f, wz * .10f - KV.t * .5f); wn2 = kv_n(wxx * .19f - KV.t * .7f, wz * .33f + KV.t * .9f); } const float n1 = wn1, n2 = wn2; float wv = (n1 - .5f) * .7f + (n2 - .5f) * .6f * sc2;
        int src = kv_fl(ys - 1.f - (y - ys) * 1.05f + wv * (2.f + e * .55f)); if (src >= ys) src = ys - 1; if (src < 0) src = 0;
        kv4 rf = ys > 0 ? col[src] : KV.sky[30]; float fr = .80f - .0065f * e + wv * .35f; fr = fr < .30f ? .30f : fr > .92f ? .92f : fr;
        kv4 s = kv_mix(kv_mix(KV.deep, KV.sky[40], .18f), rf, fr); float dg = (x - KV.sunx) * gx; dg = 1.f / (1.f + dg * dg);
        float gl = kv_cl((n2 * .6f + n1 * .4f - .50f) * 6.f) * dg * dg * KV.sung * (KG_L.isun ? 1.25f : 1.1f) * (1.f - wx); s = kv_add(s, KV.sun, gl);
        if (n1 > .74f && e > 10.f) s = kv_add(s, KV.lt, (n1 - .74f) * 1.1f * kv_cl(n2 * 2.f - .6f));
        col[y] = kv_mix(s, KV.haze, kv_cl(t / 3200.f) * .6f);
    }
    if (KV.fl > .4f) for (int y = 0; y <= KV_FH; y++) col[y] = kv_mul(col[y], 1.15f);
    if (g_kx.stars > 0) for (int b = 0; b < 2; b++) {
        float hx = KV.hx - b * 120.f, hy = KV.hy + b * 6.f, sl = b ? KV.hb : KV.ha;
        for (int y = kv_fl(hy); y <= KV_FH; y++) { float d = y - hy, w = 1.f + d * .13f, q = 1.f - kv_abs(x - hx - d * sl) / w; if (d > 0.f && q > 0.f) col[y] = kv_add(col[y], kv_set(.80f, .90f, 1.f), q * .55f * (1.f - d * .006f)); }
        for (int y = kv_fl(hy) - 4; y < hy + 4; y++) if (y >= 0) { float dx = x - hx, dy = y - hy, q = kv_cl(4.f - sqrtf(dx * dx * .35f + dy * dy * 2.f)), r = kv_abs(dx) < 13.f && kv_abs(dy + 3.f) < .8f ? .7f : 0.f, tl = dx > 2.f && dx < 15.f && kv_abs(dy + .5f) < 1.1f ? 1.f : 0.f; q = q > r ? q : r; if (tl > q) q = tl; col[y] = kv_mix(col[y], kv_set(.03f, .05f, .12f), kv_cl(q)); }
    }
    KV_T(3)
    for (int f = 0; f < 2; f++) {   /* fumigenes rouges aux deux bouts du titre */
        float fx = f ? 230.f : 12.f, fy = KV_TB * .5f - 1.f, dx = x - fx; if (dx > 62.f || dx < -40.f) continue;
        float fk = .85f + .15f * kv_sin(KV.t * 7.3f + f * .4f);
        for (int y = 14; y < KV_FH; y++) {
            float up = fy - y, d2 = dx * dx + up * up, r = 1.f - d2 * .00028f; if (r <= 0.f && up <= 0.f) break; kv4 c = r > 0.f ? kv_add(col[y], kv_set(1.f, .10f, .12f), fk * .46f * r * r * r) : col[y];
            if (up > 0.f) { float cx = up * .34f + 4.f * kv_sin(up * .012f - KV.t * .22f + f * .3f), w = 2.f + up * .30f, q = 1.f - (dx - cx) * (dx - cx) / (w * w);
                if (q > 0.f) { float n = kv_n(dx * .13f + f * 9.f, up * .11f - KV.t * 1.9f) * .65f + kv_n(dx * .31f, up * .27f - KV.t * 3.3f) * .35f, a = kv_cl(q * 1.5f) * kv_cl(n * 2.6f - .62f) * (1.f - up / 66.f); if (a > 0.f) c = kv_mix(c, kv_mix(kv_set(1.05f, .22f, .20f), kv_set(.62f, .05f, .10f), kv_cl(up * .025f + .4f - n * .5f)), a * .82f); } }
            if (d2 < 7.f) c = kv_mix(c, kv_set(1.3f, 1.05f, .85f), kv_cl(1.6f - d2 * .25f));
            col[y] = _mm_blend_ps(c, col[y], 8);
        }
    }
    if (front) kv_smoke(col, x, 1, KV_FH);
    if (KV.party > 0.f) for (int i = 0; i < 3; i++) {   /* confettis bleus, blancs, rouges */
        uint32_t h = kv_h((uint32_t)(c >> 1), (uint32_t)i + 31u); if (h % 7u > 1u) continue;
        float yy = kg_frac(KV.t * (.20f + (h >> 8 & 7) * .025f) + (h >> 12 & 255) / 255.f) * (KV_FH + 10.f) - 5.f, sz = 1.2f + kv_sin(KV.t * 1.7f + (h >> 20 & 15) * .06f); int cc = (h >> 24 & 7) % 5 / 2;
        kv4 k = cc == 0 ? kv_set(.95f, .10f, .18f) : cc == 1 ? kv_set(.14f, .36f, .95f) : kv_set(1.f, 1.f, 1.f);
        for (int y = kv_fl(yy); y < yy + sz; y++) if (y >= 0 && y <= KV_FH) col[y] = _mm_blend_ps(kv_mix(col[y], k, kv_cl(KV.party) * .95f), col[y], 8);
    }
    if (wx > 0.f) for (int i = 0; i < 2; i++) { uint32_t h = kv_h((uint32_t)c, (uint32_t)i + 5u); if (h % 5u > 1u) continue; float yy = kg_frac(KV.t * (1.9f + (h >> 8 & 3) * .3f) + (h >> 12 & 255) / 255.f) * (KV_FH + 24.f) - 12.f; for (int y = kv_fl(yy); y < yy + 11.f; y++) if (y >= 0 && y <= KV_FH) col[y] = _mm_blend_ps(kv_mix(col[y], kv_set(.82f, .90f, 1.f), .34f), col[y], 8); }
    KV_T(4)
    /* sortie 12 bits, hautes lumieres douces */
    const __m128 one = _mm_set1_ps(1.f), m12 = _mm_set1_ps(4092.f);
    for (int y = 0; y <= KV_FH; y++, out += KV_PX) {
        __m128 v = _mm_max_ps(col[y], _mm_setzero_ps()), hi = _mm_max_ps(_mm_sub_ps(v, _mm_set1_ps(.8f)), _mm_setzero_ps());
        v = _mm_blend_ps(_mm_sub_ps(v, _mm_mul_ps(hi, _mm_set1_ps(.45f))), v, 8); v = _mm_min_ps(v, one);
        __m128i i = _mm_cvtps_epi32(_mm_mul_ps(v, m12)); _mm_storel_epi64((__m128i *)out, _mm_packus_epi32(i, i));
    }
    KV_T(5)
}

/* ---- pleine definition : titre ---- */
static inline uint32_t kv_bit(const uint8_t *src, const kf_glyph *g, int x) { return x < 0 || x >= g->w ? 0u : (src[x >> 1] >> ((x & 1) * 4)) & 15u; }
static uint16_t g_kvf[KV_SC * 2];              /* fumee ou jet devant le titre, par pixel */
static struct { const kf_glyph *g; int gx; } g_kvt[8];   /* lettres du titre et leur place, calculees 1 fois par image */
static void kv_glyphs(uint16_t *row, int xa, int xb, float x, int gy0, int mode, float A, int Y, int hide)   /* row : interieur, indice X - xa ; mode 0 uni marine, 1 face, 2 reflet, 3 tranche rouge */
{
    uint32_t r, gg, bb; const int xi = (int)(x + 1000.5f) - 1000; { const kf_glyph *h = g_kvt[1].g; if (gy0 < h->oy - 2 || gy0 > h->oy + h->h + 2 || xi + g_kvt[0].gx >= xb || xi + g_kvt[7].gx + g_kvt[7].g->w <= xa) return; }
    { const kf_glyph *g = g_kvt[1].g; float v = k_clamp01((float)(gy0 - g->oy) / g->h); const kg_theme *T = kg_th(); kc f;
      if (mode == 0) f = KC(0x061230); else if (mode == 3) f = k_mix(KC(0xc8142a), KC(0x5a0614), v);
      else f = v < .5f ? k_mix(T->t0, k_mix(T->t0, KG_L.sky[1], .34f), v * v * 3.4f) : k_mix(K_WHITE, k_mix(T->t1, KG_L.sky[2], .10f), (v - .5f) * 2.f);
      r = kg_c10(f.r); gg = kg_c10(f.g); bb = kg_c10(f.b); }
    const int swp = mode == 1 && (xa * (1.f / 420.f) - KV.sweep) * 9.f < 1.5f && (xb * (1.f / 420.f) - KV.sweep) * 9.f > -4.f;
    for (int l = 0; l < 8; l++) {
        const kf_glyph *g = g_kvt[l].g; const int gx = xi + g_kvt[l].gx, gy = gy0 - g->oy;
        if (gy < 0 || gy >= g->h || gx >= xb || gx + g->w <= xa) continue;
        const uint8_t *src = KF[KF_TITLE].bits + g->off + (size_t)gy * ((g->w + 1u) >> 1);
        int a = gx < xa ? xa - gx : 0, b = gx + g->w > xb ? xb - gx : g->w;
        const uint32_t A0 = (uint32_t)(A * 1024.f); const uint8_t *fs = 0; int fd = 0;
        if (hide >= 0) { int fy = gy + hide; if (fy >= 0 && fy < g->h) { fs = KF[KF_TITLE].bits + g->off + (size_t)fy * ((g->w + 1u) >> 1); fd = hide; } }   /* face posee ensuite : inutile de peindre dessous */
        for (int i = a; i < b; i++) {
            uint32_t c = (src[i >> 1] >> ((i & 1) * 4)) & 15u; if (!c) continue;
            if (fs && i + fd < g->w && ((fs[(i + fd) >> 1] >> (((i + fd) & 1) * 4)) & 15u) == 15u) continue;
            uint16_t *d = row + (gx + i - xa) * 4; if (!swp && c == 15u && A0 >= 1023u && !g_kvf[gx + i - xa]) { uint64_t w = (uint64_t)r | (uint64_t)gg << 16 | (uint64_t)bb << 32 | 1024ull << 48; memcpy(d, &w, 8); continue; }
            uint32_t al = c * A0 / 15u, R = r, G = gg, B = bb, fr = g_kvf[gx + i - xa]; if (fr) al = al * (1023u - (fr > 1023u ? 1023u : fr)) >> 10;
            if (swp) {   /* reflet qui balaie les lettres : drapeau du PSG, bleu marine, filet blanc, bande rouge, filet blanc, bleu marine */
                const float w = kv_abs(((gx + i) * (1.f / 420.f) - KV.sweep) + Y * .0011f);
                if (w < .125f) {
                    const uint32_t k = w < .105f ? 1024u : (uint32_t)((.125f - w) * 51200.f), q = w < .042f ? 0u : w < .055f ? 1u : 2u;
                    static const uint16_t C[3][3] = { { 875, 65, 165 }, { 1023, 1023, 1023 }, { 50, 200, 560 } };   /* sur 1023 */
                    R = (R * (1024u - k) + C[q][0] * k) >> 10; G = (G * (1024u - k) + C[q][1] * k) >> 10; B = (B * (1024u - k) + C[q][2] * k) >> 10;
                }
            }
            if (al >= 1023u) { d[0] = (uint16_t)R; d[1] = (uint16_t)G; d[2] = (uint16_t)B; } else kg_over(d, R, G, B, al);
        }
    }
}
/* textes et pilules de kg_build poses sur le film : formes [g_kvi0, g_kvi1), textes [g_kvt0, g_kvt1) */
static int g_kvi0, g_kvi1, g_kvt0, g_kvt1;
static void kv_over(kg_ws *W, int Y, int xa, int xb)
{
    for (int k = g_kvi0; k < g_kvi1; k++) {
        const kg_it *it = &g_it[k]; if (Y < it->ry0 || Y >= it->ry1 || it->rx0 >= xb || it->rx1 <= xa) continue;
        if (it->kind == KG_FILL) kg_fill_row(W, it, Y, xa, xb); else if (it->kind == KG_RING) kg_ring_row(W, it, Y, xa, xb); else kg_glow_row(W, it, Y, xa, xb);
    }
    for (int k = g_kvt0; k < g_kvt1; k++) {
        const kg_tx *t = &g_tx[k]; if (!t->n || Y < t->ty0 || Y >= t->ty1 || t->tx0 >= xb || t->tx1 <= xa) continue;
        uint32_t cr = kg_c10(t->c.r), cg = kg_c10(t->c.g), cb = kg_c10(t->c.b);
        for (int j = 0; j < t->n; j++) {
            const kf_glyph *g = g_tg[t->g0 + j].g; int gy = Y - (t->Y + g->oy), gx = t->X + g_tg[t->g0 + j].x + g->ox;
            if (gy < 0 || gy >= g->h || gx >= xb || gx + g->w <= xa) continue;
            const uint8_t *src = KF[t->f].bits + g->off + (size_t)gy * ((g->w + 1u) >> 1);
            for (int i = gx < xa ? xa - gx : 0; i < g->w && gx + i < xb; i++) { uint32_t v = kv_bit(src, g, i); if (v) kg_over(W->row + (gx + i) * 4, cr, cg, cb, v * 17u * t->A * 1024u / 65025u); }
        }
    }
}
/* avion a helice qui tire une banderole, au-dessus du titre ; kv_banset : 1 fois par tranche */
static struct { float x, bx, bw, dim; int on; int8_t wv[KV_SC * 2]; uint16_t sh[KV_SC * 2]; const kf_glyph *g[KV_SC * 2]; int16_t gi[KV_SC * 2]; } KB;
static __attribute__((noinline, minsize)) void kv_banset(int xa, int xb)
{
    static const char *const TX[3] = { "ICI C'EST PARIS", "PARIS SAINT-GERMAIN", "ALLEZ PARIS" };
    float p = KV.t * (1.f / 21.f) + .62f; int n = kv_fl(p); KB.on = 0; KB.x = KV_OW + 90.f - (p - n) * 21.f * 92.f; if (KV.wet > 0.f || KB.x < -620.f) return;
    const char *s = TX[n % 3]; float tw = k_text_w(KF_HEAD, s, 2.f); KB.bx = KB.x + 74.f; KB.bw = tw + 36.f; KB.dim = .86f + .14f * (1.f - KV.night);
    if (KB.x - 30.f > xb || KB.bx + KB.bw < xa) return;
    KB.on = 1; float cx = 0.f; const char *q = s;
    for (int X = xa; X < xb; X++) {
        int i = X - xa; float r = X - KB.bx, gx = r - 18.f, a = r * .0052f - KV.t * .75f; KB.g[i] = 0;
        KB.wv[i] = (int8_t)kv_fl(kv_sin(a) * (1.f + r * .008f) + .5f); KB.sh[i] = (uint16_t)((.86f + .14f * kv_sin(a + .25f)) * KB.dim * 256.f); if (r < 0.f || r >= KB.bw || gx < 0.f) continue;
        while (*q) { const kf_glyph *g = k_glyph(KF_HEAD, (uint8_t)*q); float ad = g ? g->adv + 2.f : 0.f; if (gx < cx + ad) { KB.g[i] = g; KB.gi[i] = (int16_t)((int)(gx - cx) - g->ox); break; } cx += ad; q++; }
    }
}
static __attribute__((noinline)) void kv_banner(uint16_t *row, int xa, int xb, int Y)
{
    const kf_glyph *gh = k_glyph(KF_HEAD, 'H'); const int ch = gh ? gh->h : 24, co = gh ? gh->oy : 0, yi = Y - 79; const float y = (float)yi, dim = KB.dim;
    int X0 = (int)KB.x - 27; for (int X = X0 > xa ? X0 : xa; X < xb && X < KB.bx; X++) {   /* avion vers la gauche, puis le cable */
        uint16_t *d = row + (X - xa) * 4; float u = X - KB.x; uint32_t fr = g_kvf[X - xa]; if (fr > 1000u) continue;
        if (u < 30.f) {
            float b = 5.2f - .0070f * (u - 2.f) * (u - 2.f) - kv_abs(y), w = u > -12.f && u < 4.f ? 2.f - kv_abs(y + 5.5f) : -9.f, fi = u > 19.f && u < 28.f ? (y < 0.f && y > -11.f + (28.f - u) * .5f ? 1.f : -9.f) : -9.f, m = b > w ? b : w; int f = fi > m; if (f) m = fi; m = kv_cl(m + .5f);
            if (m > 0.f) { kc c = f ? KC(0xe0182c) : kv_abs(y - .5f) < 1.3f ? KC(0xe0182c) : y < 0 && b > w ? KC(0xffffff) : KC(0x123a86); kg_over(d, (uint32_t)(kg_c10(c.r) * dim), (uint32_t)(kg_c10(c.g) * dim), (uint32_t)(kg_c10(c.b) * dim), (uint32_t)(m * 1024.f)); } else if (kv_abs(u + 25.f) < 1.f && kv_abs(y) < 9.f) kg_over(d, 900, 900, 940, 460);
        }
        if (u >= 28.f && yi == 1) kg_over(d, 900, 910, 940, 700);
    }
    int b0 = (int)KB.bx, b1 = (int)(KB.bx + KB.bw); if (b0 < xa) b0 = xa; if (b1 > xb) b1 = xb;
    for (int X = b0; X < b1; X++) {
        int i = X - xa, yy = yi - KB.wv[i], e = 15 - (yy < 0 ? -yy : yy); uint32_t fr = g_kvf[i], sh = KB.sh[i], A; if (e < 0 || fr > 1000u) continue;
        uint32_t cr = e < 3 ? 224 : e < 5 ? 255 : 12, cg = e < 3 ? 24 : e < 5 ? 255 : 47, cb = e < 3 ? 44 : e < 5 ? 255 : 114; const kf_glyph *g = KB.g[i]; int gy = yy + ch / 2;
        if (g && gy >= 0 && gy < ch) { int j = gy + co - g->oy, gi = KB.gi[i]; if (j >= 0 && j < g->h && gi >= 0 && gi < g->w) { uint32_t v = (KF[KF_HEAD].bits[g->off + (size_t)j * ((g->w + 1u) >> 1) + (size_t)(gi >> 1)] >> ((gi & 1) * 4)) & 15u; cr += (255 - cr) * v / 15u; cg += (255 - cg) * v / 15u; cb += (255 - cb) * v / 15u; } }
        A = 1023u - fr; kg_over(row + i * 4, cr * sh >> 6, cg * sh >> 6, cb * sh >> 6, A);
    }
}
/* vraie video a la place du decor calcule : une image BC1 de KV_VW x KV_VH, 0 = film calcule (secours) */
#define KV_VW ((KV_OW + 3) & ~3)
#define KV_VH ((KV_OH + 3) & ~3)
#define KV_VSZ (KV_VW * KV_VH / 2)
static const uint8_t *g_kvid;
static void kv_vrow(uint16_t *row, int xa, int nc, int Y)   /* xa multiple de 4 ; ecrit nc pixels (arrondi a 4) */
{
    const uint8_t *b = g_kvid + ((size_t)(Y >> 2) * (KV_VW / 4) + (xa >> 2)) * 8; const int sh = (Y & 3) * 8;
    for (int x = 0; x < nc; x += 4, b += 8) {
        uint32_t c0 = b[0] | b[1] << 8, c1 = b[2] | b[3] << 8, ix = b[4 + (sh >> 3)]; uint64_t q[4]; int v[2][3];
        for (int k = 0; k < 2; k++) { uint32_t c = k ? c1 : c0; v[k][0] = (c >> 11) * 33; v[k][1] = (c >> 5 & 63) * 1023 / 63; v[k][2] = (c & 31) * 33; }
        for (int k = 0; k < 4; k++) { const int w = k == 0 ? 3 : k == 1 ? 0 : k == 2 ? 2 : 1; uint64_t o = 1024ull << 48; for (int j = 0; j < 3; j++) o |= (uint64_t)((v[0][j] * w + v[1][j] * (3 - w)) / 3) << (16 * j); q[k] = o; }
        for (int i = 0; i < 4; i++) memcpy(row + (x + i) * 4, &q[ix >> (2 * i) & 3], 8);
    }
}
static void kv_draw(kg_ws *W, void *buf, kg_emit_fn emit, void *ectx)
{
    static const uint8_t BY[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    uint16_t (*px)[KV_SC + 1][4] = buf;
    const uint8_t *vid = g_kvid; if (!vid) kv_col(0, px[0][0]);
    for (int s = 0; s * KV_SC < KV_FW; s++) {
        int c0 = s * KV_SC, nc = KV_FW - c0 < KV_SC ? KV_FW - c0 : KV_SC, xa = c0 * 2, xb = xa + nc * 2;
        if (!vid) {
        if (s) for (int y = 0; y <= KV_FH; y++) memcpy(px[y][0], px[y][KV_SC], 8);
        for (int c = 1; c <= nc; c++) kv_col(c0 + c, px[0][c]);
        }
        int fro = 0; if (!vid && KV.type & 1) for (int j = 0; j < 3; j++) if (KV.trx[j][0] < c0 + nc + 2 && KV.trx[j][1] > c0 - 2 || (KV.j[j].on && kv_abs(KV.j[j].x - c0 - nc * .5f) < nc * .5f + 3.f + KV.j[j].s * 1.2f)) fro = 1;   /* fumee ou avion devant le titre */
        if (!fro) memset(g_kvf, 0, sizeof g_kvf);
        kv_banset(xa, xb);
        for (int Y = 0; Y < KV_OH; Y++) {
            int i0 = KV.in0[Y], a = i0 > xa ? i0 : xa, b = KV_OW - i0 < xb ? KV_OW - i0 : xb; if (a >= b) continue;
            uint16_t *row = W->row + (KV_IX + xa) * 4; int y = Y >> 1;
            if (vid) kv_vrow(row, xa, nc * 2, Y); else {
            const uint8_t *by = BY[Y & 3]; const __m256i dz = _mm256_setr_epi16(by[0], by[0], by[0], 0, by[1], by[1], by[1], 0, by[2], by[2], by[2], 0, by[3], by[3], by[3], 0);
            uint16_t vl[KV_PX + 16] __attribute__((aligned(32))); const uint16_t *p0 = px[y + (Y & 1)][0], *q0 = px[y + !(Y & 1)][0];   /* 3/4 de la ligne la plus proche */
            for (int i = 0; i < KV_PX; i += 16) { int k = i + 16 > KV_PX ? KV_PX - 16 : i; __m256i p = _mm256_loadu_si256((const __m256i *)(p0 + k)), q = _mm256_loadu_si256((const __m256i *)(q0 + k)); _mm256_storeu_si256((__m256i *)(vl + k), _mm256_srli_epi16(_mm256_add_epi16(_mm256_add_epi16(p, p), _mm256_add_epi16(p, q)), 2)); }
            for (int c = 0; c < nc; c += 4) {
                __m256i a = _mm256_load_si256((const __m256i *)(vl + c * 4)), b = _mm256_loadu_si256((const __m256i *)(vl + c * 4 + 4)), m = _mm256_add_epi16(a, b), e = _mm256_srli_epi16(_mm256_add_epi16(m, _mm256_add_epi16(a, a)), 2), o = _mm256_srli_epi16(_mm256_add_epi16(m, _mm256_add_epi16(b, b)), 2);
                __m256i l = _mm256_unpacklo_epi64(e, o), h = _mm256_unpackhi_epi64(e, o);
                l = _mm256_srli_epi16(_mm256_add_epi16(_mm256_permute2x128_si256(e = l, h, 0x20), dz), 2); h = _mm256_srli_epi16(_mm256_add_epi16(_mm256_permute2x128_si256(e, h, 0x31), dz), 2);
                if (fro && Y >= 56) for (int k = 0; k < 4; k++) { g_kvf[c * 2 + k] = ((uint16_t *)&l)[k * 4 + 3]; g_kvf[c * 2 + 4 + k] = ((uint16_t *)&h)[k * 4 + 3]; }
                if (Y < 34) { const __m256i w = _mm256_set1_epi16((short)((34 - Y) * (34 - Y) / 8)), k3 = _mm256_set1_epi16(1023); l = _mm256_add_epi16(l, _mm256_mulhi_epu16(_mm256_slli_epi16(_mm256_sub_epi16(k3, _mm256_min_epu16(l, k3)), 6), w)); h = _mm256_add_epi16(h, _mm256_mulhi_epu16(_mm256_slli_epi16(_mm256_sub_epi16(k3, _mm256_min_epu16(h, k3)), 6), w)); }   /* reflet du verre */
                _mm256_storeu_si256((__m256i *)(row + c * 8), _mm256_blend_epi16(l, _mm256_set1_epi16(1024), 0x88)); _mm256_storeu_si256((__m256i *)(row + c * 8 + 16), _mm256_blend_epi16(h, _mm256_set1_epi16(1024), 0x88));
            }
            }
            KV_T(6)
            if (!vid && KB.on && Y > 58 && Y < 101) kv_banner(row, xa, xb, Y);
            KV_T(7)
            kv_over(W, Y + KV_IY, KV_IX + a, KV_IX + b);
            emit(ectx, KV_IX + a, Y + KV_IY, b - a, W->row + (KV_IX + a) * 4);
            KV_T(8)
        }
    }
}
/* titre CHAMPION hors de la video, dans sa bande : relief, montee a l'ouverture et drapeau qui balaie, fond transparent. Y et X dans la boite */
static __attribute__((noinline, minsize)) void kv_title(kg_ws *W, kg_emit_fn emit, void *ectx)
{
    float X = 0.f; const float sw = KV.sweep; const char *q = "CHAMPION";
    for (int l = 0; l < 8; l++) { const kf_glyph *g = k_glyph(KF_TITLE, (uint8_t)q[l]); if (!g) return; g_kvt[l].g = g; g_kvt[l].gx = (int)(X + .5f) + g->ox; X += g->adv + KT_SP; }
    const int tx = KT_TX, top = KT_TOP + (int)((1.f - kv_ss((KV.t - KV.topen) * .85f)) * 110.f);
    memset(g_kvf, 0, sizeof g_kvf); KV.sweep = sw * 1.35f + tx / 420.f;
    for (int Y = 0; Y < KT_H; Y++) {
        memset(W->row, 0, KT_W * 8);
        for (int xa = 0; xa < KT_W; xa += KV_SC * 2) {
            const int xb = xa + KV_SC * 2 < KT_W ? xa + KV_SC * 2 : KT_W; uint16_t *r = W->row + xa * 4;
            kv_glyphs(r, xa, xb, tx + 8, Y - top - 8, 0, .30f, Y + 20, 8);
            for (int k = 4; k > 0; k -= 2) kv_glyphs(r, xa, xb, tx + k, Y - top - k, k > 2 ? 0 : 3, 1.f, Y + 20, k);
            kv_glyphs(r, xa, xb, tx, Y - top, 1, 1.f, Y + 20, -1);
        }
        emit(ectx, 0, Y, KT_W, W->row);
    }
    KV.sweep = sw;
}
