/* krm_lua.h - machine Lua des plugins, dans le processus du chargeur (Lua 5.4.9, licence MIT, PUC-Rio : lua549/lua.h) */
#ifndef KRM_LUA_H
#define KRM_LUA_H
#include <stdint.h>
typedef struct {
    int (*rd)(uint64_t a, void *d, uint32_t n), (*wr)(uint64_t a, const void *s, uint32_t n);   /* memoire du jeu, 0 = reussi */
    void (*notify)(const char *s);
    const char *dir;                             /* dossier des plugins */
} lua_env;
int  krm_lua_open(const lua_env *e, uint64_t lb);   /* lb = adresse de lb_all dans le jeu ; 0 = pret */
int  krm_lua_step(double now);                   /* un tour ; rend la pause conseillee en ms */
void krm_lua_close(void);
int  krm_lua_run(const lua_env *e, uint64_t lb, double (*clock_s)(void), volatile int *stop);   /* boucle du fil d'execution */
#endif
