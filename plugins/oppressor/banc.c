/* banc : vrai moteur Lua des plugins + fausse moto. 60 images/s, plugin 1 tour sur 3, vitesse lue en retard de 2 images. */
#include "../krm-toile/lua/krm_lua.c"
#include <math.h>
static lb_all LB; static double T; static float px, py, pz = 1, vx, vy, vz, ov[8][3], head; static int grav = 1, inveh = 1, booms, balles, sons; static float bx, by, bz, rot[3], ang[3], vmax, hmax, hmin = 1e9, mur = 1e9, sautmax; static uint32_t fr, btn; static int l2, r2, lx = 128, ly = 128, faux; static int nd, travers; static uint64_t modele = 0x303fce14bf767611ull;
static int rd(uint64_t a, void *d, uint32_t n) { memcpy(d, (void *)a, n); return 0; } static int wr(uint64_t a, const void *s, uint32_t n) { memcpy((void *)a, s, n); return 0; }
static void nt(const char *s) { printf("   [%s]\n", strchr(s, '\n') + 1); }
static float g(uint64_t a) { float f; uint32_t u = (uint32_t)a; memcpy(&f, &u, 4); if (!(f == f) || fabsf(f) > 1e5f) faux++; return f; }
static void ordre(lb_cmd *c, lb_res *r) {
    uint64_t *a = c->a; r->ok = 1; r->r[0] = r->r[1] = 0;
    if (c->op == LB_VEL) { float x = g(a[0]), y = g(a[1]), z = g(a[2]); if (x*x+y*y+z*z >= 22500) faux++; vx = x; vy = y; vz = z; }
    else if (c->op == LB_BOOM) { booms++; bx = g(a[0]); by = g(a[1]); bz = g(a[2]); }
    else if (c->op == LB_SND) sons++;
    else if (c->op == LB_NAT) switch (a[0]) {
        case 0x719f040: r->r[0] = 0x77; r->r[1] = 1; break;
        case 0x6f639a0: if (a[1] != 0x77) faux++; grav = (int)a[3]; break;
        case 0x6f61090: { float p = g(a[3]), q = g(a[3] >> 32), z = g(a[4]); if (a[1] != 0x77 || a[5] != 2 || a[6] != 0) faux++; float s = fabsf(z*57.29578f - rot[2]); if (fr > 100 && s < 300 && s > sautmax) sautmax = s; p *= 57.29578f; q *= 57.29578f; z *= 57.29578f; { float v = sqrtf(vx*vx+vy*vy+vz*vz); if (v > 20) { float c = cosf(p/57.29578f), d = (-sinf(z/57.29578f)*c*vx + cosf(z/57.29578f)*c*vy + sinf(p/57.29578f)*vz) / v; nd++; if (d < .9f) travers++; } } rot[0] = p; rot[1] = q; rot[2] = z; vx = vy = vz = 0; /* 0x6f61425 : ce natif remet la vitesse du support, 0 en l'air */ break; }
        case 0x6f64820: ang[0] = g(a[3]); ang[1] = g(a[3] >> 32); ang[2] = g(a[4]); break;
        case 0x6fc89d0: balles++; if (c->n != 13 || (uint32_t)a[7] != 0x5ddf8e20u) faux++; break;
        default: faux++; } }
static void va(double s) { for (int e = (int)(s * 60), i = 0; i < e; i++) {
    lb_up *U = &LB.up; lb_dn *D = &LB.dn; if (D->seq != U->done) { for (uint32_t k = 0; k < D->ncmd; k++) { U->res[k].id = D->c[k].id; ordre(&D->c[k], &U->res[k]); } U->done = D->seq; }
    if (grav) vz -= 9.8f / 60; memmove(ov[1], ov[0], sizeof ov - sizeof *ov); if (py + vy / 60 > mur) vy = 0; px += vx / 60; py += vy / 60; pz += vz / 60; if (pz < .6f) { pz = .6f; if (vz < 0) vz = 0; } if (grav && pz < .7f) vx *= .97f, vy *= .97f;
    ov[0][0] = vx; ov[0][1] = vy; ov[0][2] = vz; float v = sqrtf(vx*vx+vy*vy+vz*vz); if (v > vmax) vmax = v; if (pz > hmax) hmax = pz; if (pz < hmin) hmin = pz; head = rot[2];
    fr++; T += 1. / 60; U->px = px; U->py = py; U->pz = pz; U->vx = ov[2][0]; U->vy = ov[2][1]; U->vz = ov[2][2]; U->head = head; if (fr % 6 == 0) U->hag = pz; U->btn = btn; U->lx = lx; U->ly = ly; U->l2 = l2; U->r2 = r2; U->veh = inveh ? modele : 0; U->fl = LF_PLAYER | (inveh ? LF_VEH : 0); U->hp = 100; U->us = (uint64_t)(T * 1e6); U->frame = fr;
    if (fr % 3 == 0) krm_lua_step(T); } }
static int er; static void ck(int ok, const char *s) { printf("%s %s\n", ok ? "ok  " : "FAUX", s); er += !ok; }
static void raz(void) { vmax = hmax = 0; hmin = 1e9; sautmax = 0; }
#define X 0x4000u
#define R1 0x800u
int main(int ac, char **av) { (void)ac; LB.up.magic = LB_MAGIC; lua_env E1 = { rd, wr, nt, av[1] }; if (krm_lua_open(&E1, (uint64_t)&LB)) return 2; va(.5); int k = -1; for (int i = 0; i < LB_NPL; i++) if (!strcmp(LB.dn.pl[i].name, "Oppressor MK2")) k = i; if (k < 0) return 3;
    va(.5); LB.up.tog[k]++; va(1); ck(LB.dn.pl[k].st == 1, LB.dn.pl[k].note); ck(grav == 1, "rien avant Croix");
    btn = X; va(.1); btn = 0; va(1.5); ck(!grav && pz > 2, "decolle"); float z0 = pz; va(4); printf("     hauteur %.1f -> %.1f\n", z0, pz); ck(fabsf(pz - z0) < 1.5f && hypotf(vx, vy) < 1, "tient sur place");
    ly = 255; va(3); ly = 128; ck(pz > z0 + 15, "monte au stick, sur place");
    raz(); r2 = 255; va(5); printf("     %.0f km/h\n", vmax * 3.6); ck(vmax > 50 && vmax < 57, "R2 : croisiere"); raz(); btn = X; va(2.5); btn = 0; printf("     %.0f km/h\n", vmax * 3.6); ck(vmax > 80 && vmax < 92, "turbo"); btn = X; va(12); printf("     apres 12 s de turbo : %.0f km/h\n", hypotf(vx, vy) * 3.6); ck(hypotf(vx, vy) > 85, "turbo illimite"); btn = 0; va(1);
    raz(); float c0 = rot[2]; lx = 255; va(2); printf("     cap %.0f, penche %.0f, pas max %.1f deg\n", rot[2] - c0, rot[1], sautmax); ck(rot[2] < c0 - 90 && rot[1] > 25, "vire a droite en se penchant"); lx = 128; va(1);
    raz(); ly = 0; va(8); printf("     plus bas %.2f\n", hmin); ck(hmin > .65f, "pique : ne touche pas le sol"); ly = 255; va(3); ly = 128; ck(pz > 40, "remonte");
    int b0 = booms + balles; for (int i = 0; i < 3; i++) { btn = R1; va(.1); btn = 0; va(.5); } va(2); printf("     explosions %d, vraies roquettes %d\n", booms, balles); ck(booms + balles == b0 + 3, "3 missiles"); btn = R1; va(.05); btn = 0; va(.05); btn = R1; va(.05); btn = 0; va(2); ck(booms + balles == b0 + 4, "cadence");
    float cd = rot[2]; (void)cd; r2 = 0; l2 = 255; { float z = pz; va(14); printf("     de %.0f m a %.1f m\n", z, pz); } ck(grav == 1 && pz < 1, "L2 : atterrit"); l2 = 0; va(2);
    btn = X; va(.1); btn = 0; va(1.5); ck(!grav, "redecolle"); mur = py + 60; r2 = 255; for (int i = 0; i < 1; i++) va(5); r2 = 0; printf("     demande apres mur %.0f m/s\n", hypotf(vx, vy)); mur = 1e9;
    inveh = 0; va(.5); ck(grav == 1, "il descend : gravite rendue"); inveh = 1; modele = 0xeaaf21f38026627dull; btn = X; va(.1); btn = 0; va(1); ck(grav == 1, "voiture : rien"); modele = 0x74c429dde950bc5ull; btn = X; va(.1); btn = 0; va(1); ck(!grav, "autre moto"); LB.up.tog[k]++; va(.5); ck(grav == 1 && LB.dn.pl[k].st == 0, "plugin arrete : gravite rendue");
    printf("     nez hors direction : %d sur %d\n", travers, nd); ck(nd > 100 && travers * 50 < nd, "nez dans le sens du vol"); ck(!faux, "aucun ordre faux"); krm_lua_close(); printf("%d erreurs\n", er); return er; }
