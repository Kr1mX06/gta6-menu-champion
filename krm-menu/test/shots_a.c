/* pages reelles du menu pour l'apercu (shots_b.c dessine) */
#define main t_main
#include "t_champ.c"
#undef main
static int nf_, ns_ = 3;
#include "../rt/krm_emo_list.h"
static const char *emn2(int i) { return EMOTES[i].full; }
static const char *hsg2(int i, int *p, int *o) { static const struct { int p; const char *n; } H_[13] = { { 12000, "10th Ave Apartment" }, { 55000, "9th Ave House" }, { 650000, "Capri Mansion" }, { 1000000, "Star Island Mansion" }, { 475000, "Leaf Links Mansion" }, { 110000, "Belville House" }, { 260000, "Lake Bonner House" }, { 75000, "Salton House" }, { 25000, "Hamlet Cottage" }, { 85000, "Lake Tallaloko Cabin" }, { 190000, "Watson Lake House" }, { 150000, "Kelly County House" }, { 40000, "Southside House" } }; *p = H_[i].p; *o = i == 1; return H_[i].n; }
const void *shot(int k)
{
    static int in; if (!in) { in = 1; world(); S.now = fake_now; S.real_pad = fpad; S.nc_flag = &nf_; S.nc_speed = &ns_; S.bank = bankf; S.em_n = 118; S.em_name = emn2; S.em_play = &emp; S.em_req = &emr; emp = 5; S.hs_n = 13; S.hs_get = hsg2; S.hs_do = hsd; S.hs_note = hst; S.ext_n = xn; S.ext_get = xg; S.epoch = 1782000000; for (int i = 0; i < 20; i++) frame(0); w_np = 12; for (int i = 0; i < 12; i++) w_ped[i][0] = 0x5a000001u + (u32)i * 2; }
    static const struct { int cat, pg, arg; const char *t; int sel, h; } P[] = { { 0, PG_SELF, 0, 0, 0, 19 }, { 0, PG_EMO, 0, "Émotes", 6, 21 }, { 8, PG_SHOP, 0, 0, 1, 12 }, { 8, PG_HOMES, 0, "Maisons à acheter", 3, 16 }, { 8, PG_HOME, 3, "Star Island Mansion", 0, 18 }, { 0, PG_MONEY, 0, "Argent", 1, 7 } };
    if (k >= NEL(P)) return 0; T0 += 9000000; f_god = f_stam = f_norag = 1; c_flood = 12; f_meteor = 1; f_vfly = 1; c_vboost = 45; S.fps60 = 1; G32(0xe0ec6e0) = P[k].h; G32(0xe0ec6e4) = 24; S.open = 1; g_cat = P[k].cat; g_sp = 0; g_st[0].pg = CATPAGE[g_cat]; g_st[0].arg = 0;
    if (P[k].t) go_page(P[k].pg, P[k].arg, P[k].t); g_st[g_sp].sel = P[k].sel; g_note_t = 0; for (int i = 0; i < 3; i++) frame(0); return ch_view();
}
