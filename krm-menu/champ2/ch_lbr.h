/* ch_lbr.h - passerelle des plugins Lua entre le menu (dans le jeu) et la machine Lua (dans le chargeur, lua/krm_lua.c).
 * Le chargeur lit `up` et ecrit `dn` par copie noyau. Un lot d'ordres n'est ecrit que si le precedent est fini (up.done == dn.seq). */
#ifndef CH_LBR_H
#define CH_LBR_H
#include <stdint.h>
#define LB_MAGIC 0x3142554cu        /* "LUB1" */
#define LB_NCMD 24
#define LB_NHUD 96
#define LB_NPL 12
enum { LB_ROW = 1, LB_NAT, LB_TP, LB_CAR, LB_VEL, LB_BOOM, LB_SND, LB_ROPE };   /* ordres */
enum { LB_CROSS, LB_SET, LB_GET };                                    /* LB_ROW : a[2] */
#define LB_WHO 0x4b524d57484full    /* cellules (LB_WHO, 1) = joueur, (LB_WHO, 2) = vehicule : remplacees dans le jeu */
enum { LF_VEH = 1, LF_DEAD = 2, LF_MENU = 4, LF_NOCLIP = 8, LF_AIR = 16, LF_PLAYER = 32, LF_SWIM = 64 };
typedef struct { uint32_t id; uint16_t op, n; uint64_t a[16]; } lb_cmd;
typedef struct { uint32_t id, ok; uint64_t r[2]; } lb_res;
typedef struct { float x, y, w, h; uint32_t rgba, tex; } lb_hud;      /* centre, tailles en fractions d'ecran ; tex 0 = rectangle uni */
typedef struct { char name[32], note[72]; uint32_t st; } lb_pl;       /* st : 0 arrete, 1 en marche, 2 en panne */
typedef struct {
    uint32_t magic, frame, done, scan, stop; uint8_t tog[LB_NPL];     /* tog, scan, stop : compteurs, +1 a chaque appui */
    uint32_t fl, btn; uint8_t lx, ly, rx, ry, l2, r2, z0, z1;
    float px, py, pz, head, vx, vy, vz, hag, food, drink; int32_t hp, hpmax, stars, hour, min; uint32_t weap; uint64_t veh, us;
    float ax, ay, az; uint32_t ahit;                                  /* point vise au dernier appui sur R2 (z0 : compteur d'appuis) ; ahit : 1 = du solide */
    lb_res res[LB_NCMD];
} lb_up;
typedef struct {
    uint32_t seq, run, beat, npl, cur, z[3];                          /* ecrit en dernier. run : plugins en marche ; beat : +1 par tour ; cur : liste d'affichage active */
    uint32_t ncmd, z2; lb_cmd c[LB_NCMD]; struct { uint32_t n, z; lb_hud i[LB_NHUD]; } hud[2]; lb_pl pl[LB_NPL];
} lb_dn;
typedef struct { lb_up up; lb_dn dn; } lb_all;
#endif
