/* ch_wear.h - garde-robe piece par piece, facons de porter, forme du corps, vehicules perso.
 * Memes tables et memes appels que l'ancien menu (wd_scan, wd_tick, bs_scan, pv_scan), relus dans son code machine. */
#include "ch_wdata.h"
#define WT(o) (D_W + (o))
#define WD_DEF 0xe95fb08ull                              /* table des vetements : +0x10 fiches (0x58), +0x18 groupes, +0x20 index */
#define WD_MALE 0x1c2b2213u
#define WD_FEMALE 0x6d155a1bu
static u8 *wd_def(u32 h) { return h ? FC(u8 *, 0x82deb0ull, u64, u32)(WD_DEF, h) : 0; }
static u32 *wd_tag(u8 *d, u32 tag, u32 *n)               /* valeurs d'une etiquette, en remontant les parents (8 niveaux) */
{
    for (int l = 0; d && l < 8; l++) {
        u8 *a = *(u8 **)(d + 0x30); u32 c = *(u16 *)(d + 0x38);
        if (a) for (u32 i = 0; i < c; i++, a += 0x18) if (*(u32 *)a == tag && *(u32 *)(a + 0xc)) { *n = *(u32 *)(a + 0xc); return *(u32 **)(a + 0x10); }
        d = wd_def(*(u32 *)(d + 4));
    }
    *n = 0; return 0;
}
/* parcours de la table : f(fiche, cle, index) */
#define WD_EACH(d, key, idx) \
    for (u8 *it_ = *(u8 **)(WD_DEF + 0x10), *g_ = *(u8 **)(WD_DEF + 0x20), *e_ = it_ && g_ && *(u32 *)(WD_DEF + 0x18) < 0x10001 ? g_ + (u64)*(u32 *)(WD_DEF + 0x18) * 0xd0 : g_; g_ < e_; g_ += 0xd0) \
        for (int k_ = 0; k_ < 16; k_++) \
            for (u32 idx = *(u32 *)(g_ + k_ * 12 + 0x14), key = *(u32 *)(g_ + k_ * 12 + 0x10), once_ = (i8_)g_[k_] >= 0; once_; once_ = 0) \
                for (u8 *d = it_ + (u64)idx * 0x58; once_; once_ = 0)
/* nom : libelle du jeu, sinon notre liste, sinon les mots de la fiche */
static void wd_name(char *b, int max, u32 h)
{
    b[0] = 0; u8 *T = GP(0xe0edb10ull), *a = T ? *(u8 **)(T + 0x110) : 0; int lo = 0, hi = a ? (int)*(u16 *)(T + 0x118) - 1 : -1; u32 l1 = 0, l2 = 0;
    while (lo <= hi) {
        int m = (lo + hi) >> 1; u8 *e = a + m * 0x30; u32 k = *(u32 *)e;
        if (k == h) { u8 *p = *(u8 **)(e + 0x10); u32 n = *(u16 *)(e + 0x18); if (n > 16) n = 16; for (u32 i = 0; p && i < n; i++, p += 0x18) if (*(u16 *)(p + 0x10) && *(u32 **)(p + 8)) { if (*(u32 *)p == 0x73186832u) l2 = **(u32 **)(p + 8); else if (*(u32 *)p == 0x1e32a1bbu) l1 = **(u32 **)(p + 8); } break; }
        if (h < k) hi = m - 1; else lo = m + 1;
    }
    const char *s = l1 ? gtext(l1) : 0;
    if (s) { scpy(b, max, s); if (l2 && l2 != l1 && (s = gtext(l2))) { scat(b, max, " - "); scat(b, max, s); } return; }
    int o = ht_find(D_WNAME, NEL(D_WNAME), h); if (o >= 0) { const u8 *q = (const u8 *)D_WN + o; scpy(b, max, WT(D_WSTEM[(q[0] - 1) * 255 + q[1] - 1])); if (q[2]) { scat(b, max, " "); scat(b, max, (const char *)q + 2); } return; }
    static const u32 TG_[3] = { 0xa9473ab4u, 0xe60617aeu, 0x7b0e292du }; u8 *d = wd_def(h);
    for (int i = 0; d && i < 3; i++) { u32 n, *v = wd_tag(d, TG_[i], &n); if (v && (o = ht_find(D_WWORD, NEL(D_WWORD), v[0])) >= 0) { if (b[0]) scat(b, max, " "); scat(b, max, WT(o)); } }
    scat(b, max, b[0] ? " " : "Pièce "); char x[9]; for (int i = 0; i < 8; i++) x[i] = "0123456789ABCDEF"[h >> (28 - i * 4) & 15]; x[8] = 0; scat(b, max, d && b[0] != 'P' ? x + 4 : x);
}
/* tenue portee : copie dans une collection du jeu, puis liberation */
static u32 wn_i[96][2]; static int wn_n;                 /* {piece, variante} */
static int wd_coll(u32 *c, u8 **rec) { *c = (u32)NI(0x6faefa0ull); if ((u16)*c == 0xffff) return 0; *rec = (u8 *)(uintptr_t)(0xb506570ull + ((u64)(u16)*c << 7)); return 1; }
static void wd_worn(void)
{
    u32 c; u8 *r; wn_n = 0; if (!MEe || !wd_coll(&c, &r)) return;
    if (NB(0x6fb2990ull, ME, c)) { u32 n = *(u32 *)(r + 0x4c), *p = *(u32 **)(r + 0x50); if (p && n < 256) for (u32 i = 0; i < n && wn_n < NEL(wn_i); i++) { wn_i[wn_n][0] = p[i * 2]; wn_i[wn_n++][1] = p[i * 2 + 1]; } }
    NC(0x6faeea0ull, c);
}
static int wd_has(u32 h) { for (int i = 0; i < wn_n; i++) if (wn_i[i][0] == h) return 1; return 0; }
/* pose : file de 8 demandes, une seule en cours */
static struct { u32 h, v, cat; } wq[12]; static int wq_n;
static struct { int st, t; u32 c; u8 *r; u64 a; u32 d; H p; int off; } wj; static int wd_dirty;
static void wd_put(u32 h, u32 v)
{
    u8 *d = wd_def(h); u32 cat = d ? *(u32 *)(d + 0x18) : 0; if (!cat) { bad("Pièce absente du jeu"); return; }
    for (int i = 0; i < wq_n; i++) if (wq[i].cat == cat) { wq[i].h = h; wq[i].v = v; return; }
    if (wq_n < NEL(wq)) { wq[wq_n].h = h; wq[wq_n].v = v; wq[wq_n++].cat = cat; }
}
static void wd_tick(void)
{
    if (wj.st) {
        if (!NB(0x6fadd30ull, wj.a, wj.d)) { if (++wj.t <= 300) return; bad("Pièce pas chargée"); }
        else if (same(wj.p, ME) && NB(0x6facbf0ull, ME, wj.a, wj.d, 0)) good(wj.off ? "Pièce enlevée" : "Pièce mise"); else bad("Pièce refusée sur ce perso");
        FC(void, 0x2eee7d0ull, u8 *)(wj.r); NC(0x6faeea0ull, wj.c); wj.st = 0; wd_dirty = 1; return;
    }
    if (wd_dirty && !wq_n) { wd_dirty = 0; wd_worn(); }
    if (!wq_n || of_st || pm.st) return;
    u32 h = wq[0].h, v = wq[0].v, cat = wq[0].cat; for (int i = 1; i < wq_n; i++) wq[i - 1] = wq[i]; wq_n--;
    u32 c; u8 *r; if (!wd_coll(&c, &r)) { bad("Jeu occupé, réessaie"); return; }
    int okc = NB(0x6fb2990ull, ME, c), same_ = 0, rm = 0; u32 del[16];
    if (okc) {
        u32 n = *(u32 *)(r + 0x4c), *p = *(u32 **)(r + 0x50);
        if (p && n && n < 256) for (u32 i = 0; i < n && rm < 16; i++) { u32 x = p[i * 2]; if (x == h && v < 2) same_ = 1; u8 *d = wd_def(x); if (d && *(u32 *)(d + 0x18) == cat) del[rm++] = x; }
        if (v == 1 && !same_) { NC(0x6faeea0ull, c); wd_dirty = 1; return; }     /* a enlever, mais deja partie (bottes et chaussures) : ne pas la remettre */
        if (same_) { u8 *q = GP(0xe95fc38ull); u32 k = G16(0xe95fc40ull); for (u32 i = 0; q && i < k; i++, q += 0x28) if (*(u32 *)q == cat) { if (q[0x20]) okc = 0; break; } if (!okc) { NC(0x6faeea0ull, c); bad("Cette pièce ne s'enlève pas"); return; } }
        for (int i = 0; i < rm; i++) okc = NB(0x6fb1940ull, c, (u64)del[i]);
        if (!same_) okc = NB(0x6faf1d0ull, c, (u64)(v ? v : 0x44e21c90u) << 32 | h);
    }
    if (okc && FC(int, 0x60383b0ull, u8 *)(r)) {
        static u8 z[32] __attribute__((aligned(32))); z64 s; memset(&s, 0, sizeof s); memset(z, 0, sizeof z); FC(void, 0x1d07e80ull, void *, u64, void *, z64)(r, 6, z, s);
        wj.a = *(u64 *)r; wj.d = *(u32 *)(r + 8); wj.c = c; wj.r = r; wj.t = 0; wj.p = ME; wj.off = same_; wj.st = 1;
    } else { NC(0x6faeea0ull, c); bad("Pièce refusée sur ce perso"); }
}
/* liste d'une categorie : triee par genre puis par code, comme l'ancien menu */
#define WD_MAX 2560
#define WD_PG 300
static u64 wl[WD_MAX]; static int wl_n, wl_cat = -1, wl_c[3], wl_f[3];
static void wd_scan(int cat)
{
    if (wl_cat == cat && wl_n) return;
    wl_n = 0; wl_cat = cat; memset(wl_c, 0, sizeof wl_c); if ((u32)cat >= NEL(D_WCAT)) return; const ch_wcat *C = &D_WCAT[cat];
    WD_EACH(d, key, idx) {
        if (*(u32 *)(d + 0x18) != C->h || wl_n >= WD_MAX) continue; int s = 2;
        if (!(C->f & 4)) {
            u32 n, *v = wd_tag(d, 0x3a57a0fcu, &n); int m = 0, f = 0; if (n > 32) n = 32;
            for (u32 i = 0; v && i < n; i++) { u32 x = v[i]; if (x == WD_MALE || x == 0x69bf94f9u || x == 0xec8426cfu) m = 1; if (x == WD_FEMALE || x == 0x5c0bdd1fu || x == 0x581034ceu) f = 1; }
            s = m && !f ? 0 : f && !m ? 1 : 2;
        }
        wl_c[s]++; wl[wl_n++] = (u64)s << 32 | key;
    }
    for (int g = wl_n / 2; g > 0; g /= 2) for (int i = g; i < wl_n; i++) { u64 x = wl[i]; int j = i; for (; j >= g && wl[j - g] > x; j -= g) wl[j] = wl[j - g]; wl[j] = x; }
    wl_f[0] = 0; wl_f[1] = wl_c[0]; wl_f[2] = wl_c[0] + wl_c[1];
}
/* facons de porter : variantes des pieces portees */
static struct { u32 h, v[8]; u8 n, cur; } wv[24]; static int wv_n;
static void wv_scan(void)
{
    wv_n = 0; wd_worn();
    for (int i = 0; i < wn_n && wv_n < NEL(wv); i++) {
        __typeof__(wv[0]) *w = &wv[wv_n]; w->h = wn_i[i][0]; w->n = w->cur = 0; u8 *d = wd_def(w->h);
        for (int l = 0; d && l < 8; l++) { u8 *a = *(u8 **)(d + 0x10); u32 n = *(u32 *)(d + 0xc); for (u32 k = 0; a && n < 64 && k < n && w->n < 8; k++, a += 0xb8) { u32 x = *(u32 *)a; int j = 0; for (; j < w->n; j++) if (w->v[j] == x) break; if (j == w->n) w->v[w->n++] = x; } d = wd_def(*(u32 *)(d + 4)); }
        for (int j = 0; j < w->n; j++) if (w->v[j] == wn_i[i][1]) w->cur = (u8)j;
        if (w->n > 1) wv_n++;
    }
}
static int wd_catof(u32 h) { u8 *d = wd_def(h); u32 c = d ? *(u32 *)(d + 0x18) : 0; for (int i = 0; c && i < NEL(D_WCAT); i++) if (D_WCAT[i].h == c) return i; return -1; }
static void wv_word(char *b, int max, u32 v) { int o = ht_find(D_WWORD, NEL(D_WWORD), v); if (o >= 0) { scpy(b, max, WT(o)); return; } char x[5]; for (int i = 0; i < 4; i++) x[i] = "0123456789ABCDEF"[v >> (12 - i * 4) & 15]; x[4] = 0; scpy(b, max, "Variante "); scat(b, max, x); }
/* forme du corps : 39 reglages, 32 crans au plus, tries par rang dans la table */
#define NBS 39
static u64 bs_k[NBS][32]; static int bs_n[NBS], bs_v[NBS], bs_r[NBS], bs_nr; static const char *bs_l[NBS];
static void bs_scan(void)
{
    u8 *m = MEe ? *(u8 **)(MEe + 0x20) : 0; bs_nr = 0; if (!m) return; u32 sex = *(u32 *)(m + 0x294) & 4 ? WD_MALE : WD_FEMALE; memset(bs_n, 0, sizeof bs_n);
    WD_EACH(d, key, idx) {
        u32 c = *(u32 *)(d + 0x18); int k = 0; for (; k < NBS; k++) if (D_BSCAT[k] == c) break; if (k == NBS || bs_n[k] >= 32) continue;
        if (!k) { u32 n, *v = wd_tag(d, 0xfa177698u, &n); if (!v || v[0] != sex) continue; }
        int i = bs_n[k]++; u64 x = (u64)idx << 32 | key; for (; i > 0 && bs_k[k][i - 1] > x; i--) bs_k[k][i] = bs_k[k][i - 1]; bs_k[k][i] = x;
    }
    wd_worn();
    for (int k = 0; k < NBS; k++) {
        int c = -1; for (int i = 0; i < bs_n[k]; i++) if (wd_has((u32)bs_k[k][i])) c = i + !k;
        bs_v[k] = c >= 0 ? c : k == 0 ? 0 : k == 1 ? 0 : bs_n[k] / 2; bs_l[k] = "Réglage"; for (int i = 0; i < NEL(D_WCAT); i++) if (D_WCAT[i].h == D_BSCAT[k]) bs_l[k] = WT(D_WCAT[i].t);
        if (bs_n[k] >= 2) bs_r[bs_nr++] = k;
    }
}
static void bs_do(int i, int dir)
{
    if (i >= bs_nr) return; int k = bs_r[i], mx = bs_n[k] - (k != 0), v = bs_v[k] + (dir ? dir : 1), mn = k ? 0 : 1; if (v > mx) v = dir ? mx : mn; if (v < mn) v = mn; if (v == bs_v[k]) return;
    bs_v[k] = v; snd(5); wd_put((u32)bs_k[k][v - !k], 0x44e21c90u);
}
/* vehicules perso : icones du jeu sur la carte */
static struct { u32 spr; V3 p; u8 *e; int veh, on; } pv[16]; static int pv_n;
static u8 *pv_blip(u32 i) { u8 *P = GP(0xeb69488ull); if (!P || i >= *(u32 *)(P + 0xc)) return 0; u8 *b = *(u8 **)P + (u64)*(u32 *)(P + 8) * i; if (b[0x14a] || !*(u32 *)(b + 0x100)) return 0; u32 t = *(u32 *)(b + 0x88); if (t != 0x7af2a916u && t != 0xd5287eccu) return 0; return *(float *)(b + 0xd0) != 0.f || *(float *)(b + 0xd4) != 0.f ? b : 0; }
static u8 *veh_at(V3 p) { u32 i = 0; POOL(G_VEHP, e, i) if (etype(e) == 2 && dist(epos(e), p) < 1.f) return e; return 0; }
static int veh_live(u8 *x) { u32 i = 0; if (x) { POOL(G_VEHP, e, i) if (e == x) return etype(e) == 2; } return 0; }
static void pv_scan(void)
{
    for (int k = 0; k < pv_n; k++) { pv[k].on = 0; if (veh_live(pv[k].e) && veh_idx(ekey(pv[k].e)) == pv[k].veh) pv[k].p = epos(pv[k].e); else pv[k].e = 0; }
    u8 *P = GP(0xeb69488ull); u32 n = P ? *(u32 *)(P + 0xc) : 0; if (n > 0x4000) return;
    for (u32 i = 0; i < n; i++) {
        u8 *b = pv_blip(i); if (!b) continue; V3 p; memcpy(&p, b + 0xd0, 12); u32 s = *(u32 *)(b + 0x100); u8 *e = veh_at(p);
        if (e && ((e[0xfa] == 9 || e[0xfa] == 10) != (s == 0x525cc367u))) e = 0;      /* icone moto = moto */
        int k = 0; for (; k < pv_n; k++) if (!pv[k].on && ((e && pv[k].e == e) || dist(pv[k].p, p) < 2.f)) break;
        if (k == pv_n) for (k = 0; k < pv_n; k++) if (!pv[k].on && !pv[k].e && pv[k].spr == s) break;     /* meme place, deplace */
        if (k == pv_n) { if (pv_n >= NEL(pv)) break; pv_n++; pv[k].veh = -1; pv[k].e = 0; }
        pv[k].spr = s; pv[k].p = p; pv[k].on = 1; if (e) { pv[k].e = e; pv[k].veh = veh_idx(ekey(e)); }
    }
}
static void a_pv(int i)
{
    if (i >= pv_n) return; u8 *e = veh_live(pv[i].e) ? pv[i].e : veh_at(pv[i].p);
    if (e && e != VEHe) { int s = free_seat(e, c_seat); if (s != -2) { warp_in(eh(e), s); good("Dans ton véhicule"); return; } }
    if (e && e == VEHe) { say("Tu es déjà dedans"); return; }
    tp_go(pv[i].p, head_of(efwd(MEe)), 1, 1000.f); say("Téléport à ton véhicule");
}
