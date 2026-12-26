/* krm_lua.c - plugins Lua du menu CHAMPION. Tout tourne dans le processus du chargeur, sur son propre fil :
 * chaque plugin a sa machine Lua (8 Mo et un nombre d'instructions par tour au plus), une erreur n'arrete que lui.
 * Le jeu n'est touche que par la passerelle champ2/ch_lbr.h : etat lu, ordres et affichage ecrits.
 * Lua 5.4.9 (c) 1994-2026 Lua.org, PUC-Rio, licence MIT, dans lua549/ ; compile ici d'un bloc. */
#define LUA_CORE
#define LUA_LIB
#define ltable_c
#define lvm_c
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <locale.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <ctype.h>                               /* versions ASCII : sans tables de langue */
#undef isalpha
#undef isdigit
#undef isalnum
#undef isspace
#undef iscntrl
#undef isgraph
#undef islower
#undef isupper
#undef ispunct
#undef isxdigit
#undef toupper
#undef tolower
#define isdigit(c) ((unsigned)(c) - '0' < 10u)
#define islower(c) ((unsigned)(c) - 'a' < 26u)
#define isupper(c) ((unsigned)(c) - 'A' < 26u)
#define isalpha(c) (((unsigned)(c) | 32u) - 'a' < 26u)
#define isalnum(c) (isalpha(c) || isdigit(c))
#define isspace(c) ((c) == ' ' || (unsigned)(c) - 9u < 5u)
#define iscntrl(c) ((unsigned)(c) < 32u || (c) == 127)
#define isgraph(c) ((unsigned)(c) - 33u < 94u)
#define ispunct(c) (isgraph(c) && !isalnum(c))
#define isxdigit(c) (isdigit(c) || ((unsigned)(c) | 32u) - 'a' < 6u)
#define toupper(c) (islower(c) ? (c) - 32 : (c))
#define tolower(c) (isupper(c) ? (c) + 32 : (c))
#include "lua549/luaconf.h"
#undef LUAI_FUNC
#undef LUAI_DDEC
#undef LUAI_DDEF
#undef LUA_API
#undef LUALIB_API
#undef LUAMOD_API
#undef lua_getlocaledecpoint
#define LUAI_FUNC static
#define LUAI_DDEC(d) static d
#define LUAI_DDEF static
#define LUA_API static
#define LUALIB_API static
#define LUAMOD_API static
#define lua_getlocaledecpoint() '.'
#define strcoll strcmp
static unsigned kl_seed;
#define luai_makeseed(L) (kl_seed += 0x9e3779b9u)
#define l_randomizePivot() (kl_seed += 0x9e3779b9u)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wundefined-internal"
#include "lua549/lprefix.h"
#include "lua549/lzio.c"
#include "lua549/lctype.c"
#include "lua549/lopcodes.c"
#include "lua549/lmem.c"
#include "lua549/lundump.c"
#include "lua549/ldump.c"
#include "lua549/lstate.c"
#include "lua549/lgc.c"
#include "lua549/llex.c"
#include "lua549/lcode.c"
#include "lua549/lparser.c"
#include "lua549/ldebug.c"
#include "lua549/lfunc.c"
#include "lua549/lobject.c"
#include "lua549/ltm.c"
#include "lua549/lstring.c"
#include "lua549/ltable.c"
#include "lua549/ldo.c"
#include "lua549/lvm.c"
#include "lua549/lapi.c"
#include "lua549/lauxlib.c"
#include "lua549/lbaselib.c"
#include "lua549/lcorolib.c"
#include "lua549/lmathlib.c"
#include "lua549/lstrlib.c"
#include "lua549/ltablib.c"
#include "lua549/lutf8lib.c"
#undef strcoll
#include "krm_lua.h"
#include "../champ2/ch_lbr.h"
#include "lua_nat.h"
#include "krm_lua_pre.h"
#define KN(a) ((int)(sizeof(a) / sizeof((a)[0])))
#define MEM_MAX (8u << 20)
#define STEP_MAX 3000000                          /* instructions par tour et par plugin */
#define QMAX 512
#define QPLUG 40                                 /* ordres en attente par plugin */

typedef struct { char file[64], name[32], note[72]; int st; lua_State *L; size_t mem; long left; int nh; lb_hud hud[LB_NHUD / 2]; double say; } plug;
static lua_env E; static uint64_t B; static plug P_[LB_NPL]; static int np; static lb_up U; static lb_dn D; static FILE *LOGF;
static struct { lb_cmd c; int own; } Q[QMAX]; static int qn; static uint32_t q_id; static lb_res R[512]; static uint8_t tog[LB_NPL]; static uint32_t scan_, stop_; static int first = 1, nsent; static double t_last, t_sent; static int hud_dirty, pl_dirty, cold; static uint32_t frame_;
static plug *cur;
static int wdn(const void *p, uint32_t n) { return E.wr(B + offsetof(lb_all, dn) + (uint32_t)((const char *)p - (const char *)&D), p, n); }
static void lg(const char *f, ...) { va_list a; if (!LOGF) return; if (ftell(LOGF) > 256 * 1024) return; va_start(a, f); vfprintf(LOGF, f, a); va_end(a); fflush(LOGF); }
static void cpy(char *d, size_t n, const char *s) { size_t i = 0; for (; s && s[i] && i + 1 < n; i++) d[i] = s[i]; while (i && ((unsigned char)s[i] & 0xc0) == 0x80 && ((unsigned char)d[i - 1] & 0x80)) { i--; if (((unsigned char)d[i] & 0xc0) == 0xc0) break; } d[i] = 0; }
static void *alloc(void *ud, void *p, size_t o, size_t n)
{
    plug *k = ud; if (!p) o = 0; if (!n) { free(p); k->mem -= o; return 0; }
    if (n > o && k->mem + (n - o) > MEM_MAX) return 0; void *q = realloc(p, n); if (q) k->mem += n - o; return q;
}
static void hook(lua_State *L, lua_Debug *d) { (void)d; if (!cur) return; if (cur->left >= 0) cur->left -= 1000; if (cur->left < 0) lua_sethook(L, hook, LUA_MASKCOUNT, 1), luaL_error(L, "le plugin bloque : trop de calculs dans un tour (oubli de wait ?)"); }

/* ---- fonctions donnees au prelude ---- */
static lb_cmd *put(lua_State *L, int op) { int k = 0; for (int i = 0; i < qn; i++) k += Q[i].own == (int)(cur - P_); if (qn >= QMAX || k >= QPLUG) luaL_error(L, "trop d'ordres a la fois (%d au plus) : espace-les avec wait()", QPLUG); Q[qn].own = (int)(cur - P_); lb_cmd *c = &Q[qn].c; memset(c, 0, sizeof *c); c->op = (uint16_t)op; c->id = ++q_id; R[c->id & 511].id = 0; return c; }
static int push(lua_State *L) { lua_pushinteger(L, Q[qn].c.id); qn++; return 1; }
static uint64_t hs(const char *s) { uint64_t h = 0xcbf29ce484222325ull; for (; *s; s++) { unsigned char c = (unsigned char)*s; if (c >= 'A' && c <= 'Z') c += 32; h = (h ^ c) * 0x100000001b3ull; } return h; }
static uint64_t fc(double v) { float f = (float)v; uint32_t u; memcpy(&u, &f, 4); return u; }
static int c_row(lua_State *L) { const char *l = luaL_checkstring(L, 1), *p = luaL_optstring(L, 2, 0); lb_cmd *c = put(L, LB_ROW); c->n = 4; c->a[0] = hs(l); c->a[1] = p ? hs(p) : 0; c->a[2] = (uint64_t)luaL_checkinteger(L, 3) % 3; c->a[3] = (uint32_t)(int32_t)luaL_optinteger(L, 4, 0); return push(L); }
static int c_f3(lua_State *L) { int op = (int)luaL_checkinteger(L, 1); double v[3]; for (int i = 0; i < 3; i++) { v[i] = luaL_checknumber(L, 2 + i); if (!(v[i] > -1e6 && v[i] < 1e6)) return luaL_error(L, "coordonnee hors limites"); } lb_cmd *c = put(L, op == 3 ? LB_TP : op == 5 ? LB_VEL : op == 8 ? LB_ROPE : LB_BOOM); c->n = 4; for (int i = 0; i < 3; i++) c->a[i] = fc(v[i]); c->a[3] = (uint64_t)luaL_optinteger(L, 5, 0) & 255; return push(L); }
static int c_car(lua_State *L) { const char *s = luaL_checkstring(L, 1); lb_cmd *c = put(L, LB_CAR); c->n = 1; c->a[0] = s[0] == '0' && s[1] == 'x' ? strtoull(s, 0, 16) : hs(s); return push(L); }
static int c_snd(lua_State *L) { lb_cmd *c = put(L, LB_SND); c->n = 1; c->a[0] = (uint64_t)luaL_checkinteger(L, 1) & 15; return push(L); }
typedef struct { uint64_t a, b; } hnd;
static void hnew(lua_State *L, uint64_t a, uint64_t b) { hnd *h = lua_newuserdatauv(L, sizeof *h, 0); h->a = a; h->b = b; luaL_setmetatable(L, "entite"); }
static int h_eq(lua_State *L) { hnd *x = luaL_testudata(L, 1, "entite"), *y = luaL_testudata(L, 2, "entite"); lua_pushboolean(L, x && y && x->a == y->a && x->b == y->b); return 1; }
static int h_str(lua_State *L) { hnd *x = luaL_checkudata(L, 1, "entite"); lua_pushfstring(L, "entite %p", (void *)(uintptr_t)x->a); return 1; }
static int c_who(lua_State *L) { hnew(L, LB_WHO, (uint64_t)luaL_checkinteger(L, 1)); return 1; }
static int c_nat(lua_State *L)
{
    const char *n = luaL_checkstring(L, 1); if (n[0] == '_') n++; int k = 0; for (; k < KN(LNAT); k++) if (!strcmp(LNAT[k].n, n)) break; if (k == KN(LNAT)) return luaL_error(L, "natif '%s' pas dans la liste (voir native.list())", n);
    const char *t = LNAT[k].t; int want = (int)strlen(t), got = lua_gettop(L) - 1; uint64_t a[16]; int m = 0;
    if (got > want) return luaL_error(L, "%s : %d valeurs attendues, %d recues", n, want, got);
    for (int i = 0; i < want; i++) { int j = i + 2; switch (t[i]) {
        case 'e': { hnd *h = luaL_testudata(L, j, "entite"); if (!h) return luaL_error(L, "%s : valeur %d = une entite (native.ME, native.VEHICLE ou rendue par un natif)", n, i + 1); a[m++] = h->a; a[m++] = h->b; break; }
        case 'v': { double v[3]; if (!lua_istable(L, j)) return luaL_error(L, "%s : valeur %d = une position {x, y, z}", n, i + 1); for (int q = 0; q < 3; q++) { lua_geti(L, j, q + 1); v[q] = lua_tonumber(L, -1); lua_pop(L, 1); } a[m++] = fc(v[0]) | fc(v[1]) << 32; a[m++] = fc(v[2]); break; }
        case 'f': a[m++] = fc(luaL_optnumber(L, j, 0)); break;
        case 'b': a[m++] = (uint64_t)(lua_isnumber(L, j) ? lua_tonumber(L, j) != 0 : lua_toboolean(L, j)); break;
        default: a[m++] = (uint32_t)(lua_isnoneornil(L, j) ? 0 : (lua_Integer)luaL_checknumber(L, j)); } }
    lb_cmd *c = put(L, LB_NAT); c->n = (uint16_t)(m + 1); c->a[0] = LNAT[k].a; memcpy(c->a + 1, a, (size_t)m * 8); push(L); lua_pushlstring(L, &LNAT[k].r, 1); return 2;
}
static int c_natives(lua_State *L) { lua_createtable(L, KN(LNAT), 0); for (int i = 0; i < KN(LNAT); i++) { lua_pushstring(L, LNAT[i].n); lua_rawseti(L, -2, i + 1); } return 1; }
static int c_poll(lua_State *L)                   /* rien = pas encore ; vrai puis les valeurs */
{
    uint32_t id = (uint32_t)luaL_checkinteger(L, 1); const char *k = luaL_optstring(L, 2, "i"); lb_res *r = &R[id & 511]; if (r->id != id) return 0; lua_pushboolean(L, 1); if (!r->ok) { lua_pushnil(L); return 2; }
    float f; switch (k[0]) { case 'f': memcpy(&f, &r->r[0], 4); lua_pushnumber(L, f); return 2; case 'b': lua_pushboolean(L, r->r[0] & 1); return 2; case 'u': lua_pushinteger(L, (uint32_t)r->r[0]); return 2; case 'e': if (r->r[0]) hnew(L, r->r[0], r->r[1]); else lua_pushnil(L); return 2;
    case 'v': { float v[4]; memcpy(v, r->r, 16); for (int i = 0; i < 3; i++) lua_pushnumber(L, v[i]); return 4; } case '-': lua_pushboolean(L, 1); return 2; default: lua_pushinteger(L, (int32_t)r->r[0]); return 2; }
}
static int c_hud(lua_State *L) { lua_Integer i = luaL_checkinteger(L, 1); if (i < 1 || i > KN(cur->hud)) return 0; lb_hud *h = &cur->hud[i - 1]; h->x = (float)luaL_checknumber(L, 2); h->y = (float)luaL_checknumber(L, 3); h->w = (float)luaL_checknumber(L, 4); h->h = (float)luaL_checknumber(L, 5); h->rgba = (uint32_t)luaL_checkinteger(L, 6); h->tex = (uint32_t)luaL_checkinteger(L, 7); return 0; }
static int c_hudn(lua_State *L) { lua_Integer n = luaL_checkinteger(L, 1); cur->nh = n < 0 ? 0 : n > KN(cur->hud) ? KN(cur->hud) : (int)n; hud_dirty = 1; return 0; }
static int c_log(lua_State *L) { lg("[%s] %s\n", cur->file, luaL_checkstring(L, 1)); return 0; }
static int c_notify(lua_State *L) { const char *s = luaL_checkstring(L, 1); lg("[%s] message : %s\n", cur->file, s); if (t_last - cur->say < 1.5) return 0; cur->say = t_last; char b[160]; snprintf(b, sizeof b, "%s\n%s", cur->name, s); if (E.notify) E.notify(b); return 0; }
static void path(char *b, size_t n, const char *f, const char *ext) { snprintf(b, n, "%s/%s%s", E.dir, f, ext); }
static int c_store(lua_State *L)
{
    size_t n; const char *s = luaL_checklstring(L, 1, &n); if (n > 65536) return luaL_error(L, "save : plus de 64 Ko"); char a[192], b[192]; path(a, sizeof a, cur->file, ".sav"); path(b, sizeof b, cur->file, ".tmp");
    FILE *f = fopen(b, "wb"); if (!f) return 0; int okk = fwrite(s, 1, n, f) == n; okk &= !fclose(f); if (okk) rename(b, a); return 0;
}
static int c_snap(lua_State *L)
{
#define SN(k, v) (lua_pushnumber(L, v), lua_setfield(L, 1, k))
#define SI(k, v) (lua_pushinteger(L, v), lua_setfield(L, 1, k))
#define SB(k, v) (lua_pushboolean(L, v), lua_setfield(L, 1, k))
    SN("px", U.px); SN("py", U.py); SN("pz", U.pz); SN("head", U.head); SN("vx", U.vx); SN("vy", U.vy); SN("vz", U.vz); SN("hag", U.hag); SN("food", U.food); SN("drink", U.drink);
    SI("hp", U.hp); SI("hpmax", U.hpmax); SI("stars", U.stars); SI("hour", U.hour); SI("min", U.min); SI("weap", U.weap); SI("btn", U.btn); SI("lx", U.lx); SI("ly", U.ly); SI("rx", U.rx); SI("ry", U.ry); SI("l2", U.l2); SI("r2", U.r2); SI("model", (lua_Integer)U.veh); SN("ax", U.ax); SN("ay", U.ay); SN("az", U.az); SI("ahit", U.ahit); SI("r2n", U.z0);
    SB("veh", !!(U.fl & LF_VEH)); SB("dead", !!(U.fl & LF_DEAD)); SB("menu", !!(U.fl & LF_MENU)); SB("noclip", !!(U.fl & LF_NOCLIP)); SB("air", !!(U.fl & LF_AIR)); SB("swim", !!(U.fl & LF_SWIM)); return 0;
}
static const luaL_Reg CF[] = { { "row", c_row }, { "f3", c_f3 }, { "car", c_car }, { "snd", c_snd }, { "who", c_who }, { "nat", c_nat }, { "natives", c_natives }, { "poll", c_poll }, { "hud", c_hud }, { "hudn", c_hudn }, { "log", c_log }, { "notify", c_notify }, { "store", c_store }, { "snap", c_snap }, { 0, 0 } };

/* ---- vie d'un plugin ---- */
static char *slurp(const char *p, size_t max, size_t *n) { FILE *f = fopen(p, "rb"); if (!f) return 0; char *b = malloc(max + 1); size_t k = b ? fread(b, 1, max + 1, f) : 0; fclose(f); if (!b || k > max) { free(b); return 0; } b[k] = 0; *n = k; return b; }
static void meta(const char *s, const char *tag, char *d, size_t n) { const char *p = strstr(s, tag); if (!p || p - s > 600) return; p += strlen(tag); while (*p == ' ' || *p == '\t') p++; char t[128]; size_t i = 0; while (p[i] && p[i] != '\n' && p[i] != '\r' && i < sizeof t - 1) { t[i] = p[i]; i++; } t[i] = 0; if (i) cpy(d, n, t); }
static int prep(lua_State *L)                     /* protege : bibliotheques, prelude, fichier -> env, step, stop, main */
{
    static const luaL_Reg LB_[] = { { LUA_GNAME, luaopen_base }, { LUA_COLIBNAME, luaopen_coroutine }, { LUA_TABLIBNAME, luaopen_table }, { LUA_STRLIBNAME, luaopen_string }, { LUA_MATHLIBNAME, luaopen_math }, { LUA_UTF8LIBNAME, luaopen_utf8 }, { 0, 0 } };
    for (const luaL_Reg *l = LB_; l->func; l++) { luaL_requiref(L, l->name, l->func, 1); lua_pop(L, 1); }
    luaL_newmetatable(L, "entite"); lua_pushcfunction(L, h_eq); lua_setfield(L, -2, "__eq"); lua_pushcfunction(L, h_str); lua_setfield(L, -2, "__tostring"); lua_pushboolean(L, 0); lua_setfield(L, -2, "__metatable"); lua_pop(L, 1);
    if (luaL_loadbufferx(L, (const char *)LP_PRELUDE, sizeof LP_PRELUDE - 1, "=menu", "t")) return lua_error(L);
    luaL_newlib(L, CF); lua_pushstring(L, cur->name); char p[192]; size_t n = 0; path(p, sizeof p, cur->file, ".sav"); char *s = slurp(p, 65536, &n); if (s) { lua_pushlstring(L, s, n); free(s); } else lua_pushnil(L);
    lua_call(L, 3, 3); lua_setfield(L, LUA_REGISTRYINDEX, "k_stop"); lua_setfield(L, LUA_REGISTRYINDEX, "k_step");
    path(p, sizeof p, cur->file, ""); s = slurp(p, 512 * 1024, &n); if (!s) return luaL_error(L, "fichier illisible ou plus gros que 512 Ko");
    size_t o = n >= 3 && !memcmp(s, "\xef\xbb\xbf", 3) ? 3 : 0; char cn[80]; snprintf(cn, sizeof cn, "@%s", cur->file); int e = luaL_loadbufferx(L, s + o, n - o, cn, "t"); free(s); if (e) return lua_error(L);
    lua_pushvalue(L, -2); lua_setupvalue(L, -2, 1); lua_setfield(L, LUA_REGISTRYINDEX, "k_main"); return 0;
}
static const char *msg(lua_State *L) { return lua_type(L, -1) == LUA_TSTRING ? lua_tostring(L, -1) : "erreur sans texte"; }   /* sans conversion : hors protection */
static int c_stop(lua_State *L) { if (lua_getfield(L, LUA_REGISTRYINDEX, "k_stop") == LUA_TFUNCTION) lua_call(L, 0, 0); return 0; }
static int c_step(lua_State *L) { lua_getfield(L, LUA_REGISTRYINDEX, "k_step"); lua_insert(L, 1); lua_getfield(L, LUA_REGISTRYINDEX, "k_main"); lua_call(L, 2, 1); return 1; }
static void fail(plug *p, const char *e) { p->st = 2; cpy(p->note, sizeof p->note, e ? e : "erreur inconnue"); lg("[%s] EN PANNE : %s\n", p->file, e ? e : "?"); char b[200]; snprintf(b, sizeof b, "Plugin arrete : %s\n%s", p->name, p->note); if (E.notify) E.notify(b); }
static void stop1(plug *p, int polite)
{
    if (p->L) { cur = p; p->left = STEP_MAX; if (polite) { lua_settop(p->L, 0); lua_pushcfunction(p->L, c_stop); if (lua_pcall(p->L, 0, 0, 0)) lg("[%s] a l'arret : %s\n", p->file, msg(p->L)); } lua_settop(p->L, 0); p->left = STEP_MAX; lua_close(p->L); p->L = 0; cur = 0; }
    if (!polite) { int k = 0; for (int i = 0; i < qn; i++) if (Q[i].own != (int)(p - P_)) Q[k++] = Q[i]; qn = k; }   /* ordres d'un plugin en panne : jetes */
    if (p->nh) { p->nh = 0; hud_dirty = 1; } p->mem = 0; if (p->st == 1) p->st = 0; pl_dirty = 1;
}
static void start1(plug *p)
{
    stop1(p, 1); p->st = 1; p->say = -9; pl_dirty = 1; char q[192]; path(q, sizeof q, p->file, ""); size_t n; char *s = slurp(q, 512 * 1024, &n); p->note[0] = 0; if (s) { meta(s, "@aide", p->note, sizeof p->note); free(s); }
    p->L = lua_newstate(alloc, p); if (!p->L) { fail(p, "memoire"); return; } cur = p; p->left = STEP_MAX; lua_sethook(p->L, hook, LUA_MASKCOUNT, 1000); lua_pushcfunction(p->L, prep);
    if (lua_pcall(p->L, 0, 0, 0)) { fail(p, msg(p->L)); stop1(p, 0); } else lg("[%s] demarre\n", p->file); cur = 0;
}
static void step1(plug *p, double dt)
{
    lua_State *L = p->L; cur = p; p->left = STEP_MAX; lua_settop(L, 0); lua_pushcfunction(L, c_step); lua_pushnumber(L, dt);
    int e = lua_pcall(L, 1, 1, 0); if (e || lua_type(L, -1) == LUA_TSTRING) { fail(p, msg(L)); stop1(p, 0); } cur = 0;
}
static int byname(const void *a, const void *b) { return strcmp(((const plug *)a)->file, ((const plug *)b)->file); }
static void scan(void)
{
    static plug T[LB_NPL]; int n = 0; memset(T, 0, sizeof T); DIR *d = opendir(E.dir); struct dirent *e; if (d) { while ((e = readdir(d)) && n < LB_NPL) { size_t k = strlen(e->d_name); if (k < 5 || k > 58 || e->d_name[0] == '.' || strcmp(e->d_name + k - 4, ".lua")) continue; cpy(T[n].file, sizeof T[n].file, e->d_name); n++; } closedir(d); }
    qsort(T, (size_t)n, sizeof *T, byname); for (int i = 0; i < np; i++) if (P_[i].st == 1) { int k = 0; for (; k < n; k++) if (!strcmp(T[k].file, P_[i].file)) break; stop1(&P_[i], 1); if (k < n) T[k].st = 1; }   /* ceux qui tournaient repartent avec le nouveau fichier */
    memcpy(P_, T, sizeof P_); np = n;
    for (int i = 0; i < np; i++) { plug *p = &P_[i]; cpy(p->name, sizeof p->name, p->file); size_t k = strlen(p->name); if (k > 4 && !strcmp(p->name + k - 4, ".lua")) p->name[k - 4] = 0; char q[192]; path(q, sizeof q, p->file, ""); size_t z; char *s = slurp(q, 512 * 1024, &z); if (s) { meta(s, "@nom", p->name, sizeof p->name); meta(s, "@aide", p->note, sizeof p->note); free(s); } if (p->st) { p->st = 0; start1(p); } }
    pl_dirty = 1; lg("dossier lu : %d plugins\n", np);
}
int krm_lua_open(const lua_env *e, uint64_t lb)
{
    E = *e; B = lb; if (E.rd(B, &U, sizeof U) || U.magic != LB_MAGIC) return -1; mkdir(E.dir, 0777); chmod(E.dir, 0777); kl_seed = U.frame ^ (uint32_t)U.us;
    char p[192]; path(p, sizeof p, "plugins.log", ""); LOGF = fopen(p, "w"); struct stat st; path(p, sizeof p, "LISEZMOI.txt", ""); int neuf = stat(p, &st) != 0;   /* exemples : la 1re fois seulement ; mode d'emploi : toujours a jour */
    for (int i = 0; i < KN(LP_FILES); i++) { path(p, sizeof p, LP_FILES[i].n, ""); if (strcmp(LP_FILES[i].n, "LISEZMOI.txt") && (!neuf || !stat(p, &st))) continue; FILE *f = fopen(p, "wb"); if (f) { fwrite(LP_FILES[i].d, 1, LP_FILES[i].z, f); fclose(f); chmod(p, 0666); } }
    memset(&D, 0, sizeof D); D.seq = U.done; memcpy(tog, U.tog, sizeof tog); scan_ = U.scan; stop_ = U.stop; first = cold = 1; nsent = qn = 0; scan(); return wdn(&D, sizeof D);
}
void krm_lua_close(void) { for (int i = 0; i < np; i++) stop1(&P_[i], 0); np = 0; if (LOGF) fclose(LOGF); LOGF = 0; }
int krm_lua_step(double now)
{
    int run = 0; for (int i = 0; i < np; i++) run += P_[i].st == 1; double dt = first ? 0 : now - t_last; if (dt > 1) dt = 1; if (dt < 0) dt = 0; t_last = now;
    if (E.rd(B, &U, nsent ? sizeof U : run ? offsetof(lb_up, res) : offsetof(lb_up, fl)) || U.magic != LB_MAGIC) return -1; first = 0;
    if (nsent && U.done == D.seq) { for (int i = 0; i < nsent; i++) if (U.res[i].id == D.c[i].id) R[U.res[i].id & 511] = U.res[i]; else R[D.c[i].id & 511] = (lb_res){ D.c[i].id, 0, { 0, 0 } }; nsent = 0; }
    if (U.scan != scan_) { scan_ = U.scan; scan(); memcpy(tog, U.tog, sizeof tog); }
    if (U.stop != stop_) { stop_ = U.stop; for (int i = 0; i < np; i++) stop1(&P_[i], 1); }
    for (int i = 0; i < LB_NPL; i++) if (U.tog[i] != tog[i]) { tog[i] = U.tog[i]; if (i < np) { if (P_[i].st == 1) stop1(&P_[i], 1); else start1(&P_[i]); } }
    if (cold) { int k = 0; for (int i = 0; i < np; i++) k += P_[i].st == 1; if (k) { cold = 0; frame_ = U.frame; } }   /* etat du jeu perime : attendre la prochaine image */
    else if (U.frame != frame_) { frame_ = U.frame; if (U.fl & LF_PLAYER) for (int i = 0; i < np; i++) if (P_[i].st == 1) step1(&P_[i], dt); }   /* jeu en pause : le temps des plugins aussi */
    run = 0; for (int i = 0; i < np; i++) run += P_[i].st == 1; int bad = 0;
    if (!nsent && qn) {                           /* lot suivant : contenu d'abord, numero ensuite */
        int n = qn > LB_NCMD ? LB_NCMD : qn; for (int i = 0; i < n; i++) D.c[i] = Q[i].c; memmove(Q, Q + n, (size_t)(qn - n) * sizeof *Q); qn -= n; D.ncmd = (uint32_t)n; bad |= wdn(&D.ncmd, (uint32_t)(offsetof(lb_dn, c) - offsetof(lb_dn, ncmd) + (size_t)n * sizeof(lb_cmd))); D.seq++; nsent = n; t_sent = now;
    } else if (nsent && now - t_sent > 4) { for (int i = 0; i < nsent; i++) R[D.c[i].id & 511] = (lb_res){ D.c[i].id, 0, { 0, 0 } }; t_sent = now; }   /* jeu en pause : on attend, les demandes echouent */
    if (hud_dirty) { uint32_t c = D.cur ^ 1, n = 0; for (int i = 0; i < np; i++) for (int k = 0; k < P_[i].nh && n < LB_NHUD; k++) D.hud[c].i[n++] = P_[i].hud[k]; D.hud[c].n = n; bad |= wdn(&D.hud[c], (uint32_t)(8 + n * sizeof(lb_hud))); D.cur = c; hud_dirty = 0; }
    if (pl_dirty) { for (int i = 0; i < np; i++) { cpy(D.pl[i].name, sizeof D.pl[i].name, P_[i].name); cpy(D.pl[i].note, sizeof D.pl[i].note, P_[i].note); D.pl[i].st = (uint32_t)P_[i].st; } bad |= wdn(D.pl, sizeof D.pl); D.npl = (uint32_t)np; }
    int hot = run || nsent || qn; if (!hot) cold = 1; D.run = (uint32_t)hot; if (hot || pl_dirty || !D.beat) { D.beat++; bad |= wdn(&D, offsetof(lb_dn, ncmd)); } pl_dirty = 0;
    return bad ? -1 : !hot ? 250 : U.fl & LF_MENU ? 100 : 50;
}
int krm_lua_run(const lua_env *e, uint64_t lb, double (*clock_s)(void), volatile int *stop)
{
    int k = 0, err = 0; while (!*stop && krm_lua_open(e, lb)) { if (++k > 600) return -1; usleep(500000); }   /* le menu pose la passerelle a son 1er tour */
    while (!*stop && err < 20) { int ms = krm_lua_step(clock_s()); if (ms < 0) { err++; ms = 250; } else err = 0; usleep((unsigned)ms * 1000); } krm_lua_close(); return err;
}
