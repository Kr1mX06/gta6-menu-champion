/* jeu5.h - GTA V PC : petits outils au-dessus de Script Hook V. Meme ecriture que la version GTA VI (NC / NI / NB / NF). */
#pragma once
#include <windows.h>
#include "shv.h"
#define KRM_GTA5 1
#include "../champion-gta6-pc/menu/ch_nat.h"
#include "natives5.h"
#include "donnees5.h"
#include "tp_data.h"
#define V(p) (p).x, (p).y, (p).z
/* le menu commun passe par ces quatre portes ; ici elles menent a Script Hook V */
int jeu_present(void) { return 1; }
static _Alignas(16) u8 g_rien[4096];
void *jeu_mem(u64 a) { return g_rien + (a & 0x7f8); }
static u64 f_rien(void) { return 0; }
void *jeu_fonction(u64 a) { (void)a; return (void *)(uintptr_t)f_rien; }
void jeu_natif(u64 h, void *p)
{
    struct { u64 *args, *ret; u32 argc; } *c = p; nativeInit(h);
    for (u32 i = 0; i < c->argc; i++) nativePush64(c->args[i]);
    u64 *r = nativeCall(); if (r) memcpy(c->ret, r, 24);
}
static V3 rV5(void) { float f[6]; memcpy(f, nR, 24); return (V3){ f[0], f[2], f[4] }; }   /* un nombre par case de 8 octets */
#define NV5(fn, ...) ({ NC(fn, ##__VA_ARGS__); rV5(); })
static u32 joaat(const char *s) { u32 h = 0; for (; *s; s++) { u8 c = (u8)*s; if (c >= 'A' && c <= 'Z') c += 32; h += c; h += h << 10; h ^= h >> 6; } h += h << 3; h ^= h >> 11; return h + (h << 15); }
#define DEG 57.29578f
/* ---- moi, chaque tour ---- */
static int PL, PED, VEH5; static V3 POS; static u32 g_fr;
static int drv(void) { return VEH5 && NI(n_GET_PED_IN_VEHICLE_SEAT, VEH5, -1, 0) == PED; }
static int moi(void) { return VEH5 ? VEH5 : PED; }
static V3 pos(int e) { return NV5(n_GET_ENTITY_COORDS, e, 1); }
static V3 vit(int e) { return NV5(n_GET_ENTITY_VELOCITY, e); }
static void pousse(int e, V3 v) { NC(n_SET_ENTITY_VELOCITY, e, V(v)); }
static void place(int e, V3 p) { NC(n_SET_ENTITY_COORDS_NO_OFFSET, e, V(p), 0, 0, 0); }
static float dist5(V3 a, V3 b) { return vlen(vsub(a, b)); }
static V3 cam_pos(void) { return NV5(n_GET_GAMEPLAY_CAM_COORD); }
static V3 cam_dir5(void) { V3 r = NV5(n_GET_GAMEPLAY_CAM_ROT, 2); float x = r.x / DEG, z = r.z / DEG, c = f_cos(x); return (V3){ -f_sin(z) * c, f_cos(z) * c, f_sin(x) }; }
#define TOUS(n) (g_fr % (n) == 0)
/* entites proches */
static int g_vh[256], g_nvh, g_pd[256], g_npd;
static void scan(void) { g_nvh = worldGetAllVehicles(g_vh, 256); g_npd = worldGetAllPeds(g_pd, 256); if (g_nvh > 256) g_nvh = 256; if (g_npd > 256) g_npd = 256; }
#define VEHS(e, r) for (int _i = 0, e; _i < g_nvh; _i++) if ((e = g_vh[_i]) && e != VEH5 && NB(n_DOES_ENTITY_EXIST, e) && dist5(pos(e), POS) < (r))
#define PEDS(e, r) for (int _i = 0, e; _i < g_npd; _i++) if ((e = g_pd[_i]) && e != PED && NB(n_DOES_ENTITY_EXIST, e) && dist5(pos(e), POS) < (r))
static int mission(int e) { return NB(n_IS_ENTITY_A_MISSION_ENTITY, e); }
/* supprime une entite creee par nous ou un passant quelconque */
static void efface(int e) { static int t; t = e; if (!e || !NB(n_DOES_ENTITY_EXIST, e)) return; NC(n_SET_ENTITY_AS_MISSION_ENTITY, e, 1, 1); NC(n_DELETE_ENTITY, &t); }
/* point vise : rayon depuis la camera ; l'entite touchee sort par *e */
static int vise(V3 *o, int *e)
{
    V3 a = cam_pos(), d = cam_dir5(), b = vadd(a, vmul(d, 900.f)); static u64 hit, ent, c[3], n[3]; hit = ent = 0;
    int h = NI(n_START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE, V(a), V(b), 511, moi(), 7);
    NI(n_GET_SHAPE_TEST_RESULT, h, &hit, c, n, &ent); if (!(hit & 1)) return 0;
    float f[6]; memcpy(f, c, 24); *o = (V3){ f[0], f[2], f[4] }; if (e) *e = (int)(u32)ent; return 1;
}
static float alea(float a, float b) { return rndf(a, b); }
