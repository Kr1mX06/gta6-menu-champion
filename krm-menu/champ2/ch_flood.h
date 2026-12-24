/* ch_flood.h - montee et baisse de la mer. 0xe08b864 = niveau ; la montee demande aussi d'etendre les plans d'eau aux cases seches
 * (flood_tick de l'ancien menu). Les plans d'origine sont gardes (S.keep : hors du blob, survit a un rechargement) puis remis. */
typedef struct { u64 key; u8 pad[16]; float h; u8 f, p2[11]; } wq_t;                  /* plan d'eau, 0x28 */
typedef struct { float a, b; i16 n; u16 first; } wcell;                                /* case de 512, 12 o */
_Static_assert(sizeof(wq_t) == 0x28 && sizeof(wcell) == 12, "eau");
typedef struct { u32 nq, nc, busy, pad; u64 owner; struct { u64 key; u16 q, p[3]; } q[352]; struct { u64 key; wcell c; u16 cell, q; } c[61]; } wsave;
_Static_assert(sizeof(wsave) <= 0x3000, "sauvegarde eau");
static wsave ws_loc;
static u64 wcell_key(int i) { int r = i / 68, c = i % 68; return (u64)(u16)(r * 512 - 0x4c00) | (u64)(u16)(c * 512 - 0x4400) << 16 | (u64)(u16)(r * 512 - 0x4a00) << 32 | (u64)(u16)(c * 512 - 0x4200) << 48; }
static void flood_set(int m)
{
    wsave *s = S.keep ? (wsave *)S.keep : &ws_loc; u8 *W = GP(0xc54ef98ull); if (s->nq > 352 || s->nc > 61) s->nq = s->nc = 0;
    if (W && *(u16 *)(W + 8) == 0x1c30 && *(wq_t **)W) {
        wq_t *Q = *(wq_t **)W; wcell *C = (wcell *)(W + 0x138);
        if (s->owner != (u64)(uintptr_t)Q) { s->nq = s->nc = 0; s->owner = (u64)(uintptr_t)Q; }       /* carte rechargee */
        if (m <= 0) {
            while (s->nc) { u32 k = --s->nc; C[s->c[k].cell] = s->c[k].c; Q[s->c[k].q].key = s->c[k].key; }
            while (s->nq) { u32 k = --s->nq; Q[s->q[k].q].key = s->q[k].key; }
        } else if (!s->nq) {
            static u16 sp[61]; int ns = 0;
            for (int i = 0; i < 0xff0 && s->nq < 352; i++) {
                int n = C[i].n, f = C[i].first, sea = 0, full = 0, best = -1; float lv = 1e9f; if (n <= 0 || f + n > 0x1c30) continue; u64 key = wcell_key(i);
                for (int j = f; j < f + n; j++) { float h = Q[j].h; if (h > .29f && h < .31f) sea = 1; else if (h > .31f && h < lv) lv = h; if (Q[j].key == key) full = 1; }
                if (sea) lv = .3f; if (full || lv > 3.1f) continue;
                for (int j = f; j < f + n; j++) if (!Q[j].f && Q[j].h > lv - .01f && Q[j].h < lv + .01f) best = j;
                if (best < 0) continue;
                if (sea) for (int j = f; j < f + n && ns < 61; j++) if (j != best && !Q[j].f && Q[j].h > .295f && Q[j].h < .305f) sp[ns++] = (u16)j;
                s->q[s->nq].key = Q[best].key; s->q[s->nq++].q = (u16)best; Q[best].key = key;
            }
            for (int i = 0; i < 0xff0 && (int)s->nc < ns; i++) if (!C[i].n) { u32 k = s->nc; u16 j = sp[k]; s->c[k].cell = (u16)i; s->c[k].q = j; s->c[k].c = C[i]; s->c[k].key = Q[j].key; Q[j].key = wcell_key(i); C[i].a = C[i].b = Q[j].h; C[i].n = 1; C[i].first = j; s->nc++; }
        }
    }
    GF(0xe08b864ull) = (float)m;
}
