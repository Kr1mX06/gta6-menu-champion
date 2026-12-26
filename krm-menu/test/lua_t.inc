/* mode 5 : plugins Lua, moteur et passerelle relies en memoire */
#include "../lua/krm_lua.h"
#include <sys/stat.h>
static int lrd(uint64_t a, void *d, uint32_t n) { memcpy(d, (void *)a, n); return 0; }
static int lwr(uint64_t a, const void *s, uint32_t n) { memcpy((void *)a, s, n); return 0; }
static char lmsg[4000]; static int lmsgn; static void lnot(const char *s) { lmsgn++; snprintf(lmsg, sizeof lmsg, "%s", s); }
#define CK(c, ...) do { int o_ = !!(c); er += !o_; printf(__VA_ARGS__); printf(" %s\n", o_ ? "ok" : "FAUX"); } while (0)
static double lt; static void lrun(int fr) { static int q; for (int i = 0; i < fr; i++) { frame(0); lt += 1. / 60; if (++q % 3 == 0) krm_lua_step(lt); } }
static void lput(const char *n, const char *s) { char p[200]; snprintf(p, sizeof p, "/tmp/plug/%s", n); FILE *f = fopen(p, "wb"); fputs(s, f); fclose(f); }
static int lpi(const char *n) { for (u32 i = 0; i < LB.dn.npl; i++) if (!strcmp(LB.dn.pl[i].name, n)) return (int)i; return -1; }
static int lst(const char *n) { int i = lpi(n); return i < 0 ? -1 : (int)LB.dn.pl[i].st; }
static void ltog(const char *n) { int i = lpi(n); if (i >= 0) { S.open = 0; lua_do(1 + i); } lrun(12); }
static int lua_test(void)
{
    static volatile int tl_v; S.tl_req = &tl_v; int er = 0; if (system("rm -rf /tmp/plug")) return 1; S.open = 0; in_car = 0; for (int i = 0; i < 5; i++) frame(0);
    lua_env e = { lrd, lwr, lnot, "/tmp/plug" }; CK(S.lbr == &LB, "passerelle posee"); CK(!krm_lua_open(&e, (uint64_t)&LB), "ouverture"); lrun(30); CK(LB.dn.npl == 3 && lp_n() == 3, "3 exemples : %u", LB.dn.npl);
    for (u32 i = 0; i < LB.dn.npl; i++) printf("  %s | %s\n", LB.dn.pl[i].name, LB.dn.pl[i].note);
    int f0 = (int)LB.up.frame; lrun(60); CK((int)LB.up.frame == f0, "au repos : passerelle muette");
    /* exemples */
    ltog("Compteur de vitesse"); in_car = 1; lrun(60); CK(lst("Compteur de vitesse") == 1, "compteur en marche"); spr_n = 0; lrun(60); CK(spr_n > 60 * 5, "compteur dessine : %d", spr_n); in_car = 0; lrun(30); spr_n = 0; lrun(30); CK(!spr_n, "a pied : rien"); ltog("Compteur de vitesse"); CK(!lst("Compteur de vitesse"), "compteur arrete");
    ltog("Record de saut"); in_car = 1; lrun(200); in_car = 0; lrun(60); CK(lst("Record de saut") == 1, "record en marche"); ltog("Seconde chance"); lrun(60); CK(lst("Seconde chance") == 1, "seconde chance en marche");
    lua_do(1 + 3 + 2); lrun(12); CK(!lst("Record de saut") && !lst("Seconde chance"), "tout arreter");
    /* fonctions */
    lput("a.lua", "-- @nom Essai A\n-- @aide note a\nassert(select('#', player.pos()) == 3)\nassert(select('#', player.aim()) == 6) assert(math.type(select(6, player.aim())) == 'integer') assert(type(select(5, player.aim())) == 'boolean') assert(type(player.aim()) == 'number') local x, y, z = player.pos() world.rope(x, y + 5, z + 9) world.hooks()\nmenu.on('Invincible')\nsave('n', load('n', 0) + 1) save('t', 'a\\tb\\nc\\\\d')\nassert(menu.get('Invincible') == 1, 'get')\nassert(menu.get('Pose toile') ~= nil, 'pose absente') menu.set('Pose toile', 4) assert(menu.get('Pose toile') == 4, 'pose')\nassert(menu.get('Ligne qui manque') == nil, 'absente')\nlocal h = native.call('GET_ENTITY_HEALTH', native.ME)\nassert(type(h) == 'number', 'vie ' .. tostring(h))\nlocal x, y, z = native.call('GET_ENTITY_COORDS', native.ME, true)\nassert(type(z) == 'number', 'pos')\nassert(not pcall(native.call, 'DELETE_TOUT'))\nassert(not io and not os and not load('zz') and not require and not debug and not dofile)\nnotify('bien', load('n'))\nlocal k = 0\nevery(0.1, function() k = k + 1 wait(0.25) end)\nafter(2, function() print('k', k) notify('k' .. k) menu.off('Invincible') end)\non('press', function(b) notify('touche ' .. b) end)\non('stop', function() save('fini', true) end)\n");
    lput("b.lua", "-- @nom Boucle\nwhile true do pcall(function() while true do end end) end\n");
    lput("c.lua", "-- @nom Memoire\nlocal t = {} while true do t[#t + 1] = ('x'):rep(100000) .. #t end\n");
    lput("d.lua", "-- @nom Faute\nlocal x = = 3\n"); lput("e.lua", "-- @nom Hud\nfor i = 1, 60 do hud.rect(i, i, i, 5, 5, '#ffffff') end\n"); lput("f.lua", "\xef\xbb\xbf-- @nom Gc\nsetmetatable({}, { __gc = function() while true do end end })\n");
    lput("g.lua", "-- @nom Rafale\non('tick', function() for i = 1, 500 do menu.on('Invincible') end end)\n"); lput("h.lua", "-- @nom Nombre\nerror(42)\n"); lput("i.lua", "-- @nom Codefou\nlocal c = coroutine.wrap(function() wait(1) end) c()\n");
    f_god = 0; lua_do(1 + 3 + 1); lrun(12); CK(LB.dn.npl == 12, "dossier relu : %u", LB.dn.npl);
    ltog("Essai A"); lrun(60); CK(lst("Essai A") == 1, "essai A : %s", LB.dn.pl[lpi("Essai A")].note); CK(f_god == 1, "menu.on"); CK(tl_v == 4, "Pose toile par plugin : %d", tl_v); CK(rp_st == 1, "toile accrochee : %d", rp_st); CK(!strcmp(lmsg, "Essai A\nbien 1"), "message : %s", lmsg); lrun(120); CK(!strncmp(lmsg, "Essai A\nk", 9), "minuteur : %s", lmsg); lrun(30); CK(!f_god, "menu.off"); lrun(120);
    for (int i = 0; i < 6; i++) frame(0x4000); krm_lua_step(lt += .05); lrun(12); CK(!strcmp(lmsg, "Essai A\ntouche CROSS"), "touche : %s", lmsg);
    { u32 z = LB.up.z0, g = LB.up.ahit >> 8; frame(0x100); frame(0x100); frame(0); CK(LB.up.z0 == z && LB.up.ahit >> 8 == g + 1, "L2 compte a part"); frame(0x200); frame(0); CK(LB.up.z0 == z + 1 && LB.up.ahit >> 8 == g + 1, "R2 comme avant"); }
    ltog("Essai A"); ltog("Essai A"); lrun(60); CK(!strcmp(lmsg, "Essai A\nbien 2"), "sauvegarde : %s", lmsg);
    lput("j.txt", "");
    static const char *const BAD[] = { "Boucle", "Memoire", "Faute", "Hud", "Gc", "Rafale", "Nombre", "Codefou" };
    for (int i = 0; i < 8; i++) { ltog(BAD[i]); lrun(60); CK(lst(BAD[i]) == 2 && lst("Essai A") == 1, "%s en panne : %s", BAD[i], LB.dn.pl[lpi(BAD[i])].note); }
    spr_n = 0; lrun(10); CK(!spr_n, "aucun trait laisse"); lrun(400); CK(LB.up.done == LB.dn.seq, "file videe");
    /* page du menu */
    char b[96]; row r; int n = lua_rows(); CK(n == 12 + 5, "lignes %d", n); for (int i = 0; i < n; i++) { memset(&r, 0, sizeof r); lua_row(i, &r, b); if (!r.l || !lua_help(i)) er++; }
    /* chargeur parti */
    for (int i = 0; i < 400; i++) frame(0); u32 fr = LB.up.frame; for (int i = 0; i < 30; i++) frame(0); CK(LB.up.frame == fr, "chargeur parti : passerelle muette"); lrun(30); CK(LB.up.frame != fr && lst("Essai A") == 1, "chargeur revenu");
    krm_lua_close(); printf("lua : %d erreurs, %d mauvais appels\n", er, bad_args); return er || bad_args;
}
#undef CK
