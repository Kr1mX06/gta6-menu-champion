/* krm_hsui_ld.h - cote chargeur : dessine la page Homestead (liste de rectangles du runtime, rt/krm_hsui_blk.h) dans la memoire du
 * CHARGEUR, avec les photos de /data/krm/hsui_fr.bin, puis pose les bandes de 8 lignes changees dans l'image LPZ. Le jeu ne cree aucune
 * image et ne garde aucune photo. Fil a part : hsui_start() / hsui_stop(). HUI_RD / HUI_WR : lecture / ecriture dans GTA. */
#include "rt/krm_hsui_blk.h"
#include <smmintrin.h>
#ifndef HUI_RD
#define HUI_RD(a, d, n) rd((a), (d), (n))
static int hui_wr(uint64_t a, const void *s, uint32_t n) { pthread_mutex_lock(&g_kmx); int r = kernel_proc_copyin(P, s, (intptr_t)a, n); pthread_mutex_unlock(&g_kmx); return r; }
#define HUI_WR(a, s, n) hui_wr((a), (s), (n))
#define HUI_LOG(...) out(__VA_ARGS__)
#define HUI_BIN "/data/krm/hsui_fr.bin"
static uint64_t hui_now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u; }
#endif
static uint32_t hd_tab[64][4], hd_n;           /* largeur, hauteur, place, taille */
static uint8_t *hd_px[64], *hd_fb, *hd_old;   /* hd_old : page deja posee (0 = pas de memoire : bandes entieres) */
static uint64_t hd_use[64], hd_tick;
static hui_q hd_q[HUI_Q]; static uint32_t hd_nq;
static uint64_t hd_have[HUI_NB], hd_want[HUI_NB], hd_sent[2][HUI_NB], hd_img[2];
#define HD_TW 100                              /* case de dessin : 100 x 8 pixels */
#define HD_TC (HUI_W / HD_TW)
static uint64_t hd_th[HUI_NB][HD_TC];          /* contenu de chaque case de hd_fb */
static uint32_t *hd_op[64];                    /* par photo : morceaux de 32 x 32 points entierement opaques, 1 bit chacun (64 par ligne) */
static uint32_t hd_np;                         /* tampons envoyes pour la page */
static uint32_t hd_on;                         /* ouverture en cours */

static void hd_free(void) { for (int i = 0; i < 64; i++) { free(hd_px[i]); hd_px[i] = 0; free(hd_op[i]); hd_op[i] = 0; } free(hd_fb); hd_fb = 0; free(hd_old); hd_old = 0; memset(hd_sent, 0, sizeof hd_sent); memset(hd_have, 0, sizeof hd_have); memset(hd_th, 0, sizeof hd_th); }
static int hd_drop(void)                       /* rend la photo la moins utile ; jamais une image de la liste en cours */
{
    int k = -1; for (int i = 0; i < 64; i++) if (hd_px[i] && hd_use[i] != hd_tick && (k < 0 || hd_use[i] < hd_use[k])) k = i;
    if (k < 0) return 0;
    free(hd_px[k]); hd_px[k] = 0; return 1;
}
static void *hd_alloc(size_t n) { void *p; while (!(p = malloc(n)) && hd_drop()) {} return p; }
static int hd_load(int plus)                   /* images de la liste, et plus (-1 = aucune) ; 0 = tout est la, 1 fichier, 2 memoire */
{
    FILE *f = 0; int e = 0, tot = 0; hd_tick++;
    for (uint32_t k = 0; k < hd_nq; k++) hd_use[hd_q[k].img & 63] = hd_tick;
    if (plus >= 0) hd_use[plus] = hd_tick;
    for (int i = 0; i < 64; i++) tot += hd_px[i] != 0;
    for (int i = 0; i < 64 && !e; i++) {
        if (hd_use[i] != hd_tick || hd_px[i]) continue;
        if (!f && !(f = fopen(HUI_BIN, "rb"))) return 1;
        if (!hd_n) {
            uint32_t h[4]; if (fread(h, 4, 4, f) != 4 || h[0] != 0x49555348u || h[1] != 1 || !h[2] || h[2] > 64 || fread(hd_tab, 16, h[2], f) != h[2]) { e = 1; break; }
            for (uint32_t j = 0; j < h[2]; j++) if (!hd_tab[j][0] || !hd_tab[j][1] || hd_tab[j][0] > 2048 || hd_tab[j][1] > 2048 || hd_tab[j][3] != hd_tab[j][0] * hd_tab[j][1] * 4) e = 1;
            if (e) break;
            hd_n = h[2];
        }
        if ((uint32_t)i >= hd_n) { e = 1; break; }
        while (tot >= 18 && hd_drop()) tot--;  /* 18 images au plus : environ 30 Mo ; moins si la memoire manque (hd_alloc) */
        uint8_t *p = hd_alloc(hd_tab[i][3]); if (!p) { e = 2; break; }
        if (fseek(f, (long)hd_tab[i][2], SEEK_SET) || fread(p, 1, hd_tab[i][3], f) != hd_tab[i][3]) { free(p); e = 1; break; }
        hd_px[i] = p; tot++;
        if (!hd_op[i] && (hd_op[i] = calloc(64, 8))) {
            const uint32_t w = hd_tab[i][0], h = hd_tab[i][1];
            for (uint32_t cy = 0; cy * 32 < h; cy++) for (uint32_t cx = 0; cx * 32 < w; cx++) {
                uint32_t a = 255; for (uint32_t y = cy * 32; y < cy * 32 + 32 && y < h; y++) for (uint32_t x = cx * 32; x < cx * 32 + 32 && x < w; x++) a &= p[(y * w + x) * 4 + 3];
                if (a == 255) hd_op[i][cy * 2 + (cx >> 5)] |= 1u << (cx & 31);
            }
        }
    }
    if (f) fclose(f);
    return e;
}
#define HD_SSE __attribute__((target("sse4.1")))
static inline void hd_over(uint8_t *d, uint32_t r, uint32_t g, uint32_t b, uint32_t a)   /* couleur droite, alpha 0..255 ; image premultipliee */
{
    if (a == 255) { d[0] = (uint8_t)r; d[1] = (uint8_t)g; d[2] = (uint8_t)b; d[3] = 255; return; }
    uint32_t n = 255 - a;
    d[0] = (uint8_t)((r * a + d[0] * n + 127) / 255); d[1] = (uint8_t)((g * a + d[1] * n + 127) / 255);
    d[2] = (uint8_t)((b * a + d[2] * n + 127) / 255); d[3] = (uint8_t)(a + (d[3] * n + 127) / 255);
}
static inline HD_SSE __m128i hd_tex(const uint8_t *t, int w, int h, int u, int v)      /* lecture lissee ; u, v en 1/65536 de point ; 4 x 32 bits, 8 bits + 8 */
{
    int x = u >> 16, y = v >> 16; const int fx = u >> 8 & 255, fy = v >> 8 & 255;
    int x1 = x + 1, y1 = y + 1; if (x < 0) x = 0; if (y < 0) y = 0; if (x1 < 0) x1 = 0; if (y1 < 0) y1 = 0;
    if (x > w - 1) x = w - 1; if (x1 > w - 1) x1 = w - 1; if (y > h - 1) y = h - 1; if (y1 > h - 1) y1 = h - 1;
    const int *a = (const int *)(const void *)t + (size_t)y * w, *c = (const int *)(const void *)t + (size_t)y1 * w;
    const __m128i k = _mm_set1_epi32((256 - fx) | fx << 16);
    __m128i p = _mm_madd_epi16(_mm_cvtepu8_epi16(_mm_unpacklo_epi8(_mm_cvtsi32_si128(a[x]), _mm_cvtsi32_si128(a[x1]))), k);
    __m128i q = _mm_madd_epi16(_mm_cvtepu8_epi16(_mm_unpacklo_epi8(_mm_cvtsi32_si128(c[x]), _mm_cvtsi32_si128(c[x1]))), k);
    return _mm_srli_epi32(_mm_add_epi32(_mm_mullo_epi32(p, _mm_set1_epi32(256 - fy)), _mm_mullo_epi32(q, _mm_set1_epi32(fy))), 8);
}
typedef struct { int x0, y0, x1, y1, du, dv; uint8_t flat, full; uint32_t r, g, b, a; } hd_geo;   /* rectangle prepare : bords en pixels, pas de lecture, aplat */
static hd_geo hd_g[HUI_Q];
static HD_SSE void hd_prep(const hui_q *q, hd_geo *G)   /* un pixel est couvert si son centre l'est : pas de trait entre deux morceaux */
{
    const int i = q->img & 63; memset(G, 0, sizeof *G);
    G->x0 = (q->p[0] + 7) >> 4; G->y0 = (q->p[1] + 7) >> 4; G->x1 = (q->p[2] + 7) >> 4; G->y1 = (q->p[3] + 7) >> 4;
    const uint8_t *t = hd_px[i]; int64_t pw = q->p[2] - q->p[0], ph = q->p[3] - q->p[1], uw = (int64_t)q->uv[2] - q->uv[0], vh = (int64_t)q->uv[3] - q->uv[1];
    if (pw <= 0 || ph <= 0) { G->x1 = G->x0; return; }
    G->du = (int)((uw << 16) / pw); G->dv = (int)((vh << 16) / ph);
    if (t && (uw > 64 || vh > 64)) return;
    uint32_t o[4] = { 0x2d00, 0x1f00, 0x3500, 0xff00 }; G->flat = 1;   /* aplat */
    if (t) _mm_storeu_si128((__m128i *)(void *)o, hd_tex(t, (int)hd_tab[i][0], (int)hd_tab[i][1], (int)(((int64_t)q->uv[0] + q->uv[2]) << 11) - 32768, (int)(((int64_t)q->uv[1] + q->uv[3]) << 11) - 32768));
    G->r = (o[0] >> 8) * (q->c & 255) / 255; G->g = (o[1] >> 8) * (q->c >> 8 & 255) / 255; G->b = (o[2] >> 8) * (q->c >> 16 & 255) / 255; G->a = (o[3] >> 8) * (q->c >> 24) / 255;
}
static int hd_hides(const hui_q *q, const hd_geo *G, int xa, int xb, int ya, int yb)   /* couvre toute la case, sans transparence : rien a peindre dessous */
{
    if (G->x0 > xa || G->x1 < xb || G->y0 > ya || G->y1 < yb) return 0;
    if (G->flat) return G->a == 255;
    const int i = q->img & 63; const uint32_t *m = hd_op[i]; if (!m || q->r || q->c >> 24 != 255) return 0;
    int64_t u0 = ((int64_t)q->uv[0] << 12) + (((int64_t)(xa * 16 + 8 - q->p[0]) * G->du) >> 4), u1 = ((int64_t)q->uv[0] << 12) + (((int64_t)(xb * 16 - 8 - q->p[0]) * G->du) >> 4);
    int64_t v0 = ((int64_t)q->uv[1] << 12) + (((int64_t)(ya * 16 + 8 - q->p[1]) * G->dv) >> 4), v1 = ((int64_t)q->uv[1] << 12) + (((int64_t)(yb * 16 - 8 - q->p[1]) * G->dv) >> 4);
    int a = (int)(u0 >> 16) - 2, b = (int)(u1 >> 16) + 2, c = (int)(v0 >> 16) - 2, d = (int)(v1 >> 16) + 2, w = (int)hd_tab[i][0], h = (int)hd_tab[i][1];
    if (a < 0) a = 0; if (c < 0) c = 0; if (b > w - 1) b = w - 1; if (d > h - 1) d = h - 1;
    for (int y = c >> 5; y <= d >> 5; y++) for (int x = a >> 5; x <= b >> 5; x++) if (!(m[y * 2 + (x >> 5)] >> (x & 31) & 1)) return 0;
    return 1;
}
static HD_SSE void hd_quad(const hui_q *q, const hd_geo *G, int xa, int xb, int ya, int yb)   /* pixels xa..xb-1, ya..yb-1 */
{
    const int i = q->img & 63, x0 = G->x0, y0 = G->y0, x1 = G->x1, y1 = G->y1, xs = x0 < xa ? xa : x0, xe = x1 > xb ? xb : x1, ys = y0 < ya ? ya : y0, ye = y1 > yb ? yb : y1; if (xs >= xe || ys >= ye) return;
    if (G->flat) { for (int y = ys; y < ye; y++) { uint8_t *d = hd_fb + ((size_t)y * HUI_W + (size_t)xs) * 4; for (int x = xs; x < xe; x++, d += 4) hd_over(d, G->r, G->g, G->b, G->a); } return; }
    const uint32_t cr = q->c & 255, cg = q->c >> 8 & 255, cb = q->c >> 16 & 255, ca = q->c >> 24;
    const uint8_t *t = hd_px[i]; const int tw = (int)hd_tab[i][0], th = (int)hd_tab[i][1], du = G->du, dv = G->dv;
    const int m = du > 80000 || dv > 80000 ? 2 : 1, R = q->r;   /* reduction : 4 lectures par pixel */
    for (int y = ys; y < ye; y++) {
        int v = (int)(((int64_t)q->uv[1] << 12) + (((int64_t)(y * 16 + 8 - q->p[1]) * dv) >> 4)) - 32768;
        uint8_t *d = hd_fb + ((size_t)y * HUI_W + (size_t)xs) * 4;
        for (int x = xs; x < xe; x++, d += 4) {
            int u = (int)(((int64_t)q->uv[0] << 12) + (((int64_t)(x * 16 + 8 - q->p[0]) * du) >> 4)) - 32768; __m128i s;
            if (m == 1) s = hd_tex(t, tw, th, u, v);
            else s = _mm_srli_epi32(_mm_add_epi32(_mm_add_epi32(hd_tex(t, tw, th, u - du / 4, v - dv / 4), hd_tex(t, tw, th, u + du / 4, v - dv / 4)), _mm_add_epi32(hd_tex(t, tw, th, u - du / 4, v + dv / 4), hd_tex(t, tw, th, u + du / 4, v + dv / 4))), 2);
            s = _mm_srli_epi32(s, 8);
            if (q->c == ~0u && !R && _mm_extract_epi32(s, 3) == 255) { s = _mm_packus_epi32(s, s); *(int *)(void *)d = _mm_cvtsi128_si32(_mm_packus_epi16(s, s)); continue; }
            uint32_t o[4]; _mm_storeu_si128((__m128i *)(void *)o, s);
            uint32_t a = o[3] * ca / 255; if (!a) continue;
            if (R) {                             /* coins arrondis de la page */
                int dx = x < x0 + R ? x0 + R - x : x >= x1 - R ? x - (x1 - R - 1) : 0, dy = y < y0 + R ? y0 + R - y : y >= y1 - R ? y - (y1 - R - 1) : 0;
                if (dx > 0 && dy > 0) { int e = (R * R - dx * dx - dy * dy) * 128 / R + 128; if (e <= 0) continue; if (e < 256) a = a * (uint32_t)e >> 8; }
            }
            hd_over(d, o[0] * cr / 255, o[1] * cg / 255, o[2] * cb / 255, a);
        }
    }
}
static void hd_draw(void)                        /* seulement les cases dont le contenu visible change */
{
    static uint16_t in[HUI_Q];
    for (uint32_t k = 0; k < hd_nq; k++) hd_prep(&hd_q[k], &hd_g[k]);
    for (int b = 0; b < HUI_NB; b++) {
        const int ya = b * 8, yb = ya + 8; uint32_t n = 0; uint64_t H = 1469598103934665603ull;
        for (uint32_t k = 0; k < hd_nq; k++) if (hd_g[k].y0 < yb && hd_g[k].y1 > ya && hd_g[k].x0 < hd_g[k].x1) in[n++] = (uint16_t)k;
        for (int c = 0; c < HD_TC; c++) {
            const int xa = c * HD_TW, xb = xa + HD_TW; uint32_t k0 = n; uint64_t h = 1469598103934665603ull;
            while (k0) { const uint32_t k = in[--k0]; if (hd_hides(&hd_q[k], &hd_g[k], xa, xb, ya, yb)) break; }
            for (uint32_t j = k0; j < n; j++) { const uint32_t k = in[j]; if (hd_g[k].x0 < xb && hd_g[k].x1 > xa) { uint64_t w[3]; memcpy(w, &hd_q[k], 24); for (int z = 0; z < 3; z++) h = (h ^ w[z]) * 1099511628211ull, h ^= h >> 29; } }
            h |= 1; H = (H ^ h) * 1099511628211ull; H ^= H >> 29;
            if (h == hd_th[b][c]) continue;
            for (int y = ya; y < yb; y++) memset(hd_fb + ((size_t)y * HUI_W + (size_t)xa) * 4, 0, HD_TW * 4);
            for (uint32_t j = k0; j < n; j++) hd_quad(&hd_q[in[j]], &hd_g[in[j]], xa, xb, ya, yb);
            hd_th[b][c] = h;
        }
        hd_have[b] = hd_want[b] = H | 1;
    }
}
#ifndef HUI_WS
static int hui_ws(uint64_t a, const void *s, uint32_t n)   /* tout le tampon d'un coup puis relu : chaque appel a un cout fixe, 4 Ko a la fois = 10 fois plus long */
{
    static uint8_t chk[HUI_PK]; return n > HUI_PK || HUI_WR(a, s, n) || HUI_RD(a, chk, n) || memcmp(chk, s, n) ? -1 : 0;
}
#define HUI_WS(a, s, n) hui_ws((a), (s), (n))
#endif
#define HUI_U(f, v) HUI_WR(blk + offsetof(hui_blk, f), &(v), 4)
/* relais : attend que st_go vaille want ; 0 = bon, 1 = page fermee, 3 = pas de reponse */
static hui_blk hd_h;                           /* tete du bloc, relue d'un coup */
static int hd_go(uint64_t blk, uint32_t want)
{
    for (int i = 0; i < 14000; i++) {
        if (HUI_RD(blk, &hd_h, offsetof(hui_blk, q))) return 3;
        if (hd_h.st_go == want) return 0;
        if (want && hd_h.on != hd_on) return 1;
        usleep(50);
    }
    return 3;
}
static uint32_t hd_rgb(uint32_t *o, uint32_t l, uint32_t n)   /* suite brute o[l] finie en o[n] : 3 octets par pixel si tout est opaque ; rend la nouvelle fin */
{
    const uint32_t c = n - l - 1; uint32_t a = ~0u; if (c < 8) return n;
    for (uint32_t i = 0; i < c; i++) a &= o[l + 1 + i]; if (a >> 24 != 255) return n;
    uint8_t *d = (uint8_t *)(void *)(o + l + 1); for (uint32_t i = 0; i < c; i++, d += 3) { uint32_t v = o[l + 1 + i]; d[0] = (uint8_t)v; d[1] = (uint8_t)(v >> 8); d[2] = (uint8_t)(v >> 16); }
    o[l] |= HUI_RGB; return l + 1 + (c * 3 + 3) / 4;
}
static uint32_t hd_pack(uint32_t b, uint32_t *o, int dif)   /* bande b en suites (krm_hsui_blk.h) ; rend le nombre de mots, 9602 au plus */
{
    const uint32_t *s = (const uint32_t *)(const void *)hd_fb + b * 8 * HUI_W, N = 8 * HUI_W; uint32_t i = 0, n = 1, l = 0;   /* l = place de la suite brute ouverte, 0 = aucune */
    const uint32_t *q = dif && hd_old ? (const uint32_t *)(const void *)hd_old + b * 8 * HUI_W : 0;
    while (i < N) {
        uint32_t r = 0; if (q) while (i + r < N && s[i + r] == q[i + r]) r++;
        if (r >= 3 || (r && i + r == N)) { if (l) { n = hd_rgb(o, l, n); l = 0; } if (n + 1 > N + 2) goto brut; o[n++] = HUI_SKIP | r; l = 0; i += r; continue; }
        r = 1; while (i + r < N && s[i + r] == s[i]) r++;
        if (r >= 4) { if (l) { n = hd_rgb(o, l, n); l = 0; } if (n + 2 > N + 2) goto brut; o[n++] = r; o[n++] = s[i]; l = 0; i += r; continue; }
        if (n + r + 1 > N + 2) goto brut;
        if (!l) { l = n; o[n++] = HUI_LIT; }
        o[l] += r; while (r--) o[n++] = s[i++];
    }
    if (l) n = hd_rgb(o, l, n);
    o[0] = b | (n - 1) << 16; return n;
brut:
    o[1] = HUI_LIT | N; memcpy(o + 2, s, N * 4u); n = hd_rgb(o, 1, N + 2); o[0] = b | (n - 1) << 16; return n;
}
static int hd_relay(uint64_t blk, uint64_t st, int k, const uint8_t *fl)
{
    static uint32_t pk[HUI_PK / 4], one[8 * HUI_W + 2];
    uint32_t n = 0, v = 1, np = 1, nb = 0; int rc = HUI_RD(blk + offsetof(hui_blk, st_have), &n, 4) || HUI_U(st_want, v) ? 3 : 0;
    for (uint32_t b = 0; b <= HUI_NB && !rc; b++) {
        uint32_t w = 0; if (b < HUI_NB) { if (!(fl[b >> 3] >> (b & 7) & 1)) continue; w = hd_pack(b, one, hd_sent[k][b] != 0); }
        if (nb && (b == HUI_NB || np + w > HUI_PK / 4)) {   /* tampon plein ou fini : un seul echange pour toutes ces bandes */
            if ((rc = hd_go(blk, n + 1))) break;
            if (hd_h.on != hd_on || hd_h.img[k] != hd_img[k]) { rc = 1; break; }
            pk[0] = nb;
            hd_np++; n++; if (HUI_WS(st, pk, np * 4u) || HUI_U(st_have, n)) { rc = 3; break; }
            np = 1; nb = 0;
        }
        if (w) { memcpy(pk + np, one, w * 4u); np += w; nb++; }
    }
    if (!rc) rc = hd_go(blk, n + 1);             /* derniere bande recopiee */
    v = 0; HUI_U(st_want, v); if (hd_go(blk, 0) && !rc) rc = 3;   /* tampon rendu */
    return rc;
}
static int hd_send(uint64_t blk, int k, uint32_t *seq)   /* 0 = pose (ou rien a faire), 1 = page fermee entre-temps, 3 = refuse */
{
    uint8_t fl[24] = { 0 }; int any = 0;
    for (int b = 0; b < HUI_NB; b++) if (hd_sent[k][b] != hd_have[b]) { fl[b >> 3] |= (uint8_t)(1u << (b & 7)); any = 1; }
    if (!any) return 0;
    uint32_t v = 1; if (HUI_WR(blk + offsetof(hui_blk, busy), &v, 4)) return 3;
    int rc = 0; uint64_t st = 0; if (HUI_RD(blk + offsetof(hui_blk, st_buf), &st, 8)) rc = 3;
    if (st) { if (!rc) rc = hd_relay(blk, st, k, fl); if (!rc) { if (hd_old) for (int b = 0; b < HUI_NB; b++) if (fl[b >> 3] >> (b & 7) & 1) memcpy(hd_old + (size_t)b * 8 * HUI_W * 4, hd_fb + (size_t)b * 8 * HUI_W * 4, 8 * HUI_W * 4); memcpy(hd_sent[k], hd_have, sizeof hd_have); } }
    else for (int b = 0; b < HUI_NB && !rc;) {
        if (!(fl[b >> 3] >> (b & 7) & 1)) { b++; continue; }
        int e = b; while (e < HUI_NB && e - b < 16 && fl[e >> 3] >> (e & 7) & 1) e++;
        struct { uint32_t on; uint64_t img[2]; } s = { 0 };
        if (HUI_RD(blk + offsetof(hui_blk, on), &s.on, 4) || HUI_RD(blk + offsetof(hui_blk, img), s.img, 16) || s.on != hd_on || s.img[k] != hd_img[k]) rc = 1;   /* fermee : ne plus toucher a l'image */
        else if (HUI_WR(hd_img[k] + (uint64_t)b * 8 * HUI_W * 4, hd_fb + (size_t)b * 8 * HUI_W * 4, (uint32_t)(e - b) * 8 * HUI_W * 4)) rc = 3;
        else for (; b < e; b++) hd_sent[k][b] = hd_have[b];
    }
    if (!rc) {
        uint32_t kk = (uint32_t)k; ++*seq;
        if (HUI_WR(blk + offsetof(hui_blk, fl), fl, 24) || HUI_WR(blk + offsetof(hui_blk, fl_k), &kk, 4) || HUI_WR(blk + offsetof(hui_blk, done_on) + 4u * kk, &hd_on, 4)
            || HUI_WR(blk + offsetof(hui_blk, fl_seq), seq, 4)) rc = 3;
    } else memset(hd_sent[k], 0, sizeof hd_sent[k]);
    v = 0; HUI_WR(blk + offsetof(hui_blk, busy), &v, 4);
    return rc;
}
/* un tour ; rend l'attente avant le suivant, en us */
static uint32_t hsui_step(uint64_t blk)
{
    static uint32_t seq, drawn, fl_seq, bad_on, nlog; static uint64_t t_on, t_idle, t_fl; static int redo;
    struct { uint32_t magic, seq, n, on; uint64_t img[2]; uint32_t ack, z; } h; uint64_t now = hui_now();
    if (HUI_RD(blk, &h, sizeof h) || h.magic != HUI_MAGIC) return 100000;
    if (!h.on) { if (hd_on) { hd_on = 0; t_idle = now; } if (hd_fb && now - t_idle > 20000000) hd_free(); return 30000; }
    if (h.on == bad_on) return 60000;
    if (h.on != hd_on) { hd_on = h.on; t_on = now; redo = 1; drawn = 0; memset(hd_sent, 0, sizeof hd_sent); hd_img[0] = hd_img[1] = 0; fl_seq = h.ack; HUI_RD(blk + offsetof(hui_blk, fl_seq), &fl_seq, 4); }
    if (!h.img[0] && !h.img[1]) return 10000;    /* LPZ pas pret */
    for (int k = 0; k < 2; k++) if (h.img[k] != hd_img[k]) { hd_img[k] = h.img[k]; memset(hd_sent[k], 0, sizeof hd_sent[k]); drawn = 0; }
    if (redo && now - t_on > 450000) {           /* LPZ previent au plus tard en 100 ms : ce qu'il a ecrit avant est repose une fois */
        redo = 0; drawn = 0; for (int k = 0; k < 2; k++) for (int b = 416 / 8; b <= 440 / 8; b++) hd_sent[k][b] = 0;
    }
    if (fl_seq != h.ack) { if (!t_fl) t_fl = now; if (now - t_fl < 500000) return 8000; } t_fl = 0;   /* envoi precedent pas encore montre */
    if (h.seq == drawn) {                        /* rien a faire : photos des autres maisons lues d'avance, une par tour */
        static uint32_t pre_on; static int pre; if (pre_on != h.on) { pre_on = h.on; pre = HUI_CARD0; }
        while (pre < HUI_CARD0 + HUI_CARDS && hd_px[pre]) pre++;
        if (pre < HUI_CARD0 + HUI_CARDS && hd_n) hd_load(pre++);
        return 8000;
    }
    if ((h.seq & 1) || h.n > HUI_Q) return 2000;
    int e = 0;
    if (h.seq != seq || !hd_nq) {
        uint32_t s2 = 0; seq = 0;
        if (HUI_RD(blk + offsetof(hui_blk, q), hd_q, h.n * (uint32_t)sizeof(hui_q)) || HUI_RD(blk + offsetof(hui_blk, seq), &s2, 4)) return 60000;
        if (s2 != h.seq) return 2000;            /* liste changee pendant la lecture */
        seq = h.seq; hd_nq = h.n;
    }
    e = hd_load(-1); const uint64_t t1 = hui_now(); uint64_t t2 = t1; hd_np = 0;
    if (!e && !hd_fb) { hd_fb = hd_alloc((size_t)HUI_W * HUI_H * 4); if (!hd_fb) e = 2; memset(hd_have, 0, sizeof hd_have); memset(hd_th, 0, sizeof hd_th); if (hd_fb && !hd_old) hd_old = malloc((size_t)HUI_W * HUI_H * 4); memset(hd_sent, 0, sizeof hd_sent); }
    if (!e) {
        hd_draw(); t2 = hui_now();
        for (int k = 0; k < 2 && !e; k++) {
            if (!hd_img[k]) continue;
            e = hd_send(blk, k, &fl_seq);
            if (!e && k == 0 && hd_img[1]) {     /* deux images : la premiere d'abord montree */
                uint32_t a = 0; for (int i = 0; i < 100 && !HUI_RD(blk + offsetof(hui_blk, fl_ack), &a, 4) && a != fl_seq; i++) usleep(4000);
            }
        }
        if (e == 1) return 5000;
    }
    if (nlog < 60 && (e || nlog < 40)) { nlog++; HUI_LOG("Homestead : page %u, %u rectangles, %u us (photos %u, dessin %u, envoi %u en %u fois)%s\n", h.on, hd_nq, (unsigned)(hui_now() - now), (unsigned)(t1 - now), (unsigned)(t2 - t1), (unsigned)(hui_now() - t2), hd_np, e == 1 ? ", hsui_fr.bin illisible" : e == 2 ? ", memoire refusee" : e == 3 ? ", ecriture refusee" : ""); }
    if (e) { uint32_t v = (uint32_t)e; bad_on = h.on; HUI_WR(blk + offsetof(hui_blk, err), &v, 4); return 60000; }
    drawn = h.seq; return 8000;
}
#ifndef HUI_TEST
static volatile int hd_stop; static pthread_t hd_fil; static int hd_run; static uint64_t hd_rt;
static void *hsui_main(void *arg)
{
    (void)arg;
    uint64_t blk = 0;
    while (!hd_stop) { if (!blk) rd(hd_rt + IMP_OFF + offsetof(krm_imp2, hui_buf), &blk, 8); usleep(blk ? hsui_step(blk) : 200000); }
    hd_free(); return 0;
}
static void hsui_start(uint64_t rt) { hd_rt = rt; hd_run = !pthread_create(&hd_fil, 0, hsui_main, 0); if (!hd_run) HUI_LOG("Homestead : fil refuse\n"); }
static void hsui_stop(void) { hd_stop = 1; if (hd_run) pthread_join(hd_fil, 0); }
#endif
