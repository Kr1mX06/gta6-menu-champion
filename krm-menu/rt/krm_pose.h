/* krm_pose.h - moteur poses VI-Emotes v1.1 (MIT, skicarver522) porte PS5 pour roue emotes Champions Glass.
 * Port de poseplug/src/pose_core.hpp (Retarget::prepare / evaluate, clips v3 mode AlignAxis seul) + apply() de plugin.cpp.
 * Crochet : call eval_pose (VA 0x26a5470, runtime 0x2aa5470) dans job pose 0x8944ea0 -> krm_pose (entry2.S +0x28).
 * Squelette joueur (RE 2026-12-16, krm_peek.c) : state = [[T + 0x10 + 8*slot] + 0x60], T = [ped+0xd8], slot = [T+0xC0+idx], idx = [0xea7d9f0].
 * Version 1 : pose de repos = bind (pas idle vivant), pas de sol, pas de fermeture boucle, pas vetements/expressions. */
#include "krm_emo_list.h"
#include "krm_toile_seg.h"   /* poses de balancement (plugin Toile) : clip TL_CLIP, juste apres les 118 danses */
#ifdef KRM_CHAMPC   /* temoins de plantage (1er essai CHAMPION) : 4 octets lus par le chargeur : [0] script/roue [1] pose joueur [2] pose PNJ [3] son */
#define PS_CR(k, v) (((volatile uint8_t *)&IMP.rent_pad)[k] = (uint8_t)(v))
#else
#define PS_CR(k, v) ((void)0)
#endif
/* clip courant : krm_load5 (resident) copie clip i de emotes.bin dans ps_cbuf (IMP.emo) sur demande IMP.emo_req = i+1 -> emo_have
 * (GTA refuse mmap > 1 Mo : 118 clips 9 Mo restent cote loader) ; pclip_t rempli par ps_play (thread script) avant ps_on */
static uint8_t ps_cbuf[0x31200] __attribute__((aligned(16)));   /* clip max emotes.bin 201168 o (0x311d0) */
static pclip_t ps_pc[EMO_N + 1];
static const pclip_t *ps_clip_load(int i)
{
    if (i < 0 || i > TL_CLIP || IMP.emo_have != (uint32_t)i + 1) return 0;
    const uint8_t *c = ps_cbuf, *B = c;
    pclip_t *p = &ps_pc[i];
    p->fps = *(const float *)c; p->frames = *(const uint16_t *)(c + 4); p->loop_start = *(const uint16_t *)(c + 6);
    p->nb = *(const uint16_t *)(c + 8); p->flags = *(const uint16_t *)(c + 10); p->loop = *(const uint16_t *)(c + 12);
    for (int k = 0; k < 9; k++) p->body[k] = ((const float *)(c + 16))[k];
    const uint8_t *e = c + 52;
    p->e = (const pent_t *)e;
    p->q = (const int16_t *)(e + 28 * p->nb);
    uint64_t qo = (uint64_t)(e - B) + 28ull * p->nb + 8ull * p->frames * p->nb;
    p->off = (const float *)(B + ((qo + 3) & ~3ull));
    if (!p->frames || !p->nb || p->nb > 128 || !(p->fps > 0)) return 0;
    return p;
}

#define PS_NMAX 1024
#define PS_EVAL 0x2aa5470ull
#define PS_SKIDX 0xea7d9f0ull
#define PS_PLAYER 0xe0dbcb0ull
typedef struct { float x, y, z, w; } pq;
typedef struct { float x, y, z; } pv;
static inline pv v_add(pv a, pv b) { return (pv){ a.x + b.x, a.y + b.y, a.z + b.z }; }
static inline pv v_sub(pv a, pv b) { return (pv){ a.x - b.x, a.y - b.y, a.z - b.z }; }
static inline pv v_mul(pv a, float s) { return (pv){ a.x * s, a.y * s, a.z * s }; }
static inline float v_dot(pv a, pv b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline pv v_cross(pv a, pv b) { return (pv){ a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static inline float v_len(pv a) { return sqrtf(v_dot(a, a)); }
static inline pv v_norm(pv a) { float l = v_len(a); return l > 1e-8f ? v_mul(a, 1.f / l) : (pv){ 0, 0, 0 }; }
static inline pq q_mul(pq a, pq b)
{
    return (pq){ a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                 a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z };
}
static inline pq q_conj(pq a) { return (pq){ -a.x, -a.y, -a.z, a.w }; }
static inline pq q_norm(pq a)
{
    float l = sqrtf(a.x * a.x + a.y * a.y + a.z * a.z + a.w * a.w);
    if (!(l > 1e-8f)) return (pq){ 0, 0, 0, 1 };
    float s = 1.f / l; return (pq){ a.x * s, a.y * s, a.z * s, a.w * s };
}
static inline pv q_rot(pq q, pv v) { pq r = q_mul(q_mul(q, (pq){ v.x, v.y, v.z, 0 }), q_conj(q)); return (pv){ r.x, r.y, r.z }; }
static inline pq q_nlerp(pq a, pq b, float t)   /* chemin court, normalise (pas de slerp : sin/acos absents, ecarts faibles) */
{
    if (a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0) b = (pq){ -b.x, -b.y, -b.z, -b.w };
    return q_norm((pq){ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t });
}
static pq q_from_to(pv a, pv b)
{
    float d = v_dot(a, b);
    if (d < -0.9999f) {
        pv ax = v_cross(a, (pv){ 1, 0, 0 });
        if (v_len(ax) < 1e-3f) ax = v_cross(a, (pv){ 0, 1, 0 });
        ax = v_norm(ax); return (pq){ ax.x, ax.y, ax.z, 0 };
    }
    pv c = v_cross(a, b); return q_norm((pq){ c.x, c.y, c.z, 1 + d });
}
static pq q_cols(pv c0, pv c1, pv c2)
{
    float m00 = c0.x, m10 = c0.y, m20 = c0.z, m01 = c1.x, m11 = c1.y, m21 = c1.z, m02 = c2.x, m12 = c2.y, m22 = c2.z, tr = m00 + m11 + m22;
    pq q;
    if (tr > 0) { float s = sqrtf(tr + 1) * 2; q = (pq){ (m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, .25f * s }; }
    else if (m00 > m11 && m00 > m22) { float s = sqrtf(1 + m00 - m11 - m22) * 2; q = (pq){ .25f * s, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s }; }
    else if (m11 > m22) { float s = sqrtf(1 + m11 - m00 - m22) * 2; q = (pq){ (m01 + m10) / s, .25f * s, (m12 + m21) / s, (m02 - m20) / s }; }
    else { float s = sqrtf(1 + m22 - m00 - m11) * 2; q = (pq){ (m02 + m20) / s, (m12 + m21) / s, .25f * s, (m10 - m01) / s }; }
    return q_norm(q);
}
static uint32_t ps_joaat(const char *s, int max)
{
    uint32_t h = 0;
    for (int i = 0; i < max && s[i]; i++) { char c = s[i]; if (c >= 'A' && c <= 'Z') c += 32; h += (uint8_t)c; h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; h += h << 15; return h;
}
static inline int ps_ok(uint64_t p) { return p >= 0x100000ull && p < 0x7fffffffffffull; }

/* ---- etat (script -> crochet) ---- */
static volatile int ps_on, ps_clip, ps_gen;      /* ps_gen change = nouveau clip a preparer */
static volatile uint64_t ps_state, ps_t0, ps_tstop;
static volatile int ps_prep_gen = -1, ps_ready, ps_written;
/* ---- squelette + retarget (crochet seul) ---- */
volatile uint64_t ps_dbg[16];   /* [14] PNJ appliques pose | rapide<<16 | rsel rate rapide<<32 | pose<<48 ; [15] echecs preparation par raison (octets) */   /* [10] reserve pleine [11] verrou timeout [12] preparations PNJ ratees [13] types | octets<<8 | regions<<40 */   /* [8] appels job rapide joueur */   /* diag sonde : state, frame, records, octets */
/* infos canaux par jeu de records : frame pose (ps_rp) et frame reduite crExpressions (ps_rx, 396 pistes, canal max 0x6e0) */
typedef struct { const uint8_t *rec; uint32_t rb, hash; int rn, maxch, npos; int16_t pos[4]; uint8_t wr[PS_NMAX]; } ps_ri_t;
/* contexte squelette prepare (Skeleton + Retarget du plugin VI-Emotes, 1 par ped la-bas) : [0] joueur, [1] PNJ (type squelette courant).
 * ps_c choisi sous verrou ps_busy ; noms ps_* inchanges (#define) -> prepare/apply identiques */
typedef struct {
    int n, pelvis, root, nw, ncand, no, ready, gen;
    int16_t cand[12], off[8];
    int16_t *map;   /* PNJ : os -> indice compact brot/bpos (0 = joueur, tableaux pleins) */
    int key;   /* PNJ : nb os du type (tableaux alloues taille exacte dans ps_pool), 0 = libre */
    int16_t *par, *bent, *write, ent[128];
    uint8_t *inw, *gm;   /* gm : os vetement GM_* (solveur vetements = pose repos) */
    pq *brot, *bwr, tgt[128], basis;
    pv *bpos, *bwp, up;
    float scale;
    ps_ri_t rp, rx, rc;   /* records frame pose / frame reduite crExpressions / tissu (PNJ ; joueur : ps_rc global) */
} ps_ctx_t;
/* joueur : tableaux pleine taille ; PNJ (plage = nombreux types 560 / 715 / 833 os...) : 64 o/os pris dans ps_pool, 1 contexte par type */
static int16_t ps_j_par[PS_NMAX], ps_j_bent[PS_NMAX], ps_j_write[PS_NMAX];
static uint8_t ps_j_inw[PS_NMAX], ps_j_gm[PS_NMAX];
static pq ps_j_brot[PS_NMAX], ps_j_bwr[PS_NMAX];
static pv ps_j_bpos[PS_NMAX], ps_j_bwp[PS_NMAX];
#define PS_NCX 1   /* joueur ; PNJ : ps_nx (contextes + tableaux dans reserve) */
static ps_ctx_t ps_cx[PS_NCX] = { { .par = ps_j_par, .bent = ps_j_bent, .write = ps_j_write, .inw = ps_j_inw, .gm = ps_j_gm,
                                     .brot = ps_j_brot, .bwr = ps_j_bwr, .bpos = ps_j_bpos, .bwp = ps_j_bwp } };
/* reserve PNJ : ps_pool (runtime) puis IMP.npool[0..2] (3 x 1 Mo mmap loader, GTA refuse > 1 Mo) ; plage = dizaines types squelette (560 / 715 / 831 / 833...) */
#define PS_NNX 64
static ps_ctx_t *ps_nx[PS_NNX];
static int ps_nnx;
static pq ps_s_brot[PS_NMAX];   /* preparation PNJ : repos plein (puis compacte) */
static pv ps_s_bpos[PS_NMAX];
static uint8_t ps_pool[0x18000] __attribute__((aligned(16)));
static uint32_t ps_pool_used, ps_pool_reg;
static uint8_t *ps_pool_get(uint32_t sz)   /* jamais rendu (1 fois par type) */
{
    for (; ps_pool_reg < 7; ps_pool_reg++, ps_pool_used = 0) {
        uint8_t *b = ps_pool_reg ? (uint8_t *)(uintptr_t)IMP.npool[ps_pool_reg - 1] : ps_pool;
        uint32_t lim = ps_pool_reg ? (uint32_t)IMP.npsz[ps_pool_reg - 1] : (uint32_t)sizeof ps_pool;
        if (b && ps_ok((uint64_t)(uintptr_t)b) && ps_pool_used + sz <= lim) { uint8_t *p = b + ps_pool_used; ps_pool_used += sz; return p; }
    }
    return 0;
}
static uint32_t ps_nx_sz(int n)
{
    uint32_t a = (uint32_t)n * 2u, b = ((uint32_t)n + 15u) & ~15u, cs = ((uint32_t)sizeof(ps_ctx_t) + 15u) & ~15u;
    return cs + 3 * ((a + 15u) & ~15u) + 2 * b;
}
static ps_ctx_t *ps_nx_new(int n)   /* contexte PNJ + tableaux taille exacte (36 o/os) */
{
    uint32_t a = (uint32_t)n * 2u, b = ((uint32_t)n + 15u) & ~15u, cs = ((uint32_t)sizeof(ps_ctx_t) + 15u) & ~15u, sz = ps_nx_sz(n);
    uint8_t *p = ps_pool_get(sz);
    if (!p) return 0;
    __builtin_memset(p, 0, sz);
    ps_ctx_t *k = (ps_ctx_t *)p; p += cs;
    k->par = (int16_t *)p; p += (a + 15u) & ~15u;
    k->bent = (int16_t *)p; p += (a + 15u) & ~15u;
    k->write = (int16_t *)p; p += (a + 15u) & ~15u;
    k->inw = p; p += b;
    k->gm = p; p += b;
    k->brot = ps_s_brot;
    k->bwr = ps_j_bwr;   /* monde repos : preparation seule (apply : parent non ecrit = racine -> live_root) -> partage */
    k->bpos = ps_s_bpos;
    k->bwp = ps_j_bwp;   /* tampon preparation seule (sous verrou) : partage */
    k->key = n;
    return k;
}
static int ps_nx_pack(ps_ctx_t *k, int n)   /* apres preparation : garde repos des os lus par apply (ecrits, GM_, 0, candidats position) */
{
    int u = 0;
    for (int i = 0; i < n; i++) if (!i || k->inw[i] || k->gm[i]) u++;
    u += k->ncand + k->no;
    uint32_t a = ((uint32_t)n * 2u + 15u) & ~15u, sz = a + 16u * (uint32_t)u + ((12u * (uint32_t)u + 15u) & ~15u);
    uint8_t *p = ps_pool_get(sz);
    if (!p) return 0;
    int16_t *map = (int16_t *)p; pq *br = (pq *)(p + a); pv *bp = (pv *)(p + a + 16u * (uint32_t)u);
    int j = 0;
    for (int i = 0; i < n; i++) map[i] = -1;
    for (int i = 0; i < n + k->ncand + k->no; i++) {
        int b = i < n ? i : i < n + k->ncand ? k->cand[i - n] : k->off[i - n - k->ncand];
        if (b < 0 || b >= n || map[b] >= 0 || (i < n && b && !k->inw[b] && !k->gm[b])) continue;
        map[b] = (int16_t)j; br[j] = ps_s_brot[b]; bp[j] = ps_s_bpos[b]; j++;
    }
    for (int i = 0; i < n; i++) if (map[i] < 0) map[i] = map[0];   /* securite : os non garde -> os 0 */
    k->map = map; k->brot = br; k->bpos = bp;
    return 1;
}
static ps_ctx_t *ps_c = &ps_cx[0];
#define ps_n (ps_c->n)
#define ps_pelvis (ps_c->pelvis)
#define ps_root (ps_c->root)
#define ps_nw (ps_c->nw)
#define ps_ncand (ps_c->ncand)
#define ps_no (ps_c->no)
#define ps_cand (ps_c->cand)
#define ps_off (ps_c->off)
#define ps_par (ps_c->par)
#define ps_bent (ps_c->bent)
#define ps_ent (ps_c->ent)
#define ps_inw (ps_c->inw)
#define ps_gm (ps_c->gm)
#define ps_write (ps_c->write)
#define ps_brot (ps_c->brot)
#define ps_bwr (ps_c->bwr)
#define ps_tgt (ps_c->tgt)
#define ps_basis (ps_c->basis)
#define ps_bpos (ps_c->bpos)
#define ps_bwp (ps_c->bwp)
#define ps_up (ps_c->up)
#define ps_scale (ps_c->scale)
#define ps_rp (ps_c->rp)
#define ps_rx (ps_c->rx)
static pq ps_world[PS_NMAX];   /* tampon apply (sous verrou), partage */
static ps_ri_t ps_rc;   /* records tissu (joueur seul) */

static int ps_parent(uint64_t st, int i)
{
    int split = (int)*(volatile uint32_t *)(st + 0x1d0);
    uint64_t tb = i < split ? *(volatile uint64_t *)(*(volatile uint64_t *)(st + 0x18) + 0x40) : *(volatile uint64_t *)(st + 0x198);
    int k = i < split ? i : i - split;
    if (!ps_ok(tb)) return -2;
    return *(volatile int16_t *)(tb + 2ull * (uint64_t)k);
}
static int ps_bone_count(uint64_t st)
{
    uint32_t g = *(volatile uint32_t *)(st + 0x14);
    if (!g || g > 64) return -1;
    int n = 0;
    for (uint32_t i = 0; i < g; i++) { uint64_t gp = *(volatile uint64_t *)(st + 0x18 + 8 * i); if (!ps_ok(gp)) return -1; n += *(volatile uint16_t *)(gp + 0x6c); }
    return n;
}
static uint64_t ps_player_state(void)
{
    uint64_t ped = *(volatile uint64_t *)PS_PLAYER;
    if (!ps_ok(ped)) return 0;
    uint64_t T = *(volatile uint64_t *)(ped + 0xd8);
    if (!ps_ok(T)) return 0;
    uint8_t sl = *(volatile uint8_t *)(T + 0xc0 + *(volatile uint8_t *)PS_SKIDX);
    if (sl == 0xff) return 0;
    uint64_t comp = *(volatile uint64_t *)(T + 0x10 + 8ull * sl);
    if (!ps_ok(comp)) return 0;
    uint64_t st = *(volatile uint64_t *)(comp + 0x60);
    if (!ps_ok(st) || *(volatile uint64_t *)(st + 8) != ped + 0x40) return 0;   /* state+8 = matrice entite */
    int n = ps_bone_count(st);
    return n > 20 && n <= PS_NMAX ? st : 0;
}
static int ps_anc(int a, int b) { for (int x = ps_par[b]; x >= 0; x = ps_par[x]) if (x == a) return 1; return 0; }
static int ps_bone_of(const pclip_t *c, uint32_t tag) { for (int e = 0; e < c->nb; e++) if (c->e[e].tag == tag) return ps_ent[e]; return -1; }
static inline uint16_t ps_rec(const ps_ri_t *ri, const uint8_t *rec, int b, int which) { return b < ri->rn ? *(const uint16_t *)(rec + 10 * b + which) : 0x8000; }   /* PS5 : 10 o par os (+0 pos, +2 rot, +4 echelle) */
static int ps_readers(const ps_ri_t *ri, const uint8_t *rec, int n, int which, int idx)
{
    int r = 0;
    for (int b = 0; b < n && b < ri->rn; b++) if ((ps_rec(ri, rec, b, which) & 0x7fff) == idx) r++;
    return r;
}

/* empreinte records (FNV-1a) : pointeur records recree entre images (cache holder) -> recalcul seulement si contenu change */
static uint32_t ps_hash(const uint8_t *p, uint32_t n) { uint32_t h = 2166136261u; for (uint32_t i = 0; i < n; i++) { h ^= p[i]; h *= 16777619u; } return h; }
/* remplit ri pour records rec (rb octets) : canal max, position corps, canaux rotation ecrivables (piste, non partagee) */
static void ps_rinfo(ps_ri_t *ri, const uint8_t *rec, uint32_t rb, uint32_t h)
{
    int n = ps_n;
    ri->rec = rec; ri->rb = rb; ri->hash = h; ri->rn = (int)(rb / 10); ri->maxch = 0; ri->npos = 0;
    for (int i = 0; i < ri->rn; i++) for (int w = 0; w <= 2; w += 2) { uint16_t v = ps_rec(ri, rec, i, w); if (!(v & 0x8000) && (v & 0x7fff) > ri->maxch) ri->maxch = v & 0x7fff; }
    for (int k = 0; k < ps_ncand && !ri->npos; k++) {
        int cb = ps_cand[k], com = 1;
        for (int i = 0; i < ps_no; i++) if (ps_off[i] != cb && !ps_anc(cb, ps_off[i])) com = 0;
        uint16_t pi = ps_rec(ri, rec, cb, 0);
        if (com && !(pi & 0x8000) && ps_readers(ri, rec, n, 0, pi & 0x7fff) == 1) ri->pos[ri->npos++] = (int16_t)cb;
    }
    for (int i = 0; i < ps_no && !ri->npos; i++) { uint16_t pi = ps_rec(ri, rec, ps_off[i], 0); if (!(pi & 0x8000) && ps_readers(ri, rec, n, 0, pi & 0x7fff) == 1) ri->pos[ri->npos++] = ps_off[i]; }
    for (int k = 0; k < ps_nw; k++) { uint16_t r = ps_rec(ri, rec, ps_write[k], 2); ri->wr[k] = !(r & 0x8000) && ps_readers(ri, rec, n, 2, r & 0x7fff) == 1; }
}
/* ri a jour pour rec (meme contenu -> reutilise) ; 0 si records invalides */
static int ps_rsel(ps_ri_t *ri, const uint8_t *rec)
{
    if (ri->rec == rec) return 1;
    uint32_t rb = *(const uint32_t *)(rec - 8);
    if (rb % 10 || rb / 10 < 16 || rb / 10 > (uint32_t)ps_n) return 0;
    for (int b = 1; b < 16; b++) if (*(const uint16_t *)(rec + 10 * b + 8) != 2 * b) return 0;   /* format PS5 : +8 = 2*index (groupe 0) */
    uint32_t h = ps_hash(rec, rb);
    if (h == ri->hash && rb == ri->rb) { ri->rec = rec; return 1; }
    ps_rinfo(ri, rec, rb, h);
    return 1;
}

/* Retarget::prepare (v3, AlignAxis) sur bind pose ; retourne 0 si echec */
static void ps_pfail(int r) { uint64_t v = ps_dbg[15], c = v >> (8 * r) & 0xff; if (c < 255) ps_dbg[15] = v + (1ull << (8 * r)); }
static int ps_prepare(uint64_t st, const uint8_t *rec, const pclip_t *c)
{
    int n = ps_bone_count(st);
    if (n <= 20 || n > PS_NMAX || c->nb > 128) { ps_pfail(0); return 0; }
    ps_n = n;
    {   /* records = rec_holder + 0x20, octets a holder+0x18 (= rec - 8) ; PS5 10 o par os (Xbox 12), sonde 2026-12-16 : 8510 o = 851 os */
        uint32_t rb = *(const uint32_t *)(rec - 8);
        ps_dbg[0] = st; ps_dbg[1] = (uint64_t)(uintptr_t)rec; ps_dbg[3] = rb;
        if (rb % 10 || rb / 10 < 16 || rb / 10 > (uint32_t)n) { IMP.timeouts = rb; IMP.render_us = 8; ps_pfail(1); return 0; }
    }
    uint32_t g = *(volatile uint32_t *)(st + 0x14);
    static uint32_t hash[PS_NMAX];
    int b = 0;
    for (uint32_t gi = 0; gi < g; gi++) {
        uint64_t gp = *(volatile uint64_t *)(st + 0x18 + 8 * gi), def = *(volatile uint64_t *)(gp + 0x28);
        int cnt = *(volatile uint16_t *)(gp + 0x6c);
        if (cnt && !ps_ok(def)) { ps_pfail(2); return 0; }
        for (int i = 0; i < cnt && b < n; i++, b++) {
            const float *r = (const float *)(def + 0x50ull * i);
            ps_brot[b] = q_norm((pq){ r[0], r[1], r[2], r[3] });
            ps_bpos[b] = (pv){ r[4], r[5], r[6] };
            uint64_t np = *(volatile uint64_t *)(def + 0x50ull * i + 0x30);
            hash[b] = ps_ok(np) ? ps_joaat((const char *)np, 64) : 0;
            ps_gm[b] = ps_ok(np) && ((const char *)np)[0] == 'G' && ((const char *)np)[1] == 'M' && ((const char *)np)[2] == '_';
        }
    }
    if (b != n) { ps_pfail(3); return 0; }
    for (int i = 0; i < n; i++) {
        int p = ps_parent(st, i);
        if (p >= i || p < -1) { ps_pfail(4); return 0; }
        ps_par[i] = (int16_t)p;
        if (p < 0) { ps_bwr[i] = ps_brot[i]; ps_bwp[i] = ps_bpos[i]; }
        else { ps_bwr[i] = q_norm(q_mul(ps_bwr[p], ps_brot[i])); ps_bwp[i] = v_add(ps_bwp[p], q_rot(ps_bwr[p], ps_bpos[i])); }
        ps_bent[i] = -1;
    }
    int mapped = 0; ps_pelvis = -1;
    int flagged[8], nf = 0;
    for (int e = 0; e < c->nb; e++) {
        int bb = -1;
        for (int i = 0; i < n && bb < 0; i++) if (hash[i] == c->e[e].tag || (c->e[e].alt && hash[i] == c->e[e].alt)) bb = i;        ps_ent[e] = (int16_t)bb;
        if (bb >= 0 && ps_bent[bb] < 0) {
            ps_bent[bb] = (int16_t)e; mapped++;
            if (c->e[e].flags & 4) { if (ps_pelvis < 0) ps_pelvis = bb; if (nf < 8) flagged[nf++] = bb; }
        } else ps_ent[e] = -1;
    }
    if (ps_pelvis < 0 || mapped < 8) { ps_pfail(5); return 0; }
    int off[8], no = 0;
    for (int i = 0; i < nf; i++) { int under = 0; for (int j = 0; j < nf; j++) if (j != i && ps_anc(flagged[j], flagged[i])) under = 1; if (!under) off[no++] = flagged[i]; }
    pq body = q_cols((pv){ c->body[0], c->body[1], c->body[2] }, (pv){ c->body[3], c->body[4], c->body[5] }, (pv){ c->body[6], c->body[7], c->body[8] });
    int head = ps_bone_of(c, 0x34c53e77u), la = ps_bone_of(c, 0x3363e579u), ra = ps_bone_of(c, ps_joaat("SKEL_R_UpperArm", 64));
    ps_basis = (pq){ 0, 0, 0, 1 };
    if (head >= 0 && la >= 0 && ra >= 0) {
        pv up = v_norm(v_sub(ps_bwp[head], ps_bwp[ps_pelvis])), right = v_sub(ps_bwp[ra], ps_bwp[la]);
        right = v_norm(v_sub(right, v_mul(up, v_dot(right, up))));
        pv fwd = v_cross(up, right);
        if (v_len(up) > .5f && v_len(right) > .5f) ps_basis = q_norm(q_mul(q_cols(right, fwd, up), q_conj(body)));
    }
    ps_up = v_norm(q_rot(ps_basis, (pv){ 0, 0, 1 }));
    if (v_len(ps_up) < .5f) ps_up = (pv){ 0, 0, 1 };
    float leg = 0; int lc = 0;
    static const char *LG[2][3] = { { "SKEL_L_Thigh", "SKEL_L_Calf", "SKEL_L_Foot" }, { "SKEL_R_Thigh", "SKEL_R_Calf", "SKEL_R_Foot" } };
    for (int s = 0; s < 2; s++) {
        int t = ps_bone_of(c, ps_joaat(LG[s][0], 64)), k = ps_bone_of(c, ps_joaat(LG[s][1], 64)), f = ps_bone_of(c, ps_joaat(LG[s][2], 64));
        if (t >= 0 && k >= 0 && f >= 0) { leg += v_len(v_sub(ps_bwp[t], ps_bwp[k])) + v_len(v_sub(ps_bwp[k], ps_bwp[f])); lc++; }
    }
    if (lc) leg /= (float)lc;
    ps_scale = 1.f;
    if ((c->flags & 1) && leg > .35f && leg < 1.5f) { ps_scale = leg / .86f; if (ps_scale < .7f) ps_scale = .7f; if (ps_scale > 1.3f) ps_scale = 1.3f; }
    ps_root = -1;
    if (ps_par[ps_pelvis] >= 0) { int cand = ps_par[ps_pelvis], ok = 1; for (int i = 0; i < no; i++) if (off[i] != cand && !ps_anc(cand, off[i])) ok = 0; if (ok) ps_root = cand; }
    /* cibles AlignAxis (clips : 66/66 entrees mode 3) */
    static pq fix[128]; static uint8_t fset[128];
    for (int e = 0; e < c->nb; e++) {
        fix[e] = (pq){ 0, 0, 0, 1 }; fset[e] = 0;
        int bb = ps_ent[e];
        if (bb < 0) continue;
        int ch = -1;
        for (int ce = c->e[e].child, gd = 0; ce >= 0 && gd < 64; ce = c->e[ce].child, gd++) { int cb = ps_ent[ce]; if (cb >= 0 && ps_anc(bb, cb)) { ch = cb; break; } }
        pq gq = { 0, 0, 0, 1 }; int have = 0;
        if (ch >= 0) {
            pv dw = v_sub(ps_bwp[ch], ps_bwp[bb]);
            if (v_len(dw) > 1e-3f) {
                pv l = v_norm(q_rot(q_conj(ps_bwr[bb]), dw)), d = v_norm((pv){ c->e[e].dir[0], c->e[e].dir[1], c->e[e].dir[2] });
                float cs = v_dot(l, d);
                if (cs > .70710678f) gq = (pq){ 0, 0, 0, 1 };
                else if (cs < -.70710678f) gq = (pq){ 0, 0, 1, 0 };
                else gq = q_from_to(l, d);
                have = 1;
            }
        }
        if (!have && c->e[e].parent >= 0 && fset[c->e[e].parent]) gq = fix[c->e[e].parent];
        fix[e] = gq; fset[e] = 1;
        ps_tgt[e] = q_norm(q_mul(ps_basis, gq));
        fset[e] = have ? 1 : 2;
    }
    /* 2026-12-18 : racine clip sans enfant descendant (SKEL_Pelvis GTA VI : Spine_Root frere sous ROOT, pas enfant ; axe x bassin vers BAS
     * vs clip vers HAUT -> bassin retourne 180 : fesses / dos veste devant). Calque sur 1er os mappe de sa chaine clip : fix = fix_ref x bind_ref^-1 x bind */
    for (int e = 0; e < c->nb; e++) {
        int bb = ps_ent[e];
        if (bb < 0 || fset[e] != 2 || c->e[e].parent >= 0) continue;
        for (int ce = c->e[e].child, gd = 0; ce >= 0 && gd < 64; ce = c->e[ce].child, gd++) {
            int cb = ps_ent[ce];
            if (cb < 0 || fset[ce] != 1) continue;
            fix[e] = q_norm(q_mul(fix[ce], q_mul(q_conj(ps_bwr[cb]), ps_bwr[bb])));
            ps_tgt[e] = q_norm(q_mul(ps_basis, fix[e]));
            break;
        }
    }
    /* os ecrits : mappes + ancetres non racine, parents d'abord */
    for (int i = 0; i < n; i++) ps_inw[i] = 0;
    for (int i = 0; i < n; i++) { if (ps_bent[i] < 0) continue; for (int x = i; x >= 0 && ps_par[x] >= 0 && !ps_inw[x]; x = ps_par[x]) ps_inw[x] = 1; }
    ps_nw = 0;
    for (int i = 0; i < n; i++) if (ps_inw[i]) ps_write[ps_nw++] = (int16_t)i;
    /* position corps : SKEL_ROOT (os 0) si ancetre commun + piste dediee, sinon racine/offset (choix par jeu records : ps_rinfo) */
    ps_ncand = 0; ps_cand[ps_ncand++] = 0;
    for (int a = ps_root; a >= 0 && ps_ncand < 10; a = ps_par[a]) ps_cand[ps_ncand++] = (int16_t)a;
    ps_no = no; for (int i = 0; i < no; i++) ps_off[i] = (int16_t)off[i];
    uint32_t rb = *(const uint32_t *)(rec - 8);
    ps_rinfo(&ps_rp, rec, rb, ps_hash(rec, rb));
    ps_rx.rec = 0; ps_rx.rb = 0;
    IMP.timeouts = rb; IMP.flip_err = (uint64_t)ps_rp.maxch << 16 | (uint32_t)ps_rp.rn;   /* diag lu par krm_peek */
    return 1;
}

static inline int ps_ch_ok(const ps_ri_t *ri, int idx) { return idx >= 0 && !(idx & 3) && idx < 0x7ffc && idx <= ri->maxch; }
static pq ps_read_q(const float *fr, int idx, pq bind)
{
    const uint32_t *u = (const uint32_t *)(fr + idx);
    if ((u[0] & u[1] & u[2] & u[3]) == 0xffffffffu) return bind;
    return q_norm((pq){ fr[idx], fr[idx + 1], fr[idx + 2], fr[idx + 3] });
}

/* TOILE : le clip TL_CLIP donne une pose visee ; le corps y va par des ressorts (un par os, bassin d'abord, mains et pieds en retard),
 * tire par la force ressentie, puis mains sur la toile ou mains et pieds sur le mur. Sous verrou ps_busy. */
#define TL_BONES 66
#ifndef TLJ_W
#define TLJ_W .62f     /* jambes en l'air : raideur, prise a la force, amorti, angle max, elan du corps */
#define TLJ_K 2.f
#define TLJ_A .8f
#define TLJ_L .75f
#define TLJ_E .2f
#endif
#define TL_PETIT __attribute__((noinline, minsize))      /* runtime limite a 1 Mo */
static volatile int g_tl_n;       /* 1..TL_N */
/* ecrit par le menu, repere du perso (x droite, y devant, z haut) : 0-3 corps penche, 4-6 force ressentie, 7 phase, 8-10 direction de la toile, 11 poids de la main (< 0 : gauche),
 * 12 mur, 13-16 distance du mur (main g, main d, pied g, pied d) ; rendu : 18-20 main qui tient la toile */
static float g_tl_rot[24] = { 0, 0, 0, 1 };
TL_PETIT static void tl_turn(pq *d, int a, int b, pq q) { for (int e = a; e <= b; e++) d[e] = q_mul(q, d[e]); }
TL_PETIT static pv tl_ax(pq q) { return q_rot(q, (pv){ 1, 0, 0 }); }
TL_PETIT static pv tl_ay(pq q) { return q_rot(q, (pv){ 0, 1, 0 }); }
TL_PETIT static void tl_step(pq *s, pv *v, pq g, float w, float h, float am)      /* ressort : va vers g sans jamais changer de vitesse d'un coup */
{
    pq e = q_mul(g, q_conj(*s)); float k = (e.w < 0.f ? -2.f : 2.f) * w * w * h, c = 1.f / (1.f + am * w * h);
    *v = v_mul(v_add(*v, (pv){ e.x * k, e.y * k, e.z * k }), c);
    pq r = q_mul((pq){ v->x * h * .5f, v->y * h * .5f, v->z * h * .5f, 0 }, *s); *s = q_norm((pq){ s->x + r.x, s->y + r.y, s->z + r.z, s->w + r.w });
}
TL_PETIT static void tl_limb(pq *d, int a, int b, float l1, float l2, float sg, pv L)      /* 2 os + charniere : bout du membre en L */
{
    float m = v_len(L), x = (l1 + l2) * .985f; if (m < .2f) return; if (m > x) { L = v_mul(L, x / m); m = x; }
    float c = (m * m - l1 * l1 - l2 * l2) / (2.f * l1 * l2); if (c < -.9f) c = -.9f;
    pv X = tl_ax(d[a]), n = v_add(v_mul(X, c), v_mul(tl_ay(d[a]), sg * sqrtf(1.f - c * c)));
    tl_turn(d, a + 1, b, q_from_to(tl_ax(d[a + 1]), n)); tl_turn(d, a, b, q_from_to(v_norm(v_add(v_mul(X, l1), v_mul(n, l2))), v_mul(L, 1.f / m)));
}
TL_PETIT static void tl_sample(const pclip_t *c, float t, pq *dl, pv *off)
{
    static pq st[TL_BONES], tg[TL_BONES]; static pv om[TL_BONES], ost;
    static int cur, gen = -1; static float t0, tv;
    const float *G = g_tl_rot, K = 1.f / 32767.f; int n = g_tl_n;
    if (n < 1 || n > TL_N) n = cur > 0 ? cur : 1;
    int neuf = gen != ps_gen;     /* 1re image : le fondu d'entree du moteur suffit */
    if (neuf || n != cur) { t0 = t; cur = n; gen = ps_gen; }
    float u = t - t0, m = (float)TL_SEG[n - 1].n, fp = (u < 0.f ? 0.f : u) * c->fps, ph = G[7];
    int loop = TL_SEG[n - 1].loop, s = TL_SEG[n - 1].start;
    if (!(ph > 0.f && ph < 1.f)) ph = 0.f;
    if (loop == 2) fp = ph * (m - 1.f); else if (loop == 3) fp = ph * m;      /* 2 : suit le balancement ; 3 : suit la distance parcourue */
    if (loop & 1) fp -= floorf(fp / m) * m; else if (fp > m - 1.f) fp = m - 1.f;
    int f0 = (int)fp; if (f0 >= (int)m) f0 = (int)m - 1;
    int f1 = f0 + 1 < (int)m ? f0 + 1 : loop & 1 ? 0 : f0;
    float a = fp - (float)f0, dt = neuf ? 0.f : t - tv; tv = t;
    const int16_t *q0 = c->q + (size_t)(s + f0) * TL_BONES * 4, *q1 = c->q + (size_t)(s + f1) * TL_BONES * 4;
    const float *o0 = c->off + (s + f0) * 3, *o1 = c->off + (s + f1) * 3;
    for (int e = 0; e < TL_BONES; e++, q0 += 4, q1 += 4)
        tg[e] = q_nlerp((pq){ q0[0] * K, q0[1] * K, q0[2] * K, q0[3] * K }, (pq){ q1[0] * K, q1[1] * K, q1[2] * K, q1[3] * K }, a);
    pv o = { o0[0] + (o1[0] - o0[0]) * a, o0[1] + (o1[1] - o0[1]) * a, o0[2] + (o1[2] - o0[2]) * a }, F = { G[4], G[5], G[6] };
    pq R = q_norm((pq){ G[0], G[1], G[2], G[3] }), P = q_mul(R, tg[0]), Pc = q_conj(P);
    if (!(dt > 0.f)) dt = 0.f; if (dt > .06f) dt = .06f;
    float dou = u < .4f ? .5f + u * 1.25f : 1.f;      /* nouveau mouvement : le corps y glisse, puis se raffermit */
    int sub = 1 + (int)(dt * 125.f); float h = dt / (float)sub;
    for (int e = 0; e < TL_BONES; e++) {
        int r = e >= 39 ? e - 27 : e;                                                    /* cote droit = memes reglages */
        if (r > 15 && r < 35) continue;                                                  /* doigts : suivent la main */
        /* raideur, prise a la force, retard de rotation */
        float w = !e ? 24.f : r < 9 ? 21.f : r < 12 ? 15.f : r == 12 ? 18.f : r == 13 ? 15.f : r == 14 ? 13.f : r == 15 ? 11.f : r == 35 ? 15.f : r == 36 ? 12.f : 10.f;
        float k = r < 9 ? 0.f : r < 12 ? .08f : r == 12 ? .04f : r == 13 ? .26f : r < 16 ? .4f : r == 35 ? .16f : .32f;
        float am = 1.5f, lim = .45f, el = .12f;
        if (r >= 35 && n != 3 && n != 7 && n != 8) { w *= TLJ_W; k *= TLJ_K; am = TLJ_A; lim = TLJ_L; el = TLJ_E; }      /* en l'air : jambes relachees, elles pendent et continuent sur leur elan */
        pq g = q_mul(R, tg[e]);
        if (e) {
            pv x = v_sub(v_mul(v_cross(tl_ax(g), F), k), v_mul(om[0], k * el)); float l = v_len(x); if (l > lim) x = v_mul(x, lim / l);
            if (r == 35 || r == 36) x = v_add(x, v_mul(tl_ax(R), G[e == 35 ? 17 : e == 36 ? 21 : e - 40]));      /* balancement propre a chaque jambe, donne par le menu */
            g = q_mul(Pc, q_mul(q_norm((pq){ x.x * .5f, x.y * .5f, x.z * .5f, 1 }), g));
        }
        if (neuf) { st[e] = g; om[e] = (pv){ 0, 0, 0 }; }
        else if (dt > 0.f) for (int i = 0; i < sub; i++) tl_step(&st[e], &om[e], g, w * dou, h, am);
        dl[e] = e ? q_mul(st[0], st[e]) : st[0];
    }
    ost = neuf ? o : v_add(ost, v_mul(v_sub(o, ost), dt * 14.f / (1.f + dt * 14.f)));
    static pq co[8]; pq av[8]; static const uint8_t CB[4] = { 13, 40, 35, 62 };           /* corrections (charnieres, mur, toile) : appliquees en douceur */
    for (int i = 0; i < 2; i++) {                                                        /* i : 0 gauche, 1 droite */
        int b = i ? 40 : 13, j = i ? 62 : 35;
        pq w = q_mul(dl[b + 2], q_conj(tg[b + 2])); for (int e = b + 3; e < b + 22; e++) dl[e] = q_mul(w, tg[e]);
        av[i * 2] = dl[b]; av[i * 2 + 1] = dl[b + 1]; av[i * 2 + 4] = dl[j]; av[i * 2 + 5] = dl[j + 1];
        for (int z = 0; z < 2; z++) {                                                    /* coude et genou ne plient que d'un cote */
            int q = z ? j : b; float sg = z ? -1.f : 1.f; pv y = tl_ay(dl[q]), x = tl_ax(dl[q + 1]); float f = v_dot(x, y) * sg;
            if (f < .03f) tl_turn(dl, q + 1, z ? j + 3 : b + 21, q_from_to(x, v_norm(v_add(x, v_mul(y, sg * (.03f - f))))));
        }
    }
    pv T = v_mul(tl_ax(dl[1]), .08f); for (int e = 2; e < 9; e++) T = v_add(T, v_mul(tl_ax(dl[e]), .06f));      /* haut du dos, depuis le bassin */
    if (G[12] > 0.f) {                                                                   /* mur : chaque main, chaque pied va le toucher, et le quitte pendant qu'il avance */
        pv W = q_rot(R, (pv){ 0, 1, 0 });
        for (int i = 0; i < 4; i++) {
            int bras = i < 2, q = bras ? (i ? 40 : 13) : i == 3 ? 62 : 35; float l1 = bras ? .28f : .45f, l2 = bras ? .25f : .42f, D = G[13 + i], q2 = i == 1 || i == 2 ? ph * 2.f - 1.f : ph * 2.f;
            if (!(D > .1f && D < 1.1f)) continue;
            if (q2 > 0.f && q2 < 1.f) D -= .7f * q2 * (1.f - q2);
            pv L = v_add(v_mul(tl_ax(dl[q]), l1), v_mul(tl_ax(dl[q + 1]), l2)); float d = D - .07f - v_dot(L, W) - (bras ? v_dot(T, W) : 0.f);
            tl_limb(dl, q, bras ? q + 21 : q + 3, l1, l2, bras ? 1.f : -1.f, v_add(L, v_mul(W, d)));
        }
    }
    int b = G[11] < 0.f ? 13 : 40; pv A = v_add(v_mul(tl_ax(dl[b]), .28f), v_mul(tl_ax(dl[b + 1]), .25f)), U = { G[8], G[9], G[10] }; float q = G[11] < 0.f ? -G[11] : G[11];
    if (q > .01f && v_dot(U, U) > .5f) {                                                 /* le bras qui tient reste dans l'axe de la toile */
        pv N = v_norm(A); float f = (v_dot(N, U) + .5f) * 2.f; q *= f < 0.f ? 0.f : f > 1.f ? 1.f : f; tl_turn(dl, b, b + 21, q_nlerp((pq){ 0, 0, 0, 1 }, q_from_to(N, U), q > 1.f ? 1.f : q));
    }
    for (int i = 0; i < 4; i++) {
        int e = CB[i], f = e + (i < 2 ? 21 : 3); pq x = q_mul(dl[e], q_conj(av[i * 2])), y = q_mul(dl[e + 1], q_conj(av[i * 2 + 1])), z = q_conj(y);
        pq *p = &co[i * 2]; float r = neuf ? 1.f : dt * 16.f / (1.f + dt * 16.f); p[0] = q_nlerp(p[0], x, r); p[1] = q_nlerp(p[1], y, r);
        dl[e] = q_mul(p[0], av[i * 2]); tl_turn(dl, e + 1, f, q_mul(p[1], z));
    }
    A = v_add(v_mul(tl_ax(dl[b]), .28f), v_mul(tl_ax(dl[b + 1]), .25f));
    A = v_add(v_add(A, v_mul(tl_ax(dl[b + 2]), .1f)), v_add(T, v_mul(tl_ax(dl[b - 1]), .15f))); g_tl_rot[18] = A.x; g_tl_rot[19] = A.y; g_tl_rot[20] = A.z;
    *off = q_rot(R, ost);
}

/* un appel eval_pose du joueur : ecrit rotations (+ position corps) du clip dans frame, poids w */
#define PSB(b) ps_brot[ps_c->map ? ps_c->map[b] : (b)]
#define PSP(b) ps_bpos[ps_c->map ? ps_c->map[b] : (b)]
static void ps_apply(uint64_t st, float *fr, const uint8_t *rec, const ps_ri_t *ri, const pclip_t *c, float t, float w)
{
    if (ps_bone_count(st) != ps_n) return;
    uint32_t posed = *(volatile uint32_t *)(st + 0x1d8);
    uint64_t pb = *(volatile uint64_t *)st;
    const int16_t *slots = posed && posed <= PS_NMAX && ps_ok(pb) ? (const int16_t *)(pb + (uint64_t)posed * 0x60 + 0x30) : 0;
    /* echantillon clip : intro puis boucle */
    float n = (float)c->frames, ls = (float)c->loop_start, fp = t * c->fps;
    if (fp < 0) fp = 0;
    if (c->loop && fp >= n) { float L = n - ls; fp = ls + (fp - ls - floorf((fp - ls) / L) * L); }
    else if (!c->loop && fp > n - 1) fp = n - 1;
    int f0 = (int)fp; if (f0 >= c->frames) f0 = c->frames - 1;
    float a = fp - floorf(fp);
    int f1 = f0 + 1 < c->frames ? f0 + 1 : (c->loop ? c->loop_start : f0);
    const int16_t *q0 = c->q + (size_t)f0 * c->nb * 4, *q1 = c->q + (size_t)f1 * c->nb * 4;
    const float *o0 = c->off + f0 * 3, *o1 = c->off + f1 * 3;
    pv off = { o0[0] + (o1[0] - o0[0]) * a, o0[1] + (o1[1] - o0[1]) * a, o0[2] + (o1[2] - o0[2]) * a };
    static pq dl[128];
    const float K = 1.f / 32767.f;
    if (c == &ps_pc[TL_CLIP]) tl_sample(c, t, dl, &off);
    else for (int e = 0; e < c->nb; e++)
        dl[e] = q_nlerp((pq){ q0[4 * e] * K, q0[4 * e + 1] * K, q0[4 * e + 2] * K, q0[4 * e + 3] * K },
                        (pq){ q1[4 * e] * K, q1[4 * e + 1] * K, q1[4 * e + 2] * K, q1[4 * e + 3] * K }, a);
    pq live_root = PSB(0);
    { uint16_t r0 = ps_rec(ri, rec, 0, 2); if (!(r0 & 0x8000) && ps_ch_ok(ri, r0 & 0x7fff) && (!slots || slots[0] != -1)) live_root = ps_read_q(fr, r0 & 0x7fff, PSB(0)); }
    pq bc = q_conj(ps_basis);
    /* face ou regarde le perso (pose_core.hpp live basis) : ROOT bind = 180 deg autour z ; si direction live opposee a bind -> F = demi-tour autour haut
     * (2026-12-18 : sans ca corps danse dos a direction perso -> veste simulee (attachee perso) retournee devant) */
    pq F = { 0, 0, 0, 1 };
    {
        pv bf = q_rot(ps_basis, (pv){ 0, 1, 0 }), lf = q_rot(q_mul(live_root, q_conj(PSB(0))), bf);
        if (v_dot(lf, bf) < 0.f) F = (pq){ ps_up.x, ps_up.y, ps_up.z, 0 };
        ps_dbg[2] = F.w == 0.f ? 1 : 0;   /* diag : 1 = demi-tour applique */
    }
    int wrote = 0;
    for (int k = 0; k < ps_nw; k++) {
        int b = ps_write[k], p = ps_par[b];
        pq pw = p < 0 ? (pq){ 0, 0, 0, 1 } : ps_inw[p] ? ps_world[p] : (ps_par[p] < 0 ? live_root : ps_bwr[p]);
        uint16_t rr = ps_rec(ri, rec, b, 2);
        int idx = rr & 0x7fff, posd = !slots || slots[b] != -1, e = ps_bent[b];
        if (!ri->wr[k] || !posd || !ps_ch_ok(ri, idx)) {   /* pas ecrivable : os mappe = monde danse (enfants justes), sinon rotation reelle du frame */
            pq act = PSB(b);
            if (!(rr & 0x8000) && posd && ps_ch_ok(ri, idx)) act = ps_read_q(fr, idx, PSB(b));
            ps_world[b] = e >= 0 ? q_norm(q_mul(F, q_mul(q_mul(q_mul(ps_basis, dl[e]), bc), ps_tgt[e]))) : q_norm(q_mul(pw, act));
            continue;
        }
        if (e >= 0) ps_world[b] = q_norm(q_mul(F, q_mul(q_mul(q_mul(ps_basis, dl[e]), bc), ps_tgt[e])));
        else ps_world[b] = q_norm(q_mul(pw, PSB(b)));
        pq lr = q_norm(q_mul(q_conj(pw), ps_world[b]));
        pq orig = ps_read_q(fr, idx, PSB(b));
        pq r = w >= .999f ? lr : q_nlerp(orig, lr, w);
        fr[idx] = r.x; fr[idx + 1] = r.y; fr[idx + 2] = r.z; fr[idx + 3] = r.w;
        wrote++;
    }
    pv o = v_mul(q_rot(q_mul(F, ps_basis), off), ps_scale);
    if (c->flags & 1) {
        if (o.x < -.45f) o.x = -.45f; if (o.x > .45f) o.x = .45f;
        if (o.y < -.45f) o.y = -.45f; if (o.y > .45f) o.y = .45f;
        if (o.z < -.9f) o.z = -.9f; if (o.z > .55f) o.z = .55f;
    }
    for (int k = 0; k < ri->npos; k++) {
        int b = ri->pos[k], p = ps_par[b];
        if (slots && slots[b] == -1) continue;
        uint16_t pi = ps_rec(ri, rec, b, 0);
        int idx = pi & 0x7fff;
        if ((pi & 0x8000) || !ps_ch_ok(ri, idx)) continue;
        pq pw = p < 0 ? (pq){ 0, 0, 0, 1 } : ps_inw[p] ? ps_world[p] : (ps_par[p] < 0 ? live_root : ps_bwr[p]);
        pv ours = v_add(PSP(b), q_rot(q_conj(pw), o));
        const uint32_t *u = (const uint32_t *)(fr + idx);
        int def = (u[0] & u[1] & u[2] & u[3]) == 0xffffffffu;
        pv org = def ? PSP(b) : (pv){ fr[idx], fr[idx + 1], fr[idx + 2] };
        fr[idx] = org.x + (ours.x - org.x) * w; fr[idx + 1] = org.y + (ours.y - org.y) * w; fr[idx + 2] = org.z + (ours.z - org.z) * w;
        if (def) fr[idx + 3] = 0.f;
    }
    /* os vetement GM_ : solveur vetements calcule depuis pose repos -> t-shirt/short restent en arriere ; passe pose = repos local (collent au corps) */
    if (ri == &ps_rp) for (int b = 0; b < ps_n && b < ri->rn; b++) {   /* 2026-12-18 remise apres correctif bassin (passe pose seule) (vetements calcules avant pose) ; diag ps_dbg[2] = ecritures GM_ passe expr (rot bas, pos haut) */
        if (!ps_gm[b] || (slots && slots[b] == -1)) continue;
        uint16_t rr = ps_rec(ri, rec, b, 2), pi = ps_rec(ri, rec, b, 0);
        if (!(rr & 0x8000) && ps_ch_ok(ri, rr & 0x7fff)) {
            int idx = rr & 0x7fff;
            pq r = q_nlerp(ps_read_q(fr, idx, PSB(b)), PSB(b), w);
            fr[idx] = r.x; fr[idx + 1] = r.y; fr[idx + 2] = r.z; fr[idx + 3] = r.w;
        }
        if (!(pi & 0x8000) && ps_ch_ok(ri, pi & 0x7fff)) {
            int idx = pi & 0x7fff;
            const uint32_t *u = (const uint32_t *)(fr + idx);
            int def = (u[0] & u[1] & u[2] & u[3]) == 0xffffffffu;
            pv org = def ? PSP(b) : (pv){ fr[idx], fr[idx + 1], fr[idx + 2] };
            fr[idx] = org.x + (PSP(b).x - org.x) * w; fr[idx + 1] = org.y + (PSP(b).y - org.y) * w; fr[idx + 2] = org.z + (PSP(b).z - org.z) * w;
            if (def) fr[idx + 3] = 0.f;
        }
    }
    ps_written = wrote;
}

/* passe commune : expr = 1 depuis job crExpressions (avant expressions : helpers MH_/RB_/BM_/GM_ ventre suivent),
 * expr = 0 depuis eval_pose (prepare + reecriture idempotente ; sautee pendant fondu si deja ecrit par passe expr) */
#define PS_EXPR 0x8ca0350ull   /* job crExpressions runtime (VA 0x88a0350, enqueue lea r8 0x895eba3) */
static volatile int ps_busy;
static volatile uint64_t ps_xfr;
/* PNJ (patron 2026-12-18) : danse aussi tous PNJ humains < 15 m, meme clip / meme temps, preparation joueur reutilisee (meme squelette) */
#define PS_NPC_R2 1600.f   /* 40 m (patron : > 30 m) */
#define PS_NT 1024   /* decision figee par PNJ et par danse (1 = danse, 2 = jamais) : distance lue a 1re vue -> plus d alternance loin (clignotement) */
static volatile uint64_t ps_tk[PS_NT];
static volatile uint8_t ps_tv[PS_NT];
static int ps_tab(uint64_t st, int v)
{
    uint32_t h = (uint32_t)((st >> 4) * 2654435761ull) % PS_NT;
    for (int i = 0; i < 32; i++) {
        uint32_t j = (h + (uint32_t)i) % PS_NT;
        uint64_t k = ps_tk[j];
        if (k == st) { int t = ps_tv[j]; return t ? t : 2; }
        if (!k) {
            uint64_t z = 0;
            if (__atomic_compare_exchange_n(&ps_tk[j], &z, st, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) { ps_tv[j] = (uint8_t)v; return v; }
            if (z == st) { int t = ps_tv[j]; return t ? t : 2; }
        }
    }
    return 2;   /* table pleine : PNJ en plus jamais touches */
}
static int ps_npc_ok(uint64_t st)
{
    if (!ps_ready || !ps_state || ps_cx[0].n <= 0) return 0;
    ps_dbg[7] += 1;   /* diag PNJ : bits 0-19 appels autres squelettes, 20-39 meme nb os, 40-59 < 15 m */
    if (ps_bone_count(st) < 400) return 0;   /* humains seulement (PNJ 560 os ; 131 = animaux -> alternance contexte = PNJ inactifs) */
    uint64_t m = *(volatile uint64_t *)(st + 8), pm = *(volatile uint64_t *)(ps_state + 8);
    if (!ps_ok(m) || !ps_ok(pm)) return 0;
    const volatile float *a = (const volatile float *)(m + 0x30), *b = (const volatile float *)(pm + 0x30);
    float dx = a[0] - b[0], dy = a[1] - b[1], dz = a[2] - b[2];
    return ps_tab(st, dx * dx + dy * dy + dz * dz < PS_NPC_R2 ? 1 : 2) == 1;
}
static void ps_pass(uint64_t st, float *fr, uint8_t *rec, int expr, uint32_t fb)   /* expr : 0 pose, 1 expressions, 2 tissu, 3 pose rapide (PNJ loin/foule) */
{
    if (expr == 3 && st == ps_state) return;
    if (!(ps_on && IMP.enabled && (st == ps_state || (ps_clip != TL_CLIP && ps_npc_ok(st))) && ps_ok((uint64_t)(uintptr_t)fr) && !((uintptr_t)fr & 15) && ps_ok((uint64_t)(uintptr_t)rec))) { if (expr) ps_dbg[6] |= 1 << 8; return; }
    int cl = ps_clip, gen = ps_gen;
    if (cl < 0 || cl > TL_CLIP || (cl == TL_CLIP && (ps_pc[cl].nb != TL_BONES || ps_pc[cl].frames != TL_FRAMES)) || !ps_pc[cl].frames || IMP.emo_have != (uint32_t)cl + 1) return;
    const pclip_t *c = &ps_pc[cl];
    for (int sp = 0; __atomic_exchange_n(&ps_busy, 1, __ATOMIC_ACQUIRE); sp++) { if (sp > 300000) { ps_dbg[11]++; return; } __builtin_ia32_pause(); }   /* preparation + application sous meme verrou ; attente courte (PNJ en parallele) */
    if (st != ps_state) {   /* PNJ : contexte [1], prepare sur son squelette (meme clip, meme horloge) */
        static int bad_n = -1, bad_gen = -1, fails;   /* type squelette PNJ en echec : par danse, apres 30 echecs (avant : bloque a vie -> PNJ inertes danses suivantes) */
        static int badk[32], badc[32], nbad, seen[128], nseen;
        if (bad_gen != gen) { bad_gen = gen; bad_n = -1; fails = 0; ps_nnx = 0; ps_pool_used = 0; ps_pool_reg = 0; nbad = 0; nseen = 0; }   /* reserve videe par danse (avant : types ville gardaient reserve -> plage personne) */
        int nb = ps_bone_count(st);
        ps_dbg[7] += 1ull << 20;
        { int f = 0; for (int q = 0; q < nseen && !f; q++) f = seen[q] == nb; if (!f && nseen < 128) seen[nseen++] = nb; }   /* diag types distincts vus */
        for (int q = 0; q < nbad; q++) if (badk[q] == nb && badc[q] >= 3) { __atomic_store_n(&ps_busy, 0, __ATOMIC_RELEASE); return; }   /* type en echec : ignore (memoire rendue) */
        if (ps_prep_gen == gen && ps_ready && nb != bad_n) {
            ps_ctx_t *k = 0;
            for (int q = 0; q < ps_nnx; q++) if (ps_nx[q]->key == nb) { k = ps_nx[q]; break; }
            if (!k && !expr && ps_nnx < PS_NNX && (k = ps_nx_new(nb))) ps_nx[ps_nnx++] = k;
            ps_dbg[13] = (uint64_t)ps_nnx | (uint64_t)ps_pool_used << 8 | (uint64_t)ps_pool_reg << 40 | (uint64_t)nseen << 48;   /* nouveau type : contexte dans reserve */
            if (!k) { ps_dbg[10]++; __atomic_store_n(&ps_busy, 0, __ATOMIC_RELEASE); return; }   /* reserve pleine : type ignore (pas d alternance) */
            ps_c = k;
            if ((ps_c->gen != gen || ps_c->n != nb) && !expr) {   /* preparation passe pose seule (pose rapide : records autre format -> echec effacait contexte = PNJ s arretaient puis reprenaient) */
                ps_c->brot = ps_s_brot; ps_c->bpos = ps_s_bpos; ps_c->map = 0;
                PS_CR(2, 1); ps_c->ready = ps_prepare(st, rec, c); PS_CR(2, 2); ps_c->gen = gen; ps_c->rc.rec = 0; ps_c->rc.rb = 0;
                if (ps_c->ready && !ps_nx_pack(ps_c, nb)) { ps_c->ready = 0; ps_c->key = -1; ps_dbg[10]++; }   /* reserve pleine au compactage */
                if (!ps_c->ready) {   /* echec : rend memoire si dernier alloue + type banni cette danse */
                    ps_dbg[12]++; ps_c->n = 0;
                    if (ps_nnx && ps_nx[ps_nnx - 1] == ps_c && (uint8_t *)ps_c + ps_nx_sz(nb) == (ps_pool_reg ? (uint8_t *)(uintptr_t)IMP.npool[ps_pool_reg - 1] : ps_pool) + ps_pool_used) { ps_nnx--; ps_pool_used -= ps_nx_sz(nb); }
                    else ps_c->key = -1;
                    { int q = 0; while (q < nbad && badk[q] != nb) q++; if (q == nbad && nbad < 32) { badk[nbad] = nb; badc[nbad++] = 0; } if (q < 32) badc[q]++; }
                    ps_c = &ps_cx[0]; __atomic_store_n(&ps_busy, 0, __ATOMIC_RELEASE); return;
                } else ps_dbg[7] += 1ull << 40;
                ps_dbg[3] = (uint64_t)nb << 48 | (ps_dbg[3] & 0xffffffffffffull);
            }
            ps_ri_t *ri2 = expr == 1 ? &ps_rx : expr == 2 ? &ps_c->rc : &ps_rp;
            int rs = ps_c->ready && ps_c->gen == gen && ps_c->n == nb ? ps_rsel(ri2, rec) : -1;
            if (!rs) ps_dbg[14] += expr == 3 ? 1ull << 32 : !expr ? 1ull << 48 : 0;
            if (rs == 1 && !expr) ps_dbg[14] += 1; else if (rs == 1 && expr >= 2) ps_dbg[14] += 1ull << 16;   /* champ 16-31 : tissu PNJ + rapide */
            if (rs == 1 && !((expr == 1 || expr == 2) && fb && fb < (uint32_t)(ri2->maxch + 4) * 4u)) {
                uint64_t nw2 = IMP.proc_time();
                float el2 = (float)(nw2 - ps_t0) * 1e-6f, w2 = el2 / .25f;
                if (w2 > 1.f) w2 = 1.f;
                if (ps_tstop) { float k = 1.f - (float)(nw2 - ps_tstop) * 1e-6f / .3f; if (k < 0.f) k = 0.f; w2 *= k; }
                if (w2 > 0.f) { PS_CR(2, 3 + expr); ps_apply(st, fr, rec, ri2, c, el2, w2); PS_CR(2, 9); }
            }
            ps_c = &ps_cx[0];
        }
        __atomic_store_n(&ps_busy, 0, __ATOMIC_RELEASE);
        return;
    }
    if (ps_prep_gen != gen) {
        if (expr) { ps_dbg[6] |= 1 << 9; __atomic_store_n(&ps_busy, 0, __ATOMIC_RELEASE); return; }   /* preparation seulement en passe pose (records valides) */
        ps_dbg[2] = (uint64_t)(uintptr_t)fr;
        PS_CR(1, 1); ps_ready = ps_prepare(st, rec, c); PS_CR(1, 2); ps_prep_gen = gen; if (!ps_ready) { ps_on = 0; IMP.render_us = 7; }
    }
    if (!ps_ready) { if (expr) ps_dbg[6] |= 1 << 10; __atomic_store_n(&ps_busy, 0, __ATOMIC_RELEASE); return; }
    uint64_t now = IMP.proc_time();
    float el = (float)(now - ps_t0) * 1e-6f, w = el / .25f;
    if (w > 1.f) w = 1.f;
    if (ps_tstop) { float k = 1.f - (float)(now - ps_tstop) * 1e-6f / .3f; if (k <= 0.f) { ps_on = 0; k = 0.f; } w *= k; }
    if (!expr && w < .999f && ps_xfr == (uint64_t)(uintptr_t)fr) { ps_xfr = 0; __atomic_store_n(&ps_busy, 0, __ATOMIC_RELEASE); return; }   /* fondu : pas de nlerp double */
    ps_ri_t *ri = expr == 2 ? &ps_rc : expr ? &ps_rx : &ps_rp;
    int ok = ps_rsel(ri, rec);   /* expr : frame reduite (records propres) ; taille frame fb = octets (0x1d90 >= (canal max + 4) * 4) */
    if (ok && expr && fb && fb < (uint32_t)(ri->maxch + 4) * 4u) ok = 0;
    if (!ok) ps_dbg[6] |= 1 << (expr ? 11 : 13);
    else if (w > 0.f) { PS_CR(1, 3 + expr); ps_apply(st, fr, rec, ri, c, el, w); PS_CR(1, 9); }
    __atomic_store_n(&ps_busy, 0, __ATOMIC_RELEASE);
    if (!ok) return;
    if (expr) { ps_xfr = (uint64_t)(uintptr_t)fr; ps_dbg[4]++; } else ps_xfr = 0;
    IMP.render_us = (uint32_t)(ps_n * 100000 + ps_ready * 10000 + ps_written);   /* diag (champ inutilise sous LPZ) */
}

/* diag vetements : erreur max (1 - |dot|) x1e6 entre rotation globale os GM_ et parent x repos local
 * globales eval_pose (VA 0x26a5470) : [st] + (n + 1) * 0x30 + i * 0x30 = quat, trans, echelle (n = [st+0x1d8]) */
static uint32_t ps_gm_err(uint64_t st)
{
    uint64_t pb = *(volatile uint64_t *)st;
    uint32_t n = *(volatile uint32_t *)(st + 0x1d8);
    if (!ps_ok(pb) || n != (uint32_t)ps_n) return 0;
    const volatile float *G = (const volatile float *)(uintptr_t)(pb + (uint64_t)(n + 1) * 0x30);
    float mx = 0.f;
    for (int b = 0; b < ps_n; b++) {
        int p = ps_par[b];
        if (!ps_gm[b] || p < 0) continue;
        pq e = q_mul((pq){ G[p * 12], G[p * 12 + 1], G[p * 12 + 2], G[p * 12 + 3] }, ps_brot[b]);
        float dt = e.x * G[b * 12] + e.y * G[b * 12 + 1] + e.z * G[b * 12 + 2] + e.w * G[b * 12 + 3];
        float er = 1.f - (dt < 0.f ? -dt : dt);
        if (er > mx) mx = er;
    }
    return (uint32_t)(mx * 1e6f);
}
static void ps_gm_note(int hi)   /* ps_dbg[2] : bas = max apres eval_pose, haut = max dans tick script */
{
    if (!ps_on || !ps_ready || ps_tstop) return;
    uint64_t v = ps_gm_err(ps_state), d = ps_dbg[2], cur = hi ? d >> 32 : d & 0xffffffffull;
    if (v > cur) ps_dbg[2] = hi ? (d & 0xffffffffull) | v << 32 : (d & ~0xffffffffull) | v;
}

/* crochet : appele a la place de eval_pose (job pose, threads moteur) */
uint64_t krm_pose(uint64_t st, float *fr, uint8_t *rec, uint64_t a4)
{
    if (ps_on && st == ps_state) ps_dbg[8] += 1ull << 32;   /* diag : passes pose joueur (haut) */
    ps_pass(st, fr, rec, 0, 0);
    uint64_t r = ((uint64_t (*)(uint64_t, float *, uint8_t *, uint64_t))(uintptr_t)PS_EVAL)(st, fr, rec, a4);
    return r;
}

/* signature holder records (jeu 0x144E2AC50 Xbox) : holder[0] = f(frame_desc+0x28, state+0x1b8), sinon holder perime/autre frame */
static uint64_t ps_hsig(uint64_t f, uint64_t s)
{
    const uint64_t K = 0x9DDFEA08EB382D69ull;
    uint64_t a = ((f + 0x651E95C4D06FBFB1ull) ^ s) * K, b = s ^ a;
    a = ((a >> 47) ^ b) * K;
    return ((a >> 47) ^ a) * K;
}

/* crochet JOB TISSU (VA 0x894f310, enqueue lea r8 @0x8962fa2 ; PC plugin kClothJobRva 0x048B0590) : tourne AVANT eval_pose,
 * lit frame anim -> sans danse dedans, tissu (veste) simule sur pose idle. job+0x28 frame, +0x30 frame_desc (u32 +0x34 octets),
 * +0x38 owner (+0x98 conteneur composants, +0x88 rec_holder). Slot entree +0x38 (ex krm_fast : job rapide = 0 appel joueur). */
#define PS_FASTJ 0x8d44ac0ull   /* job pose rapide (VA 0x8944ac0, lea r8 @0x895f3c0) */
#define PS_CLOTH 0x8d447f0ull   /* 2026-12-18 : 0x894f310 jamais appele -> candidat 0x89447f0 (lea r8 @0x895f5b0) */
static void ps_cnt8(int byte)   /* diag ps_dbg[8] bas : octet 0 appels, 1 conteneur ok, 2 squelette joueur, 3 signature ok (sature 255) */
{
    uint64_t v = ps_dbg[8], c = v >> (8 * byte) & 0xff;
    if (c < 255) ps_dbg[8] = v + (1ull << (8 * byte));
}
uint64_t krm_fast(uint64_t job)   /* job pose rapide 0x8944ac0 (PNJ loin / foule, GitHub kFastPoseJob) : +0x28 frame, +0x30 state, +0x38 records */
{
    if (ps_on && ps_ok(job)) {
        float *fr = *(float *volatile *)(job + 0x28);
        uint64_t st = *(volatile uint64_t *)(job + 0x30), rec = *(volatile uint64_t *)(job + 0x38);
        if (ps_ok(st) && ps_ok(rec) && *(volatile int32_t *)(st + 0x1d4) > 0) ps_pass(st, fr, (uint8_t *)(uintptr_t)rec, 3, 0);
    }
    return ((uint64_t (*)(uint64_t))(uintptr_t)PS_FASTJ)(job);
}

/* job TISSU PS5 (2026-12-18 scan eboot) : VA 0x894fb40, enqueue lea r8 @0x896984c ; motif original kClothJobRva : job+0x28 frame,
 * +0x30 frame_desc (u32 +0x34 octets frame, +0x28 signature), +0x38 owner (+0x88 rec_holder, +0x98 conteneur) ; pile 0x8728 = simulation.
 * Danse ecrite dans frame AVANT simulation -> veste / cheveux suivent danse. Joueur seul. Diag ps_dbg[8] octets (peek ligne TISSU). */
#define PS_CLOTHJ 0x8d4fb40ull
uint64_t krm_cloth(uint64_t job)
{
    if (ps_on && ps_ok(job)) {
        float *fr = *(float *volatile *)(job + 0x28);
        uint64_t fd = *(volatile uint64_t *)(job + 0x30), ow = *(volatile uint64_t *)(job + 0x38);
        ps_cnt8(0);
        uint64_t cont = ps_ok(ow) ? *(volatile uint64_t *)(ow + 0x98) : 0;
        if (ps_ok(fd) && ps_ok(cont)) {
            ps_cnt8(1);
            uint8_t sl = *(volatile uint8_t *)(cont + 0xc0 + *(volatile uint8_t *)PS_SKIDX);
            uint64_t comp = sl != 0xff ? *(volatile uint64_t *)(cont + 0x10 + 8ull * sl) : 0;
            uint64_t rh = *(volatile uint64_t *)(ow + 0x88);
            if (ps_ok(comp) && ps_ok(rh) && *(volatile uint64_t *)(comp + 0x60) == ps_state) {
                ps_cnt8(2);
                if (*(volatile uint64_t *)rh == ps_hsig(*(volatile uint64_t *)(fd + 0x28), *(volatile uint64_t *)(ps_state + 0x1b8))) {
                    ps_cnt8(3);
                    ps_pass(ps_state, fr, (uint8_t *)(uintptr_t)(rh + 0x20), 2, *(volatile uint32_t *)(fd + 0x34));
                }
            } else if (ps_ok(comp) && ps_ok(rh)) {   /* PNJ : veste / cheveux suivent danse (meme chemin que joueur) */
                uint64_t st2 = *(volatile uint64_t *)(comp + 0x60);
                if (ps_ok(st2) && st2 != ps_state && *(volatile uint64_t *)rh == ps_hsig(*(volatile uint64_t *)(fd + 0x28), *(volatile uint64_t *)(st2 + 0x1b8)))
                    ps_pass(st2, fr, (uint8_t *)(uintptr_t)(rh + 0x20), 2, *(volatile uint32_t *)(fd + 0x34));
            }
        }
    }
    return ((uint64_t (*)(uint64_t))(uintptr_t)PS_CLOTHJ)(job);
}

/* crochet job crExpressions (pointeur job enqueue retarge) : job+0x28 frame, +0x30 owner (+8 frame_desc, u16 +0x3c octets frame,
 * +0x88 rec_holder -> records +0x20, +0x98 conteneur composants) ; meme structure que job expr Xbox 0x435EC20 */
uint64_t krm_expr(uint64_t job)
{
    if (ps_on) ps_dbg[5]++;   /* diag : bits 0-19 appels job expr pendant emote, 20-39 joueur, 40-59 joueur + signature OK ; ps_dbg[6] bits etapes ; ps_dbg[7] = fb<<48 | records */
    if (ps_on && ps_ok(job)) {
        float *fr = *(float *volatile *)(job + 0x28);
        uint64_t ow = *(volatile uint64_t *)(job + 0x30);
        uint64_t cont = ps_ok(ow) ? *(volatile uint64_t *)(ow + 0x98) : 0;
        ps_dbg[6] |= ps_ok(ow) ? 1 : 0;
        if (ps_ok(cont)) {
            ps_dbg[6] |= 2;
            uint8_t sl = *(volatile uint8_t *)(cont + 0xc0 + *(volatile uint8_t *)PS_SKIDX);
            uint64_t comp = sl != 0xff ? *(volatile uint64_t *)(cont + 0x10 + 8ull * sl) : 0;
            uint64_t rh = *(volatile uint64_t *)(ow + 0x88);
            if (ps_ok(comp)) { ps_dbg[6] |= 4; if (*(volatile uint64_t *)(comp + 0x60) == ps_state) ps_dbg[6] |= 8; }
            if (ps_ok(rh)) ps_dbg[6] |= 16;
            int sig = ps_ok(rh) && *(volatile uint64_t *)rh == ps_hsig(*(volatile uint64_t *)(ow + 8 + 0x28), *(volatile uint64_t *)(ps_state + 0x1b8));
            ps_dbg[6] |= sig ? 1 << 14 : 1 << 15;
            if (ps_ok(comp) && *(volatile uint64_t *)(comp + 0x60) == ps_state) ps_dbg[5] += sig ? 1ull << 20 | 1ull << 40 : 1ull << 20;
            if (sig && ps_ok(comp) && *(volatile uint64_t *)(comp + 0x60) == ps_state)
                ps_pass(ps_state, fr, (uint8_t *)(uintptr_t)(rh + 0x20), 1, *(volatile uint16_t *)(ow + 0x3c));
            else if (ps_ok(comp) && ps_ok(rh)) {   /* PNJ proche : sa passe expressions ecrasait danse (1er mouvement puis arret) */
                uint64_t st2 = *(volatile uint64_t *)(comp + 0x60);
                if (ps_ok(st2) && st2 != ps_state && *(volatile uint64_t *)rh == ps_hsig(*(volatile uint64_t *)(ow + 8 + 0x28), *(volatile uint64_t *)(st2 + 0x1b8)))
                    ps_pass(st2, fr, (uint8_t *)(uintptr_t)(rh + 0x20), 1, *(volatile uint16_t *)(ow + 0x3c));
            }
        }
    }
    return ((uint64_t (*)(uint64_t))(uintptr_t)PS_EXPR)(job);
}

/* thread script : demarrer / arreter (appele par emote_tick) */
static int ps_play(int clip)
{
    uint64_t st = ps_player_state();
    if (!st) return 0;
    ps_on = 0;
    if (!ps_clip_load(clip)) return 0;
    ps_dbg[4] = ps_dbg[5] = ps_dbg[6] = ps_dbg[7] = ps_dbg[8] = 0;   /* compteurs par danse (ps_dbg[2] : apres preparation) */
    for (int i = 0; i < PS_NT; i++) { ps_tk[i] = 0; ps_tv[i] = 0; }   /* decisions PNJ refaites par danse */
    ps_dbg[14] = ps_dbg[15] = 0;
    ps_state = st; ps_clip = clip; ps_tstop = 0; ps_t0 = IMP.proc_time();
    ps_gen = ps_gen + 1;
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    ps_on = 1;
    return 1;
}
static void ps_stop(void) { if (ps_on && !ps_tstop) ps_tstop = IMP.proc_time(); }
