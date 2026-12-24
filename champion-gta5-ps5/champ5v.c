/* champ5v.c - Champions Menu GTA V PS5 (PPSA04264 v01.010.002), blob plat injecte.
 * Point d'entree : debut gestionnaire natif DOES_CAM_EXIST (base+0x1669710) -> krm_hook.
 * krm_hook refait DOES_CAM_EXIST a l'identique (resultat ecrit, contrairement a Beach)
 * puis execute le tick menu une fois par image (GET_FRAME_COUNT).
 * Natives = appel direct gestionnaire base+offset (carte re/natives/natives_gta5_1010002_map.json). */
#include <stdint.h>

typedef uint64_t u64; typedef uint32_t u32; typedef uint8_t u8;

/* ---- imports remplis par champ5v_load ---- */
typedef struct {
    u64 magic;      /* 'CHAMP5V1' */
    u64 base;       /* base eboot (0x400000 attendu) */
    u64 cam_pool;   /* adresse globale pool cameras (base+0x5087590) */
    u64 ticks;      /* compteur ticks menu (diag, lu par loader) */
    u64 hooks;      /* compteur appels crochet (diag) */
} imp_t;
__attribute__((section(".imp"), used)) volatile imp_t IMP = { 0x3156354d50414843ull };

void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }

/* ---- appel natif ---- */
typedef struct {
    u64 *ret; u32 argc; u32 _p0; u64 *args; u32 datacount; u32 _p1;
    float *orig[4]; float buf[4][4];
} nctx;
typedef void (*nfn)(nctx *);

enum {
    N_GET_FRAME_COUNT = 0x16e1b40, N_DRAW_RECT = 0x16a8900,
    N_SET_TEXT_FONT = 0x16c9610, N_SET_TEXT_SCALE = 0x16c9520, N_SET_TEXT_COLOUR = 0x16c9540,
    N_SET_TEXT_OUTLINE = 0x16c9640, N_SET_TEXT_CENTRE = 0x16c9570,
    N_BEGIN_TEXT_DISPLAY = 0x16c5d60, N_ADD_TEXT_STR = 0x16c7390, N_END_TEXT_DISPLAY = 0x16c5dc0,
    N_IS_DISABLED_CONTROL_PRESSED = 0x1786580, N_IS_DISABLED_CONTROL_JUST_PRESSED = 0x17869a0,
    N_DISABLE_CONTROL_ACTION = 0x17881f0,
    N_BEGIN_FEED_POST = 0x16c1e80, N_END_FEED_POST_TICKER = 0x16c2d20,
    N_PLAY_SOUND_FRONTEND = 0x16568e0,
};

static u64 g_args[32], g_ret[4];
static nctx g_ctx;

static u64 ncall(u32 off, int argc)
{
    g_ctx.ret = g_ret; g_ctx.args = g_args; g_ctx.argc = (u32)argc; g_ctx.datacount = 0; g_ret[0] = 0;
    ((nfn)(IMP.base + off))(&g_ctx);
    for (u32 i = g_ctx.datacount; i > 0; i--) {   /* recopie resultats Vector3 */
        float *o = g_ctx.orig[i - 1];
        o[0] = g_ctx.buf[i - 1][0]; o[2] = g_ctx.buf[i - 1][1]; o[4] = g_ctx.buf[i - 1][2];
    }
    return g_ret[0];
}
static inline u64 F(float f) { union { float f; u32 u; } x; x.f = f; return x.u; }
static inline u64 P(const void *p) { return (u64)p; }

/* ---- wrappers ---- */
static u32 frame_count(void) { return (u32)ncall(N_GET_FRAME_COUNT, 0); }
static void rect(float x, float y, float w, float h, int r, int g, int b, int a)
{ g_args[0] = F(x); g_args[1] = F(y); g_args[2] = F(w); g_args[3] = F(h);
  g_args[4] = r; g_args[5] = g; g_args[6] = b; g_args[7] = a; g_args[8] = 0; ncall(N_DRAW_RECT, 9); }
static void text(const char *s, float x, float y, float sc, int font, int centre, int r, int g, int b, int a)
{
    g_args[0] = font; ncall(N_SET_TEXT_FONT, 1);
    g_args[0] = F(0.0f); g_args[1] = F(sc); ncall(N_SET_TEXT_SCALE, 2);
    g_args[0] = r; g_args[1] = g; g_args[2] = b; g_args[3] = a; ncall(N_SET_TEXT_COLOUR, 4);
    g_args[0] = centre; ncall(N_SET_TEXT_CENTRE, 1);
    ncall(N_SET_TEXT_OUTLINE, 0);
    g_args[0] = P("STRING"); ncall(N_BEGIN_TEXT_DISPLAY, 1);
    g_args[0] = P(s); ncall(N_ADD_TEXT_STR, 1);
    g_args[0] = F(x); g_args[1] = F(y); g_args[2] = 0; ncall(N_END_TEXT_DISPLAY, 3);
}
static int pressed(int c) { g_args[0] = 2; g_args[1] = c; return (int)(u32)ncall(N_IS_DISABLED_CONTROL_PRESSED, 2); }
static int just(int c) { g_args[0] = 2; g_args[1] = c; return (int)(u32)ncall(N_IS_DISABLED_CONTROL_JUST_PRESSED, 2); }
static void disable(int grp, int c) { g_args[0] = grp; g_args[1] = c; g_args[2] = 1; ncall(N_DISABLE_CONTROL_ACTION, 3); }
static void feed(const char *s)
{ g_args[0] = P("STRING"); ncall(N_BEGIN_FEED_POST, 1); g_args[0] = P(s); ncall(N_ADD_TEXT_STR, 1);
  g_args[0] = 0; g_args[1] = 1; ncall(N_END_FEED_POST_TICKER, 2); }
static void sound(const char *n)
{ g_args[0] = (u64)-1; g_args[1] = P(n); g_args[2] = P("HUD_FRONTEND_DEFAULT_SOUNDSET"); g_args[3] = 1; ncall(N_PLAY_SOUND_FRONTEND, 4); }

/* ---- natives noyau (carte re/natives, signatures verifiees 2026-12-12) ---- */
enum {
    N_PLAYER_PED_ID = 0x17c8ed0, N_PLAYER_ID = 0x17c8eb0,
    N_GET_ENTITY_COORDS = 0x168b8a0, N_SET_ENTITY_COORDS_NO_OFFSET = 0x1695770,
    N_SET_ENTITY_HEADING = 0x1695af0, N_SET_ENTITY_VELOCITY = 0x16971c0,
    N_SET_ENTITY_COLLISION = 0x1695630, N_SET_ENTITY_INVINCIBLE = 0x1696160,
    N_GET_FIRST_BLIP_INFO_ID = 0x16ca2b0, N_DOES_BLIP_EXIST = 0x16cd620, N_GET_BLIP_INFO_ID_COORD = 0x16ca570,
    N_GET_GROUND_Z_FOR_3D_COORD = 0x16e1d10,
    N_IS_PED_IN_ANY_VEHICLE = 0x1796030, N_GET_VEHICLE_PED_IS_IN = 0x1798c60, N_SET_PED_INTO_VEHICLE = 0x1797ea0,
    N_SET_PLAYER_INVINCIBLE = 0x17c9430, N_CLEAR_PLAYER_WANTED_LEVEL = 0x17c6340,
    N_SET_SUPER_JUMP_THIS_FRAME = 0x16ed140, N_SET_RUN_SPRINT_MULT = 0x17c9c90,
    N_SET_VEHICLE_FIXED = 0x1853df0, N_SET_VEHICLE_DEFORMATION_FIXED = 0x1853e80, N_SET_VEHICLE_DIRT_LEVEL = 0x18514e0,
    N_SET_VEHICLE_FORWARD_SPEED = 0x1846dd0, N_SET_VEHICLE_ON_GROUND_PROPERLY = 0x1841ed0,
    N_SET_VEHICLE_MOD_KIT = 0x185e540, N_SET_VEHICLE_MOD = 0x185f610, N_GET_NUM_VEHICLE_MODS = 0x185f990,
    N_REQUEST_MODEL = 0x1809550, N_HAS_MODEL_LOADED = 0x1809580, N_IS_MODEL_IN_CDIMAGE = 0x1809840,
    N_CREATE_VEHICLE = 0x183fcc0, N_SET_MODEL_AS_NO_LONGER_NEEDED = 0x1809760,
    N_GIVE_WEAPON_TO_PED = 0x1874d70, N_REMOVE_ALL_PED_WEAPONS = 0x1874fe0, N_SET_PED_INFINITE_AMMO_CLIP = 0x1874bd0,
    N_SET_WEATHER_TYPE_NOW_PERSIST = 0x16e0b40, N_CLEAR_OVERRIDE_WEATHER = 0x16e1400, N_CLEAR_WEATHER_TYPE_PERSIST = 0x16e0fe0,
    N_SET_CLOCK_TIME = 0x1675fd0, N_PAUSE_CLOCK = 0x1676070, N_SET_TIME_SCALE = 0x16e02c0,
    N_GET_GAMEPLAY_CAM_ROT = 0x1670c20, N_GET_DISABLED_CONTROL_NORMAL = 0x1786de0,
};

enum {
    N_SET_PED_CAN_RAGDOLL = 0x17aaa70, N_SET_ENTITY_VISIBLE = 0x1696f60, N_SET_ENTITY_HEALTH = 0x1695e10,
    N_GET_ENTITY_MAX_HEALTH = 0x168bdd0, N_SET_PED_ARMOUR = 0x1797db0, N_GET_PLAYER_MAX_ARMOUR = 0x17c8670,
    N_SET_PLAYER_WANTED_LEVEL = 0x17c5c50, N_SET_PLAYER_WANTED_LEVEL_NOW = 0x17c5e90, N_GET_PLAYER_WANTED_LEVEL = 0x17c6650,
    N_SET_SWIM_MULT = 0x17c9c00, N_SET_PED_MAX_TIME_UNDERWATER = 0x17a13d0,
    N_CLEAR_PED_BLOOD_DAMAGE = 0x17ad150, N_RESET_PED_VISIBLE_DAMAGE = 0x17ac930,
    N_STAT_GET_INT = 0x17e56b0, N_STAT_SET_INT = 0x17e44a0, N_GET_ENTITY_MODEL = 0x168c810,
    N_SET_POLICE_IGNORE_PLAYER = 0x17c6800, N_SET_EVERYONE_IGNORE_PLAYER = 0x17c6940,
};
enum {
    N_REQUEST_IPL = 0x180a440, N_REMOVE_IPL = 0x180a5d0,
    N_SET_EXPLOSIVE_AMMO_THIS_FRAME = 0x16ed050, N_SET_FIRE_AMMO_THIS_FRAME = 0x16ed090, N_SET_EXPLOSIVE_MELEE_THIS_FRAME = 0x16ed100,
    N_SET_PLAYER_WEAPON_DAMAGE_MODIFIER = 0x17cc940,
    N_SET_VEHICLE_DENSITY_TF = 0x1842df0, N_SET_PED_DENSITY_TF = 0x1798e90, N_SET_RANDOM_VEHICLE_DENSITY_TF = 0x1842e30, N_SET_PARKED_VEHICLE_DENSITY_TF = 0x1842e50,
    N_SET_ARTIFICIAL_LIGHTS_STATE = 0x16aba90, N_SET_GRAVITY_LEVEL = 0x16e8fc0, N_SET_VEHICLE_CHEAT_POWER_INCREASE = 0x18620b0,
    N_FORCE_LIGHTNING_FLASH = 0x16e17d0, N_SET_WIND_SPEED = 0x16e16c0, N_SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE = 0x17a1880,
    N_HIDE_HUD_AND_RADAR_TF = 0x16cf880, N_DISPLAY_RADAR = 0x16c89e0, N_SET_RIOT_MODE = 0x16ece40, N_ADD_EXPLOSION = 0x169dc80,
    N_GET_PED_LAST_WEAPON_IMPACT_COORD = 0x1877ad0, N_SET_BEAST_JUMP_TF = 0x16ed1c0, N_SET_PLAYER_MELEE_DMG = 0x17ccac0,
    N_SET_VEH_CUSTOM_PRIMARY = 0x1844590, N_SET_VEH_CUSTOM_SECONDARY = 0x1844820, N_SET_VEH_NEON_ENABLED = 0x1869f90, N_SET_VEH_NEON_COLOUR = 0x1869d90,
    N_SET_VEH_PLATE = 0x184b630, N_SET_VEH_DOOR_OPEN = 0x1849020, N_SET_VEH_DOORS_SHUT = 0x1848d60, N_SET_VEH_REDUCE_GRIP = 0x185b770,
    N_APPLY_FORCE = 0x1690e10, N_SET_PLAYER_MODEL = 0x17c51e0, N_SET_PED_DEFAULT_COMPONENT = 0x17a62d0,
    N_GET_PED_NEARBY_VEHICLES = 0x17b7bd0, N_GET_PED_NEARBY_PEDS = 0x17b7d50, N_EXPLODE_VEHICLE = 0x1843a60,
    N_SET_PLAYER_DEFENSE = 0x17cc9c0, N_SET_TIMECYCLE = 0x16b67f0, N_CLEAR_TIMECYCLE = 0x16b68e0,
    N_ANIMPOSTFX_PLAY = 0x16ba210, N_ANIMPOSTFX_STOP_ALL = 0x16ba3d0, N_SET_VEH_LIGHT_MULT = 0x184a840,
    N_SET_VEH_ENGINE_HEALTH = 0x18554c0, N_SET_VEH_WINDOW_TINT = 0x1860ce0, N_SET_VEH_STRONG_AXLES = 0x1855e70,
    N_SET_SEETHROUGH = 0x16aca90, N_SET_NIGHTVISION = 0x16ab380, N_SET_PED_GRAVITY = 0x17a0940, N_SET_ENTITY_PROOFS = 0x1696820,
    N_SET_GAMEPLAY_CAM_RELATIVE_PITCH = 0x1671320, N_GET_GAMEPLAY_CAM_RELATIVE_PITCH = 0x1671020,
    N_CREATE_CAM = 0x1668fb0, N_SET_CAM_COORD = 0x166a040, N_SET_CAM_ROT = 0x166a110, N_RENDER_SCRIPT_CAMS = 0x1668ea0,
    N_DESTROY_CAM = 0x1669370, N_SET_CAM_ACTIVE = 0x1669750,
    N_GET_GAME_TIMER = 0x16e1b10, N_CREATE_OBJECT = 0x1775570, N_ATTACH_ENTITY_TO_ENTITY = 0x16919f0,
};
#include "tp_data.h"
typedef struct { float x, y, z; } v3;
static v3 ret_v3(void) { v3 v; float *f = (float *)g_ret; v.x = f[0]; v.y = f[2]; v.z = f[4]; return v; }
static float ret_f(void) { return *(float *)g_ret; }

/* joaat (GET_HASH_KEY) en local */
static u32 joaat(const char *s)
{
    u32 h = 0;
    for (; *s; s++) { u8 c = (u8)*s; if (c >= 'A' && c <= 'Z') c += 32; h += c; h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; h += h << 15; return h;
}
/* trigo sans libm */
static float wrapd(float d) { while (d > 180.f) d -= 360.f; while (d < -180.f) d += 360.f; return d; }
static float sin_d(float d)
{
    float x = wrapd(d) * 0.017453293f, s = 1.f;
    if (x > 1.5707963f) x = 3.1415927f - x; else if (x < -1.5707963f) x = -3.1415927f - x;
    float x2 = x * x; (void)s;
    return x * (1.f - x2 / 6.f * (1.f - x2 / 20.f * (1.f - x2 / 42.f * (1.f - x2 / 72.f))));
}
static float cos_d(float d) { return sin_d(d + 90.f); }

/* ---- acces jeu ---- */
static int ped(void) { return (int)(u32)ncall(N_PLAYER_PED_ID, 0); }
static int pid(void) { return (int)(u32)ncall(N_PLAYER_ID, 0); }
static int veh(void)
{
    int p = ped();
    g_args[0] = p; g_args[1] = 0;
    if (!(u32)ncall(N_IS_PED_IN_ANY_VEHICLE, 2)) return 0;
    g_args[0] = p; g_args[1] = 0; return (int)(u32)ncall(N_GET_VEHICLE_PED_IS_IN, 2);
}
static int self_ent(void) { int v = veh(); return v ? v : ped(); }
static v3 coords(int e) { g_args[0] = e; g_args[1] = 1; ncall(N_GET_ENTITY_COORDS, 2); return ret_v3(); }
static void set_coords(int e, float x, float y, float z)
{ g_args[0] = e; g_args[1] = F(x); g_args[2] = F(y); g_args[3] = F(z); g_args[4] = 0; g_args[5] = 0; g_args[6] = 0;
  ncall(N_SET_ENTITY_COORDS_NO_OFFSET, 7); }
static void set_heading(int e, float h) { g_args[0] = e; g_args[1] = F(h); ncall(N_SET_ENTITY_HEADING, 2); }
static v3 cam_rot(void) { g_args[0] = 2; ncall(N_GET_GAMEPLAY_CAM_ROT, 1); return ret_v3(); }
static float stick(int c) { g_args[0] = 0; g_args[1] = c; ncall(N_GET_DISABLED_CONTROL_NORMAL, 2); return ret_f(); }
static void fn2(u32 n, u64 a, u64 b) { g_args[0] = a; g_args[1] = b; ncall(n, 2); }
static void fn1(u32 n, u64 a) { g_args[0] = a; ncall(n, 1); }

/* ---- controles (groupe frontend 2) ---- */
enum { C_RB = 206, C_UP = 172, C_DOWN = 173, C_LEFT = 174, C_RIGHT = 175, C_ACCEPT = 201, C_CANCEL = 202, C_LB = 205, C_LT = 207, C_RT = 208 };

/* ---- etat fonctions ---- */
enum { T_NOCLIP, T_SUPERJUMP, T_RUN, T_GOD, T_NOWANTED, T_VGOD, T_AMMO, T_FREEZETIME, T_SLOWMO, T_NORAGDOLL, T_INVIS, T_OXY, T_SWIM, T_IGNORE, T_EXPAMMO, T_FIREAMMO, T_EXPMELEE, T_DMG, T_NOTRAFFIC, T_BLACKOUT, T_MOONGRAV, T_VPOWER, T_STORM, T_STICKY, T_GHOST, T_TPGUN, T_EXPGUN, T_FIREGUN, T_PUNCH, T_DEF, T_BEAST, T_LOWGRAV, T_RAINBOW, T_NEON, T_DRIFT, T_LIGHTS, T_RIOT, T_NOHUD, T_NORADAR, T_NIGHT, T_THERMAL, T_PROOF, T_COUNT };
static u8 tog[T_COUNT];
static v3 g_saved; static int g_has_saved;

/* TP marqueur : etat sur plusieurs images (collision charge) */
static int tp_state; static float tp_x, tp_y; static int tp_try;
/* apparition vehicule : attente modele */
static u32 sp_hash, sp_obj; static int sp_wait;

static void notif(const char *s) { feed(s); }

static void tp_marker_start(void)
{
    g_args[0] = 8; int b = (int)(u32)ncall(N_GET_FIRST_BLIP_INFO_ID, 1);
    g_args[0] = b; if (!b || !(u32)ncall(N_DOES_BLIP_EXIST, 1)) { notif("~r~Aucun marqueur pose"); return; }
    g_args[0] = b; ncall(N_GET_BLIP_INFO_ID_COORD, 1); v3 c = ret_v3();
    tp_x = c.x; tp_y = c.y; tp_try = 0; tp_state = 1;
    set_coords(self_ent(), tp_x, tp_y, 800.f);
}
static void tp_marker_step(void)
{
    static float gz; static const float Z[] = { 800, 600, 400, 300, 200, 150, 100, 75, 50, 25, 10, 0 };
    int e = self_ent();
    for (unsigned i = 0; i < sizeof Z / sizeof Z[0]; i++) {
        gz = 0;
        g_args[0] = F(tp_x); g_args[1] = F(tp_y); g_args[2] = F(Z[i]); g_args[3] = P(&gz); g_args[4] = 0; g_args[5] = 0;
        if ((u32)ncall(N_GET_GROUND_Z_FOR_3D_COORD, 6)) { set_coords(e, tp_x, tp_y, gz + 1.f); tp_state = 0; notif("Teleporte au marqueur"); return; }
    }
    set_coords(e, tp_x, tp_y, 800.f);
    if (++tp_try > 90) { set_coords(e, tp_x, tp_y, 120.f); tp_state = 0; notif("~y~Sol introuvable, TP a 120 m"); }
}
static void tp_forward(float d)
{
    int e = self_ent(); v3 c = coords(e), r = cam_rot();
    set_coords(e, c.x - sin_d(r.z) * d, c.y + cos_d(r.z) * d, c.z);
}

static void spawn_start(const char *model, int ufo)
{
    sp_obj = 0;
    if (ufo) { sp_obj = joaat("p_spinning_anus_s"); g_args[0] = sp_obj; if ((u32)ncall(N_IS_MODEL_IN_CDIMAGE, 1)) { g_args[0] = sp_obj; ncall(N_REQUEST_MODEL, 1); } else sp_obj = 0; }
    sp_hash = joaat(model);
    g_args[0] = sp_hash; if (!(u32)ncall(N_IS_MODEL_IN_CDIMAGE, 1)) { notif("~r~Modele absent"); sp_hash = 0; return; }
    g_args[0] = sp_hash; ncall(N_REQUEST_MODEL, 1); sp_wait = 0;
}
static void spawn_step(void)
{
    int objok = 1;
    if (sp_obj) { g_args[0] = sp_obj; objok = (int)(u32)ncall(N_HAS_MODEL_LOADED, 1); if (!objok) { g_args[0] = sp_obj; ncall(N_REQUEST_MODEL, 1); } }
    g_args[0] = sp_hash;
    if (!(u32)ncall(N_HAS_MODEL_LOADED, 1) || !objok) {
        g_args[0] = sp_hash; ncall(N_REQUEST_MODEL, 1);
        if (++sp_wait > 300) { notif("~r~Chargement modele trop long"); sp_hash = 0; }
        return;
    }
    int p = ped(), old = veh(); v3 c = coords(p), r = cam_rot();
    (void)old;
    g_args[0] = sp_hash; g_args[1] = F(c.x - sin_d(r.z) * 3.f); g_args[2] = F(c.y + cos_d(r.z) * 3.f); g_args[3] = F(c.z + 0.5f);
    g_args[4] = F(r.z); g_args[5] = 0; g_args[6] = 0; g_args[7] = 0;
    int v = (int)(u32)ncall(N_CREATE_VEHICLE, 8);
    if (v) {
        g_args[0] = p; g_args[1] = v; g_args[2] = (u64)-1; ncall(N_SET_PED_INTO_VEHICLE, 3);
        if (sp_obj) {   /* OVNI : helico invisible + modele OVNI attache */
            g_args[0] = sp_obj; g_args[1] = F(c.x); g_args[2] = F(c.y); g_args[3] = F(c.z + 10.f); g_args[4] = 0; g_args[5] = 0; g_args[6] = 0;
            int o = (int)(u32)ncall(N_CREATE_OBJECT, 7);
            if (o) {
                g_args[0] = o; g_args[1] = 0; g_args[2] = 0; ncall(N_SET_ENTITY_COLLISION, 3);
                g_args[0] = o; g_args[1] = v; g_args[2] = 0; g_args[3] = F(0); g_args[4] = F(0); g_args[5] = F(0); g_args[6] = F(0); g_args[7] = F(0); g_args[8] = F(0);
                g_args[9] = 0; g_args[10] = 0; g_args[11] = 0; g_args[12] = 0; g_args[13] = 2; g_args[14] = 1; g_args[15] = 0; ncall(N_ATTACH_ENTITY_TO_ENTITY, 16);
                g_args[0] = v; g_args[1] = 0; g_args[2] = 0; ncall(N_SET_ENTITY_VISIBLE, 3);
            }
            g_args[0] = sp_obj; ncall(N_SET_MODEL_AS_NO_LONGER_NEEDED, 1); sp_obj = 0;
        }
        notif("Vehicule apparu");
    }
    else notif("~r~Creation vehicule echouee");
    g_args[0] = sp_hash; ncall(N_SET_MODEL_AS_NO_LONGER_NEEDED, 1);
    sp_hash = 0;
}

static const char *const WEAPONS[] = {
    "WEAPON_KNIFE", "WEAPON_BAT", "WEAPON_PISTOL", "WEAPON_COMBATPISTOL", "WEAPON_APPISTOL", "WEAPON_PISTOL50",
    "WEAPON_REVOLVER", "WEAPON_STUNGUN", "WEAPON_MICROSMG", "WEAPON_SMG", "WEAPON_ASSAULTSMG", "WEAPON_COMBATPDW",
    "WEAPON_ASSAULTRIFLE", "WEAPON_CARBINERIFLE", "WEAPON_ADVANCEDRIFLE", "WEAPON_SPECIALCARBINE", "WEAPON_BULLPUPRIFLE",
    "WEAPON_MG", "WEAPON_COMBATMG", "WEAPON_MINIGUN", "WEAPON_PUMPSHOTGUN", "WEAPON_SAWNOFFSHOTGUN", "WEAPON_ASSAULTSHOTGUN",
    "WEAPON_HEAVYSHOTGUN", "WEAPON_SNIPERRIFLE", "WEAPON_HEAVYSNIPER", "WEAPON_MARKSMANRIFLE", "WEAPON_GRENADELAUNCHER",
    "WEAPON_RPG", "WEAPON_HOMINGLAUNCHER", "WEAPON_RAILGUN", "WEAPON_FIREWORK", "WEAPON_GRENADE", "WEAPON_STICKYBOMB",
    "WEAPON_MOLOTOV", "WEAPON_PROXMINE", "WEAPON_FLARE", "WEAPON_PARACHUTE",
};

/* ---- menu ---- */
enum { K_PAGE, K_ACT, K_TOG, K_TPX };
typedef struct { const char *label; u8 kind; u8 arg; u8 val; const char *s; } item;
enum { A_TPMARK, A_TPFWD, A_SAVE, A_LOADPOS, A_SPAWN, A_FIX, A_BOOST, A_FLIP, A_TUNE, A_ALLW, A_NOW, A_WEATHER, A_WNAT, A_HOUR, A_HEAL, A_ARMOR, A_CLEAN, A_WUP, A_WDOWN, A_MONEY, A_SUICIDE, A_FAST, A_PLATE, A_DOORSO, A_DOORSC, A_JUMP, A_TINT, A_EXPLV, A_ARMORV, A_BLOWCARS, A_BURNPEDS, A_FLYPEDS, A_TC, A_TCCLR, A_FX, A_FXCLR, A_MODEL };

static const item P0[] = { { "Joueur", K_PAGE, 5 }, { "Téléportation", K_PAGE, 6 }, { "Déplacement", K_PAGE, 1 }, { "Monde", K_PAGE, 7 },
    { "Véhicule", K_PAGE, 2 }, { "Armes", K_PAGE, 3 }, { "Environnement", K_PAGE, 4 } };
static const item P1[] = {
    { "TP au marqueur", K_ACT, A_TPMARK }, { "TP en avant (5 m)", K_ACT, A_TPFWD },
    { "Sauver position", K_ACT, A_SAVE }, { "TP position sauvée", K_ACT, A_LOADPOS },
    { "No-clip (R1 + Bas)", K_TOG, T_NOCLIP }, { "Traverser les murs", K_TOG, T_GHOST }, { "Super saut", K_TOG, T_SUPERJUMP }, { "Course rapide", K_TOG, T_RUN },
    { "Nage rapide", K_TOG, T_SWIM },
};
static const item P5[] = {
    { "Invincible", K_TOG, T_GOD }, { "Soigner", K_ACT, A_HEAL }, { "Armure max", K_ACT, A_ARMOR }, { "Nettoyer", K_ACT, A_CLEAN },
    { "Jamais recherché", K_TOG, T_NOWANTED }, { "Recherche +1", K_ACT, A_WUP }, { "Recherche -1", K_ACT, A_WDOWN },
    { "Ignoré par tous", K_TOG, T_IGNORE }, { "Pas de ragdoll", K_TOG, T_NORAGDOLL }, { "Invisible", K_TOG, T_INVIS },
    { "Oxygène infini", K_TOG, T_OXY }, { "Méga saut", K_TOG, T_BEAST }, { "Super poings", K_TOG, T_PUNCH },
    { "Défense x10", K_TOG, T_DEF }, { "Anti-tout (feu, balles, chocs)", K_TOG, T_PROOF }, { "Gravité basse", K_TOG, T_LOWGRAV },
    { "Devenir Michael", K_ACT, A_MODEL, 0, "player_zero" }, { "Devenir Franklin", K_ACT, A_MODEL, 0, "player_one" },
    { "Devenir Trevor", K_ACT, A_MODEL, 0, "player_two" }, { "Devenir Alien", K_ACT, A_MODEL, 0, "s_m_m_movalien_01" },
    { "Devenir Chop", K_ACT, A_MODEL, 0, "a_c_chop" }, { "Devenir Puma", K_ACT, A_MODEL, 0, "a_c_mtlion" },
    { "Devenir Chimpanzé", K_ACT, A_MODEL, 0, "a_c_chimp" }, { "Devenir Mime", K_ACT, A_MODEL, 0, "s_m_y_mime" }, { "Argent +1 milliard", K_ACT, A_MONEY, 1 }, { "Argent max (2,1 milliards)", K_ACT, A_MONEY, 2 }, { "Suicide", K_ACT, A_SUICIDE },
};
static const item P7[] = {
    { "Émeute", K_TOG, T_RIOT }, { "Exploser voitures proches", K_ACT, A_BLOWCARS }, { "Brûler piétons proches", K_ACT, A_BURNPEDS },
    { "Piétons s'envolent", K_ACT, A_FLYPEDS }, { "Masquer HUD", K_TOG, T_NOHUD }, { "Radar coupé", K_TOG, T_NORADAR },
    { "Vision nocturne", K_TOG, T_NIGHT }, { "Vision thermique", K_TOG, T_THERMAL },
    { "Filtre cinéma", K_ACT, A_TC, 0, "NG_filmic01" }, { "Filtre rouge", K_ACT, A_TC, 0, "REDMIST_blend" }, { "Filtre ivre", K_ACT, A_TC, 0, "drug_wobbly" },
    { "Filtre noir & blanc", K_ACT, A_TC, 0, "BlackOut" }, { "Filtre néon", K_ACT, A_TC, 0, "MP_Bull_tost" }, { "Retirer filtre", K_ACT, A_TCCLR },
    { "Effet aliens", K_ACT, A_FX, 0, "DrugsMichaelAliensFight" }, { "Effet DMT", K_ACT, A_FX, 0, "DMT_flight" }, { "Effet turbo", K_ACT, A_FX, 0, "RaceTurbo" },
    { "Effet vision Chop", K_ACT, A_FX, 0, "ChopVision" }, { "Effet mort", K_ACT, A_FX, 0, "DeathFailOut" }, { "Retirer effets", K_ACT, A_FXCLR },
};
static const item P6[] = {
    { "Secrets & OVNI", K_PAGE, 100 }, { "Pièces vaisseau", K_PAGE, 101 }, { "Lettres", K_PAGE, 102 }, { "Pièces sous-marin", K_PAGE, 103 },
    { "Déchets nucléaires", K_PAGE, 104 }, { "Peyotls", K_PAGE, 105 }, { "Panneaux à vendre", K_PAGE, 106 },
    { "Paquets cachés", K_PAGE, 107 }, { "Tracts Epsilon", K_PAGE, 108 }, { "Véhicules Epsilon", K_PAGE, 109 },
    { "Cascades", K_PAGE, 110 }, { "Lieux connus", K_PAGE, 111 }, { "En hauteur", K_PAGE, 112 },
    { "Sous l'eau", K_PAGE, 113 }, { "Sûrs", K_PAGE, 114 },
};
static const item P2[] = {
    { "Réparer", K_ACT, A_FIX }, { "Invincible", K_TOG, T_VGOD }, { "Boost", K_ACT, A_BOOST },
    { "Remettre sur roues", K_ACT, A_FLIP }, { "Tuning max", K_ACT, A_TUNE },
    { "Puissance x3", K_TOG, T_VPOWER }, { "Collé à la moto", K_TOG, T_STICKY },
    { "Peinture arc-en-ciel", K_TOG, T_RAINBOW }, { "Néons arc-en-ciel", K_TOG, T_NEON }, { "Drift", K_TOG, T_DRIFT }, { "Phares x10", K_TOG, T_LIGHTS },
    { "Plaque CHAMPION", K_ACT, A_PLATE }, { "Ouvrir portes", K_ACT, A_DOORSO }, { "Fermer portes", K_ACT, A_DOORSC },
    { "Saut véhicule", K_ACT, A_JUMP }, { "Vitres noires", K_ACT, A_TINT }, { "Blindage (moteur, essieux)", K_ACT, A_ARMORV },
    { "Exploser véhicule", K_ACT, A_EXPLV },
    { "Adder", K_ACT, A_SPAWN, 0, "adder" }, { "Zentorno", K_ACT, A_SPAWN, 0, "zentorno" }, { "T20", K_ACT, A_SPAWN, 0, "t20" },
    { "Kuruma blindée", K_ACT, A_SPAWN, 0, "kuruma2" }, { "Insurgent", K_ACT, A_SPAWN, 0, "insurgent" },
    { "Sanchez", K_ACT, A_SPAWN, 0, "sanchez" }, { "Buzzard", K_ACT, A_SPAWN, 0, "buzzard" }, { "Hydra", K_ACT, A_SPAWN, 0, "hydra" },
    { "OVNI pilotable", K_ACT, A_SPAWN, 9, "buzzard2" }, { "Space Docker", K_ACT, A_SPAWN, 0, "dune2" },
    { "Oppressor Mk II", K_ACT, A_SPAWN, 0, "oppressor2" }, { "Deluxo", K_ACT, A_SPAWN, 0, "deluxo" }, { "Scramjet", K_ACT, A_SPAWN, 0, "scramjet" },
    { "Vigilante", K_ACT, A_SPAWN, 0, "vigilante" }, { "Ruiner 2000", K_ACT, A_SPAWN, 0, "ruiner2" }, { "Thruster (jetpack)", K_ACT, A_SPAWN, 0, "thruster" },
    { "Stromberg", K_ACT, A_SPAWN, 0, "stromberg" }, { "Toreador", K_ACT, A_SPAWN, 0, "toreador" }, { "Lazer", K_ACT, A_SPAWN, 0, "lazer" },
    { "Avenger", K_ACT, A_SPAWN, 0, "avenger" }, { "Akula", K_ACT, A_SPAWN, 0, "akula" }, { "Hunter", K_ACT, A_SPAWN, 0, "hunter" },
    { "B-11 Strikeforce", K_ACT, A_SPAWN, 0, "strikeforce" }, { "Volatol", K_ACT, A_SPAWN, 0, "volatol" },
};
static const item P3[] = { { "Toutes les armes", K_ACT, A_ALLW }, { "Munitions infinies", K_TOG, T_AMMO }, { "Retirer armes", K_ACT, A_NOW },
    { "Balles explosives", K_TOG, T_EXPAMMO }, { "Balles incendiaires", K_TOG, T_FIREAMMO }, { "Poings explosifs", K_TOG, T_EXPMELEE },
    { "Dégâts x10", K_TOG, T_DMG }, { "Arme téléporteur", K_TOG, T_TPGUN }, { "Arme explosive (impact)", K_TOG, T_EXPGUN },
    { "Arme incendiaire (impact)", K_TOG, T_FIREGUN } };
static const item P4[] = {
    { "Météo naturelle", K_ACT, A_WNAT },
    { "Ensoleillé", K_ACT, A_WEATHER, 0, "EXTRASUNNY" }, { "Dégagé", K_ACT, A_WEATHER, 0, "CLEAR" }, { "Nuageux", K_ACT, A_WEATHER, 0, "CLOUDS" },
    { "Couvert", K_ACT, A_WEATHER, 0, "OVERCAST" }, { "Pluie", K_ACT, A_WEATHER, 0, "RAIN" }, { "Orage", K_ACT, A_WEATHER, 0, "THUNDER" },
    { "Brouillard", K_ACT, A_WEATHER, 0, "FOGGY" }, { "Neige", K_ACT, A_WEATHER, 0, "XMAS" }, { "Halloween", K_ACT, A_WEATHER, 0, "HALLOWEEN" },
    { "Heure 06:00", K_ACT, A_HOUR, 6 }, { "Heure 12:00", K_ACT, A_HOUR, 12 }, { "Heure 18:00", K_ACT, A_HOUR, 18 }, { "Heure 00:00", K_ACT, A_HOUR, 0 },
    { "Figer l'heure", K_TOG, T_FREEZETIME }, { "Ralenti", K_TOG, T_SLOWMO },
    { "Zéro trafic & piétons", K_TOG, T_NOTRAFFIC }, { "Panne de courant", K_TOG, T_BLACKOUT }, { "Gravité lunaire", K_TOG, T_MOONGRAV },
    { "Orage électrique", K_TOG, T_STORM },
    { "Vitesse jeu x1", K_ACT, A_FAST, 1 }, { "Vitesse jeu x2", K_ACT, A_FAST, 2 }, { "Vitesse jeu x3", K_ACT, A_FAST, 3 },
    { "Vitesse jeu x4", K_ACT, A_FAST, 4 }, { "Vitesse jeu x5", K_ACT, A_FAST, 5 },
};
typedef struct { const char *title; const item *it; int n; } page;
#define PG(t, a) { t, a, (int)(sizeof a / sizeof a[0]) }
static const page PAGES[] = { PG("CHAMPIONS MENU", P0), PG("Déplacement", P1), PG("Véhicule", P2), PG("Armes", P3), PG("Environnement", P4), PG("Joueur", P5), PG("Téléportation", P6), PG("Monde", P7) };
static item g_tmp;
static int page_n(int p) { return p >= 100 ? TPC[p - 100].n : PAGES[p].n; }
static const char *page_title(int p) { return p >= 100 ? TPC[p - 100].t : PAGES[p].title; }
static const item *page_item(int p, int i)
{ if (p < 100) return &PAGES[p].it[i];
  g_tmp.label = TPD[TPC[p - 100].a + i].n; g_tmp.kind = K_TPX; g_tmp.arg = 0; g_tmp.val = 0; g_tmp.s = 0; return &g_tmp; }
static int g_stk_p[4], g_stk_s[4], g_depth;

static int g_fast = 1;
#define OFF_TS_REQ 0x3f38f04u   /* SET_TIME_SCALE : valeur demandee */
#define OFF_TS_CUR 0x3f38ef4u   /* echelle appliquee */
#define OFF_TS_LIM1 0x3f38f00u  /* jeu lit partout min(REQ, LIM1, CUR, LIM2) */
#define OFF_TS_LIM2 0x3f38f0cu
static void set_ts(float v)
{
    u64 b = IMP.base;
    *(volatile float *)(b + OFF_TS_REQ) = v; *(volatile float *)(b + OFF_TS_CUR) = v;
    *(volatile float *)(b + OFF_TS_LIM1) = v; *(volatile float *)(b + OFF_TS_LIM2) = v;
}
static int g_open, g_page, g_sel, g_scroll, g_greeted;
static u32 g_last_frame = 0xffffffffu;

static void noclip_on(void); static void noclip_off(void);
static void force_up(int e, float z)
{ g_args[0] = e; g_args[1] = 1; g_args[2] = F(0); g_args[3] = F(0); g_args[4] = F(z); g_args[5] = F(0); g_args[6] = F(0); g_args[7] = F(0);
  g_args[8] = 0; g_args[9] = 0; g_args[10] = 1; g_args[11] = 1; g_args[12] = 0; g_args[13] = 1; ncall(N_APPLY_FORCE, 14); }
static void nearby(int what)
{
    static u64 arr[1 + 40]; int p = ped(); arr[0] = 40;
    g_args[0] = p; g_args[1] = P(arr);
    int n;
    if (what == A_BLOWCARS) { n = (int)(u32)ncall(N_GET_PED_NEARBY_VEHICLES, 2); }
    else { g_args[2] = (u64)-1; n = (int)(u32)ncall(N_GET_PED_NEARBY_PEDS, 3); }
    int me = veh();
    for (int k = 0; k < n && k < 40; k++) {
        int e = (int)(u32)arr[1 + k]; if (!e || e == me) continue;
        if (what == A_BLOWCARS) { g_args[0] = e; g_args[1] = 1; g_args[2] = 0; ncall(N_EXPLODE_VEHICLE, 3); }
        else if (what == A_BURNPEDS) { v3 c = coords(e); g_args[0] = F(c.x); g_args[1] = F(c.y); g_args[2] = F(c.z); g_args[3] = 3; g_args[4] = F(1.f); g_args[5] = 1; g_args[6] = 0; g_args[7] = F(0.f); g_args[8] = 0; ncall(N_ADD_EXPLOSION, 9); }
        else force_up(e, 40.f);
    }
    notif(n ? "Fait" : "Personne autour");
}
/* changement modele joueur : attente chargement */
static u32 md_hash; static int md_wait;
static void model_start(const char *m)
{ md_hash = joaat(m); g_args[0] = md_hash; if (!(u32)ncall(N_IS_MODEL_IN_CDIMAGE, 1)) { notif("~r~Modele absent"); md_hash = 0; return; }
  g_args[0] = md_hash; ncall(N_REQUEST_MODEL, 1); md_wait = 0; }
static void model_step(void)
{
    g_args[0] = md_hash;
    if (!(u32)ncall(N_HAS_MODEL_LOADED, 1)) { g_args[0] = md_hash; ncall(N_REQUEST_MODEL, 1); if (++md_wait > 300) md_hash = 0; return; }
    fn2(N_SET_PLAYER_MODEL, pid(), md_hash); fn1(N_SET_PED_DEFAULT_COMPONENT, ped());
    g_args[0] = md_hash; ncall(N_SET_MODEL_AS_NO_LONGER_NEEDED, 1); md_hash = 0;
}
static void on_toggle(int t)
{
    int on = tog[t];
    switch (t) {
    case T_GOD: fn2(N_SET_PLAYER_INVINCIBLE, pid(), on); break;
    case T_RUN: g_args[0] = pid(); g_args[1] = F(on ? 1.49f : 1.0f); ncall(N_SET_RUN_SPRINT_MULT, 2); break;
    case T_VGOD: { int v = veh(); if (v) fn2(N_SET_ENTITY_INVINCIBLE, v, on); } break;
    case T_AMMO: fn2(N_SET_PED_INFINITE_AMMO_CLIP, ped(), on); break;
    case T_FREEZETIME: fn1(N_PAUSE_CLOCK, on); break;
    case T_SLOWMO: fn1(N_SET_TIME_SCALE, F(on ? 0.4f : 1.0f)); break;
    case T_NORAGDOLL: fn2(N_SET_PED_CAN_RAGDOLL, ped(), !on); break;
    case T_INVIS: g_args[0] = ped(); g_args[1] = !on; g_args[2] = 0; ncall(N_SET_ENTITY_VISIBLE, 3); break;
    case T_OXY: fn2(N_SET_PED_MAX_TIME_UNDERWATER, ped(), F(on ? 1000000.f : 30.f)); break;
    case T_SWIM: g_args[0] = pid(); g_args[1] = F(on ? 1.49f : 1.0f); ncall(N_SET_SWIM_MULT, 2); break;
    case T_IGNORE: fn2(N_SET_POLICE_IGNORE_PLAYER, pid(), on); fn2(N_SET_EVERYONE_IGNORE_PLAYER, pid(), on); break;
    case T_DMG: g_args[0] = pid(); g_args[1] = F(on ? 10.f : 1.f); ncall(N_SET_PLAYER_WEAPON_DAMAGE_MODIFIER, 2); break;
    case T_BLACKOUT: fn1(N_SET_ARTIFICIAL_LIGHTS_STATE, on); break;
    case T_MOONGRAV: fn1(N_SET_GRAVITY_LEVEL, on ? 2 : 0); break;
    case T_STORM: if (on) { ncall(N_CLEAR_OVERRIDE_WEATHER, 0); fn1(N_SET_WEATHER_TYPE_NOW_PERSIST, P("THUNDER")); fn1(N_SET_WIND_SPEED, F(12.f)); } else fn1(N_SET_WIND_SPEED, F(-1.f)); break;
    case T_STICKY: fn2(N_SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE, ped(), on ? 1 : 0); break;
    case T_VPOWER: { int v = veh(); if (v && !on) fn2(N_SET_VEHICLE_CHEAT_POWER_INCREASE, v, F(1.f)); } break;
    case T_NOCLIP: if (on) noclip_on(); else noclip_off(); break;
    case T_PUNCH: g_args[0] = pid(); g_args[1] = F(on ? 100.f : 1.f); g_args[2] = 0; ncall(N_SET_PLAYER_MELEE_DMG, 3); break;
    case T_DEF: fn2(N_SET_PLAYER_DEFENSE, pid(), F(on ? 0.1f : 1.f)); break;
    case T_PROOF: { int p = ped(); g_args[0] = p; for (int k = 1; k < 9; k++) g_args[k] = on; ncall(N_SET_ENTITY_PROOFS, 9); } break;
    case T_LOWGRAV: fn2(N_SET_PED_GRAVITY, ped(), !on); break;
    case T_DRIFT: { int v = veh(); if (v) fn2(N_SET_VEH_REDUCE_GRIP, v, on); } break;
    case T_LIGHTS: { int v = veh(); if (v) fn2(N_SET_VEH_LIGHT_MULT, v, F(on ? 10.f : 1.f)); } break;
    case T_RIOT: fn1(N_SET_RIOT_MODE, on); break;
    case T_NORADAR: fn1(N_DISPLAY_RADAR, !on); break;
    case T_NIGHT: fn1(N_SET_NIGHTVISION, on); break;
    case T_THERMAL: fn1(N_SET_SEETHROUGH, on); break;
    case T_NEON: { int v = veh(); if (v) for (int k = 0; k < 4; k++) { g_args[0] = v; g_args[1] = k; g_args[2] = on; ncall(N_SET_VEH_NEON_ENABLED, 3); } } break;
    case T_GHOST: if (!on) { g_args[0] = ped(); g_args[1] = 1; g_args[2] = 0; ncall(N_SET_ENTITY_COLLISION, 3); } break;
    }
}
static void do_action(const item *it)
{
    int v;
    switch (it->arg) {
    case A_TPMARK: tp_marker_start(); break;
    case A_TPFWD: tp_forward(5.f); break;
    case A_SAVE: g_saved = coords(self_ent()); g_has_saved = 1; notif("Position sauvée"); break;
    case A_LOADPOS: if (g_has_saved) set_coords(self_ent(), g_saved.x, g_saved.y, g_saved.z); else notif("~r~Aucune position"); break;
    case A_SPAWN: if (!sp_hash) spawn_start(it->s, it->val == 9); break;
    case A_FIX: if ((v = veh())) { fn1(N_SET_VEHICLE_FIXED, v); fn1(N_SET_VEHICLE_DEFORMATION_FIXED, v); fn2(N_SET_VEHICLE_DIRT_LEVEL, v, F(0.f)); notif("Réparé"); } else notif("~r~Pas en véhicule"); break;
    case A_BOOST: if ((v = veh())) fn2(N_SET_VEHICLE_FORWARD_SPEED, v, F(70.f)); break;
    case A_FLIP: if ((v = veh())) fn2(N_SET_VEHICLE_ON_GROUND_PROPERLY, v, F(5.f)); break;
    case A_TUNE:
        if (!(v = veh())) { notif("~r~Pas en véhicule"); break; }
        fn2(N_SET_VEHICLE_MOD_KIT, v, 0);
        for (int m = 0; m < 50; m++) {
            if (m == 23 || m == 24) continue;   /* roues : garder origine */
            g_args[0] = v; g_args[1] = m; int n = (int)(u32)ncall(N_GET_NUM_VEHICLE_MODS, 2);
            if (n > 0) { g_args[0] = v; g_args[1] = m; g_args[2] = n - 1; g_args[3] = 0; ncall(N_SET_VEHICLE_MOD, 4); }
        }
        notif("Tuning max"); break;
    case A_ALLW: { int p = ped();
        for (unsigned i = 0; i < sizeof WEAPONS / sizeof WEAPONS[0]; i++) {
            g_args[0] = p; g_args[1] = joaat(WEAPONS[i]); g_args[2] = 9999; g_args[3] = 0; g_args[4] = 0; ncall(N_GIVE_WEAPON_TO_PED, 5);
        }
        notif("Armes données"); } break;
    case A_NOW: fn2(N_REMOVE_ALL_PED_WEAPONS, ped(), 1); break;
    case A_WEATHER: ncall(N_CLEAR_OVERRIDE_WEATHER, 0); fn1(N_SET_WEATHER_TYPE_NOW_PERSIST, P(it->s)); break;
    case A_WNAT: ncall(N_CLEAR_WEATHER_TYPE_PERSIST, 0); ncall(N_CLEAR_OVERRIDE_WEATHER, 0); break;
    case A_HEAL: { int p = ped(); fn1(N_GET_ENTITY_MAX_HEALTH, p); int mh = (int)(u32)g_ret[0];
        g_args[0] = p; g_args[1] = mh; g_args[2] = 0; g_args[3] = 0; ncall(N_SET_ENTITY_HEALTH, 4); notif("Soigné"); } break;
    case A_ARMOR: { fn1(N_GET_PLAYER_MAX_ARMOUR, pid()); int ma = (int)(u32)g_ret[0]; fn2(N_SET_PED_ARMOUR, ped(), ma); } break;
    case A_CLEAN: fn1(N_CLEAR_PED_BLOOD_DAMAGE, ped()); fn1(N_RESET_PED_VISIBLE_DAMAGE, ped()); break;
    case A_WUP: case A_WDOWN: { int pl = pid(); fn1(N_GET_PLAYER_WANTED_LEVEL, pl); int w = (int)(u32)g_ret[0] + (it->arg == A_WUP ? 1 : -1);
        if (w < 0) w = 0; if (w > 5) w = 5;
        g_args[0] = pl; g_args[1] = w; g_args[2] = 0; ncall(N_SET_PLAYER_WANTED_LEVEL, 3); fn2(N_SET_PLAYER_WANTED_LEVEL_NOW, pl, 0); } break;
    case A_MONEY: { fn1(N_GET_ENTITY_MODEL, ped()); u32 m = (u32)g_ret[0]; const char *st = 0;
        if (m == joaat("player_zero")) st = "SP0_TOTAL_CASH"; else if (m == joaat("player_one")) st = "SP1_TOTAL_CASH"; else if (m == joaat("player_two")) st = "SP2_TOTAL_CASH";
        if (!st) { notif("~r~Personnage inconnu"); break; }
        static int cash; cash = 0; u32 h = joaat(st);
        g_args[0] = h; g_args[1] = P(&cash); g_args[2] = (u64)-1; ncall(N_STAT_GET_INT, 3);
        long long nv = it->val == 2 ? 2147483647LL : (long long)cash + 1000000000LL; if (nv > 2147483647LL) nv = 2147483647LL;
        g_args[0] = h; g_args[1] = (u64)(u32)(int)nv; g_args[2] = 1; ncall(N_STAT_SET_INT, 3); notif(it->val == 2 ? "Argent max" : "+1 milliard $"); } break;
    case A_SUICIDE: g_args[0] = ped(); g_args[1] = 0; g_args[2] = 0; g_args[3] = 0; ncall(N_SET_ENTITY_HEALTH, 4); break;
    case A_FAST: g_fast = it->val; if (g_fast == 1) set_ts(1.f); break;
    case A_PLATE: if ((v = veh())) fn2(N_SET_VEH_PLATE, v, P("CHAMPION")); break;
    case A_DOORSO: if ((v = veh())) for (int k = 0; k < 6; k++) { g_args[0] = v; g_args[1] = k; g_args[2] = 0; g_args[3] = 0; ncall(N_SET_VEH_DOOR_OPEN, 4); } break;
    case A_DOORSC: if ((v = veh())) fn2(N_SET_VEH_DOORS_SHUT, v, 0); break;
    case A_JUMP: if ((v = veh())) force_up(v, 12.f); break;
    case A_TINT: if ((v = veh())) fn2(N_SET_VEH_WINDOW_TINT, v, 1); break;
    case A_ARMORV: if ((v = veh())) { fn2(N_SET_VEH_ENGINE_HEALTH, v, F(1000.f)); fn2(N_SET_VEH_STRONG_AXLES, v, 1); notif("Blindé"); } break;
    case A_EXPLV: if ((v = veh())) { g_args[0] = v; g_args[1] = 1; g_args[2] = 0; ncall(N_EXPLODE_VEHICLE, 3); } break;
    case A_BLOWCARS: case A_BURNPEDS: case A_FLYPEDS: nearby(it->arg); break;
    case A_TC: fn1(N_SET_TIMECYCLE, P(it->s)); break;
    case A_TCCLR: ncall(N_CLEAR_TIMECYCLE, 0); break;
    case A_FX: g_args[0] = P(it->s); g_args[1] = 0; g_args[2] = 1; ncall(N_ANIMPOSTFX_PLAY, 3); break;
    case A_FXCLR: ncall(N_ANIMPOSTFX_STOP_ALL, 0); break;
    case A_MODEL: if (!md_hash) model_start(it->s); break;
    case A_HOUR: g_args[0] = it->val; g_args[1] = 0; g_args[2] = 0; ncall(N_SET_CLOCK_TIME, 3); break;
    }
}

static void ipl_list(const char *l, u32 n)
{
    static char b[64];
    while (l && *l) {
        int k = 0; while (*l && *l != '|' && k < 63) b[k++] = *l++;
        b[k] = 0; if (*l == '|') l++;
        g_args[0] = P(b); ncall(n, 1);
    }
}
static void tp_entry(const tpl *t)
{
    ipl_list(t->rm, N_REMOVE_IPL);
    ipl_list(t->ipl, N_REQUEST_IPL);
    int e = self_ent();
    if (t->z > 900.f && e == ped()) {   /* ciel : parachute */
        g_args[0] = e; g_args[1] = joaat("GADGET_PARACHUTE"); g_args[2] = 1; g_args[3] = 0; g_args[4] = 0; ncall(N_GIVE_WEAPON_TO_PED, 5);
    }
    set_coords(e, t->x, t->y, t->z);
}
/* no-clip identique GTA VI (noclip2_rt.S) : R1+Bas on/off, R2 seul quitte, stick gauche suit camera,
   R1 monte, L1 descend, L2 vitesse suivante (10), L2 maintenu 2,5 s = vitesse 1, vehicule deplace si dedans */
static const float NCV[10] = { 0.10f, 0.22f, 0.5f, 1.0f, 1.75f, 2.75f, 4.0f, 6.0f, 8.0f, 10.0f };
static int nc_speed, nc_cam; static v3 nc_pos; static u32 nc_l2t; static float nc_yaw, nc_pitch;
/* camera libre a nous pendant noclip : camera jeu ne recentre plus rien */
static void noclip_on(void)
{
    nc_pos = coords(self_ent()); v3 r = cam_rot(); nc_yaw = r.z; nc_pitch = 0.f;
    g_args[0] = P("DEFAULT_SCRIPTED_CAMERA"); g_args[1] = 1; nc_cam = (int)(u32)ncall(N_CREATE_CAM, 2);
    if (nc_cam) { g_args[0] = 1; g_args[1] = 0; g_args[2] = 0; g_args[3] = 1; g_args[4] = 0; g_args[5] = 0; ncall(N_RENDER_SCRIPT_CAMS, 6); }
}
static void noclip_off(void)
{
    int e = self_ent(); g_args[0] = e; g_args[1] = 1; g_args[2] = 0; ncall(N_SET_ENTITY_COLLISION, 3); nc_speed = 0;
    if (nc_cam) { g_args[0] = 0; g_args[1] = 0; g_args[2] = 0; g_args[3] = 1; g_args[4] = 0; g_args[5] = 0; ncall(N_RENDER_SCRIPT_CAMS, 6);
                  fn2(N_DESTROY_CAM, nc_cam, 0); nc_cam = 0; }
}
static void noclip_step(void)
{
    static const int D[] = { 24, 25, 30, 31, 1, 2, 44, 37, 21, 22, 71, 72, 59, 60, 140, 141, 142, 143, 0 };
    for (unsigned i = 0; i < sizeof D / sizeof D[0]; i++) disable(0, D[i]);
    if (just(C_RT) && !pressed(C_LT)) { tog[T_NOCLIP] = 0; noclip_off(); return; }
    u32 t = (u32)ncall(N_GET_GAME_TIMER, 0);
    if (just(C_LT)) { nc_speed = (nc_speed + 1) % 10; nc_l2t = t; }
    else if (pressed(C_LT) && nc_l2t && t - nc_l2t > 2500) { nc_speed = 0; nc_l2t = 0; }
    if (!pressed(C_LT)) nc_l2t = 0;
    float lx = stick(1), ly = stick(2);
    if (lx > -0.08f && lx < 0.08f) lx = 0; if (ly > -0.08f && ly < 0.08f) ly = 0;
    nc_yaw = wrapd(nc_yaw - lx * 3.0f);
    nc_pitch -= ly * 2.2f; if (nc_pitch > 85.f) nc_pitch = 85.f; if (nc_pitch < -85.f) nc_pitch = -85.f;
    float f = -stick(31), s = stick(30), v = NCV[nc_speed];
    if (f > -0.1f && f < 0.1f) f = 0; if (s > -0.1f && s < 0.1f) s = 0;
    float sy = sin_d(nc_yaw), cy = cos_d(nc_yaw), sp = sin_d(nc_pitch), cp = cos_d(nc_pitch);
    nc_pos.x += (-sy * cp * f + cy * s) * v;
    nc_pos.y += ( cy * cp * f + sy * s) * v;
    nc_pos.z += sp * f * v;
    if (pressed(C_RB)) nc_pos.z += v;
    if (pressed(C_LB)) nc_pos.z -= v;
    int e = self_ent();
    g_args[0] = e; g_args[1] = 0; g_args[2] = 0; ncall(N_SET_ENTITY_COLLISION, 3);
    g_args[0] = e; g_args[1] = 0; g_args[2] = 0; g_args[3] = 0; ncall(N_SET_ENTITY_VELOCITY, 4);
    set_coords(e, nc_pos.x, nc_pos.y, nc_pos.z);
    set_heading(e, wrapd(nc_yaw) + 180.f);   /* dos camera */
    if (nc_cam) {   /* camera 4 m derriere, 1 m au-dessus, suit regard */
        g_args[0] = nc_cam; g_args[1] = F(nc_pos.x + sy * cp * 4.f); g_args[2] = F(nc_pos.y - cy * cp * 4.f); g_args[3] = F(nc_pos.z - sp * 4.f + 1.f);
        ncall(N_SET_CAM_COORD, 4);
        g_args[0] = nc_cam; g_args[1] = F(nc_pitch); g_args[2] = F(0); g_args[3] = F(nc_yaw); g_args[4] = 2; ncall(N_SET_CAM_ROT, 5);
    }
}
/* traverser murs : collision coupee, pieds recolles au sol sous soi */
static void ghost_step(void)
{
    int p = ped(); if (veh()) return;
    v3 c = coords(p); static float gz; gz = 0;
    g_args[0] = p; g_args[1] = 0; g_args[2] = 0; ncall(N_SET_ENTITY_COLLISION, 3);
    g_args[0] = F(c.x); g_args[1] = F(c.y); g_args[2] = F(c.z + 1.5f); g_args[3] = P(&gz); g_args[4] = 0; g_args[5] = 0;
    if ((u32)ncall(N_GET_GROUND_Z_FOR_3D_COORD, 6) && c.z - gz < 3.f) set_coords(p, c.x, c.y, gz + 1.0f);
}

#define MX 0.84f
#define MW 0.24f
#define ROWH 0.034f
#define VIS 12
static void draw_menu(void)
{
    const float top = 0.12f;
    rect(MX, top, MW, 0.075f, 10, 26, 63, 245);
    rect(MX, top + 0.034f, MW, 0.008f, 218, 41, 28, 255);
    text("CHAMPIONS MENU", MX, top - 0.028f, 0.62f, 7, 1, 255, 255, 255, 255);
    rect(MX, top + 0.0525f, MW, 0.03f, 0, 0, 0, 230);
    text(page_title(g_page), MX, top + 0.041f, 0.32f, 4, 1, 255, 255, 255, 255);
    if (g_sel < g_scroll) g_scroll = g_sel;
    if (g_sel >= g_scroll + VIS) g_scroll = g_sel - VIS + 1;
    int pn = page_n(g_page), n = pn - g_scroll < VIS ? pn - g_scroll : VIS;
    float y0 = top + 0.0675f + ROWH / 2;
    for (int k = 0; k < n; k++) {
        int i = g_scroll + k; const item *it = page_item(g_page, i);
        float y = y0 + k * ROWH;
        rect(MX, y, MW, ROWH, 10, 10, 10, 210);
        if (i == g_sel) rect(MX, y, MW - 0.01f, ROWH - 0.006f, 218, 41, 28, 255);
        text(it->label, MX - MW / 2 + 0.012f, y - 0.013f, 0.35f, 4, 0, 255, 255, 255, 255);
        if (it->kind == K_PAGE) text(">", MX + MW / 2 - 0.014f, y - 0.013f, 0.35f, 4, 0, 255, 255, 255, 255);
        if (it->kind == K_TOG) {   /* interrupteur rond */
            int on = tog[it->arg];
            rect(MX + MW / 2 - 0.022f, y, 0.022f, 0.016f, on ? 30 : 74, on ? 160 : 74, on ? 80 : 82, 255);
            rect(MX + MW / 2 - (on ? 0.0165f : 0.0275f), y, 0.009f, 0.014f, 255, 255, 255, 255);
        }
    }
    float yf = y0 + n * ROWH - ROWH / 2 + 0.012f;
    rect(MX, yf, MW, 0.024f, 10, 26, 63, 245);
    text("by rimka06510 | L1 + Droite", MX, yf - 0.01f, 0.26f, 4, 1, 255, 255, 255, 200);
}

static void features(void)
{
    if (tog[T_SUPERJUMP]) fn1(N_SET_SUPER_JUMP_THIS_FRAME, pid());
    if (tog[T_NOWANTED]) fn1(N_CLEAR_PLAYER_WANTED_LEVEL, pid());
    if (tog[T_GOD]) fn2(N_SET_PLAYER_INVINCIBLE, pid(), 1);
    if (tog[T_VGOD]) { int v = veh(); if (v) fn2(N_SET_ENTITY_INVINCIBLE, v, 1); }
    if (pressed(C_RB) && just(C_DOWN)) { tog[T_NOCLIP] ^= 1; if (tog[T_NOCLIP]) noclip_on(); else noclip_off(); }
    else if (tog[T_NOCLIP]) noclip_step();
    if (tog[T_GHOST] && !tog[T_NOCLIP]) ghost_step();
    if (g_fast > 1) set_ts((float)g_fast);
    if (tog[T_EXPAMMO]) fn1(N_SET_EXPLOSIVE_AMMO_THIS_FRAME, pid());
    if (tog[T_FIREAMMO]) fn1(N_SET_FIRE_AMMO_THIS_FRAME, pid());
    if (tog[T_EXPMELEE]) fn1(N_SET_EXPLOSIVE_MELEE_THIS_FRAME, pid());
    if (tog[T_DMG]) { g_args[0] = pid(); g_args[1] = F(10.f); ncall(N_SET_PLAYER_WEAPON_DAMAGE_MODIFIER, 2); }
    if (tog[T_NOTRAFFIC]) { fn1(N_SET_VEHICLE_DENSITY_TF, F(0.f)); fn1(N_SET_PED_DENSITY_TF, F(0.f)); fn1(N_SET_RANDOM_VEHICLE_DENSITY_TF, F(0.f)); fn1(N_SET_PARKED_VEHICLE_DENSITY_TF, F(0.f)); }
    if (tog[T_BLACKOUT]) fn1(N_SET_ARTIFICIAL_LIGHTS_STATE, 1);
    if (tog[T_VPOWER]) { int v = veh(); if (v) fn2(N_SET_VEHICLE_CHEAT_POWER_INCREASE, v, F(3.f)); }
    if (tog[T_STORM]) { static u32 nl; u32 t = (u32)ncall(N_GET_GAME_TIMER, 0); if (t - nl > 2500) { nl = t; ncall(N_FORCE_LIGHTNING_FLASH, 0); } }
    if (tog[T_STICKY]) fn2(N_SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE, ped(), 1);
    if (md_hash) model_step();
    if (tog[T_BEAST]) fn1(N_SET_BEAST_JUMP_TF, pid());
    if (tog[T_NOHUD]) ncall(N_HIDE_HUD_AND_RADAR_TF, 0);
    if (tog[T_PROOF] || tog[T_PUNCH] || tog[T_DEF]) { static u32 lt; u32 t = (u32)ncall(N_GET_GAME_TIMER, 0); if (t - lt > 1000) { lt = t; for (int k = T_PUNCH; k <= T_DEF; k++) if (tog[k]) on_toggle(k); if (tog[T_PROOF]) on_toggle(T_PROOF); } }
    if (tog[T_TPGUN] || tog[T_EXPGUN] || tog[T_FIREGUN]) {
        static float ic[6]; g_args[0] = ped(); g_args[1] = P(ic);
        if ((u32)ncall(N_GET_PED_LAST_WEAPON_IMPACT_COORD, 2)) {
            float x = ic[0], y = ic[2], z = ic[4];
            if (tog[T_TPGUN]) set_coords(self_ent(), x, y, z + 1.f);
            if (tog[T_EXPGUN] || tog[T_FIREGUN]) { g_args[0] = F(x); g_args[1] = F(y); g_args[2] = F(z); g_args[3] = tog[T_EXPGUN] ? 2 : 3; g_args[4] = F(1.f); g_args[5] = 1; g_args[6] = 0; g_args[7] = F(0.f); g_args[8] = 0; ncall(N_ADD_EXPLOSION, 9); }
        }
    }
    if (tog[T_RAINBOW] || tog[T_NEON]) {
        int v = veh();
        if (v) {
            u32 t = (u32)ncall(N_GET_GAME_TIMER, 0); float h = (float)(t % 3600) / 10.f;
            int r = (int)(127 + 127 * sin_d(h)), g = (int)(127 + 127 * sin_d(h + 120)), b = (int)(127 + 127 * sin_d(h + 240));
            if (tog[T_RAINBOW]) { g_args[0] = v; g_args[1] = r; g_args[2] = g; g_args[3] = b; ncall(N_SET_VEH_CUSTOM_PRIMARY, 4);
                                  g_args[0] = v; g_args[1] = b; g_args[2] = r; g_args[3] = g; ncall(N_SET_VEH_CUSTOM_SECONDARY, 4); }
            if (tog[T_NEON]) { g_args[0] = v; g_args[1] = r; g_args[2] = g; g_args[3] = b; ncall(N_SET_VEH_NEON_COLOUR, 4); }
        }
    }
    if (tog[T_NORAGDOLL]) fn2(N_SET_PED_CAN_RAGDOLL, ped(), 0);
    if (tog[T_IGNORE]) { fn2(N_SET_POLICE_IGNORE_PLAYER, pid(), 1); fn2(N_SET_EVERYONE_IGNORE_PLAYER, pid(), 1); }
    if (tp_state) tp_marker_step();
    if (sp_hash) spawn_step();
}

static void tick(void)
{
    if (!g_greeted) { g_greeted = 1; feed("~b~Champions Menu~s~ charge. ~r~L1 + Droite~s~ pour ouvrir."); }
    features();
    if (pressed(C_LB) && just(C_RIGHT)) { g_open = !g_open; g_page = 0; g_sel = 0; g_scroll = 0; g_depth = 0; sound(g_open ? "SELECT" : "BACK"); return; }
    if (!g_open) return;
    static const int G[] = { 27, 19, 20, 85, 80, 140, 141, 142, 143, 37, 22, 45, 44, 21, 74, 99, 100 };
    for (unsigned i = 0; i < sizeof G / sizeof G[0]; i++) disable(0, G[i]);
    int pn = page_n(g_page);
    if (just(C_UP))   { g_sel = (g_sel + pn - 1) % pn; sound("NAV_UP_DOWN"); }
    if (just(C_DOWN) && !pressed(C_RB)) { g_sel = (g_sel + 1) % pn; sound("NAV_UP_DOWN"); }
    if (just(C_ACCEPT)) {
        const item *it = page_item(g_page, g_sel);
        sound("SELECT");
        if (it->kind == K_PAGE) { if (g_depth < 4) { g_stk_p[g_depth] = g_page; g_stk_s[g_depth++] = g_sel; } g_page = it->arg; g_sel = 0; g_scroll = 0; }
        else if (it->kind == K_TOG) { tog[it->arg] ^= 1; on_toggle(it->arg); }
        else if (it->kind == K_TPX) tp_entry(&TPD[TPC[g_page - 100].a + g_sel]);
        else do_action(it);
    }
    if (just(C_CANCEL)) {
        if (g_depth) { g_depth--; g_page = g_stk_p[g_depth]; g_sel = g_stk_s[g_depth]; g_scroll = 0; } else g_open = 0;
        sound("BACK");
    }
    if (g_open) draw_menu();
}

/* ---- crochet : DOES_CAM_EXIST(cam) identique au jeu, puis tick ---- */
void krm_hook(nctx *c)
{
    int h = *(int *)c->args, r = 0;
    if (h >= 0) {
        u64 pool = *(volatile u64 *)IMP.cam_pool;
        u8 *flags = *(u8 **)(pool + 0x10);
        r = flags[h >> 8] == (u8)h && *(u64 *)(pool + 8) != 0;
    }
    *(u32 *)c->ret = (u32)r;


    u32 f = frame_count();
    if (f == g_last_frame) return;
    g_last_frame = f;
    IMP.ticks++;
    tick();
}
