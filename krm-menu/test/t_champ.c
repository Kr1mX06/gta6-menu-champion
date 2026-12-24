/* Banc d'essai du menu CHAMPION hors console.
 * Faux jeu : memoire 0x400000..0xf000000 projetee aux vraies adresses, chaque natif connu = un petit saut vers nat() qui
 * verifie le nombre de cellules (nat.inc), toute autre adresse = int3 (plantage visible). ASan/UBSan surveillent le menu. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <ucontext.h>
#include <unistd.h>
#include <sys/mman.h>
#include <string.h>
#include <math.h>
#define memset ch_memset
#define memcpy ch_memcpy
#define memcmp ch_memcmp
#include "../champ2/champ2.c"
#undef memset
#undef memcpy
#undef memcmp
static struct { unsigned long a; const char *n, *src; unsigned mask; } NAT[] = {
#include "nat.inc"
};
#define NNAT ((int)(sizeof NAT / sizeof NAT[0]))
static unsigned hits[NNAT]; static int bad_args, fuzz, cur_pg, cur_i; static u64 T0 = 1000000; static u32 rs = 12345;
static u32 rr(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static u64 fake_now(void) { return T0; }
typedef struct { u8 b[0x800]; } ent;
#define NV_ 40
#define NP_ 60
static u64 lastm; static u32 *VFL, *PFL; static int del_p; static ent *vehs, *peds, *objs; static u8 *models; static int in_car = 1, no_player;
static H hof(u8 *e) { return (H){ (u64)(uintptr_t)e, 0x77 }; }
static u8 *eof_(const u64 *a) { u8 *e = (u8 *)a[0]; if (a[1] != 0x77) return 0; if ((e >= (u8 *)vehs && e < (u8 *)(vehs + NV_)) || (e >= (u8 *)peds && e < (u8 *)(peds + NP_)) || (e >= (u8 *)objs && e < (u8 *)(objs + 4))) return *(u8 **)(e + 0x20) ? e : 0; return 0; }
typedef struct { u64 *args, *ret; u32 argc; } nctx;
static void rf(u64 *r, float f) { *r = 0; __builtin_memcpy(r, &f, 4); }
static u32 w_ped[64][2], w_out[64][2]; static int w_np, w_no, w_app, wd_open;
static struct { V3 to; float b, r, hd; int k, al; } sk[60]; static int sk_n[8], ec_sim, me_sh, me_j, me_c;
static int gnd, item_on, tr_ok = 1, tr_at, dropw, spr_n; static u32 item_h[2]; static int hp_now = 180; static u8 zdead[64]; static float ts_now = 1.f; static u32 w_hand = 0xa2719263u; static int f_l2;
static int txd_n, dl_n, dl_max; static struct { float q[5]; u32 c; int a, o; } dl[400];
static void dl_put(const float *q, u32 c, int a) { u32 ix = G32(0xeab6fe8) & 1, n = G32(0xc74abe0 + ix * 0x7d08); if (n >= 400) { printf("LISTE PLEINE\n"); bad_args++; return; } G32(0xc742ee0 + ix * 0x7d08 + n * 0x50 + 0x30) = ~0u; G32(0xc74abe0 + ix * 0x7d08) = n + 1; if (q && n < 400) { memcpy(dl[n].q, q, 20); dl[n].c = c; dl[n].a = a; } if (n < 400 && !q) dl[n].a = -1; }
static void dl_frame(void) { u32 ix = G32(0xeab6fe8) & 1, n = G32(0xc74abe0 + ix * 0x7d08); dl_n = (int)n; if (dl_n > dl_max) dl_max = dl_n; for (u32 i = 0; i < n && i < 400; i++) dl[i].o = (int)G32(0xc742ee0 + ix * 0x7d08 + i * 0x50 + 0x30); if (G32(0xc752cf0 + ix * 0x410) > 32) { printf("ACCROCHES %u\n", G32(0xc752cf0 + ix * 0x410)); bad_args++; } ix ^= 1; G32(0xeab6fe8) = ix; G32(0xc74abe0 + ix * 0x7d08) = 0; G32(0xc752cf0 + ix * 0x410) = 0; }
static int ws_on, ws_has(u32 h); static void ws_del(const u32 *g, u32 why); static int hits_of(unsigned long a) { for (int i = 0; i < NNAT; i++) if (NAT[i].a == a) return (int)hits[i]; return 0; }
static void nat(int id, nctx *c)
{
    unsigned long a = NAT[id].a; hits[id]++;
    if (NAT[id].mask > 1 && !(NAT[id].mask >> c->argc & 1)) { static u8 sn[NNAT]; bad_args++; if (!sn[id]++) printf("ARGS %#lx %s: %u cellules (attendu %#x) page %d ligne %d\n", a, NAT[id].n, c->argc, NAT[id].mask, cur_pg, cur_i); }
    u64 *A = c->args, *R = c->ret; u8 *e = c->argc >= 2 ? eof_(A) : 0; R[0] = 0; R[1] = 0;
    for (u32 i = 0; i < c->argc; i++) { float f; u32 u = (u32)A[i]; __builtin_memcpy(&f, &u, 4); if (a != 0x6f87970 && !(a == 0x6f7f5f0 && i == 1) && f != f && u != ~0u && !(A[i] >> 32)) { static int k; if (k++ < 10 && u > 0x7f800000u && u < 0x7fffffffu) printf("NaN? %s arg %u = %#x page %d ligne %d\n", NAT[id].n, i, u, cur_pg, cur_i); } }
    if (fuzz && a != 0x719f040 && a != 0x707c390 && a != 0x6faefa0 && a != 0x6faeea0 && a != 0x6fb2990 && a != 0x6fb1940 && a != 0x6faf1d0 && rr() % 9 == 0) { R[0] = rr() % 3 ? 0 : 1; return; }
    switch (a) {
    case 0x707c1d0: if (!no_player) { H h = hof(peds[0].b); R[0] = h.a; R[1] = h.b; } break;
    case 0x707c390: { H h = hof(peds[1].b); R[0] = h.a; R[1] = h.b; break; }
    case 0x703dc40: R[0] = 5; R[1] = 5; break;
    case 0x6fc4840: { u32 u = (u32)A[0]; __builtin_memcpy(&ts_now, &u, 4); break; }
    case 0x6eeeb50: case 0x719f040: if (in_car || a == 0x719f040) { H h = hof(vehs[0].b); R[0] = h.a; R[1] = h.b; } break;
    case 0x6f5d2e0: if (e) { V3 p = epos(e); __builtin_memcpy(R, &p, 12); } break;
    case 0x6f64340: if (e) __builtin_memcpy(R, e + 0x700, 12); break;
    case 0x6f61490: if (e) { __builtin_memcpy(e + 0x700, A + 2, 12); float *v = (float *)(e + 0x700); for (int i = 0; i < 3; i++) if (!(v[i] > -2000 && v[i] < 2000)) { printf("VITESSE folle %f page %d ligne %d\n", v[i], cur_pg, cur_i); bad_args++; } } break;
    case 0x6f753e0: case 0x6f69ae0: if (e) { V3 p; __builtin_memcpy(&p, A + 2, 12); if (!(p.x > -20000 && p.x < 20000 && p.y > -20000 && p.y < 20000 && p.z > -500 && p.z < 9000)) { printf("POSITION folle %f %f %f page %d ligne %d\n", p.x, p.y, p.z, cur_pg, cur_i); bad_args++; } *(V3 *)(e + 0x70) = p; *(u32 *)(e + 0x7c) = 0; } break;
    case 0x6f5c270: if (e) rf(R, 12.f); break;
    case 0x6f5d3f0: R[0] = (u64)hp_now; break; case 0x6f5e690: if (e == peds[0].b) hp_now = (int)A[2]; break;
    case 0x6f5b5b0: if (e && e >= (u8 *)peds && e < (u8 *)(peds + NP_)) R[0] = zdead[(ent *)e - peds]; break;
    case 0x7145d20: R[0] = (u64)item_on; break; case 0x7136160: R[0] = item_h[A[2] ? 0 : 1]; break;
    case 0x71b2200: R[0] = (u64)tr_at; break; case 0x71a4530: if (e == eof_(A + 2) || !eof_(A + 2)) { printf("REMORQUE folle\n"); bad_args++; } tr_at = tr_ok; break; case 0x71aaca0: tr_at = 0; break; case 0x719d6f0: R[0] = 0; break;
    case 0x71308a0: case 0x7146230: if (e) { int j = (int)((ent *)e - peds); __builtin_memcpy(&sk[j].to, A + 2, 12); __builtin_memcpy(&sk[j].b, A + (a == 0x71308a0 ? 4 : 6), 4); if (a == 0x71308a0 && ((A[4] >> 32) != 0xffffffffu || A[5] != 0x3e80000000000000ull)) { printf("TACHE folle\n"); bad_args++; } sk[j].k = a == 0x71308a0 ? 1 : 3; sk_n[sk[j].k]++; } break;
    case 0x7122410: case 0x7129cd0: if (e) { int j = (int)((ent *)e - peds); sk[j].k = a == 0x7122410 ? 0 : 2; __builtin_memcpy(&sk[j].hd, A + 2, 4); sk_n[2]++; } break;
    case 0x7060ef0: if (e) __builtin_memcpy(&sk[(ent *)e - peds].r, A + 2, 4); break; case 0x7053c80: if (e) sk[(ent *)e - peds].r = 1.f; break;
    case 0x711a130: if (e) { sk_n[4]++; sk[(ent *)e - peds].k = 4; } break; case 0x711a570: if (e) sk_n[5]++; break; case 0x7039090: if (e == peds[0].b) R[0] = (u64)me_c; break;
    case 0x6fc89d0: sk_n[6]++; break; case 0x6f5ca20: if (e) sk[(ent *)e - peds].al = (int)A[2]; break; case 0x6f5f860: if (e) sk[(ent *)e - peds].al = 255; break;
    case 0x717b240: dropw++; break; case 0x71194b0: R[0] = 1; break; case 0x71193b0: txd_n++; break; case 0x71195b0: txd_n--; break;
    case 0x6f7f960: { if (A[0] != ~0ull) { printf("FILM %#llx\n", (unsigned long long)A[0]); bad_args++; } float q[5]; for (int i = 0; i < 5; i++) { u32 u = (u32)A[1 + i]; __builtin_memcpy(&q[i], &u, 4); } for (int i = 0; i < 4; i++) if (!(q[i] > -4.f && q[i] < 4.f)) { printf("RECTANGLE fou %f\n", q[i]); bad_args++; } if (!(q[2] > 0 && q[3] > 0)) { printf("RECTANGLE vide\n"); bad_args++; } dl_put(q, (u32)A[6] << 16 | (u32)A[7] << 8 | (u32)A[8], (int)A[9]); break; }
    case 0x6f7f5f0: { dl_put(0, 0, 0); spr_n++; for (int i = 2; i < 6; i++) { float f; u32 u = (u32)A[i]; __builtin_memcpy(&f, &u, 4); if (!(f >= 0 && f <= 1.f)) { printf("JAUGE hors ecran %f\n", f); bad_args++; } } break; }
    case 0x703c8e0: R[0] = 200; break;
    case 0x6f6cd60: rf(R, 1.f); break; case 0x70406b0: R[0] = rr() % 40 == 0 ? 5 : 0; break;
    case 0x6f1b410: { V3 p = epos(peds[0].b); p.z += 1.7f; __builtin_memcpy(R, &p, 12); break; }
    case 0x71739e0: { u64 o = A[3]; if (o) { *(float *)o = gnd ? 10.f : 2.f; R[0] = gnd ? 2 : 1; } break; }
    case 0x70d06f0: R[0] = 3; break;
    case 0x70cf0a0: { R[0] = 2; if (c->argc >= 3 && A[1] > 0x1000000) { *(u32 *)A[1] = 1; } if (c->argc >= 3 && A[2] > 0x1000000) { V3 p = epos(peds[0].b); p.x += 30; __builtin_memcpy((void *)A[2], &p, 12); } break; }
    case 0x70d1c90: case 0x70d16b0: case 0x70d2250: case 0x70d29b0: case 0x70d0cd0: case 0x70d1af0: case 0x6fadd30: case 0x7166690: R[0] = 1; break;
    case 0x7120250: case 0x70392e0: case 0x70373f0: case 0x70393b0: case 0x7197c60: R[0] = rr() & 1; if (ec_sim) R[0] = a == 0x70392e0 ? me_sh : a == 0x70373f0 ? me_j : 0; break;
    case 0x7033b20: printf("DELETE_PED appele : sans effet dans le jeu\n"); bad_args++; break;
    case 0x707c7a0: R[0] = 1; break; case 0x70343c0: R[0] = 1; break;
    case 0x70d1e10: { static u64 k1[1]; static u32 v1[1] = { 77 }; k1[0] = lastm = A[0]; G32(0xe961804) = 1; G32(0xe96180c) = 1; *(void **)0xe961810 = k1; *(void **)0xe961820 = v1; R[0] = 1; break; }
    case 0x6fbbb20: R[0] = 5; break; case 0x70ae7b0: rf(R, 40.f); break;
    case 0x717d7e0: R[0] = w_hand; if (c->argc > 2 && A[2] > 0x1000000) *(u32 *)A[2] = w_hand; break;
    case 0x71791b0: R[0] = ws_on ? (u64)ws_has((u32)A[2]) : 1; break;
    case 0x7188ca0: if (ws_on) ws_del((const u32 *)(uintptr_t)A[2], (u32)A[3]); break;
    case 0x6faefa0: if (fuzz && rr() % 5 == 0) R[0] = 0xffff; else { R[0] = 0x30007; wd_open++; } break;
    case 0x6faeea0: if ((u32)A[0] != 0x30007) { printf("COLLECTION inconnue\n"); bad_args++; } wd_open--; break;
    case 0x6fb2990: { u8 *r = (u8 *)0xb506570 + (7 << 7); memcpy(w_out, w_ped, sizeof w_out); *(u32 *)(r + 0x4c) = (u32)w_np; *(void **)(r + 0x50) = w_out; w_no = w_np; R[0] = 1; break; }
    case 0x6fb1940: for (int i = 0; i < w_no; i++) if (w_out[i][0] == (u32)A[1]) { w_out[i][0] = w_out[w_no - 1][0]; w_out[i][1] = w_out[w_no - 1][1]; w_no--; R[0] = 1; break; } break;
    case 0x6faf1d0: if (w_no < 60) { w_out[w_no][0] = (u32)A[1]; w_out[w_no++][1] = (u32)(A[1] >> 32); } R[0] = 1; break;
    case 0x6facbf0: if (A[2] == 0xabc) { memcpy(w_ped, w_out, sizeof w_ped); w_np = w_no; w_app++; } R[0] = 1; break;
    default: R[0] = NAT[id].mask & 1 ? 0 : rr() & 1;
    }
}
/* ---- fonctions moteur ---- */
static u8 *arena; static u32 an; static u8 *zbuf(u32 n) { n = (n + 63) & ~63u; if (an + n > 0x4000000) an = 0; u8 *p = arena + an; an += n; memset(p, 0, n); return p; }
static u8 *f_h2e(u64 *h) { return eof_(h); }
static void f_e2h(u8 *e, H *h, int k) { (void)k; *h = hof(e); }
static u8 *f_z(void); static int lay_on; static u8 *f_lay(u32 id) { if (!lay_on) return f_z(); static u8 L[NV_][0x700], D[NV_][0x900]; for (int i = 0; i < NV_; i++) if (eid(vehs[i].b) == id) { *(u8 **)(L[i] + 0x670) = i & 1 ? D[i] : 0; *(u8 **)(L[i] + 0x668) = D[i]; D[i][0x83d] = i != 5 && i != 6; return L[i]; } return 0; }
static u8 *f_wheels(u32 id) { (void)id; static u8 w[0x200], a[8 * 0x120]; *(u32 *)(w + 0xec) = 4; *(u8 **)(w + 0xf0) = a; return w; }
static u8 *f_z(void) { return fuzz && rr() % 4 == 0 ? 0 : zbuf(0x4000); }
static u64 f_0(void) { return 0; }
/* faux inventaire : composant (+0x18) puis inventaire ; chaque fonction d'argent verifie qu'elle recoit bien l'inventaire */
static u64 iv_comp[0x40], iv_obj[0x40]; static i64 iv_bal[2] = { 500000, 100000 }; static int iv_n[4];
static u8 *f_ivc(u32 id) { (void)id; if (fuzz && rr() % 6 == 0) return 0; iv_comp[3] = fuzz && rr() % 9 == 0 ? 0 : (u64)(uintptr_t)iv_obj; iv_obj[0] = 0x1111; *(u32 *)&iv_obj[1] = 7; return (u8 *)iv_comp; }
static void iv_ck(void *q, const char *f) { if (q != (void *)iv_obj) { printf("%s : mauvais inventaire, page %d ligne %d\n", f, cur_pg, cur_i); bad_args++; } }
static i64 f_ivb(void *q, u32 it, u32 ps) { iv_ck(q, "solde"); iv_n[0]++; if (it != 0x7c407083u || (ps != 0x96f2de61u && ps != 0x545aa73au)) { printf("solde : mauvais objet\n"); bad_args++; } return iv_bal[ps == 0x545aa73au]; }
static void *f_iva(u32 *out, void *q, u8 *s, int k) { iv_ck(q, "ajout"); iv_n[1]++; if (k != 2 || *(u32 *)s != 0x0a647ff0 || *(u64 *)(s + 0x20) != 0x100000001ull || *(void **)(s + 0x28) != s + 0x40) { printf("ajout : mauvaise fiche\n"); bad_args++; }
    int b = *(u32 *)(s + 0x40) == 0x5a4bcfc9u; iv_bal[b] += (i64)*(float *)(s + 0x44); if (b && iv_bal[1] > 2000000) { printf("banque au-dessus du plafond : %lld\n", (long long)iv_bal[1]); bad_args++; } if (fuzz && rr() % 5 == 0) { *out = 0; return out; } *out = 77; return out; }
static u8 f_ivt(void *q, u32 it, i64 v, u32 *l, void *ps, int z) { (void)it; (void)ps; (void)z; iv_ck(q, "retrait"); iv_n[2]++; if (v <= 0 || v > iv_bal[0]) { printf("retrait fou %lld\n", (long long)v); bad_args++; } u64 *c = *(u64 **)(l + 2); l[1] = 1; memset(c, 0, 0x38); c[0] = c[1] = c[2] = c[3] = 1; c[4] = (u64)v; *(u32 *)(c + 6) = 1; return 1; }
static u8 iv_tx[0x200]; static i64 iv_pend; static u8 *f_ivq(void *q, int a, u32 h, int b) { (void)a; (void)h; (void)b; iv_ck(q, "file"); memset(iv_tx, 0, sizeof iv_tx); iv_pend = 0; return iv_tx; }
static void f_ivp(u8 *x, u64 *o, int z) { (void)z; *(i32 *)(x + 0x16c) += 1; iv_pend += (i64)o[5]; }
static u8 f_ivs(void *q, u8 *x) { (void)x; iv_ck(q, "validation"); iv_n[3]++; iv_bal[0] -= iv_pend; return 1; }
static float f_hnd[0x400]; static u8 *f_comp(u32 id) { (void)id; static u8 c[0x100]; static u64 *l[8]; static u64 o[8][0x100]; static u8 lst[0x400]; static int in; if (!in) { in = 1; for (int i = 0; i < 0x100; i++) ((float *)lst)[i] = 1.5f; int n = 0; for (int f = 0; f < 8; f++) { int k = 0; for (; k < n; k++) if (o[k][0] == D_HF[f].cls) break; if (k == n) { for (int j = 1; j < 0x100; j++) { float q = 2.f; __builtin_memcpy((u8 *)&o[k][j], &q, 4); __builtin_memcpy((u8 *)&o[k][j] + 4, &q, 4); } o[k][0] = D_HF[f].cls; l[k] = o[k]; n++; } if (D_HF[f].lst) { *(u8 **)((u8 *)o[k] + D_HF[f].lst) = lst; *(u32 *)((u8 *)o[k] + D_HF[f].lst + 8) = 2; } } *(u32 *)(c + 0x24) = (u32)n; *(u64 ***)(c + 0x28) = l; } return c; }
static r2 f_ofreq(u64 k, u32 h) { (void)k; (void)h; return (r2){ fuzz && rr() % 3 == 0 ? 0 : 0x1234500001ull, 7 }; }
static u8 *f_mkped(void *c);
static int made_v, made_p, del_v;
static void mk(int t, int i, u64 key, V3 p) { u8 *e = t ? peds[i].b : vehs[i].b, *m = models + (t ? 40 + i : i) * 0x400; memset(e, 0, sizeof(ent)); memset(m, 0, 0x400); *(u64 *)(m + 0x60) = key; *(u32 *)(m + 0x68) = 0x55; *(u32 *)(m + 0x264) = t && i % 5 ? 0xf6a70676u : 1; *(u32 *)(m + 0x2e0) = 0x99; *(u8 **)(e + 0x20) = m; e[0x30] = t ? 3 : 2; *(V3 *)(e + 0x40) = (V3){ 1, 0, 0 }; *(V3 *)(e + 0x60) = (V3){ 0, 0, 1 }; *(V3 *)(e + 0x50) = (V3){ 0, 1, 0 }; *(V3 *)(e + 0x70) = p; *(u32 *)(e + 0x9c) = (t ? 0x60000u : 0x40000u) | (u32)i; *(u32 *)(e + 0xe8) = i % 7 == 3 ? 0x180000 : 0; (t ? PFL : VFL)[i] = 0x1ffff; }
static int f_vreq(u8 *a, void *z, u32 *st) { (void)z; if (rr() & 1) { st[0] = 1; return -1; } for (int i = 1; i < NV_; i++) if (!VFL[i]) { mk(0, i, *(u64 *)a, *(V3 *)(a + 0x20)); st[0] = 5; made_v++; return i; } st[0] = 5; return -1; }
static int n_lock; static void f_lk(u64 c) { if (c != 0xeab6f10) bad_args++; n_lock++; } static void f_ulk(u64 c) { if (c != 0xeab6f10 || --n_lock < 0) bad_args++; }
static int f_pdel(u8 *x) { int i = (int)((ent *)x - peds); if (n_lock != 1) { printf("ped_kill sans verrou\n"); bad_args++; } if (i < 2 || i >= NP_ || !PFL[i]) { printf("SUPPRIME personnage %d page %d ligne %d\n", i, cur_pg, cur_i); bad_args++; return 0; } PFL[i] = 0; *(u8 **)(x + 0x20) = 0; del_p++; return 1; }
static void f_vdel(u8 *e) { int i = (int)((ent *)e - vehs); if (i <= 0 || i >= NV_) { printf("SUPPRIME voiture %d page %d ligne %d\n", i, cur_pg, cur_i); bad_args++; return; } VFL[i] = 0; *(u8 **)(e + 0x20) = 0; del_v++; }
static u8 *f_mkped(void *c) { if (rr() % 3 == 0) return 0; for (int i = 2; i < NP_; i++) if (!PFL[i]) { mk(1, i, lastm, *(V3 *)((u8 *)c + 0x40)); made_p++; return peds[i].b; } return 0; }
static void patch(u64 a, void *f) { u8 *p = (u8 *)a; p[0] = 0x49; p[1] = 0xbb; *(void **)(p + 2) = f; p[10] = 0x41; p[11] = 0xff; p[12] = 0xe3; }
static void natpatch(int i)
{   /* mov rsi,rdi ; mov edi,i ; mov r11,nat ; jmp r11 */
    u8 *p = (u8 *)NAT[i].a; if (*p != 0xcc) return; p[0] = 0x48; p[1] = 0x89; p[2] = 0xfe; p[3] = 0xbf; *(int *)(p + 4) = i; p[8] = 0x49; p[9] = 0xbb; *(void **)(p + 10) = (void *)nat; p[18] = 0x41; p[19] = 0xff; p[20] = 0xe3;
}
static void crash(int s, siginfo_t *si, void *u) { ucontext_t *c = u; printf("PLANTE signal %d rip %#llx adresse %p page %d ligne %d fuzz %d\n", s, (unsigned long long)c->uc_mcontext.gregs[REG_RIP], si->si_addr, cur_pg, cur_i, fuzz); void *r = __builtin_return_address(0); (void)r; u64 *sp = (u64 *)c->uc_mcontext.gregs[REG_RSP]; for (int i = 0; i < 6; i++) printf("  pile %#llx\n", (unsigned long long)sp[i]); printf("  base nat %p a_wx %p\n", (void *)nat, (void *)ch_script); fflush(stdout); _exit(3); }
static int nf_n; static void nf_ck(void *u, void *t) { if (u != (void *)0xb3b1b20 || !t) { printf("NOTIF folle %p %p\n", u, t); bad_args++; } nf_n++; } static void nf_ob(void *u, void *t) { if (u != (void *)0xc71fcf0 || !t) { printf("OBJECTIF fou\n"); bad_args++; } nf_n++; }
static void cam_set(void) { float yaw = .6f; for (int k = 0; k < 2; k++) { float *m = (float *)(0xe0c8350ull + (u64)k * 0x730); memset(m, 0, 0x730); V3 F = { cosf(yaw), sinf(yaw), -.1f }; F = vnorm(F); V3 R = vnorm((V3){ F.y, -F.x, 0 }), U = { R.y * F.z - R.z * F.y, R.z * F.x - R.x * F.z, R.x * F.y - R.y * F.x }; V3 M[4] = { R, U, { -F.x, -F.y, -F.z }, { -3.f, -2.f, 12.f } }; for (int i = 0; i < 4; i++) memcpy(m + 0x30 + i * 4, &M[i], 12); m[0x20] = 1.4f; m[0x25] = 1.4f * 16.f / 9.f; } }
static void repop(void) { for (int t = 0; t < 2; t++) for (int i = 0; i < (t ? 24 : 16); i++) if (!(t ? PFL : VFL)[i] || i < 2) mk(t, i, t ? D_MODEL[i].k : D_VEH[i].k, (V3){ (float)(i * 3 % 32), (float)(i * 7 % 32), 10.f }); }
/* petit catalogue de pieces : 3 peintures + 2 pieces */
static u8 cat[0x4000]; static void mkcat(void)
{
    static u32 ti[8], tv[4]; static u8 tb[3][0x20]; u8 *b = cat; *(u8 **)CAT_BASE = b; static u32 ids[6];
    for (int i = 0; i < 6; i++) { u8 *d = b + 0x100 + i * 0x200, *q = d + 0x100, *p2 = d + 0x140; ti[i] = (u32)(d - b); ids[i] = 10 + (u32)i; *(u64 *)d = 0xa515b30; *(u32 *)(d + 0x1c) = ids[i]; d[0x19] = 1; *(u8 **)(d + 0x10) = q; *(u32 *)(q + 0xc) = i < 3 ? D_PCAT[0] : D_VCAT[94 + i].h; static u8 *pl[6][1]; pl[i][0] = p2; *(u8 ***)(d + 0x30) = pl[i]; *(u8 **)(p2 + 0x10) = p2 + 0x20; *(u64 *)(p2 + 0x20) = 0xa514238; *(u32 *)(p2 + 0x30) = 500 + (u32)i; }
    *(u8 **)0xd065280 = tb[0]; *(u32 *)(tb[0] + 0x14) = 6; *(u32 **)(tb[0] + 0x18) = ti;
    static u32 tc[3]; for (int i = 0; i < 3; i++) { u8 *d = b + 0x2000 + i * 0x100; tc[i] = (u32)(d - b); *(u64 *)d = 0xa515be0; *(u32 *)(d + 0x1c) = 500 + (u32)i; *(u8 **)(d + 0x10) = d + 0x40; d[0x54] = (u8)(i * 90); d[0x55] = 200; } *(u8 **)0xd065210 = tb[1]; *(u32 *)(tb[1] + 0x14) = 3; *(u32 **)(tb[1] + 0x18) = tc;
    u8 *d = b + 0x3000; tv[0] = 0x3000; *(u64 *)d = 0xa516330; d[0x19] = 1; *(u8 **)(d + 0x10) = d + 0x40; *(u32 *)(d + 0x60) = 6; *(u32 **)(d + 0x68) = ids; *(u8 **)0xd065208 = tb[2]; *(u32 *)(tb[2] + 0x14) = 1; *(u32 **)(tb[2] + 0x18) = tv; *(u64 *)(d + 0x28) = D_VEH[0].k;
    static u8 T[0x20], slot[24], itm[4 * 32]; *(u32 *)T = 1; *(u8 **)(T + 8) = slot; *(u32 *)slot = 0x55; *(u64 *)(slot + 16) = (u64)itm; *(u32 *)(slot + 0xc) = 4; for (int i = 0; i < 4; i++) *(u32 *)(itm + i * 32) = i < 2 ? D_OUTF[i * 9].h : 77u + (u32)i; *(u8 **)0xb50c730 = T;
    static u8 bl[0x200]; *(float *)(bl + 0xd0) = 300; *(float *)(bl + 0xd4) = 400; *(u8 **)0xb392958 = bl; static u8 rel[0x400]; *(u8 **)0xc71f340 = rel;
}
/* fausse garde-robe : NW pieces, groupes de 16, etiquettes genre et variantes */
#define NW 9000
static u8 *wit, *wgr; static u8 *f_wdef(u64 t, u32 h) { (void)t; u32 i = h ^ 0x5a000000u; if (h == 0x187c3314) i = 5; return i < NW && (!fuzz || rr() % 50) ? wit + i * 0x58 : 0; }
static int f_coll(u8 *r) { *(u64 *)r = 0xabc; *(u32 *)(r + 8) = 3; return !(fuzz && rr() % 6 == 0); }
static u32 *fl_ref; static u8 *mkwear(void)
{
    wit = calloc(NW, 0x58); wgr = malloc((NW / 16 + 1) * 0xd0); memset(wgr, 0x80, (NW / 16 + 1) * 0xd0);
    static u32 gv[4] = { WD_MALE, WD_FEMALE, 0x5c0bdd1f, 0x69bf94f9 }, wd1[1] = { 0x008cbe03 }; static u8 vr[4 * 0xb8]; for (int i = 0; i < 4; i++) *(u32 *)(vr + i * 0xb8) = D_WWORD[i * 7].h;
    for (u32 i = 0; i < NW; i++) {
        u8 *d = wit + i * 0x58, *tg = calloc(3, 0x18); int c = i < 1200 ? 9 : i < 1900 ? 60 : (int)(i % 515); if (i >= 7000) *(u32 *)(d + 0x18) = D_BSCAT[i % 39]; else *(u32 *)(d + 0x18) = D_WCAT[c].h;
        *(u32 *)tg = 0x3a57a0fc; *(u32 *)(tg + 0xc) = 1 + (i % 7 == 0); *(void **)(tg + 0x10) = &gv[i % 3]; *(u32 *)(tg + 0x18) = 0xfa177698; *(u32 *)(tg + 0x24) = 1; *(void **)(tg + 0x28) = &gv[i & 1]; *(u32 *)(tg + 0x30) = 0xa9473ab4; *(u32 *)(tg + 0x3c) = 1; *(void **)(tg + 0x40) = wd1;
        if (i % 3 == 1) { *(u32 *)(d + 4) = (i - 1) ^ 0x5a000000u; } else { *(void **)(d + 0x30) = tg; *(u16 *)(d + 0x38) = 3; }
        if (i % 2) { *(void **)(d + 0x10) = vr; *(u32 *)(d + 0xc) = 4; }
        u8 *g = wgr + i / 16 * 0xd0; g[i % 16] = 0x11; *(u32 *)(g + i % 16 * 12 + 0x10) = i ^ 0x5a000000u; *(u32 *)(g + i % 16 * 12 + 0x14) = i;
    }
    *(u8 **)0xe95fb18 = wit; *(u8 **)0xe95fb28 = wgr; *(u32 *)0xe95fb20 = NW / 16 + 1; patch(0x82deb0, f_wdef); patch(0x60383b0, f_coll);
    static u8 ex[2 * 0x28]; *(u32 *)ex = D_WCAT[60].h; ex[0x20] = 1; *(u8 **)0xe95fc38 = ex; *(u16 *)0xe95fc40 = 2; w_np = 40; for (int i = 0; i < 40; i++) w_ped[i][0] = (u32)(1100 + i * 190) ^ 0x5a000000u;
    static u8 T[0x200], e[2 * 0x30], pp[2 * 0x18]; static u32 l[2] = { 1, 2 }; *(u8 **)0xe0edb10 = T; *(u8 **)(T + 0x110) = e; *(u16 *)(T + 0x118) = 2; for (int i = 0; i < 2; i++) { *(u32 *)(e + i * 0x30) = 0x5a000000u + (u32)i; *(u8 **)(e + i * 0x30 + 0x10) = pp; *(u16 *)(e + i * 0x30 + 0x18) = 2; } *(u32 *)pp = 0x1e32a1bb; *(u16 *)(pp + 0x10) = 1; *(u32 **)(pp + 8) = &l[0]; *(u32 *)(pp + 0x18) = 0x73186832; *(u16 *)(pp + 0x28) = 1; *(u32 **)(pp + 0x20) = &l[1];
    /* icones carte */
    static u8 P[0x10], bl[40 * 0x180]; *(u8 **)P = bl; *(u32 *)(P + 8) = 0x180; *(u32 *)(P + 0xc) = 40; *(u8 **)0xeb69488 = P; for (int i = 0; i < 40; i += 2) { u8 *b = bl + i * 0x180; *(u32 *)(b + 0x100) = i % 4 ? 0x525cc367 : 0x1234; *(u32 *)(b + 0x88) = i % 6 ? 0x7af2a916 : 0xd5287ecc; *(float *)(b + 0xd0) = (float)(i * 3 % 32); *(float *)(b + 0xd4) = (float)(i * 7 % 32); *(float *)(b + 0xd8) = 10.f; }
    /* plans d'eau : une case sur deux a 1 a 3 plans */
    static u8 WW[0x138 + 0xff0 * 12]; wq_t *Q = calloc(0x1c30, sizeof *Q); *(wq_t **)WW = Q; *(u16 *)(WW + 8) = 0x1c30; wcell *C = (wcell *)(WW + 0x138); int q = 0; for (int i = 0; i < 0xff0; i++) if (i % 3 && q < 0x1c00) { C[i].n = (i16)(1 + i % 3); C[i].first = (u16)q; for (int j = 0; j < C[i].n; j++, q++) { Q[q].key = (u64)q * 77; Q[q].h = i % 5 ? .3f : i % 10 ? 2.f : 12.f; } } *(u8 **)0xc54ef98 = WW;
    fl_ref = malloc(sizeof WW + 0x1c30 * 0x28); memcpy(fl_ref, WW, sizeof WW); memcpy((u8 *)fl_ref + sizeof WW, Q, 0x1c30 * 0x28); return WW;
}
static int fl_same(void) { u8 *W = *(u8 **)0xc54ef98; size_t z = 0x138 + 0xff0 * 12; return !memcmp(fl_ref, W, z) && !memcmp((u8 *)fl_ref + z, *(u8 **)W, 0x1c30 * 0x28); }
static u8 *f_doors(void) { static u8 d[0x40], l[4 * 0xc0]; *(int *)(d + 0x24) = 4; *(u8 **)(d + 0x30) = l; return d; }
static u8 *f_parts(void) { static u8 v[0x400], w[2][0x20]; static u8 *l[2]; *(u32 *)(v + 0x304) = 2; *(u8 ***)(v + 0x308) = l; for (int i = 0; i < 2; i++) { l[i] = w[i]; *(u8 **)(w[i] + 0x10) = cat + 0x100 + (2 + i) * 0x200 + 0x100; *(u32 *)(w[i] + 0x1c) = 12 + (u32)i; } return v; }
static u8 prof_o[0x800]; static u8 *prof_get(u8 *q) { (void)q; return prof_o; }
static void world(void)
{
    u8 *g = mmap((void *)0x400000, 0xec00000, 7, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0); if (g != (u8 *)0x400000) { perror("mmap"); exit(2); }
    memset(g, 0xcc, 0xa000000 - 0x400000);
    for (int i = 0; i < NNAT; i++) natpatch(i);
    patch(E_H2E, f_h2e); patch(E_E2H, f_e2h); patch(0x68bdb0, f_wheels); patch(0xa5a6c0, f_comp); patch(0x2ec0430, f_ofreq); patch(0x57a8970, f_mkped); patch(0x71dd370, f_vreq);
    static const u32 Z[] = { 0x4029d0, 0x411310, 0xa9cb50, 0x2b626b0, 0x1edcdb0, 0x3d1dc90 }; for (int i = 0; i < NEL(Z); i++) patch(Z[i], f_z);
    static const u32 O[] = { 0x1c32910, 0x1d07e80, 0x2312970, 0x23cd9a0, 0x24d4ff0, 0x2cca6b0, 0x2eee7d0, 0x3e19ea0, 0x7a4ca0, 0x1edc2b0 }; for (int i = 0; i < NEL(O); i++) if (O[i] != 0x2cca6b0) patch(O[i], f_0);
    patch(0x1edff60, f_ivc); patch(0x1eddb30, f_ivb); patch(0x24d8e20, f_iva); patch(0x5ac4210, f_ivt); patch(0x24d84b0, f_ivq); patch(0x5ac4680, f_ivp); patch(0x22c3c60, f_ivs);
    patch(0x2cca6b0, f_vdel); patch(0x2cd2150, f_pdel); patch(0x401050, f_lk); patch(0x401000, f_ulk); patch(0x422430, f_lay); { static u32 PL[8]; PL[3] = 2000; PL[4] = 900; *(u32 **)0xdc27100 = PL; } patch(0x411310, f_doors); patch(0xa9cb50, f_parts); mkcat(); mkwear();
    static void *prof_vt[16], *prof_q[1], *prof_p[2]; prof_vt[10] = prof_get; prof_q[0] = prof_vt; prof_p[1] = prof_q; *(void **)0xeb6f510 = prof_p; prof_o[0x3d4] = 1;
    arena = mmap(0, 0x4000000, 3, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    vehs = mmap(0, sizeof(ent) * NV_, 3, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); peds = mmap(0, sizeof(ent) * NP_, 3, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); objs = mmap(0, 0x4000, 3, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); models = calloc(110, 0x400);
    for (int t = 0; t < 2; t++) { u8 *p = calloc(1, 0x100); int n = t ? NP_ : NV_; *(u8 **)p = t ? peds[0].b : vehs[0].b; *(u32 *)(p + 8) = sizeof(ent); *(u32 *)(p + 0xc) = (u32)n; u32 *fl = calloc((size_t)n, 4); for (int i = 0; i < n; i++) fl[i] = 0; *(u32 **)(p + 0x20) = fl; *(u8 **)(t ? G_PEDP : G_VEHP) = p; if (t) PFL = fl; else VFL = fl; }
    repop(); cam_set(); { static const u32 N[] = { 0x5712040, 0x5712480, 0x5712b80, 0x5712bc0, 0x5711c60, 0x5711eb0 }; for (int i = 0; i < NEL(N); i++) patch(N[i], nf_ck); patch(0x367a5c0, nf_ob); *(u64 *)0xb3b1b18 = 0xb3b1b20; G8(0xb3a9500) = 1; *(u64 *)0xc71fce0 = 0xc71fcf0; static u8 dd[0x20000]; *(u8 **)0xb4f6398 = dd; G32(0xeab6fe8) = 0; G32(0xc74abe0) = G32(0xc74abe0 + 0x7d08) = 0; G32(0xc752cf0) = G32(0xc752cf0 + 0x410) = 0; }
    *(u8 **)G_PL = peds[0].b; GF(0xdc26980) = .6f; GF(0xdc26984) = .7f; GF(0xdc26988) = -.38f; G32(0xe0ec6e0) = 14; G32(0xe0ec6e4) = 30;
    G32(0xe961804) = 0;
}
static u8 seen[PG_N][2600]; static int opn; static int pads; static u32 pbtn; static int fpad(int h, void *d) { (void)h; u8 *p = d; memset(p, 0, 120); *(u32 *)p = pbtn; p[4] = p[5] = p[6] = p[7] = 128; p[8] = (u8)f_l2; if (fuzz) { p[8] = (u8)rr(); p[9] = (u8)rr(); p[4] = (u8)rr(); } pads++; return 0; }
static u8 pdat[128]; static u64 tmax, tsum, tn; 
static u64 cyc(void) { unsigned a, d; __asm__ volatile("rdtsc" : "=a"(a), "=d"(d)); return (u64)d << 32 | a; }
static void frame(u32 b) { dl_frame(); pbtn = b; ch_pad(0, pdat); T0 += 16667; u64 t = cyc(); ch_script(0); t = cyc() - t; tsum += t; tn++; if (t > tmax) tmax = t; }
static int xn(int g) { return g == 0 ? 14 : g == 2 ? 9 : 3; } static int xv[3][16]; static const char *const XO[] = { "a", "b", "c" };
static int xg(int g, int i, u8 *it) { it[0] = (u8)(i % 7); *(int *)(it + 4) = i; *(const char **)(it + 8) = "Externe"; *(int **)(it + 0x10) = i % 7 ? &xv[g][i] : 0; *(int *)(it + 0x1c) = 2; *(int *)(it + 0x20) = 1; if (i % 7 == 4) *(const void **)(it + 0x28) = XO; return 1; }
static volatile int emr, emp; static const char *emn(int i) { if (i < 0 || i >= 118) { printf("EMOTE hors liste %d\n", i); bad_args++; } return "Danse"; }
static char hsm[64]; static int hsown; static const char *hsg(int i, int *p, int *o) { if (i < 0 || i >= 13) { printf("MAISON hors liste %d\n", i); bad_args++; } *p = 12000 * (i + 1); *o = hsown >> i & 1; return "Maison"; }
static const float *hspos(int i) { static const float P[13][3] = { { -1001.5f, 1070.5f, 6.1f }, { -778.7f, 1470.7f, 4.f }, { -6661.f, -263.7f, 5.7f } }; return i >= 0 && i < 13 ? P[i] : 0; }
static void hsd(int i, int w) { if (i < 0 || i >= 13 || w < 1 || w > 3) { printf("MAISON action %d %d\n", i, w); bad_args++; } if (w == 1) hsown |= 1 << i; if (w == 3) hsown &= ~(1 << i); strcpy(hsm, w == 1 ? "HOMESTEAD - achetee 12000" : w == 2 ? "HOMESTEAD - Star Island" : "HOMESTEAD - vendue"); } static const char *hst(void) { return hsm; }
static i64 bk = 50000; static i64 bankf(i64 d) { if (d < 0 && bk + d < 0) return -2; return bk += d; }
extern const char *PGNAME[];
static void chkview(void) { const ch_viewd *v = ch_view(); if (!v->open) return; for (int i = 0; i < v->n; i++) { const ch_item *it = &((const ch_item *)v->it)[i]; volatile size_t l = strlen(it->label) + strlen(it->hint); (void)l; if (it->type == KI_LIST) { if (!it->opts && i >= v->top && i < v->top + VIS && v->cat_name) { static int k; if (k++ < 20) printf("LISTE sans options : %s page %d\n", it->label, g_st[g_sp].pg); } if (it->opts && it->val) for (int k = it->min; k <= it->max; k++) { if (!it->opts[k]) { printf("OPTION vide %s %d\n", it->label, k); bad_args++; } else l = strlen(it->opts[k]); } } } if (v->n && (v->sel < v->top || v->sel >= v->top + VIS || v->sel >= v->n)) { printf("SELECTION hors ecran page %d sel %d top %d n %d\n", g_st[g_sp].pg, v->sel, v->top, v->n); bad_args++; } }
#ifdef KRM_LUA
#include "lua_t.inc"
#endif
/* « Mon double » : un faux joueur court, tourne, saute, tire ; les doubles obeissent aux taches avec inertie */
static void walk(float dt)
{
    for (int j = 2; j < NP_; j++) if (PFL[j]) {
        u8 *e = peds[j].b; V3 q = epos(e), g = vsub(sk[j].to, q); g.z = 0; float l = vlen(g), v = 0, *w = (float *)(e + 0x700), hz = 0;
        if (sk[j].k == 1 || sk[j].k == 3) { float b = sk[j].b; v = b <= 1.f ? .6f + 1.1f * b : b <= 2.f ? 1.7f + 2.3f * (b - 1.f) : 4.f + 3.f * (b - 2.f); if (b <= 0.f) v = 0; v *= sk[j].r > 0 ? sk[j].r : 1.f; if (l < .3f) v = 0; }
        V3 f = efwd(e); float a = f_atan2(f.y, f.x); if (sk[j].k == 4) v = w[3]; else if (v > 0) { float t = ec_turn(f_atan2(g.y, g.x) - a), m = 7.f * dt; a += t > m ? m : t < -m ? -m : t; } else if (sk[j].k == 2) { float t = ec_turn(sk[j].hd - head_of(f)), m = 5.f * dt; a += t > m ? m : t < -m ? -m : t; }
        f = (V3){ f_cos(a), f_sin(a), 0 }; float sp = w[3] + f_clamp(v - w[3], -9.f * dt, 7.f * dt); w[3] = sp; (void)hz; if (w[2] != 0) { q.x += w[0] * dt; q.y += w[1] * dt; q.z += w[2] * dt; w[0] = w[1] = w[2] = 0; } else { q.x += f.x * sp * dt; q.y += f.y * sp * dt; if (q.z > 10.f) q.z = q.z - 9.f * dt < 10.f ? 10.f : q.z - 9.f * dt; }
        *(V3 *)(e + 0x70) = q; *(V3 *)(e + 0x50) = f;
    }
}
#define CE0(c) do { if (!(c)) { er++; puts("eteint au depart FAUX"); } } while (0)
static int echo_test(int show)
{
    int er = 0; ec_sim = 1; CE0(!f_ec); f_ec = 1; in_car = 0; S.open = 0; w_hand = 0x12345678u; f_l2 = 0; for (int i = 2; i < NP_; i++) { PFL[i] = 0; *(u8 **)(peds[i].b + 0x20) = 0; } for (int i = 0; i < NP_; i++) sk[i].r = 1.f;
#define CE(c, ...) do { int o_ = !!(c); er += !o_; printf(__VA_ARGS__); printf(" %s\n", o_ ? "ok" : "FAUX"); } while (0)
#define FR(b) do { walk(.016667f); frame(b); } while (0)
    static const struct { float t, v, w; int sh, j; } SC[] = { { 1.5f, 1.4f, 0, 0, 0 }, { 2.f, 3.6f, .9f, 0, 0 }, { 2.f, 6.6f, 0, 0, 0 }, { .6f, 6.6f, 0, 0, 1 }, { 1.2f, 0, 0, 1, 0 }, { 1.2f, 3.6f, -2.6f, 0, 0 }, { 1.5f, 6.6f, .4f, 0, 0 } };
    V3 p = { 100, 100, 10 }; float a = .3f; *(V3 *)(peds[0].b + 0x70) = p; for (int i = 0; i < 30; i++) FR(0); int sho = 0;
    for (int k = 0; k < NEL(SC); k++) for (float t = 0; t < SC[k].t; t += .016667f) { a += SC[k].w * .016667f; p.x += f_cos(a) * SC[k].v * .016667f; p.y += f_sin(a) * SC[k].v * .016667f; *(V3 *)(peds[0].b + 0x70) = p; *(V3 *)(peds[0].b + 0x50) = (V3){ f_cos(a), f_sin(a), 0 }; me_j = SC[k].j; me_sh = SC[k].sh && (int)(t * 60) % 20 < 3; sho += SC[k].sh && (int)(t * 60) % 20 == 0; FR(0); }
    me_j = me_sh = 0; int ok_ = 0, mp0 = made_p; for (int i = 0; i < 120; i++) FR(0x80); CE(!ec[0].st, "Gauche tenue : plus rien"); FR(0); a_ec(0);
    CE(ec[0].st, "menu : double demande (%d releves, %d tirs notes sur %d)", ec[0].n, ec[0].nt, sho); FR(0);
    p.x -= 40; p.y += 60; *(V3 *)(peds[0].b + 0x70) = p; for (int i = 0; i < 400 && ec[0].st != 4; i++) FR(0); CE(ec[0].st == 4 && made_p == mp0 + 1, "double la, etat %d, tenue %s", ec[0].st, wd_open ? "PAS RENDUE" : "rendue"); if (ec[0].st != 4) return 1;
    int j = (int)((ent *)he(ec[0].h) - peds); float mx = 0, sum = 0; int nf_ = 0, sn = 0; memset(sk_n, 0, sizeof sk_n); V3 last = epos(peds[j].b); int lo0 = ec[0].loops;
    for (int i = 0; i < 60 * 60 && ec[0].loops < lo0 + 3; i++) { FR(0); V3 q = epos(peds[j].b); if (dist(q, last) > 1.f) { sn++; if (show) printf("recale a %.2f s\n", ec[0].clk * 1e-6f); } last = q; float d = dist(q, ec_at(0, (float)ec[0].clk / (float)EC_DT)); if (ec[0].clk > 200000) { if (d > mx) mx = d; sum += d; nf_++; } if (show && i % 15 == 0) printf("%.2f s ecart %.2f m vitesse %.1f tache %d allure %.2f alpha %d\n", ec[0].clk * 1e-6f, d, ((float *)(peds[j].b + 0x700))[3], sk[j].k, sk[j].b, sk[j].al); }
    CE(nf_ && sum / nf_ < 1.2f && mx < 3.5f, "trajet refait 3 fois : ecart moyen %.2f m, max %.2f m", sum / (nf_ ? nf_ : 1), mx); CE(sn == 3, "recalages %d (3 retours au depart attendus)", sn);
    CE(nf_ < 60 * 45, "duree de 3 boucles : %.1f s pour %.1f s notees", nf_ / 60.f, 3 * (ec[0].n - 1) * .05f);
    CE(sk_n[6] == 3 * ec[0].nt, "tirs refaits %d", sk_n[6]); CE(sk_n[4] == 3, "sauts refaits %d", sk_n[4]); CE(sk_n[1] < nf_ / 8, "ordres de marche %d en %d images", sk_n[1], nf_);
    for (int m = 0; m < 3; m++) { for (int i = 0; i < 200; i++) { p.x += .06f; *(V3 *)(peds[0].b + 0x70) = p; FR(0); } u64 old = ec[0].born; a_ec(0); FR(0); for (int i = 0; i < 400; i++) FR(0); int n = 0; for (int i = 0; i < EC_N; i++) n += ec[i].st == 4; CE(n == (m == 0 ? 2 : 3), "encore un double : %d", n); if (m == 2) CE(old != ec[0].born, "le plus ancien est parti"); }
    int w = 0; for (int i = 2; i < NP_; i++) w += PFL[i] != 0; CE(w == 3, "personnages dans le monde %d", w);
    a_ecoff(0); FR(0); w = 0; for (int i = 2; i < NP_; i++) w += PFL[i] != 0; for (int i = 0; i < EC_N; i++) ok_ += ec[i].st; CE(!w && !ok_, "Les faire partir : reste %d", w); for (int i = 0; i < 200; i++) FR(0); CE(!pm.st && ec_cur < 0, "rien en attente");
    c_ecloop = 1; for (int i = 0; i < 200; i++) { p.x += .06f; *(V3 *)(peds[0].b + 0x70) = p; FR(0); } a_ec(0); FR(0); for (int i = 0; i < 1100; i++) FR(0); CE(!ec[0].st, "1 fois : il s'en va tout seul"); c_ecloop = 0;
    { u32 g = 0; pbtn = 0x80; S.open = 1; g = S.open; S.open = 0; (void)g; } u32 out_; memset(pdat, 0, sizeof pdat); for (int i = 0; i < 10; i++) FR(0x80); ch_pad(0, pdat); __builtin_memcpy(&out_, pdat, 4); CE(out_ & 0x80, "Gauche courte : passe au jeu"); for (int i = 0; i < 120; i++) FR(0x80); ch_pad(0, pdat); __builtin_memcpy(&out_, pdat, 4); CE(out_ & 0x80, "Gauche longue : passe au jeu"); FR(0); a_ec(0); for (int i = 0; i < 200; i++) FR(0); f_ec = 0; FR(0); w = 0; for (int i = 2; i < NP_; i++) w += PFL[i] != 0; CE(!w, "eteindre : tout le monde part, reste %d", w);
    a_wset(-1); c_stars = 4; int h0 = 0; for (int i = 0; i < NNAT; i++) if (NAT[i].a == 0x6fb9f60) h0 = i; (void)h0; CE(wl_lvl == 0, "etoiles 0"); a_wset(-1); CE(wl_lvl == 4, "etoiles demandees %d", wl_lvl);
    hsown = 0; hsm[0] = 0; gnd = 1; home_do(0, 2); for (int i = 0; i < 400 && tp.st; i++) frame(0); { V3 h = epos(peds[0].b); CE(!tp.st && f_abs(h.x + 1001.5f) < 1.f && f_abs(h.y - 1070.5f) < 1.f, "Y aller, maison pas achetee : %.0f %.0f %.1f", h.x, h.y, h.z); }
    hsown = 1; home_do(0, 3); CE(hsown == 1, "Vendre une fois : rien (%s)", g_note); home_do(0, 3); CE(hsown == 0, "Vendre deux fois : vendue"); hsown = 1; home_do(0, 3); T0 += 5000000; frame(0); home_do(0, 3); CE(hsown == 1, "Vendre, puis 5 s apres : encore demande"); home_do(1, 1); CE(hsown == 3, "Acheter marche toujours");
    printf("double : %d erreurs, %d mauvais appels, tenues ouvertes %d\n", er, bad_args, wd_open); return er || bad_args;
}
static float tst_org[32][2];
#include "t_esp.inc"
#include "t_weap.inc"
#include "t_fr.inc"
int main(int ac, char **av)
{
    setvbuf(stdout, 0, _IOLBF, 0); static u8 st[65536]; stack_t ss = { .ss_sp = st, .ss_size = sizeof st }; sigaltstack(&ss, 0); struct sigaction sa = { 0 }; sa.sa_sigaction = crash; sa.sa_flags = SA_SIGINFO | SA_ONSTACK; sigaction(SIGSEGV, &sa, 0); sigaction(SIGTRAP, &sa, 0); sigaction(SIGILL, &sa, 0); sigaction(SIGBUS, &sa, 0); sigaction(SIGFPE, &sa, 0);
    world(); static int nf, ns = 1; S.now = fake_now; S.real_pad = fpad; S.nc_flag = &nf; S.nc_speed = &ns; S.ext_n = xn; S.ext_get = xg; S.bank = bankf; S.em_n = 118; S.em_name = emn; S.em_req = &emr; S.em_play = &emp; S.hs_n = 13; S.hs_get = hsg; S.hs_do = hsd; S.hs_note = hst; S.hs_pos = hspos; S.epoch = 1782000000;
    int mode = ac > 1 ? atoi(av[1]) : 0; rs = ac > 2 ? (u32)atoi(av[2]) : 12345; int N = ac > 3 ? atoi(av[3]) : 200000;
    for (int i = 0; i < 20; i++) frame(0);
#ifdef KRM_LUA
    if (mode == 5) return lua_test();
#endif
    if (mode == 3) {                                      /* argent : chaque montant, liquide et banque */
        static u8 PT[0x20 * 3]; u8 *T = *(u8 **)0xe0edb10; *(u32 *)(PT + 0x20) = 0x96f2de61u; *(u8 **)(T + 0xb0) = PT; *(u16 *)(T + 0xb8) = 3; int er = 0;
        for (int k = 0; k < 4; k++) for (int i = 0; i < 5; i++) { iv_bal[0] = 500000; iv_bal[1] = 100000; bk = 50000; c_cash = i; a_cash(k); for (int f = 0; f < 600; f++) frame(0);
            i64 want = k == 0 ? 500000ll + CASHV[i] : k == 1 ? (100000ll + CASHV[i] > 2000000 ? 2000000 : 100000ll + CASHV[i]) : k == 2 ? (CASHV[i] > 500000 ? 0 : 500000 - CASHV[i]) : CASHV[i] > 50000 ? 0 : 50000 - CASHV[i], got = k == 3 ? bk : iv_bal[k == 1]; int ok = got == want; er += !ok; printf("argent %d montant %d : %lld %s\n", k, CASHV[i], (long long)got, ok ? "ok" : "FAUX"); }
        printf("argent : %d erreurs, %d mauvais appels, appels %d %d %d %d\n", er, bad_args, iv_n[0], iv_n[1], iv_n[2], iv_n[3]); return er || bad_args;
    }
    if (mode == 4) {                                      /* nouveautes 0.7.1 */
        int er = 0; S.open = 0; in_car = 0; gnd = 1;
#define CK(c, ...) do { int o_ = !!(c); er += !o_; printf(__VA_ARGS__); printf(" %s\n", o_ ? "ok" : "FAUX"); } while (0)
        for (int i = 2; i < NP_; i++) { PFL[i] = 0; *(u8 **)(peds[i].b + 0x20) = 0; }
        for (int d = 0; d < 3; d++) {
            c_zdif = d; c_zspd = d; c_zn = 12 + 14 * d; f_zomb = 1; int f = 0; for (; f < 12000 && zb_n < c_zn; f++) frame(0); int n0 = zb_n; for (int i = 0; i < 400; i++) frame(0);
            CK(zb_n == c_zn && n0 == c_zn, "zombies difficulte %d : %d sur %d en %d images", d, zb_n, c_zn, f);
            int m = 0; for (int i = 2; i < NP_; i++) if (PFL[i] || *(u8 **)(peds[i].b + 0x20)) m++; CK(m == zb_n, "persos dans le monde %d", m);
            float lo = 1e9f, hi = 0; for (int i = 0; i < zb_n; i++) { float q = dist(epos(he(zb[i].h)), MP); if (q < lo) lo = q; if (q > hi) hi = q; } CK(lo > 19.f && hi < 37.f, "distance %.1f a %.1f m", lo, hi);
            u8 *z0 = he(zb[0].h); zdead[(ent *)z0 - peds] = 1; int b4 = del_p; for (int i = 0; i < 580; i++) frame(0); int a4 = del_p; for (int i = 0; i < 120; i++) frame(0); memset(zdead, 0, sizeof zdead); CK(a4 == b4 && del_p > b4, "mort retire apres 10 s");
            *(V3 *)(he(zb[1].h) + 0x70) = (V3){ 900, 900, 10 }; b4 = del_p; for (int i = 0; i < 60; i++) frame(0); CK(del_p == b4 + 1, "zombie loin retire");
            gd_mode = PM_GUARD; c_gn = 12; f_grand = 1; int g0 = gd_n; a_guard(PM_GUARD); if (d == 0) { for (int i = 0; i < 3000 && gd_q; i++) frame(0); for (int i = 0; i < 100; i++) frame(0); int df = 0; for (int i = 1; i < gd_n; i++) df += he(gd[i].h) && ekey(he(gd[i].h)) != ekey(he(gd[0].h)); CK(gd_n - g0 == 12 && df > 5, "12 gardes pendant les zombies : %d, visages differents %d", gd_n - g0, df); int k = gd_n; a_gdel1(0); CK(gd_n == k - 1, "renvoyer le dernier"); a_gdel(0); } else { gd_q = 0; for (int i = 0; i < 100; i++) frame(0); a_gdel(0); }
            a_zkill(0); for (int i = 0; i < 200; i++) frame(0); m = 0; for (int i = 2; i < NP_; i++) if (PFL[i]) m++; CK(!zb_n && !m && !pm.st, "tout disparait, reste %d", m);
        }
        gnd = 0; f_zomb = 1; c_zspd = 2; int p0 = made_p; for (int i = 0; i < 600; i++) frame(0); CK(made_p == p0, "sur l'eau : aucun zombie"); f_zomb = 0; frame(0); gnd = 1;
        { u32 *PL = *(u32 **)0xdc27100; PL[4] = 1700; f_zomb = 1; p0 = made_p; for (int i = 0; i < 600; i++) frame(0); CK(made_p == p0, "reserve du jeu pleine : aucun zombie"); f_zomb = 0; PL[4] = 900; frame(0); }
        /* faim et soif : 60 images par seconde */
        f_hung = 1; c_hmin = 5; c_tmin = 10; spr_n = 0; for (int i = 0; i < 60 * 150; i++) frame(0); CK(hg_food > .49f && hg_food < .51f && hg_drink > .74f && hg_drink < .76f, "2 min 30 : faim %.3f soif %.3f", hg_food, hg_drink); CK(spr_n >= 60 * 150 * 7, "jauges dessinees");
        item_h[0] = 0x9323dac4; item_on = 1; for (int i = 0; i < 60; i++) frame(0); item_on = 0; for (int i = 0; i < 10; i++) frame(0); CK(hg_food > .88f && hg_food < .91f, "manger : %.3f", hg_food);
        item_h[0] = 0; item_h[1] = 0x9a004546; item_on = 1; for (int i = 0; i < 60; i++) frame(0); item_on = 0; for (int i = 0; i < 10; i++) frame(0); CK(hg_drink > .99f && hg_food < .9f, "boire : %.3f", hg_drink);
        hg_food = 0; hp_now = 180; for (int i = 0; i < 60 * 5; i++) frame(0); CK(hp_now <= 164 && hp_now >= 156, "5 s sans manger : vie %d", hp_now); f_god = 1; int h0 = hp_now; for (int i = 0; i < 300; i++) frame(0); CK(hp_now == h0, "invincible : vie %d", hp_now); f_god = 0;
        a_hfill(0); f_hung = 0; hp_now = 180; frame(0); spr_n = 0; for (int i = 0; i < 100; i++) frame(0); CK(!spr_n, "coupe : aucune jauge");
        /* remorque */
        repop(); lay_on = 1; in_car = 1; for (int i = 0; i < 3; i++) frame(0); a_tow(1); CK(tw.st && ((ent *)he(tw.t) - vehs == 5 || (ent *)he(tw.t) - vehs == 6), "remorque choisie %d", tw.st ? (int)((ent *)he(tw.t) - vehs) : -1); for (int i = 0; i < 30; i++) frame(0); CK(tr_at && !tw.st, "accrochee"); a_tow(0); CK(!tr_at, "decrochee"); tr_ok = 0; a_tow(1); for (int i = 0; i < 30; i++) frame(0); CK(!strncmp(g_note, "Cette remorque", 14), "refus : %s", g_note); tr_ok = 1; lay_on = 0;
        a_tow(1); CK(!tw.st, "aucune remorque autour : %s", g_note);
        w_hand = 0xa2719263u; a_wput(0); CK(!dropw, "mains nues"); w_hand = 0x12345678u; a_wput(0); CK(dropw == 1, "arme posee");
        iv_bal[0] = 500000; f_lockc = 1; for (int i = 0; i < 70; i++) frame(0); iv_bal[0] -= 150000; for (int i = 0; i < 200; i++) frame(0); CK(iv_bal[0] == 500000, "liquide bloque : %lld", (long long)iv_bal[0]); iv_bal[0] += 777; for (int i = 0; i < 70; i++) frame(0); iv_bal[0] -= 100; for (int i = 0; i < 130; i++) frame(0); CK(iv_bal[0] == 500777, "gain garde : %lld", (long long)iv_bal[0]); f_lockc = 0;
        printf("nouveautes : %d erreurs, %d mauvais appels\n", er, bad_args); return er || bad_args;
    }
    if (mode == 7) return esp_test();
    if (mode == 8) return weap_test();
    if (mode == 9) return fr_test();
    if (mode == 6) return echo_test(ac > 2 ? atoi(av[2]) : 0);
    if (mode == 2) {                                      /* L2 : ralenti seulement si demande, arme en main, hors noclip */
        int er = 0; in_car = 0;
#define T2(nom, attendu) do { f_l2 = 255; for (int i = 0; i < 40; i++) frame(0); float a = ts_now; f_l2 = 0; for (int i = 0; i < 40; i++) frame(0); int ok = a > (attendu) - .01f && a < (attendu) + .01f; er += !ok; printf("%s : L2 = %.2f, relache = %.2f %s\n", nom, a, ts_now, ok ? "ok" : "FAUX"); } while (0)
        S.open = 0; T2("depart, mains nues", 1.f); w_hand = 0x12345678u; T2("depart, arme", 1.f);
        f_slowaim = 1; T2("ligne allumee, arme", .4f); nf = 1; f_nc = 1; T2("ligne allumee, arme, noclip", 1.f); nf = 0; f_nc = 0; w_hand = 0xa2719263u; T2("ligne allumee, mains nues", 1.f); w_hand = 0x12345678u;
        a_scene(3); T2("Hors du temps", .4f); a_scene(0); T2("Tout arreter, ligne allumee par moi avant", .4f);
        f_slowaim = 0; a_scene(3); T2("Hors du temps 2", .4f); a_scene(1); T2("puis Nuit de Paris", 1.f); a_scene(3); a_scene(0); T2("puis Tout arreter", 1.f);
        a_scene(5); a_scene(0); if (f_god || c_ff || f_multi || f_dash || f_wing || f_run || f_jump || f_slowjump) { er++; printf("reste allume apres Intouchable\n"); }
        printf("L2 : %d erreurs\n", er); return er != 0;
    }
    if (mode == 0) {                                      /* toutes les pages, toutes les lignes, a pied puis en voiture */
        int rows = 0, pgs = 0;
        static struct { int pg, arg; } Q[2400];
        for (in_car = 0; in_car < 2; in_car++) { int qn = 0; for (int c = 0; c < NCAT; c++) { Q[qn].pg = CATPAGE[c]; Q[qn++].arg = 0; } Q[qn].pg = 0; Q[qn++].arg = 0;
          for (int q = 0; q < qn; q++) { int pg = Q[q].pg, arg = Q[q].arg;
            g_sp = 0; frame(0); S.open = 1; g_cat = 0; go_page(pg, arg, "x"); int n = page_n(pg, arg); pgs++; f_nc = 0;
            for (int i = 0; i < n; i++) { row r; char bb[72]; row_of(pg, arg, i, &r, bb, 0); if (r.t == KI_PAGE && r.page >= 0) { int k = 0; for (; k < qn; k++) if (Q[k].pg == r.page && Q[k].arg == r.arg) break; if (k == qn && qn < 400) { Q[qn].pg = r.page; Q[qn++].arg = r.arg; } } }
            int step = n > 80 ? n / 40 : 1;
            for (int i = 0; i < n; i += step) { cur_pg = pg; cur_i = i; repop(); for (int d = 0; d < 3; d++) { g_st[1].pg = (i16)pg; g_st[1].arg = arg; g_sp = 1; g_st[1].sel = i; item_do(pg, arg, i, d == 0 ? 1 : d == 1 ? -1 : 0, 1); g_sp = 1; g_st[1].sel = i; for (int k = 0; k < 6; k++) { frame(0); chkview(); } if (d == 2) { row r; char b[72]; row_of(pg, arg, i, &r, b, 0); if (r.t == KI_TOGGLE && r.v) { for (int k = 0; k < 90; k++) frame(k & 8 ? 2 : 0x800); item_do(pg, arg, i, 0, 1); for (int k = 0; k < 60; k++) frame(0); } } } rows++; }
        } }
        printf("pages %d lignes %d\n", pgs, rows);
    } else {                                              /* singe : manette au hasard, valeurs de retour folles */
        fuzz = 1; static const u32 B[] = { 0x10, 0x20, 0x40, 0x80, 0x4000, 0x4000, 0x2000, 0x8000, 0x400, 0x800, 0x420, 0x40, 0x40, 2, 0x200, 0 };
        for (int i = 0; i < N; i++) { if (rr() % 400 == 0) in_car ^= 1; if (i % 50 == 0) repop(); if (i % 300 == 0) { gnd = rr() & 1; lay_on = rr() & 1; item_on = rr() & 1; tr_ok = rr() & 1; item_h[0] = rr() & 1 ? HITEM[rr() % 76] : rr(); hp_now = 180; } if (i % 700 == 0 && S.open && !no_player) { static const int PGS[] = { PG_WDG, PG_WDS, PG_WDL, PG_WDV, PG_BS, PG_PV, PG_WATER, PG_SET, PG_ZOMB, PG_HUNG, PG_LEO, PG_GUARD }; int g = PGS[rr() % 12], c = (int)(rr() % 515); if (g == PG_WDL) c = rr() % 2 ? 9 | (int)(rr() % 3) << 12 : (rr() % 2 ? 60 : c) | (int)(rr() % 4) << 12 | (int)(rr() % 4) << 16; else if (g != PG_WDS) c = 0; g_sp = 0; S.fps60 = rr() & 1; go_page(g, c, "x"); } if (rr() % 3000 == 0) { no_player ^= 1; *(u8 **)G_PL = no_player ? 0 : peds[0].b; } if (!S.open && rr() % 40 == 0) { frame(0); frame(0x420); } if (!S.open && rr() % 60 == 0) { int ic = in_car; in_car = 0; for (int q = 0; q < 40; q++) { *(float *)(peds[0].b + 0x70) += .1f; frame(0); } int l = 10 + (int)(rr() % 120); for (int q = 0; q < l; q++) frame(0x80); in_car = ic; } u32 b = B[rr() % NEL(B)]; int k = 1 + (int)(rr() % 4 ? 0 : rr() % 40); if (S.open && rr() % 12 == 0) { static const u8 AM[] = { 1, 1 }; (void)AM; int pg = (int)(rr() % PG_N), arg = 0; if (pg < PG_DYN || pg == PG_VCLS || pg == PG_OUTF || pg == PG_CUST) { g_sp = 0; go_page(pg, arg, "x"); int n = page_n(pg, arg); if (n) g_st[1].sel = (int)(rr() % (u32)n); lvl_fix(&g_st[1], 1); } } seen[g_st[g_sp].pg][g_st[g_sp].sel & 511] = 1; opn += S.open; cur_pg = g_st[g_sp].pg; cur_i = g_st[g_sp].sel; while (k--) frame(b); frame(0); if (i % 4 == 0) chkview(); }
    }
    int un = 0; if (mode == 0) for (int i = 0; i < NNAT; i++) if (!hits[i]) { un++; printf("jamais appele %#lx %s\n", NAT[i].a, NAT[i].n); }
    { int c = 0; for (int i = 0; i < PG_N; i++) for (int k = 0; k < 2600; k++) c += seen[i][k]; printf("lignes vues %d, menu ouvert %d fois\n", c, opn); }
    { S.open = 0; fuzz = 0; no_player = 0; *(u8 **)G_PL = peds[0].b; repop(); c_flood = 0; for (int i = 0; i < 400; i++) frame(0); if (!fl_same()) { printf("EAU pas remise comme avant\n"); bad_args++; } c_flood = 80; for (int i = 0; i < 5; i++) frame(0); printf("eau : %u plans etendus, %u cases remplies\n", ws_loc.nq, ws_loc.nc); if (fl_same()) bad_args++; c_flood = -1000; for (int i = 0; i < 5; i++) frame(0); if (!fl_same() || GF(0xe08b864) != -1000.f) { printf("EAU pas remise\n"); bad_args++; } if (wd_open) { printf("COLLECTIONS pas liberees %d\n", wd_open); bad_args++; } printf("tenues : %d poses, %d pieces portees\n", w_app, w_np); }
    printf("voitures creees %d supprimees %d, persos crees %d supprimes %d\n", made_v, del_v, made_p, del_p);
    printf("fini mode %d graine %s : %d erreurs, %d natifs jamais appeles, %llu images, moyenne %llu cycles, max %llu\n", mode, ac > 2 ? av[2] : "-", bad_args, un, (unsigned long long)tn, (unsigned long long)(tsum / tn), (unsigned long long)tmax);
    return bad_args != 0;
}
