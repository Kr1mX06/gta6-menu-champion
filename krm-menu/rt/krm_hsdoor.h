/* krm_hsdoor.h - Homestead : les maisons achetees s'ouvrent et ont leur icone sur la carte (Krimo 2026-12-23).
 * Portes : demande de reglage du jeu (porte, 1, masque, valeur, a relacher) ; verrou = bits 0x270001. Vendue = reglage relache, le jeu reprend la porte. */
#include "krm_hsdoor_data.h"
#define N_DOOR_REQ 0x6f111f0ull         /* _REQUEST_SET_DOOR_FLAGS */
#define N_DOOR_LOCKED 0x6f10050ull      /* _IS_LOCKED_DOOR (porte) -> bool */
#define N_DOOR_KNOWN 0x6f10980ull       /* _HAS_DOOR_BEEN_REGISTERED (porte) -> bool */
#define N_DOOR_RATIO 0x6f118a0ull       /* _SET_DOOR_OPEN_RATIO (porte, -1..1, 0, 0) */
#define N_BLIP_ADD 0x7112f00ull         /* BLIP_ADD_FOR_COORDS (style, x y z) -> repere */
#define N_BLIP_SPRITE 0x7114a60ull      /* SET_BLIP_SPRITE (repere, image, 0) */
#define N_BLIP_OK 0x7114620ull          /* DOES_BLIP_EXIST */
#define N_BLIP_DEL 0x7113d60ull         /* REMOVE_BLIP */
#define N_BLIP_TEXT 0x71179b0ull        /* _BLIP_SET_TEXT (repere, texte du jeu) */
#define HD_LOCK 0x270001u
#define HD_NEAR 150.f                   /* le jeu ne charge les portes que pres de la maison */
#define HD_NAUTO ((int)(sizeof HD_AUTO / sizeof HD_AUTO[0]))
static uint8_t hd_set[17];              /* porte -> reglage demande par nous */
static uint8_t hd_auto;                 /* portail -> ouvert par nous */
static int hd_blip[HS_N];
/* IMP.hui_req, pour le journal : maison proche +1 | connues << 8 | ouvertes << 16 | reperes << 24 */

static int hd_ask(uint64_t fn, uint64_t a) { memset(g_na, 0, sizeof g_na); memcpy(g_na, &a, 8); return hs_int_call(fn, 1); }
static void hd_req(int d, uint32_t mask, uint32_t drop)
{
    const uint32_t one = 1; memset(g_na, 0, sizeof g_na); memset(g_nr, 0, sizeof g_nr);
    memcpy(g_na, &HD_ID[d], 8); memcpy(g_na + 8, &one, 4); memcpy(g_na + 0x10, &mask, 4); memcpy(g_na + 0x20, &drop, 4);
    ncall(N_DOOR_REQ, 5);
}
static void hd_ratio(int d, float r) { memset(g_na, 0, sizeof g_na); memset(g_nr, 0, sizeof g_nr); memcpy(g_na, &HD_ID[d], 8); memcpy(g_na + 8, &r, 4); ncall(N_DOOR_RATIO, 4); }
static float hd_d2(const float *p, float x, float y, float z) { x -= p[0]; y -= p[1]; z -= p[2]; return x * x + y * y + z * z; }

static const char *hd_str(void *o, int a) { (void)a; return ((const char **)o)[1]; }
static void hd_name(int b, const char *t)   /* texte du jeu = objet dont la 9e fonction rend la phrase ; le jeu la copie */
{
    static void *vt[12]; const void *ob[2] = { vt, t }; const void *tx[4] = { 0, 0, 0, ob }; const void *q = tx;
    for (int i = 0; i < 12; i++) vt[i] = (void *)hd_str;
    memset(g_na, 0, sizeof g_na); memcpy(g_na, &b, 4); memcpy(g_na + 8, &q, 8); hs_int_call(N_BLIP_TEXT, 2);
}
static void hd_blips(void)              /* une maison par passage : icone presente seulement si elle est a toi */
{
    static int i; if (++i >= HS_N) i = 0;
    const int own = (int)(hs_own >> i & 1), there = hd_blip[i] && (hd_ask(N_BLIP_OK, (uint32_t)hd_blip[i]) & 1);
    if (own && !there) {
        const uint32_t style = 0x1857a152u, img = 0x9386a142u;   /* image : blip_house */
        memset(g_na, 0, sizeof g_na); memcpy(g_na, &style, 4); memcpy(g_na + 8, &HS[i].x, 12); hd_blip[i] = hs_int_call(N_BLIP_ADD, 3);
        if (hd_blip[i]) { memset(g_na, 0, sizeof g_na); memcpy(g_na, &hd_blip[i], 4); memcpy(g_na + 8, &img, 4); hs_int_call(N_BLIP_SPRITE, 3); hd_name(hd_blip[i], HS[i].name); }
    } else if (!own && hd_blip[i]) { if (there) hd_ask(N_BLIP_DEL, (uint32_t)hd_blip[i]); hd_blip[i] = 0; }
}
static void hsdoor_tick(void)           /* apres home_tick, 4 fois par seconde */
{
    static uint64_t next; const uint64_t now = IMP.proc_time(); if (now < next) return; next = now + 250000;
    ent_t me = player_ped(); if (!ent_ok(&me)) return;
    float p[3]; ent_coords(&me, p); hd_blips();
    int h = -1; float best = HD_NEAR * HD_NEAR;
    for (int i = 0; i < HS_N; i++) { const float d = hd_d2(p, HS[i].x, HS[i].y, HS[i].z); if (d < best) { best = d; h = i; } }
    int known = 0, open = 0, nb = 0; for (int i = 0; i < HS_N; i++) nb += hd_blip[i] != 0;
    if (h >= 0) {
        const int own = (int)(hs_own >> h & 1);
        for (int d = HD_AT[h]; d < HD_AT[h + 1]; d++) {
            uint8_t *s = &hd_set[d >> 3]; const uint8_t m = (uint8_t)(1u << (d & 7));
            if (!(hd_ask(N_DOOR_KNOWN, HD_ID[d]) & 1)) { *s &= (uint8_t)~m; continue; }
            known++;
            if (own) { if (hd_ask(N_DOOR_LOCKED, HD_ID[d]) & 1) { hd_req(d, HD_LOCK, 0); *s |= m; } else open++; }
            else if (*s & m) { hd_req(d, 0, HD_LOCK); *s &= (uint8_t)~m; }
        }
        for (int k = 0; k < HD_NAUTO; k++) {
            if (HD_AUTO[k].h != h) continue;
            const float d = hd_d2(p, HD_AUTO[k].x, HD_AUTO[k].y, HD_AUTO[k].z); const uint8_t m = (uint8_t)(1u << k);
            if (!(hd_auto & m) && own && d < HD_AUTO[k].in * HD_AUTO[k].in) { hd_ratio(HD_AUTO[k].d, HD_AUTO[k].way); hd_auto |= m; }
            else if ((hd_auto & m) && (!own || d > HD_AUTO[k].out * HD_AUTO[k].out)) { hd_ratio(HD_AUTO[k].d, 0.f); hd_auto &= (uint8_t)~m; }
        }
    }
    IMP.hui_req = (uint32_t)(h + 1) | (uint32_t)known << 8 | (uint32_t)open << 16 | (uint32_t)nb << 24;
}
