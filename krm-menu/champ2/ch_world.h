/* ch_world.h - contexte par tick, pools, visee, apparition de vehicules, teleport */
static H ME, VEH; static u8 *MEe, *VEHe; static V3 MP, MV; static u32 g_fr;
#define EVERY(n) (g_fr % (n) == 0)
#define POOL(g, e, i) \
    for (u8 *_p = GP(g), *_b = _p ? *(u8 **)_p : 0, *e = 0; _b && i < *(u32 *)(_p + 0xc) && i < 0x2000; i++) \
        if (*(u32 **)(_p + 0x20) && !((~(*(u32 **)(_p + 0x20))[i]) & 0x1ffff) && (e = _b + (u64)i * *(u32 *)(_p + 8)))
static V3 vel_of(H h) { return NV(N_VEL, h, 0); }
static void vel_set(H h, V3 v) { NC(N_SETVEL, h, v); }
static void pos_set(H h, V3 p, float hd) { NC(N_SETPOS, h, p, hd, 0, 0, 0.f); }
INL float dist(V3 a, V3 b) { return vlen(vsub(a, b)); }
static H me_veh_or_ped(void) { return ok(VEH) ? VEH : ME; }
static int drv(void) { return ok(VEH) && VEHe; }

/* camera rendue */
static V3 cam_dir(void) { V3 f = { GF(0xdc26980), GF(0xdc26984), GF(0xdc26988) }; if (vdot(f, f) < .5f) { u32 c = G32(0xeab6fe8); if (c > 1) c = 0; u64 m = 0xe0c8430ull + c * 0x730; f = ((V3){ -GF(m), -GF(m + 4), -GF(m + 8) }); } return vnorm(f); }
static V3 cam_pos(void) { return NV(N_CAMPOS); }
static V3 los_n;            /* normale du dernier mur touche */
static int los(V3 a, V3 b, int fl, H ign, V3 *hit, H *ent)
{
    static u8 bp[4][32] __attribute__((aligned(32)));
    int h = NI(N_LOSST, a, b, fl, ign, 0); memset(bp, 0, sizeof bp);
    int r = NI(N_LOSGET, h, bp[0], bp[1], bp[2], bp[3], 0);
    if (r != 2 || !*(u32 *)bp[0]) return 0;
    if (hit) *hit = ((V3){ ((float *)bp[1])[0], ((float *)bp[1])[1], ((float *)bp[1])[2] });
    if (ent) *ent = *(H *)bp[3];
    los_n = ((V3){ ((float *)bp[2])[0], ((float *)bp[2])[1], ((float *)bp[2])[2] });
    return 1;
}
static int aim(V3 *hit, H *ent) { V3 c = cam_pos(), d = cam_dir(); if (los(vadd(c, vmul(d, .5f)), vadd(c, vmul(d, 300.f)), 0x1f, ME, hit, ent)) return 1; *hit = vadd(c, vmul(d, 120.f)); if (ent) *ent = (H){ 0, 0 }; return 0; }
static void boom(V3 p, int type, float shake) { NC(N_EXPLO, ME, p, type, 1.f, 1, 0, shake); }
static void bolt_at(V3 p) { NC(N_BOLT); boom(p, 0x21, .6f); }
static int blip_xy(u8 *b, V3 *p) { if (!b || *(u16 *)(b + 0x14a)) return 0; *p = ((V3){ *(float *)(b + 0xd0), *(float *)(b + 0xd4), 0 }); return p->x != 0.f || p->y != 0.f; }
static int waypoint(V3 *p) { return blip_xy(GP(0xb392958ull), p); }
static int objective(V3 *p)
{
    u8 *P = GP(0xeb69488ull), *wp = GP(0xb392958ull); if (!P || !*(u8 **)P) return 0;
    u32 n = *(u32 *)(P + 0xc), sz = *(u32 *)(P + 8), ix = G32(0xb393110ull) >> 8; if (n > 0x4000) return 0;
    if (ix < n && blip_xy(*(u8 **)P + (u64)ix * sz, p)) return 1;
    for (u32 i = 0; i < n; i++) { u8 *b = *(u8 **)P + (u64)i * sz; if (b != wp && !*(u16 *)(b + 0x14a) && (*(u32 *)(b + 0x88) == 0x1857a152u || (*(u32 *)(b + 0x114) & 8)) && blip_xy(b, p)) return 1; }
    return 0;
}

/* ---- file d'apparition de vehicules ---- */
static int c_inside = 0, c_replace = 1, c_max = 0;
static struct { int st, fr, gun, wt; u64 key; V3 dir; float dist; u32 nold; int av; } vs;
static u8 vs_old[4096]; static H vs_last, vs_gun[12]; static int vs_gn;
/* DELETE_PED (0x7033b20) n'efface que les personnages inscrits au script en cours : les notres (cree par 0x57a8970) ne le sont pas, il ne faisait donc rien
 * et les doubles, gardes et zombies restaient. On appelle la fonction qu'il appelle ensuite (0x2cd2150), comme _DELETE_ENTITY_DEFERRED (0x6f6cadf), sous le meme verrou. */
static int ped_kill(u8 *e) { FC(void, 0x401050ull, u64)(0xeab6f10ull); int r = FC(int, 0x2cd2150ull, u8 *)(e) & 255; FC(void, 0x401000ull, u64)(0xeab6f10ull); return r; }
static int veh_del(H h)          /* jamais le vehicule occupe */
{
    u8 *e = he(h); if (!e || etype(e) != 2 || e == VEHe) return 0;
    FC(void, 0x2cca6b0ull, u8 *)(e); return 1;
}
static int spawn_req(u64 key, float d, int gun, V3 dir)
{
    if (vs.st || !key) return 0;
    memset(&vs, 0, sizeof vs); vs.key = key; vs.dist = d; vs.gun = gun; vs.dir = dir; vs.st = 1;
    NC(0x70d1e10ull, key, 0); return 1;
}
static void warp_in(H v, int seat) { NC(N_CFG, ME, 0x33, seat >= 0); NC(N_INTOVEH, ME, v, seat); }
static void spawn_tick(void)
{
    if (!vs.st) return;
    u8 *P = GP(G_VEHP); if (!P || !MEe) { vs.st = 0; return; }
    u32 n = *(u32 *)(P + 0xc); u32 *fl = *(u32 **)(P + 0x20); if (n > sizeof vs_old || !fl) { vs.st = 0; return; }
    if (vs.st == 1) {
        static u8 pr[0xb0] __attribute__((aligned(32))), z[0x60] __attribute__((aligned(32))); static u32 sta[4];
        memset(pr, 0, sizeof pr); memset(z, 0, sizeof z); sta[0] = 0;
        V3 f = efwd(MEe), p = MP; float hd = head_of(f);
        if (vs.gun) { p = vadd(cam_pos(), vmul(vs.dir, 6.f)); hd = head_of(vs.dir); } else { f.z = 0; f = vnorm(f); if (vs.dist < 9.f && !vs.av) p = vadd(p, vadd(f, (V3){ f.y * 3.f, -f.x * 3.f, 0 })); else p = vadd(p, vmul(f, vs.dist)); p.z -= .9f; }   /* a cote, sinon devant */
        *(u64 *)pr = vs.key; *(i32 *)(pr + 0x1c) = -1; memcpy(pr + 0x20, &p, 12); *(float *)(pr + 0x30) = hd;
        pr[0x3a] = 1; pr[0x45] = 1; *(float *)(pr + 0x54) = 3.f;
        if (!vs.fr && !vs.gun && c_replace && veh_del(vs_last)) vs_last = (H){ 0, 0 };
        for (u32 i = 0; i < n; i++) vs_old[i] = (u8)(!((~fl[i]) & 0x1ffff));
        int r = FC(int, 0x71dd370ull, void *, void *, void *)(pr, z, sta);
        if (sta[0] == 1) { if (++vs.fr > 300) { vs.st = 0; NC(0x70d6590ull, vs.key, 0); bad("Véhicule pas chargé"); } return; }
        if (sta[0] != 5 || r == -1) { if (!vs.gun && vs.dist < 9.f && !vs.av) { vs.av = 1; return; } vs.st = 0; NC(0x70d6590ull, vs.key, 0); bad("Pas de place ici"); return; }
        vs.st = 2; vs.wt = 0; return;
    }
    u8 *b = *(u8 **)P; u32 sz = *(u32 *)(P + 8); u8 *hit = 0;
    for (u32 i = 0; b && i < n; i++) {
        if (((~fl[i]) & 0x1ffff) || vs_old[i]) continue;
        u8 *e = b + (u64)i * sz; if (ekey(e) == vs.key && dist(epos(e), MP) < 40.f) { hit = e; break; }
    }
    if (!hit) { if (++vs.wt > 120) { vs.st = 0; NC(0x70d6590ull, vs.key, 0); bad("Véhicule introuvable"); } return; }
    H h = eh(hit); vs.st = 0;
    if (vs.gun) { int k = vs_gn++ % NEL(vs_gun); veh_del(vs_gun[k]); vs_gun[k] = h; vel_set(h, vmul(vs.dir, 45.f)); }
    else {
        vs_last = h;
        if (c_inside && vs.dist < 9.f) { warp_in(h, -1); NC(0x719abf0ull, h, 1, 1, 0); }
        good("Véhicule prêt");
    }
    NC(0x70d6590ull, vs.key, 0);
}

/* ---- teleport ---- */
static struct { int st, fr, ld, in, street; V3 p; float h; V3 back; float pz; int fb; } tp;
static V3 tp_saved; static float tp_sh; static int tp_hs;
static void tp_go(V3 p, float h, int street, float probe)
{
    memset(&tp, 0, sizeof tp); tp.st = 1; tp.p = p; tp.h = h; tp.street = street; tp.pz = probe; tp.back = MP;
    NC(0x70d1af0ull, p, 0, 0); snd(3);
}
static void tp_end(V3 p)
{
    H t = me_veh_or_ped(); pos_set(t, p, tp.h);
    if (ok(VEH)) NC(N_GROUNDED, VEH, 0, 0, 0);
    NC(0x70d0b30ull); tp.st = 0; tp_saved = tp_hs == 1 ? tp_saved : tp.back; if (tp_hs != 1) { tp_sh = 0; tp_hs = 2; }
}
static void tp_tick(void)
{
    if (!tp.st) return;
    H t = me_veh_or_ped();
    if (tp.st == 2) {                                   /* interieur en chargement */
        if (NB(0x6fd76d0ull, tp.in) || ++tp.fr > 150) { tp_end(tp.p); return; }
        pos_set(t, tp.p, tp.h); return;
    }
    static u8 out[32] __attribute__((aligned(32))), o2[32] __attribute__((aligned(32))); memset(out, 0, 32);
    V3 pr = tp.p; pr.z = tp.pz;
    int r = NI(N_WATERP, pr, 1, out);
    if (r) {
        float gz = *(float *)out;
        if (r == 1 && !tp.fb && (!VEHe || (u8)(VEHe[0xfa] - 9) >= 2) && !tp.street) tp.street = 1;   /* eau : rue la plus proche */
        if (tp.street && !tp.fb) {
            tp.fb = 1; memset(out, 0, 32); memset(o2, 0, 32); V3 q = tp.p; q.z = 0;
            if (NB(0x70dc760ull, q, out, o2, 1, 3.f, 0)) {
                float *v = (float *)out; tp.p = ((V3){ v[0], v[1], v[2] }); tp.pz = v[2] + 3.f; tp.h = *(float *)o2 * .017453293f; tp.fr = 0;
                NC(0x70d1280ull, tp.p); pos_set(t, tp.p, tp.h); return;
            }
        }
        tp.p.z = gz + 1.f;
        tp.in = NI(0x6fd8050ull, tp.p);
        if (tp.in) { NC(0x6fd81e0ull, tp.in); tp.st = 2; tp.fr = 0; return; }
        tp_end(tp.p); return;
    }
    if (++tp.fr > 900) { V3 b = tp.back; tp_end(b); bad("Lieu pas chargé : retour"); return; }
    V3 hold = tp.p; if (hold.z < 1.f) hold.z = 60.f;
    if (NB(0x6f73ed0ull, hold)) { if (++tp.ld > 16) { if (tp.pz >= 999.f) { V3 b = tp.back; tp_end(b); bad("Pas de sol ici : retour"); return; } tp.pz = 1000.f; tp.ld = 0; } }
    else tp.ld = 0;
    NC(0x70d1280ull, hold); pos_set(t, hold, tp.h);
}
static void a_tp_wp(int a) { (void)a; V3 p; if (!waypoint(&p)) { bad("Pose d'abord un marqueur sur la carte"); return; } tp_go(p, head_of(efwd(MEe)), 0, 1000.f); say("Téléport au marqueur"); }
static void a_tp_obj(int a) { (void)a; V3 p; if (!objective(&p)) { bad("Aucun objectif sur la carte"); return; } tp_go(p, head_of(efwd(MEe)), 0, 1000.f); say("Téléport à l'objectif"); }
static void a_save(int a) { (void)a; tp_saved = MP; tp_sh = head_of(efwd(MEe)); tp_hs = 1; good("Position gardée"); }
static void a_back(int a) { (void)a; if (!tp_hs) { bad("Aucune position gardée"); return; } V3 p = tp_saved; tp_go(p, tp_sh, 0, p.z + 1.5f); }
static int c_fwd = 25, c_seat, c_near, c_nmin;
static void a_fwd(int a) { (void)a; V3 d = cam_dir(), p = vadd(MP, vmul(d, (float)c_fwd)); if (p.z < MP.z - 1.f && d.z < 0) p.z = MP.z; pos_set(me_veh_or_ped(), p, head_of(d)); snd(3); }
static void a_sky(int a) { (void)a; V3 p = MP; p.z += 600.f; pos_set(me_veh_or_ped(), p, head_of(efwd(MEe))); good("Saut du ciel !"); }
static int veh_idx(u64 k) { for (int i = 0; i < NEL(D_VEH); i++) if (D_VEH[i].k == k) return i; return -1; }
static int veh_kind(u64 k)      /* 1 voiture 2 moto 3 avion 4 bateau */
{
    int i = veh_idx(k); if (i < 0) return 0;
    int f = D_VEH[i].f; return f & 4 ? 3 : f & 8 ? 4 : f & 3 ? 0 : i >= 159 && i < 186 ? 2 : 1;
}
static int free_seat(u8 *e, int pas)
{
    u8 *o = FC(u8 *, 0x4029d0ull, u32)(eid(e)); if (!o) return -2;
    if (!pas) return (~*(u32 *)(o + 0x84)) & 0x1ffff ? -1 : -2;
    u8 *l = FC(u8 *, 0x422430ull, u32)(eid(e)); int n = 2;
    if (l) { u8 *q = *(u8 **)(l + 0x670); if (!q) q = *(u8 **)(l + 0x668); if (q) { n = *(i8_ *)(q + 0x83d); if (n < 0) n = -n; } }
    for (int i = 0; i + 1 < n && i < 15; i++) if ((~*(u32 *)(o + 0x88 + i * 4)) & 0x1ffff) return i;
    return -2;
}
static void a_near(int a)
{
    (void)a; u8 *best = 0; float bd = 1e9f; u32 i = 0;
    POOL(G_VEHP, e, i) {
        if (e == VEHe) continue;
        float d = dist(epos(e), MP); if (d < (float)c_nmin || d >= bd) continue;
        if (c_near && c_near != veh_kind(ekey(e))) continue;
        if (free_seat(e, c_seat) == -2) continue;
        bd = d; best = e;
    }
    if (!best) { bad("Aucun véhicule libre autour"); return; }
    warp_in(eh(best), free_seat(best, c_seat)); good("Dedans !");
}
static void a_lastv(int a) { (void)a; H v = NH(N_LASTVEH); u8 *e = he(v); if (!e) { bad("Pas de dernier véhicule"); return; } int s = free_seat(e, c_seat); if (s == -2) { bad("Place occupée"); return; } warp_in(v, s); snd(3); }
static void a_bring(int a) { (void)a; H v = NH(N_LASTVEH); u8 *e = he(v); if (!e || e == VEHe) { bad("Pas de véhicule à rappeler"); return; } V3 f = efwd(MEe); f.z = 0; pos_set(v, vadd(MP, vmul(vnorm(f), 6.f)), head_of(f)); NC(N_GROUNDED, v, 1, 0, 0); good("Ton véhicule est là"); }
