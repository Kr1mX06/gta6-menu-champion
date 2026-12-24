/* ch_nat.h - appels natifs GTA VI PS5 01.002.001 : ctx {args*, ret*, argc}, cellules de 8 octets.
 * NC(adresse, args...) range chaque argument selon son type C (int/float/H/V3/pointeur) et compte les cellules tout seul :
 * plus de compte d'arguments ecrit a la main (premiere cause de plantage de l'ancien menu). */
#ifndef CH_NAT_H
#define CH_NAT_H
#include <stdint.h>
#include <stddef.h>
typedef uint8_t u8; typedef int8_t i8_; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int16_t i16; typedef int32_t i32; typedef int64_t i64;
typedef struct { u64 a, b; } H;                 /* poignee entite = 2 cellules */
typedef struct { float x, y, z; } V3;           /* Vector3 = 2 cellules (xy, z) */
#define INL static inline __attribute__((always_inline))
#define NOI __attribute__((noinline))

void *memset(void *d, int c, size_t n) { u8 *p = d; __asm__ volatile("rep stosb" : "+D"(p), "+c"(n) : "a"(c) : "memory"); return d; }
void *memcpy(void *d, const void *s, size_t n) { void *r = d; __asm__ volatile("rep movsb" : "+D"(d), "+S"(s), "+c"(n) : : "memory"); return r; }
int memcmp(const void *a, const void *b, size_t n) { const u8 *x = a, *y = b; for (; n--; x++, y++) if (*x != *y) return *x - *y; return 0; }

#define G8(a)  (*(volatile u8 *)(uintptr_t)(a))
#define G16(a) (*(volatile u16 *)(uintptr_t)(a))
#define G32(a) (*(volatile u32 *)(uintptr_t)(a))
#define GF(a)  (*(volatile float *)(uintptr_t)(a))
#define GP(a)  (*(u8 *volatile *)(uintptr_t)(a))
#define G64(a) (*(volatile u64 *)(uintptr_t)(a))

static u64 nA[24] __attribute__((aligned(32))), nR[8] __attribute__((aligned(32)));
static u32 nN;
INL void aI(i32 v) { nA[nN++] = (u32)v; }
INL void aU(u32 v) { nA[nN++] = v; }
INL void aQ(u64 v) { nA[nN++] = v; }
INL void aF(float f) { u32 u; __builtin_memcpy(&u, &f, 4); nA[nN++] = u; }
INL void aD(double f) { aF((float)f); }
INL void aH(H h) { nA[nN++] = h.a; nA[nN++] = h.b; }
INL void aV(V3 v) { u32 x, y, z; __builtin_memcpy(&x, &v.x, 4); __builtin_memcpy(&y, &v.y, 4); __builtin_memcpy(&z, &v.z, 4); nA[nN++] = x | (u64)y << 32; nA[nN++] = z; }
INL void aP(const void *p) { nA[nN++] = (u64)(uintptr_t)p; }
#define A1(x) _Generic((x), int: aI, unsigned: aU, unsigned long: aQ, unsigned long long: aQ, float: aF, double: aD, H: aH, V3: aV, default: aP)(x)
#define F0(...)
#define F1(x) A1(x);
#define F2(x, ...) A1(x); F1(__VA_ARGS__)
#define F3(x, ...) A1(x); F2(__VA_ARGS__)
#define F4(x, ...) A1(x); F3(__VA_ARGS__)
#define F5(x, ...) A1(x); F4(__VA_ARGS__)
#define F6(x, ...) A1(x); F5(__VA_ARGS__)
#define F7(x, ...) A1(x); F6(__VA_ARGS__)
#define F8(x, ...) A1(x); F7(__VA_ARGS__)
#define F9(x, ...) A1(x); F8(__VA_ARGS__)
#define F10(x, ...) A1(x); F9(__VA_ARGS__)
#define F11(x, ...) A1(x); F10(__VA_ARGS__)
#define F12(x, ...) A1(x); F11(__VA_ARGS__)
#define F13(x, ...) A1(x); F12(__VA_ARGS__)
#define F14(x, ...) A1(x); F13(__VA_ARGS__)
#define F15(x, ...) A1(x); F14(__VA_ARGS__)
#define F16(x, ...) A1(x); F15(__VA_ARGS__)
#define FN_(_0, _1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, _16, N, ...) N
#define FE_(...) FN_(_, ##__VA_ARGS__, F16, F15, F14, F13, F12, F11, F10, F9, F8, F7, F6, F5, F4, F3, F2, F1, F0)(__VA_ARGS__)
static NOI void ncx(u64 fn)
{
    struct { void *args, *ret; u32 argc, pad; u64 z[8]; } c;
    memset(&c, 0, sizeof c); memset(nR, 0, sizeof nR);
    for (u32 i = nN; i < 24; i++) nA[i] = 0;
    c.args = nA; c.ret = nR; c.argc = nN;
    ((void (*)(void *))(uintptr_t)fn)(&c);
}
#define NC(fn, ...) do { nN = 0; FE_(__VA_ARGS__) ncx(fn); } while (0)
INL i32 rI(void) { return (i32)(u32)nR[0]; }
INL int rB(void) { return (int)(nR[0] & 1); }
INL float rF(void) { float f; __builtin_memcpy(&f, nR, 4); return f; }
INL H rH(void) { return (H){ nR[0], nR[1] }; }
INL V3 rV(void) { V3 v; __builtin_memcpy(&v, nR, 12); return v; }
#define NI(fn, ...) ({ NC(fn, ##__VA_ARGS__); rI(); })
#define NB(fn, ...) ({ NC(fn, ##__VA_ARGS__); rB(); })
#define NF(fn, ...) ({ NC(fn, ##__VA_ARGS__); rF(); })
#define NH(fn, ...) ({ NC(fn, ##__VA_ARGS__); rH(); })
#define NV(fn, ...) ({ NC(fn, ##__VA_ARGS__); rV(); })

/* ---- natifs : adresses de la table de l'ancien menu (testees en jeu) ---- */
#define N_ME 0x707c1d0ull
#define N_PARTNER 0x707c390ull
#define N_COORDS 0x6f5d2e0ull
#define N_SETPOS 0x6f753e0ull        /* ent, pos, cap, 0,0,0 */
#define N_SETPOSN 0x6f69ae0ull       /* ent, pos, 1,1,1, 0f */
#define N_VEHIN 0x6eeeb50ull
#define N_LASTVEH 0x719f040ull
#define N_INTOVEH 0x6eed140ull
#define N_VEL 0x6f64340ull           /* GET_ENTITY_SPEED_VECTOR(ent, 0) : monde */
#define N_SETVEL 0x6f61490ull
#define N_SPEED 0x6f5c270ull
#define N_HAG 0x6f6cd60ull
#define N_INV 0x6f63a70ull
#define N_VIS 0x6f60110ull
#define N_FREEZE 0x6f641e0ull
#define N_GRAV 0x6f639a0ull
#define N_HP 0x6f5d3f0ull
#define N_SETHP 0x6f5e690ull
#define N_MAXHP 0x703c8e0ull
#define N_GPROOF 0x6f5df30ull
#define N_SPROOF 0x6f5ea90ull
#define N_GCANDMG 0x6f64fb0ull
#define N_SCANDMG 0x6f65820ull
#define N_DMGMOD 0x70554a0ull
#define N_HSTATE 0x70406b0ull
#define N_RESURR 0x7037670ull
#define N_STAMINA 0x7041890ull
#define N_GFOCUS 0x7087590ull
#define N_SFOCUS 0x7087cb0ull
#define N_RAGDOLL 0x703ed40ull
#define N_CFG 0x703ee80ull
#define N_BREATH 0x70534c0ull
#define N_GARM 0x704b4a0ull
#define N_SARM 0x7043ac0ull
#define N_JUMPING 0x70373f0ull
#define N_SPRINT 0x7120250ull
#define N_ISRAG 0x70374d0ull
#define N_SWIM 0x70393b0ull
#define N_SHOOT 0x70392e0ull
#define N_TSCALE 0x6fc4840ull
#define N_RAGNOW 0x708f5f0ull
#define N_CAMPOS 0x6f1b410ull
#define N_EXPLO 0x6f54b00ull         /* ped, pos, type, 1f, 1, 0, secousse */
#define N_BOLT 0x6fc8ac0ull
#define N_BULLET 0x6fc89d0ull
#define N_CLOCK 0x6f144d0ull
#define N_WXSET 0x6fc52e0ull
#define N_WXNAT 0x6fcc050ull
#define N_ATTACK 0x711bf30ull
#define N_CLRTASK 0x71293e0ull
#define N_GREL 0x705c570ull
#define N_SREL 0x705db90ull
#define N_LOSST 0x70d06f0ull
#define N_LOSGET 0x70cf0a0ull
#define N_WATERP 0x71739e0ull
#define N_GROUNDED 0x71b2690ull
#define N_MODADD 0x7193a60ull
#define N_MODDEL 0x71a0790ull
#define N_HASW 0x71791b0ull
#define N_CURW 0x717d7e0ull

/* ---- moteur ---- */
#define E_H2E 0xaccc70ull
#define E_E2H 0xc962f0ull
#define G_PL 0xe0dbcb0ull
#define G_VEHP 0xdc27180ull
#define G_PEDP 0xe0ece80ull
#define G_OBJP 0xeb99520ull
#define FC(ret, addr, ...) ((ret (*)(__VA_ARGS__))(uintptr_t)(addr))
INL int ok(H h) { return (h.a | h.b) != 0; }
INL int same(H x, H y) { return x.a == y.a && x.b == y.b; }
static u8 *he(H h) { H t = h; return ok(h) ? FC(u8 *, E_H2E, H *)(&t) : 0; }
static H eh(u8 *e) { H h = { 0, 0 }; if (e) FC(void, E_E2H, u8 *, H *, int)(e, &h, 2); return h; }
INL u32 eid(const u8 *e) { return *(const u32 *)(e + 0x9c); }
INL int etype(const u8 *e) { return *(const u8 *)(e + 0x30); }     /* 2 vehicule 3 pieton 4 objet */
INL u64 ekey(const u8 *e) { u8 *m = *(u8 *const *)(e + 0x20); return m ? *(u64 *)(m + 0x60) : 0; }
INL V3 epos(const u8 *e) { const float *p = (const float *)(e + 0x70); const int16_t *c = (const int16_t *)(e + 0x7c); return (V3){ p[0] + 32.f * c[0], p[1] + 32.f * c[1], p[2] }; }   /* + case de 32 m */
INL V3 efwd(const u8 *e) { const float *p = (const float *)(e + 0x50); return (V3){ p[0], p[1], p[2] }; }

/* ---- maths ---- */
INL float f_sqrt(float v) { if (!(v > 0.f)) return 0.f; __asm__("sqrtss %1, %0" : "=x"(v) : "x"(v)); return v; }
INL float f_abs(float v) { return v < 0 ? -v : v; }
INL float f_clamp(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
INL V3 vadd(V3 a, V3 b) { return (V3){ a.x + b.x, a.y + b.y, a.z + b.z }; }
INL V3 vsub(V3 a, V3 b) { return (V3){ a.x - b.x, a.y - b.y, a.z - b.z }; }
INL V3 vmul(V3 a, float k) { return (V3){ a.x * k, a.y * k, a.z * k }; }
INL float vdot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
INL float vlen(V3 a) { return f_sqrt(vdot(a, a)); }
INL V3 vnorm(V3 a) { float l = vlen(a); return l > 1e-4f ? vmul(a, 1.f / l) : (V3){ 0, 1, 0 }; }
static float f_atan2(float y, float x)
{
    float ax = f_abs(x), ay = f_abs(y), mn = ax < ay ? ax : ay, mx = ax < ay ? ay : ax;
    if (mx <= 0.f) return 0.f;
    float q = mn / mx, s = q * q, r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * q + q;
    if (ay > ax) r = 1.57079633f - r;
    if (x < 0.f) r = 3.14159265f - r;
    return y < 0.f ? -r : r;
}
static float f_sin(float x)
{
    x *= 0.159154943f; x -= (float)(int)(x + (x < 0 ? -.5f : .5f)); x *= 6.2831853f;
    if (x > 1.57079633f) x = 3.14159265f - x; else if (x < -1.57079633f) x = -3.14159265f - x;
    float s = x * x; return x * (1.f + s * (-0.16666667f + s * (0.0083333f - s * 0.00019841f)));
}
INL float f_cos(float x) { return f_sin(x + 1.57079633f); }
INL float head_of(V3 f) { return f_atan2(-f.x, f.y); }   /* cap (rad) d'une direction */
INL float pitch_of(V3 f) { return f_atan2(f.z, f_sqrt(f.x * f.x + f.y * f.y)) * 57.29578f; }   /* degres */
static u32 g_rng = 0x1234567;
INL u32 rnd(void) { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
INL float rndf(float a, float b) { return a + (b - a) * (float)(rnd() & 0xffff) / 65535.f; }

/* ---- textes ---- */
static void scat(char *d, int max, const char *s) { int n = 0; while (n < max && d[n]) n++; if (!s) return; while (*s && n < max - 1) d[n++] = *s++; while (n && ((u8)*s & 0xc0) == 0x80 && *s) { n--; if (((u8)d[n] & 0xc0) != 0x80) break; } d[n] = 0; }
static void scpy(char *d, int max, const char *s) { d[0] = 0; scat(d, max, s); }
static void snum(char *d, int max, i64 v)
{
    char t[24]; int n = 0, neg = v < 0; if (neg) v = -v;
    do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 21);
    char o[24]; int k = 0; if (neg) o[k++] = '-'; while (n) o[k++] = t[--n]; o[k] = 0; scat(d, max, o);
}
#endif
