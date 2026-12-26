// krm_load5.c - etape 5 : charge menu KRM complet dans GTA (reste actif). Arret : krm_stop5.elf.
// 1 amorce cave eboot (RWX noyau) -> mmap 28 Mo dans GTA ; 2 runtime v2 copie + relocs ; 3 GOT SetFlip + scePad.
// Log /data/krm/load5.log, etat /data/krm/state5.bin (pour arret). Pas besoin ps5debug.
#include <stdarg.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <sys/user.h>
#include <time.h>

#include <ps5/kernel.h>

#include "rt/boot_blob.h"
#ifdef KRM_CHAMPC          /* menu CHAMPION en C (champ2/) a la place de l'image tierce */
#include "rt/krm_rt2c_blob.h"
#include "champ2/krm_champ2_blob.h"
#include "champ2/ch_api.h"
#ifdef KRM_LUA           /* plugins Lua : machine dans ce processus, fil a part (lua/krm_lua.c) */
#include "lua/krm_lua.h"
#endif
_Static_assert(KRM_CH2_TOTAL <= 0x100000u, "menu CHAMPION > 1 Mo : GTA refuse mmap");
#else
#include "rt/krm_rt2_blob.h"
#include "champ_blob.h"
#endif
#include "rt/krm_rent_blk.h"
#include "rt/krm_rent_data.h"
_Static_assert(KRM_RT2_TOTAL <= 0x100000u, "runtime > 1 Mo : GTA refuse mmap");
#include "../krm-loader/krm_menu.h"
#define ACQ_ORIG 0x1b53b30ull

#define AUTHID_DEBUGGER UINT64_C(0x4800000000010003)
#define VA_SF_GOT 0xa3eb6c0u
#define VA_PAD_GOT 0xa3ea780u
#define VA_CAVE 0x8f6b000u
#define IMP_OFF 0x40
#define BUF0 0x1055c20000ull
#define BUF1 0x1057c00000ull

typedef struct { int type; int req_id; int priority; int msg_id; int target_id; int user_id; int u1; int u2; int app_id;
                 int error_num; int u3; char use_icon_image_uri; char message[1024]; char icon_uri[1024]; char u4[1024]; } notify_req;
int sceKernelSendNotificationRequest(int, notify_req *, size_t, int);

typedef struct { uint64_t magic, orig, mmap, size, ptr, calls, munmap, nfree, fa[8], fl[8], xn, xa[3], xs[3], xf[3], xp[3]; } boot_imp;
typedef struct { uint64_t pid, n, a[8], l[8]; } rtmem;   /* /data/krm/rtmem.bin : blocs runtime a liberer au prochain chargement */
typedef struct {
    uint64_t magic, orig_setflip, release_mem, submit_flip, pthread_create, usleep, proc_time, orig_pad;
    uint64_t buf[2];
    uint32_t enabled, thread_state;
    uint64_t seq, done, timeouts, flip_err, drawn, renders;
    int32_t last_rc;
    uint32_t last_label, pad_held, pad_pressed, menu_open, blend_us, render_us;
    uint64_t champ;
    uint64_t attr_init, attr_stack, attr_detach;   /* piles petites + detache (sinon pile jamais liberee) */
    uint32_t pad_lx, pad_ly;
    uint64_t lpz3;   /* LPZ : etat 3e tampon (+0 etat, +4 index, +8 va), 0 = absent */
    uint64_t lpzst;  /* LPZ : mh_state -> menu dans overlay GPU LPZ */
    uint64_t lzui;   /* LPZ : offset mh_state.ui selon version */
    uint64_t attr_setstack;   /* pile thread dans runtime */
    uint64_t lzimg_off;
    uint32_t lz1080;
    uint32_t lzkoff;   /* LPZ : offset mh_state.pipe_kind (0 = 0x874 ; v2.0 0x974) */
    uint64_t lzimg_ex; /* LPZ v2.0 : image ovmenu pipe XRS (kind 10) dans va, 0 = XRS pas gere */
    uint64_t leo_tr_pi, leo_tr_gi;   /* trampolines Champions page_items / get_item (rt/krm_leo.h) */
    uint64_t emo;   /* tampon clip runtime (ecrit par runtime), 0 = pas pret */
    uint32_t emo_req, emo_have;   /* clip demande / charge (index+1) : loader reste actif et copie clip depuis emotes.bin */
    uint32_t emo_play;            /* danse en cours (index+1) -> musique music.bin (thread audio loader) */
    int32_t aud_h;                /* port audio runtime (diag) */
    uint64_t aud_ring;            /* anneau PCM runtime (AUD_N ech s16 mono 24 kHz) */
    uint32_t aud_wr, aud_rd;      /* ecrit loader / lu runtime */
    uint32_t lz_want;             /* overlay KRM affiche -> variable LPZ (ui[0]) */
    uint64_t npool[6], npsz[6];   /* reserve PNJ danses (blocs mmap) */
    uint32_t home_own, home_gen;  /* Homestead : masque maisons achetees (rt/krm_home.h), sauve /data/krm/homestead.txt */
    uint64_t rent_va;             /* Rent Mod : bloc partage (rt/krm_rent_blk.h) */
    uint32_t rent_gen, rent_pad;  /* change = sauver /data/krm/rent.txt */
#ifdef KRM_CHAMPC
    uint64_t hui_buf; uint32_t hui_size, hui_req, hui_have, hui_pad;   /* images de l'interface Homestead (rt/krm_hsui.h) */
    uint64_t fg_launch, fg_alloc, fg_map, fg_nop, fg_end; uint32_t fg_state, fg_n, fg_skip; int32_t fg_rc; uint32_t fg_gen, fg_late;   /* menu sous FGNG (rt/krm_fg.h) */
    uint64_t vid_buf; uint32_t vid_size, vid_req, vid_have; int32_t vid_rc;   /* vraie video d'en-tete */
#endif
} krm_imp2;
#define AUD_N 12288u
typedef struct { uint64_t base, rt, orig_setflip, orig_pad, champ, ss_site, ss_rel; } state5;   /* ss = crochet script */
#define CTRL 0x9200000000ull
#include "../krm-fgng.h"
#define FGNG_LAUNCH 0xebc7800ull   /* bloc ng_launch dans GTA (journal FGNG) : marque, +216 enregistre, +236 nombre, +264 tampons du jeu */
#define CH_MAGIC 0x324c4e454d534242ull   /* "BBSMENL2" page controle ChampionsMenu */
static const uint32_t CH_JE[4] = { 0x14296, 0x14cf7, 0x153ce, 0x15551 };   /* je apres cmp g_open dans gfx_tick */

static FILE *L;
static void out(const char *f, ...) { va_list a; va_start(a, f); if (L) { vfprintf(L, f, a); fflush(L); } va_end(a); }
static void notify(const char *s) { notify_req r; memset(&r, 0, sizeof r); strncpy(r.message, s, sizeof r.message - 1); sceKernelSendNotificationRequest(0, &r, sizeof r, 0); }
static pid_t P;
static pid_t find_proc(const char *nom)
{
    int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0 };
    size_t len = 0;
    if (sysctl(mib, 4, NULL, &len, NULL, 0)) return -1;
    static uint8_t buf[1 << 20];
    if (len > sizeof buf) len = sizeof buf;
    if (sysctl(mib, 4, buf, &len, NULL, 0)) return -1;
    for (size_t o = 0; o + sizeof(struct kinfo_proc) <= len;) {
        struct kinfo_proc *k = (struct kinfo_proc *)(buf + o);
        if (k->ki_structsize <= 0) break;
        if (!strcmp(k->ki_comm, nom)) return k->ki_pid;
        o += k->ki_structsize;
    }
    return -1;
}
static pid_t find_game(void) { return find_proc("eboot.bin"); }
static pthread_mutex_t g_kmx = PTHREAD_MUTEX_INITIALIZER;   /* rd/wr noyau : thread musique + boucle principale (wr tampon chk partage) */
static int rd(uint64_t a, void *d, uint32_t n) { memset(d, 0, n); pthread_mutex_lock(&g_kmx); int r = kernel_proc_copyout(P, (intptr_t)a, d, n); pthread_mutex_unlock(&g_kmx); return r; }
#define UPTR(p) ((p) >= 0x100000ull && (p) < 0x800000000000ull)
static uint64_t ped_state(void)   /* = ps_player_state (krm_pose.h) lu de l'exterieur : squelette joueur pret (0 = chargement) */
{
    uint64_t ped, T, comp, st, m; uint8_t ix, sl;
    if (rd(0xe0dbcb0ull, &ped, 8) || !UPTR(ped) || rd(ped + 0xd8, &T, 8) || !UPTR(T)) return 0;
    if (rd(0xea7d9f0ull, &ix, 1) || rd(T + 0xc0 + ix, &sl, 1) || sl == 0xff) return 0;
    if (rd(T + 0x10 + 8ull * sl, &comp, 8) || !UPTR(comp) || rd(comp + 0x60, &st, 8) || !UPTR(st)) return 0;
    return !rd(st + 8, &m, 8) && m == ped + 0x40 ? st : 0;
}
static int wr(uint64_t a, const void *s, uint32_t n)
{
    const uint8_t *p = s;
    static uint8_t chk[4096];
    for (uint32_t o = 0; o < n; o += 4096) {
        uint32_t k = n - o < 4096 ? n - o : 4096;
        pthread_mutex_lock(&g_kmx);
        int bad = kernel_proc_copyin(P, p + o, (intptr_t)(a + o), k) || kernel_proc_copyout(P, (intptr_t)(a + o), chk, k) || memcmp(chk, p + o, k);
        pthread_mutex_unlock(&g_kmx);
        if (bad) return -1;
    }
    return 0;
}
#ifdef KRM_CHAMPC
#include "krm_garde.h"
#endif
static uint64_t g_rt;   /* runtime GTA (anneau audio, video) */
#ifdef KRM_CHAMPC
/* vraie video d'en-tete : livree au runtime par morceaux, dans sa memoire ordinaire (rt/krm_rt2.c vid_step) */
#define VID_FILE "/data/krm/entete.bc1"
#define VID_IMG 100688u          /* 868 x 232 en BC1 */
#define VID_CH 40960u
static volatile int vid_stop; static volatile uint32_t vid_livre; static uint32_t g_pref;
static void *vid_main(void *a)
{
    static uint8_t b[VID_CH]; const uint32_t size = *(uint32_t *)a, nb = (size + VID_CH - 1) / VID_CH; uint32_t have = 0; const uint64_t at = g_rt + IMP_OFF; int bad = 0;
    FILE *f = fopen(VID_FILE, "rb"); if (!f) return 0;
    while (!vid_stop && have < nb && bad < 50) {
        uint32_t q = 0; if (rd(at + offsetof(krm_imp2, vid_req), &q, 4)) { bad++; usleep(100000); continue; }
        if (!q || q == have || q > nb) { usleep(have ? 1000 : 50000); continue; }
        uint32_t off = (q - 1) * VID_CH, n = size - off < VID_CH ? size - off : VID_CH; uint64_t to = 0;
        if (rd(at + offsetof(krm_imp2, vid_buf), &to, 8) || !UPTR(to) || fseek(f, off, SEEK_SET) || fread(b, 1, n, f) != n || wr(to, b, n) || wr(at + offsetof(krm_imp2, vid_have), &q, 4)) { bad++; usleep(100000); continue; }
        vid_livre = have = q;
    }
    fclose(f); out("video d'en-tete : %u morceaux livres sur %u%s\n", have, nb, bad ? ", avec des refus" : ""); return 0;
}
#endif
/* ---- Rent Mod : bloc partage dans fin reserve PNJ ---- */
static const struct { uint64_t a; uint8_t b[12]; } RENT_SIG[] = {   /* debut des fonctions moteur appelees par rt/krm_rent.h (01.002.001) */
    { 0x401050ull, { 0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54 } },
    { 0x401000ull, { 0x48, 0x8b, 0x07, 0x4c, 0x8b, 0x47, 0x08, 0xff, 0x4f, 0x18, 0x75, 0x37 } },
    { 0x20681d0ull, { 0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x53, 0x50, 0x48, 0x8d } },
    { 0x1eddb30ull, { 0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54 } },
    { 0x24d4040ull, { 0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54 } },
    { 0x24d4430ull, { 0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54 } },
    { 0x5ab3eb0ull, { 0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54 } },
    { 0x5ab4b80ull, { 0x41, 0x56, 0x53, 0x48, 0x8b, 0x06, 0x48, 0x85, 0xc0, 0x0f, 0x84, 0xf4 } },
    { 0x5ac2330ull, { 0x0f, 0xb7, 0x46, 0x10, 0x48, 0x85, 0xc0, 0x74, 0x7f, 0x53, 0x48, 0x8b } },
    { 0xc36050ull, { 0x48, 0x85, 0xff, 0x74, 0x08, 0xc5, 0xf8, 0x10, 0x06, 0xc5, 0xf8, 0x11 } },
    { 0x6f14fa0ull, { 0x55, 0x48, 0x89, 0xe5, 0x41, 0x56, 0x53, 0x83, 0x7f, 0x10, 0x00, 0x48 } },
    { 0x6f19920ull, { 0x55, 0x48, 0x89, 0xe5, 0x53, 0x50, 0x83, 0x7f, 0x10, 0x00, 0x48, 0x89 } },
    { 0x71165a0ull, { 0x55, 0x48, 0x89, 0xe5, 0x41, 0x56, 0x53, 0x48, 0x81, 0xec, 0xa0, 0x00 } },
};
static rent_blk g_rent;
static uint64_t rent_setup(uint64_t pool, uint64_t *psz)   /* rend adresse bloc (0 = pas de Rent Mod), retire RENT_SZ de la reserve */
{
    if (!pool || *psz < 0x40000) { out("Rent Mod : reserve trop petite (%#lx) -> coupe\n", (unsigned long)*psz); return 0; }
    for (unsigned i = 0; i < sizeof RENT_SIG / sizeof *RENT_SIG; i++) {
        uint8_t b[12]; rd(RENT_SIG[i].a, b, 12);
        if (memcmp(b, RENT_SIG[i].b, 12)) { out("Rent Mod : code inattendu en %#lx (autre version ?) -> coupe\n", (unsigned long)RENT_SIG[i].a); return 0; }
    }
    memset(&g_rent, 0, sizeof g_rent);
    uint32_t n = sizeof RENT_ROWS / sizeof *RENT_ROWS, o = 0, own = 0;
    for (uint32_t i = 0; i < n && i < RENT_MAX; i++) {
        uint32_t l = (uint32_t)strlen(RENT_ROWS[i].name) + 1;
        if (o + l > sizeof g_rent.names) { out("Rent Mod : noms trop longs -> coupe\n"); return 0; }
        g_rent.s[i].x = RENT_ROWS[i].x; g_rent.s[i].y = RENT_ROWS[i].y; g_rent.s[i].z = RENT_ROWS[i].z;
        g_rent.s[i].price = RENT_ROWS[i].price; g_rent.s[i].name = o;
        memcpy(g_rent.names + o, RENT_ROWS[i].name, l); o += l;
        g_rent.n = i + 1;
    }
    FILE *f = fopen("/data/krm/rent.txt", "r");   /* "v=1 day=J" puis une ligne "rang loyers_recus" par bien */
    if (!f) f = fopen("/data/krm/rent.bak", "r");   /* coupure pendant remplacement */
    if (f) {
        unsigned d = 0, i, g;
        if (fscanf(f, "v=1 day=%u", &d) == 1 && d <= 31) {
            g_rent.day = d;
            while (fscanf(f, "%u %u", &i, &g) == 2) if (i < g_rent.n) { g_rent.own[i >> 3] |= (uint8_t)(1u << (i & 7)); g_rent.got[i] = g; own++; }
        }
        fclose(f);
    }
    g_rent.magic = RENT_MAGIC;
    uint64_t va = pool + *psz - RENT_SZ;
    if (wr(va, &g_rent, sizeof g_rent)) { out("Rent Mod : ecriture refusee -> coupe\n"); return 0; }
    *psz -= RENT_SZ;
    out("Rent Mod : %u commerces, %u achetes, jour %u, bloc %#lx\n", g_rent.n, own, g_rent.day, (unsigned long)va);
    return va;
}
#ifdef KRM_CHAMPC
#ifdef KRM_HSUI
#include "krm_hsui_ld.h"
#endif
#endif
static int rent_store(uint64_t va)   /* fichier neuf puis remplacement : coupure = ancienne sauvegarde intacte (rent.bak) */
{
    static uint8_t b[RENT_SAVE_SZ];
    if (rd(va + RENT_SAVE_OFF, b, sizeof b)) return -1;
    memcpy((uint8_t *)&g_rent + RENT_SAVE_OFF, b, sizeof b);
    FILE *f = fopen("/data/krm/rent.new", "w");
    if (!f) return -1;
    int bad = fprintf(f, "v=1 day=%u\n", g_rent.day) < 0;
    for (uint32_t i = 0; i < g_rent.n; i++) if (g_rent.own[i >> 3] >> (i & 7) & 1) bad |= fprintf(f, "%u %u\n", i, g_rent.got[i]) < 0;
    bad |= fclose(f) != 0;
    if (bad) return -1;
    rename("/data/krm/rent.txt", "/data/krm/rent.bak");
    return rename("/data/krm/rent.new", "/data/krm/rent.txt");
}
static uint64_t sym(const char *lib, const char *name) { uint32_t h = 0; if (kernel_dynlib_handle(P, lib, &h)) return 0; return (uint64_t)kernel_dynlib_dlsym(P, h, name); }
static uint64_t rq8(uint64_t a) { uint64_t v = 0; rd(a, &v, 8); return v; }
static uint32_t rq4(uint64_t a) { uint32_t v = 0; rd(a, &v, 4); return v; }
static uint64_t find_hud(void)   /* krm_loader.c : film HUD Scaleform ",824569," */
{
    uint64_t base = rq8(0xeb6f4d0);
    if (!base) return 0;
    uint32_t cnt = rq4(base + 0x1c);
    uint64_t arr = rq8(base + 0x20), best = 0;
    uint32_t bestv = 0;
    for (uint32_t i = 0; i < cnt && i < 64; i++) {
        uint64_t q = rq8(rq8(arr + 8 * i) + 0x1348);
        if (!q) continue;
        uint64_t m = rq8(q + 0xc0);
        if (!m) continue;
        uint64_t s = rq8(m + 0x48);
        if (!s) continue;
        char name[0x80]; rd(rq8(s + 0x68), name, sizeof name); name[0x7f] = 0;
        if (!strstr(name, ",824569,")) continue;
        uint32_t v = 0;
        uint64_t u = rq8(rq8(m + 0x58) + 0xd8);
        if (u) { uint64_t w = rq8(u); if (w) v = rq4(w + 0xe0); }
        if (v >= bestv) { bestv = v; best = q; }
    }
    return bestv >= 10 ? best : 0;
}
#ifdef KRM_CHAMPC
/* Menu CHAMPION en C : blob plat + relocs. Page controle : +0 magie, +0x20 image, +0x28 taille, +0x1000 sauvegarde eau (S.keep). */
#define CH2_KEEP 0x1000u
static int fps_ready(void)   /* 1 = code du jeu lit la variable images/s (menu : bascule 30 / 60) */
{
    int n = 0;
    for (int i = 0; i < 4; i++) {
        uint8_t b[8]; rd(FPS[i].addr, b, (uint32_t)FPS[i].n);
        if (!memcmp(b, FPS[i].c, (size_t)FPS[i].n)) { n++; continue; }
        if (memcmp(b, FPS[i].a, (size_t)FPS[i].n) && memcmp(b, FPS[i].b, (size_t)FPS[i].n)) continue;
        kernel_mprotect(P, (intptr_t)(FPS[i].addr & ~0xfffull), 0x2000, 7);
        if (!wr(FPS[i].addr, FPS[i].c, (uint32_t)FPS[i].n)) n++;
    }
    return n == 4;
}
/* refus ponctuel de la console quand la memoire de GTA est serree (22/12, 18:16 : arret "mprotect runtime") : on insiste 20 s */
static int mprot(uint64_t a, uint64_t n)
{
    int k = 0;
    while (kernel_mprotect(P, (intptr_t)a, n, 7)) { if (++k >= 40 || find_game() != P) return -1; usleep(500000); }
    if (k) out("mprotect %#lx accepte apres %d refus\n", (unsigned long)a, k);
    return 0;
}
static int champ2_install(uint64_t img, uint64_t size, uint64_t pad)
{
    static uint8_t im[(KRM_CH2_TOTAL + 0xffffu) & ~0xffffu];
    if (size < KRM_CH2_TOTAL) return -1;
    memset(im, 0, sizeof im); memcpy(im, KRM_CH2, sizeof KRM_CH2);
    for (unsigned i = 0; i < sizeof KRM_CH2_REL / sizeof *KRM_CH2_REL; i++) {
        uint64_t v; memcpy(&v, im + KRM_CH2_REL[i], 8); v += img; memcpy(im + KRM_CH2_REL[i], &v, 8);
    }
    ch_state S; memcpy(&S, im + CH2_OFF_STATE, sizeof S);
    if (S.magic != CH2_MAGIC || S.now) return -2;
    struct stat ls;
    S.real_pad = (int (*)(int, void *))(uintptr_t)pad; S.epoch = (int64_t)time(0); S.keep = (void *)(uintptr_t)(CTRL + CH2_KEEP);
    S.lpz = stat("/data/lpz/version.txt", &ls) == 0;     /* LPZ Framegen : jeu reste a 30, LPZ double */
    S.fps60 = S.lpz ? 0 : (uint32_t)fps_ready();
    { FILE *pf = fopen("/data/krm/menu.txt", "r"); unsigned v = 0; if (pf) { if (fscanf(pf, "pref=%x", &v) != 1 || v >> 16 != 1) v = 0; fclose(pf); } S.pref = g_pref = v; }   /* couleurs et en-tete choisis */
    memcpy(im + CH2_OFF_STATE, &S, sizeof S);
    if (mprot(img, size)) return -3;
    if (wr(img, im, sizeof im)) return -4;
    uint64_t c[6] = { CH2_MAGIC, 0, 0, 0, img, size };
    if (wr(CTRL, c, sizeof c)) return -5;
    out("CHAMPION img %#lx (%#lx o, %u relocs) lpz %u 60ips %u\n", (unsigned long)img, (unsigned long)KRM_CH2_TOTAL, (unsigned)(sizeof KRM_CH2_REL / sizeof *KRM_CH2_REL), S.lpz, S.fps60);
    return 0;
}
#else
/* Champions (logique + fonctions) charge sans UI : image relocalisee, page ctrl, variables, 60 FPS (comme krm_loader.c, sans ps5debug) */
static int champ_install(uint64_t img, uint64_t tb, uint64_t padrs)
{
    const uint8_t *E = KRM_CHAMP;
    uint64_t phoff, shoff, size = 0; uint16_t phn, shn;
    memcpy(&phoff, E + 0x20, 8); memcpy(&phn, E + 0x38, 2); memcpy(&shoff, E + 0x28, 8); memcpy(&shn, E + 0x3c, 2);
    for (int i = 0; i < phn; i++) {
        const uint8_t *p = E + phoff + 0x38 * i; uint32_t t; uint64_t va, ms;
        memcpy(&t, p, 4); if (t != 1) continue;
        memcpy(&va, p + 0x10, 8); memcpy(&ms, p + 0x28, 8);
        if (va + ms > size) size = va + ms;
    }
    size = (size + 0x3fff) & ~0x3fffull;
    if (size > 0x100000) return -1;
    static uint8_t im[0x100000];
    memset(im, 0, sizeof im);
    for (int i = 0; i < phn; i++) {
        const uint8_t *p = E + phoff + 0x38 * i; uint32_t t; uint64_t off, va, fs;
        memcpy(&t, p, 4); if (t != 1) continue;
        memcpy(&off, p + 0x08, 8); memcpy(&va, p + 0x10, 8); memcpy(&fs, p + 0x20, 8);
        memcpy(im + va, E + off, fs);
    }
    int nrel = 0;
    for (int i = 0; i < shn; i++) {
        const uint8_t *sh = E + shoff + 0x40 * i; uint32_t t; uint64_t o, n;
        memcpy(&t, sh + 4, 4); if (t != 4) continue;
        memcpy(&o, sh + 0x18, 8); memcpy(&n, sh + 0x20, 8);
        for (uint64_t r = o; r < o + n; r += 0x18) {
            uint64_t ro, ri; int64_t ra;
            memcpy(&ro, E + r, 8); memcpy(&ri, E + r + 8, 8); memcpy(&ra, E + r + 0x10, 8);
            if ((uint32_t)ri == 8 && ro + 8 <= size) { uint64_t v = (uint64_t)ra + img; memcpy(im + ro, &v, 8); nrel++; }
        }
    }
    if (mprot(img, size)) return -2;
    if (wr(img, im, (uint32_t)size)) return -3;
    uint64_t fn[3]; const char *nid[3] = { "1jfXLRVzisc", "ejekcaNQNq0", "-o5uEDpN+oY" };
    for (int i = 0; i < 3; i++) { fn[i] = (uint64_t)kernel_dynlib_resolve(P, 1, nid[i]); if (!fn[i]) fn[i] = (uint64_t)kernel_dynlib_resolve(P, 0x2001, nid[i]); }
    uint64_t z8 = tb; wr(CTRL + 0x800, &z8, 8);
    uint64_t hud = find_hud();
    static uint8_t c[0x220];
    memset(c, 0, sizeof c);
    uint64_t v[8] = { CH_MAGIC, 0, 0x400000, fn[0], img, size, padrs, ACQ_ORIG };   /* +0 magic, +0x10 base, +0x18 nid, +0x20 img, +0x28 taille, +0x30 pad, +0x38 acq */
    memcpy(c, v, sizeof v);
    memcpy(c + 0x100, &hud, 8);
    if (wr(CTRL, c, sizeof c)) return -4;
    uint64_t w;
    w = padrs; wr(img + OFF_G_ORIG, &w, 8);
    w = CTRL; wr(img + OFF_G_ARGS, &w, 8);
    w = fn[1]; wr(img + OFF_G_FNGETTIMEOFDAY, &w, 8);
    w = fn[2]; wr(img + OFF_G_FNUTCTOLOCAL, &w, 8);
    w = ACQ_ORIG; wr(img + OFF_G_ACQ_ORIG, &w, 8);
    struct stat lpz_st;
    int lpz = stat("/data/lpz/version.txt", &lpz_st) == 0;   /* LPZ Framegen present : jeu reste 30, LPZ double */
    if (lpz) out("60 FPS saute (LPZ present)\n");
    for (int i = 0; i < 4 && !lpz; i++) {   /* 60 FPS */
        uint8_t b[8];
        rd(FPS[i].addr, b, (uint32_t)FPS[i].n);
        if (!memcmp(b, FPS[i].c, (size_t)FPS[i].n)) continue;
        if (!memcmp(b, FPS[i].a, (size_t)FPS[i].n) || !memcmp(b, FPS[i].b, (size_t)FPS[i].n)) {
            kernel_mprotect(P, (intptr_t)(FPS[i].addr & ~0xfffull), 0x2000, 7);
            wr(FPS[i].addr, FPS[i].c, (uint32_t)FPS[i].n);
        }
    }
    {   /* HUD relation jeu (icones gauche) : appels natives rel_tick neutralises */
        static const uint32_t RELCALL[2] = { 0x8d4b, 0x8e59 };
        for (int i = 0; i < 2; i++) { uint8_t b[2]; rd(img + RELCALL[i], b, 2); if (b[0] == 0xff && b[1] == 0xd0) { uint8_t n2[2] = { 0x66, 0x90 }; wr(img + RELCALL[i], n2, 2); } }
    }
    out("Champions charge img %#lx (%#lx o, %d relocs) hud %#lx\n", (unsigned long)img, (unsigned long)size, nrel, (unsigned long)hud);
    return 0;
}

#endif

static int stop(const char *why) { out("STOP %s\n", why); char m[128]; snprintf(m, sizeof m, "KRM : STOP %s", why); notify(m); if (L) fclose(L); return 1; }

#ifndef KRM_CHAMPC
/* ---- Leonida v0.7 (rt/krm_leo.h) : items injectes page vehicule Champions.
 * Entree page_items (champ+0x21ba2, 20 o) et get_item (champ+0x2293a, 17 o) -> jmp abs blob +0x18 / +0x20.
 * Trampolines (instructions ecrasees relogees) dans cave +0xC00 / +0xC80. Decroche avant liberation runtime. */
#define CH_PI 0x21ba2u
#define CH_GI 0x2293au
static const uint8_t PI_ORIG[20] = { 0x83,0xff,0x22, 0x7f,0x30, 0x8d,0x47,0xf7, 0x83,0xf8,0x10, 0x77,0x71, 0x48,0x8d,0x0d,0x12,0x82,0x01,0x00 };
static const uint8_t GI_ORIG[17] = { 0x55, 0x48,0x89,0xe5, 0x41,0x57, 0x41,0x56, 0x41,0x55, 0x41,0x54, 0x53, 0x48,0x83,0xec,0x18 };
static int leo_site(uint64_t a, const uint8_t *orig, uint32_t n)   /* 0 origine, 1 notre crochet, -1 inconnu */
{
    uint8_t b[20]; rd(a, b, n);
    if (!memcmp(b, orig, n)) return 0;
    if (b[0] == 0xff && b[1] == 0x25 && !b[2] && !b[3] && !b[4] && !b[5]) return 1;
    return -1;
}
static uint32_t leo_jabs(uint8_t *p, uint64_t t) { p[0] = 0xff; p[1] = 0x25; memset(p + 2, 0, 4); memcpy(p + 6, &t, 8); return 14; }
static void leo_unhook(uint64_t champ)
{
    if (leo_site(champ + CH_PI, PI_ORIG, 20) == 1) { kernel_mprotect(P, (intptr_t)((champ + CH_PI) & ~0xfffull), 0x2000, 7); wr(champ + CH_PI, PI_ORIG, 20); out("Leonida : page_items decroche\n"); }
    if (leo_site(champ + CH_GI, GI_ORIG, 17) == 1) { kernel_mprotect(P, (intptr_t)((champ + CH_GI) & ~0xfffull), 0x2000, 7); wr(champ + CH_GI, GI_ORIG, 17); out("Leonida : get_item decroche\n"); }
}
static int leo_tramp(uint64_t champ, uint64_t tpi, uint64_t tgi)
{
    if (leo_site(champ + CH_PI, PI_ORIG, 20) || leo_site(champ + CH_GI, GI_ORIG, 17)) return -1;
    uint8_t t[0x80]; uint32_t k = 0, pa, pb, la, lb; int32_t r; uint64_t tab = champ + 0x39dc8;   /* lea rcx, table sauts */
    t[k++] = 0x83; t[k++] = 0xff; t[k++] = 0x22;                    /* cmp edi, 0x22 */
    t[k++] = 0x0f; t[k++] = 0x8f; pa = k; k += 4;                   /* jg -> 0x21bd7 */
    t[k++] = 0x8d; t[k++] = 0x47; t[k++] = 0xf7;                    /* lea eax, [rdi - 9] */
    t[k++] = 0x83; t[k++] = 0xf8; t[k++] = 0x10;                    /* cmp eax, 0x10 */
    t[k++] = 0x0f; t[k++] = 0x87; pb = k; k += 4;                   /* ja -> 0x21c20 */
    t[k++] = 0x48; t[k++] = 0xb9; memcpy(t + k, &tab, 8); k += 8;   /* mov rcx, table */
    k += leo_jabs(t + k, champ + 0x21bb6);
    la = k; k += leo_jabs(t + k, champ + 0x21bd7);
    lb = k; k += leo_jabs(t + k, champ + 0x21c20);
    r = (int32_t)(la - (pa + 4)); memcpy(t + pa, &r, 4);
    r = (int32_t)(lb - (pb + 4)); memcpy(t + pb, &r, 4);
    if (wr(tpi, t, k)) return -2;
    uint8_t g[32]; memcpy(g, GI_ORIG, 17); leo_jabs(g + 17, champ + 0x2294b);
    if (wr(tgi, g, 31)) return -3;
    return 0;
}
static int leo_hook(uint64_t champ, uint64_t rt)
{
    uint8_t p[20];
    kernel_mprotect(P, (intptr_t)((champ + CH_PI) & ~0xfffull), 0x2000, 7);
    kernel_mprotect(P, (intptr_t)((champ + CH_GI) & ~0xfffull), 0x2000, 7);
    memset(p, 0xcc, sizeof p); leo_jabs(p, rt + 0x18);
    if (wr(champ + CH_PI, p, 20)) return -1;
    memset(p, 0xcc, sizeof p); leo_jabs(p, rt + 0x20);
    if (wr(champ + CH_GI, p, 17)) { wr(champ + CH_PI, PI_ORIG, 20); return -2; }
    return 0;
}
#endif

/* MUSIQUE danses : thread audio dans loader (processus separe, zero memoire GTA). /data/krm/music.bin (tools/wav2music.py) :
 * 'KMUS' n, n x { intro_off, intro_len, loop_off, loop_len } (octets / echantillons), PCM s16 mono 24 kHz -> sortie 48 kHz stereo. */
int sceAudioOutInit(void);
int sceAudioOutOpen(int user, int type, int index, unsigned len, unsigned freq, unsigned param);
int sceAudioOutOutput(int h, const void *p);
int sceAudioOutClose(int h);
int sceAudioOutSetVolume(int h, int flag, int32_t *vol);
static volatile uint32_t g_play, g_aud_stop;
static void *aud_main(void *arg)
{
    (void)arg;
    FILE *mf = fopen("/data/krm/music.bin", "rb");
    if (!mf) { out("musique : music.bin absent\n"); return 0; }
    static uint32_t tab[512 * 4];
    uint32_t hd[2] = { 0 };
    if (fread(hd, 4, 2, mf) != 2 || hd[0] != 0x53554d4bu) { out("musique : music.bin invalide\n"); fclose(mf); return 0; }
    uint32_t n = hd[1] > 512 ? 512 : hd[1];
    if (fread(tab, 16, n, mf) != n) { fclose(mf); return 0; }
    out("musique : %u sons (lecture dans GTA, anneau runtime)\n", n);
    static int16_t in[AUD_N];
    uint32_t cur = 0, stage = 0, pos = 0, w = 0, nlog = 0;
    while (!g_aud_stop) {
        usleep(50000);   /* 50 ms : ~1200 ech a produire, cible remplissage 0,35 s */
        uint64_t ring = 0; uint32_t rdx[2] = { 0, 0 };
        if (rd(g_rt + IMP_OFF + offsetof(krm_imp2, aud_ring), &ring, 8) || !ring) continue;
        rd(g_rt + IMP_OFF + offsetof(krm_imp2, aud_wr), rdx, 8);   /* aud_wr, aud_rd */
        uint32_t want = g_play;
        if (want != cur) { cur = want; stage = 0; pos = 0; w = rdx[1]; wr(g_rt + IMP_OFF + offsetof(krm_imp2, aud_wr), &w, 4); out("musique : danse %u\n", cur); }
        if (!cur || cur > n) continue;
        uint32_t fill = w - rdx[1];
        if (fill > AUD_N) { w = rdx[1]; fill = 0; }
        uint32_t need = fill < 8400 ? 8400 - fill : 0, got = 0;
        const uint32_t *t = &tab[(cur - 1) * 4];
        for (int guard = 0; got < need && guard < 4; ) {
            uint32_t off = stage ? t[2] : t[0], len = stage ? t[3] : t[1];
            if (!len || pos >= len) { if (stage && !len) break; stage = 1; pos = 0; guard++; continue; }   /* intro finie -> boucle ; boucle finie -> reprise */
            uint32_t k = len - pos; if (k > need - got) k = need - got;
            if (fseek(mf, (long)(off + pos * 2), SEEK_SET) || fread(in + got, 2, k, mf) != k) break;
            got += k; pos += k;
        }
        for (uint32_t done = 0; done < got; ) {   /* copie dans anneau GTA (2 morceaux si bouclage) */
            uint32_t i = (w + done) % AUD_N, k = AUD_N - i; if (k > got - done) k = got - done;
            if (wr(ring + 2ull * i, in + done, 2 * k)) break;
            done += k;
            if (done == got) { w += got; wr(g_rt + IMP_OFF + offsetof(krm_imp2, aud_wr), &w, 4); }
        }
        if (got && nlog < 3) { int32_t hh = 0; rd(g_rt + IMP_OFF + offsetof(krm_imp2, aud_h), &hh, 4); nlog++; out("musique : +%u ech (rempli %u) port runtime %#x\n", got, fill, hh); }
    }
    fclose(mf);
    return 0;
}

/* LPZ 2.0 : processus separe pousse son g_ui vers GTA (mh_state+0xba8) avec ui[0] = g_menu_open -> overlay KRM masque.
 * Patch ui_build (base+0x44152 cmpl $0,g_menu_open(%rip)) -> lit variable a nous (fin page bss base+0x299bfc0) = KRM affiche OU menu LPZ. */
#define LZP_CMP 0x44152ull
#define LZP_VAR 0x299bfc0ull
#define LZP_MENU 0xbae828ull
#define LZP_FG 0x1c07eull    /* apply_live : orb g_vg_hold(%rip),%cl -> fg_on (frame gen remise apres quelques s = clignote) */
#define LZP_VAR2 0x299bfc4ull
#define LZP_VGH 0xbaeaecull
#define LZP_OV 0x441a6ull     /* ui_build : movzbl g_ov_ready(%rip),%ecx -> ui[2] (0 pousse par LPZ = clignote) */
#define LZP_VAR3 0x299bfc8ull
#define LZP_OVR 0xc0f948ull
static const uint8_t LZP_OORIG[7] = { 0x0f, 0xb6, 0x0d, 0x9b, 0xb7, 0xbc, 0x00 };
static const uint8_t LZP_FORIG[6] = { 0x0a, 0x0d, 0x68, 0x2a, 0xb9, 0x00 };
static const uint8_t LZP_SIG[16] = { 0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x53, 0x48, 0x81, 0xec };
static const uint8_t LZP_ORIG[7] = { 0x83, 0x3d, 0xcf, 0xa6, 0xb6, 0x00, 0x00 };
/* ovl_present (compteur + pastille de chargement) range sa liste dans l'image du menu, lignes 423 a 437 = 2 traits transparents.
 * Il se tait si g_menu_open : ses 2 tests lisent notre variable (KRM affiche OU menu LPZ). Sources LPZ 2.0 : mihawk/main.c:3257. */
#define LZP_ATLAS 0x221a3f0ull   /* g_atlas_ok : 0 = LPZ renvoie ses lettres (notre menu les recouvre) */
static const uint64_t LZP_OL[2] = { 0x25bbeull, 0x25fd1ull };
static const uint8_t LZP_OLO[2][7] = { { 0x83, 0x3d, 0x63, 0x8c, 0xb8, 0x00, 0x00 }, { 0x83, 0x3d, 0x50, 0x88, 0xb8, 0x00, 0x00 } };
static int g_lzp_ol;
static pid_t g_lzp_pid = -1;
static uint64_t g_lzp_base;
static uint32_t g_lzp_val = 0xffffffffu;
static int lzp_rd(uint64_t a, void *d, uint32_t n) { pthread_mutex_lock(&g_kmx); int r = kernel_proc_copyout(g_lzp_pid, (intptr_t)a, d, n); pthread_mutex_unlock(&g_kmx); return r; }
static int lzp_wr(uint64_t a, const void *d, uint32_t n) { pthread_mutex_lock(&g_kmx); int r = kernel_proc_copyin(g_lzp_pid, d, (intptr_t)a, n); pthread_mutex_unlock(&g_kmx); return r; }
static void lzp_patch(void)
{
    int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0 };
    static uint8_t pb[1 << 20], vb[1 << 20];
    size_t len = sizeof pb;
    if (sysctl(mib, 4, pb, &len, NULL, 0)) { out("LPZ patch : liste processus refusee\n"); return; }
    for (size_t o = 0; o + sizeof(struct kinfo_proc) <= len && g_lzp_pid < 0;) {
        struct kinfo_proc *k = (struct kinfo_proc *)(pb + o);
        if (k->ki_structsize <= 0) break;
        o += k->ki_structsize;
        int vm[4] = { CTL_KERN, KERN_PROC, KERN_PROC_VMMAP, k->ki_pid };
        size_t vl = sizeof vb;
        if (k->ki_pid == P || sysctl(vm, 4, vb, &vl, NULL, 0)) continue;
        for (size_t v = 0; v + sizeof(int) <= vl;) {
            struct kinfo_vmentry *e = (struct kinfo_vmentry *)(vb + v);
            if (e->kve_structsize <= 0) break;
            v += e->kve_structsize;
            if (!(e->kve_protection & KVME_PROT_EXEC) || e->kve_end - e->kve_start < 0x5c000) continue;
            uint8_t b[16] = { 0 };
            if (kernel_proc_copyout(k->ki_pid, (intptr_t)(e->kve_start + 0x44110), b, 16) || memcmp(b, LZP_SIG, 16)) continue;
            g_lzp_pid = k->ki_pid; g_lzp_base = e->kve_start; break;
        }
    }
    if (g_lzp_pid < 0) { out("LPZ patch : processus LPZ 2.0 pas trouve\n"); return; }
    uint8_t c[7]; lzp_rd(g_lzp_base + LZP_CMP, c, 7);
    int32_t nd = (int32_t)(LZP_VAR - (LZP_CMP + 7));
    uint8_t pc[7] = { 0x83, 0x3d, 0, 0, 0, 0, 0x00 }; memcpy(pc + 2, &nd, 4);
    if (!memcmp(c, pc, 7)) out("LPZ patch : deja patche (pid %d)\n", g_lzp_pid);
    else if (memcmp(c, LZP_ORIG, 7)) { out("LPZ patch : octets inattendus, rien fait\n"); g_lzp_pid = -1; return; }
    else if (lzp_wr(g_lzp_base + LZP_CMP + 2, pc + 2, 4)) { out("LPZ patch : ecriture refusee\n"); g_lzp_pid = -1; return; }
    else out("LPZ patch OK pid %d base %#lx (ui[0] = KRM ou menu LPZ)\n", g_lzp_pid, (unsigned long)g_lzp_base);
    uint8_t f[6]; lzp_rd(g_lzp_base + LZP_FG, f, 6);
    int32_t fd = (int32_t)(LZP_VAR2 - (LZP_FG + 6));
    uint8_t pf[6] = { 0x0a, 0x0d, 0, 0, 0, 0 }; memcpy(pf + 2, &fd, 4);
    if (!memcmp(f, pf, 6)) out("LPZ patch fg : deja patche\n");
    else if (memcmp(f, LZP_FORIG, 6)) out("LPZ patch fg : octets inattendus, rien fait\n");
    else if (lzp_wr(g_lzp_base + LZP_FG + 2, pf + 2, 4)) out("LPZ patch fg : ecriture refusee\n");
    else out("LPZ patch fg OK (frame gen coupee si KRM affiche)\n");
    uint8_t g[7]; lzp_rd(g_lzp_base + LZP_OV, g, 7);
    int32_t gd = (int32_t)(LZP_VAR3 - (LZP_OV + 7));
    uint8_t pg[7] = { 0x0f, 0xb6, 0x0d, 0, 0, 0, 0 }; memcpy(pg + 3, &gd, 4);
    if (!memcmp(g, pg, 7)) out("LPZ patch ov : deja patche\n");
    else if (memcmp(g, LZP_OORIG, 7)) out("LPZ patch ov : octets inattendus, rien fait\n");
    else if (lzp_wr(g_lzp_base + LZP_OV + 3, pg + 3, 4)) out("LPZ patch ov : ecriture refusee\n");
    else out("LPZ patch ov OK (ui[2] pret si KRM affiche)\n");
    uint8_t h[2][7], ph[2][7]; int same = 1, orig = 1;
    for (int i = 0; i < 2; i++) {
        int32_t hd = (int32_t)(LZP_VAR - (LZP_OL[i] + 7));
        memcpy(ph[i], LZP_OLO[i], 7); memcpy(ph[i] + 2, &hd, 4);
        if (lzp_rd(g_lzp_base + LZP_OL[i], h[i], 7)) { same = orig = 0; break; }
        if (memcmp(h[i], ph[i], 7)) same = 0;
        if (memcmp(h[i], LZP_OLO[i], 7)) orig = 0;
    }
    if (same) { g_lzp_ol = 1; out("LPZ patch liste : deja patche\n"); }
    else if (!orig) out("LPZ patch liste : octets inattendus, rien fait (reparation seule)\n");
    else if (lzp_wr(g_lzp_base + LZP_OL[0] + 2, ph[0] + 2, 4) || lzp_wr(g_lzp_base + LZP_OL[1] + 2, ph[1] + 2, 4)) {
        out("LPZ patch liste : ecriture refusee\n");
        lzp_wr(g_lzp_base + LZP_OL[0] + 2, LZP_OLO[0] + 2, 4);
    } else { g_lzp_ol = 1; out("LPZ patch liste OK (LPZ n'ecrit plus sur le menu affiche)\n"); }
}
static void lzp_tick(uint32_t want)
{
    if (g_lzp_pid < 0) return;
    uint32_t mo = 0;
    if (lzp_rd(g_lzp_base + LZP_MENU, &mo, 4)) { g_lzp_pid = -1; out("LPZ patch : processus LPZ disparu\n"); return; }
    static uint32_t was;
    if (was && !want && g_lzp_ol) { uint8_t z = 0; lzp_wr(g_lzp_base + LZP_ATLAS, &z, 1); }   /* avant de rendre la main : lettres LPZ a renvoyer */
    was = want;
    uint32_t v = (want || mo) ? 1u : 0u;
    if (v != g_lzp_val && !lzp_wr(g_lzp_base + LZP_VAR, &v, 4)) g_lzp_val = v;
    uint8_t vg = 0; lzp_rd(g_lzp_base + LZP_VGH, &vg, 1);
    uint8_t v2 = (want == 1 || vg) ? 1 : 0, c2 = 0; lzp_rd(g_lzp_base + LZP_VAR2, &c2, 1);
    if (v2 != c2) lzp_wr(g_lzp_base + LZP_VAR2, &v2, 1);
    uint8_t ov = 0; lzp_rd(g_lzp_base + LZP_OVR, &ov, 1);
    uint8_t v3 = (want || ov) ? 1 : 0, c3 = 0; lzp_rd(g_lzp_base + LZP_VAR3, &c3, 1);
    if (v3 != c3) lzp_wr(g_lzp_base + LZP_VAR3, &v3, 1);
}
static void lzp_unpatch(void)
{
    if (g_lzp_pid < 0) return;
    if (lzp_wr(g_lzp_base + LZP_FG + 2, LZP_FORIG + 2, 4)) out("LPZ patch fg : restauration refusee\n");
    if (lzp_wr(g_lzp_base + LZP_OV + 3, LZP_OORIG + 3, 4)) out("LPZ patch ov : restauration refusee\n");
    if (g_lzp_ol && (lzp_wr(g_lzp_base + LZP_OL[0] + 2, LZP_OLO[0] + 2, 4) | lzp_wr(g_lzp_base + LZP_OL[1] + 2, LZP_OLO[1] + 2, 4))) out("LPZ patch liste : restauration refusee\n");
    if (lzp_wr(g_lzp_base + LZP_CMP + 2, LZP_ORIG + 2, 4)) out("LPZ patch : restauration refusee\n");
    else out("LPZ patch retire\n");
    uint32_t z = 0; lzp_wr(g_lzp_base + LZP_VAR, &z, 4); lzp_wr(g_lzp_base + LZP_VAR2, &z, 4); lzp_wr(g_lzp_base + LZP_VAR3, &z, 4);
    g_lzp_pid = -1;
}

#ifdef KRM_LUA
static volatile int g_lua_stop;
static uint64_t g_ch2;       /* image du menu dans GTA */
static int lua_wr(uint64_t a, const void *s, uint32_t n)   /* sans relecture : la passerelle n'est lue que par le menu */
{
    pthread_mutex_lock(&g_kmx); int r = kernel_proc_copyin(P, s, (intptr_t)a, n); pthread_mutex_unlock(&g_kmx); return r;
}
static double lua_clock(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + (double)t.tv_nsec * 1e-9; }
static void *lua_main(void *arg)
{
    (void)arg;
    static const lua_env E = { rd, lua_wr, notify, "/data/krm/plugins" };
    uint64_t lb = 0;
    while (!g_lua_stop) {   /* le menu pose l'adresse a son premier tour */
        if (!rd(g_ch2 + CH2_OFF_STATE + offsetof(ch_state, lbr), &lb, 8) && UPTR(lb)) break;
        lb = 0; usleep(1000000);
    }
    if (!lb) return 0;
    out("plugins Lua : passerelle %#lx\n", (unsigned long)lb);
    int r = krm_lua_run(&E, lb, lua_clock, &g_lua_stop);
    out("plugins Lua : fini (%d)\n", r);
    return 0;
}
#endif
int main(void)
{
    mkdir("/data/krm", 0777);
    L = fopen("/data/krm/load5.log", "w");
    pid_t self = getpid();
    if (kernel_get_ucred_authid(self) != AUTHID_DEBUGGER) kernel_set_ucred_authid(self, AUTHID_DEBUGGER);
    P = find_game();
    if (P < 0) return stop("GTA pas lance");
    {   /* lancement auto (krm_fan) : attendre LPZ stage 5 (si LPZ installe) + monde charge (HUD) */
        int lpz = access("/data/lpz/version.txt", F_OK) == 0 && !fgng_boot(), w = 0;
        for (; w < 450; w++) {   /* 15 min max */
            uint64_t mg = 0; int32_t sg = 0;
            if (lpz) { rd(0x400000 + 0xDC86000u, &mg, 8); rd(0x400000 + 0xDC86000u + 0x70, &sg, 4); }
            if ((!lpz || (mg == 0x38304C4F4E454D4DULL && sg == 5)) && find_hud()) break;
            if (w == 0) out("attente LPZ + monde charge\n");
            sleep(2);
            if (find_game() != P) return stop("GTA ferme pendant attente");
        }
        if (w == 450) return stop("monde jamais charge (15 min)");
        if (lpz) {   /* HUD present des chargement -> attendre frame gen qui genere (en jeu), 5 min max */
            uint64_t g0 = 0, g1 = 0; rd(0x400000 + 0xDC86000u + 0x50, &g0, 8);
            int k = 0;
            for (; k < 150; k++) {
                sleep(2);
                if (find_game() != P) return stop("GTA ferme pendant attente");
                rd(0x400000 + 0xDC86000u + 0x50, &g1, 8);
                if (g1 > g0 + 30) break;
            }
            out("frame gen active apres %d s (gen %lu)\n", k * 2, (unsigned long)g1);
        }
        out("monde charge apres %d s, attente 30 s\n", w * 2);
        for (int i = 0; i < 15; i++) { sleep(2); if (find_game() != P) return stop("GTA ferme pendant attente"); }
        {   /* injection pendant ecran chargement -> crash 1re image jeu : attendre squelette joueur stable 10 s (10 min max) */
            uint64_t s0 = 0; int k = 0, ok = 0;
            for (; k < 300 && ok < 5; k++) {
                uint64_t s = ped_state();
                ok = s && s == s0 ? ok + 1 : 0; s0 = s;
                sleep(2);
                if (find_game() != P) return stop("GTA ferme pendant attente joueur");
            }
            out("joueur en jeu apres %d s (state %#lx)\n", k * 2, (unsigned long)s0);
            if (ok < 5) return stop("joueur jamais pret (10 min)");
        }
    }
    uint64_t base = (uint64_t)kernel_dynlib_mapbase_addr(P, 0);
    out("pid %d base %#lx\n", P, (unsigned long)base);

    krm_imp2 m;
    memset(&m, 0, sizeof m);
    m.magic = 0x323030545241524bull;
    uint64_t setflip = sym("libSceAgc.sprx", "sceAgcDcbSetFlip"), padrs = sym("libScePad.sprx", "scePadReadState");
    uint64_t mm = sym("libkernel.sprx", "mmap");
    m.release_mem = sym("libSceAgc.sprx", "sceAgcCbReleaseMem");
    m.submit_flip = sym("libSceVideoOut.sprx", "sceVideoOutSubmitFlip");
    m.pthread_create = sym("libkernel.sprx", "scePthreadCreate");
    m.usleep = sym("libkernel.sprx", "sceKernelUsleep");
    m.proc_time = sym("libkernel.sprx", "sceKernelGetProcessTime");
    m.attr_init = sym("libkernel.sprx", "scePthreadAttrInit");
    m.attr_stack = sym("libkernel.sprx", "scePthreadAttrSetstacksize");
    m.attr_detach = sym("libkernel.sprx", "scePthreadAttrSetdetachstate");
    m.attr_setstack = sym("libkernel.sprx", "pthread_attr_setstack");
    out("setstack %#lx\n", (unsigned long)m.attr_setstack);
    out("attr %#lx %#lx\n", (unsigned long)m.attr_init, (unsigned long)m.attr_stack);
    m.buf[0] = BUF0; m.buf[1] = BUF1; { uint64_t mg = 0; rd(base + 0xDC86000u, &mg, 8); if (mg == 0x38304C4F4E454D4DULL) { m.lpz3 = base + 0xE7C6F80u; m.lpzst = base + 0xDC86000u;
        char vv[16] = {0}; FILE *vf = fopen("/data/lpz/version.txt", "r"); if (vf) { fgets(vv, sizeof vv, vf); fclose(vf); }
        if (!strncmp(vv, "v1.3.3", 6)) m.lzui = 0xa48; else if (!strncmp(vv, "v1.3.4", 6)) m.lzui = 0xa68; else if (!strncmp(vv, "v1.3.6", 6)) m.lzui = 0xa70; /* +rest_hold/rest_holds */
        else if ((!strncmp(vv, "v2.0", 4) || !strncmp(vv, "2.0", 3))) { m.lzui = 0xba8; m.lzkoff = 0x974; m.lzimg_ex = 0x5640000u; }   /* v2.0 : MG overlay inchange, XRS (pipe EX) +0x200000+0x5440000 toutes sorties */
        else return stop("version LPZ inconnue pour menu");
        {   /* overlay Glass calcule pour sortie 4K : en 1080p image ovmenu ailleurs -> ecriture memoire GPU LPZ -> crash */
            char ln[64]; FILE *cf = fopen("/data/lpz/config.txt", "r"); int so = 0, nat = 0;   /* saida lue a ouverture jeu (boot3) */
            if (cf) { while (fgets(ln, sizeof ln, cf)) { if (!strncmp(ln, "saida=1080", 10)) so = 1080; else if (!strncmp(ln, "saida=1440", 10)) so = 1440; else if (!strncmp(ln, "nativo=1", 8)) nat = 1; } fclose(cf); }
            if (!nat) so = 0;   /* sans nativo : LPZ garde buffers + pipes 4K (log "pipes de 4K") */
            /* probe pipes MG / MG1440 / MG1080 : off_images 0x200000 + image ovmenu ; < 4K : pas tampon jeu 4K -> fond verre fixe */
            m.lz1080 = so != 0; m.lzimg_off = so == 1080 ? 0x2ed0000u : so == 1440 ? 0x39d0000u : 0x4c30000u;
            out("LPZ sortie %dp : image overlay +%#lx", so ? so : 2160, (unsigned long)m.lzimg_off); out("\n");
        }
        int32_t fm = 0; rd(base + 0xDC86000u + 0x94, &fm, 4);
        out("LPZ %.6s : overlay GPU, ui +%#lx fmt %d (%s)\n", vv, (unsigned long)m.lzui, fm, fm == 28 ? "SDR RGBA8" : fm == 24 ? "HDR 10 bits" : "?"); } }
    {   /* FGNG : adresses reelles des tampons du jeu ; inconnues -> pas de menu (jamais ecrire a l'aveugle) */
        uint64_t mg = 0, gb[2] = { 0, 0 }; uint32_t cnt = 0;
        rd(FGNG_LAUNCH, &mg, 8);
#ifdef KRM_CHAMPC
        /* 23/12 17:15 : FGNG lance mais pas entre dans cette partie (GTA parti en 28 s, il attend 15 s) -> ancien dessin du menu = gel : pas de menu */
        if (!m.lpzst && mg != 0x32484e55414c474eull && find_proc("ps5-fg-ng.elf") > 0) return stop("FGNG absent de cette partie\nFerme GTA et relance-le");
#endif
        if (!m.lpzst && mg == 0x32484e55414c474eull) {
            rd(FGNG_LAUNCH + 236, &cnt, 4); rd(FGNG_LAUNCH + 264, gb, sizeof gb);
            out("FGNG : %u tampons du jeu %#lx %#lx\n", cnt, (unsigned long)gb[0], (unsigned long)gb[1]);
            if (cnt != 2 || !UPTR(gb[0]) || !UPTR(gb[1])) return stop("FGNG : tampons du jeu inconnus");
            m.buf[0] = gb[0]; m.buf[1] = gb[1];
            uint64_t s = setflip; int k = 0;   /* crochet FGNG pose avant le notre, sinon FGNG refuse d'entrer */
            for (; k < 60 && s == setflip; k++) { rd(base + VA_SF_GOT, &s, 8); if (s == setflip) sleep(2); if (find_game() != P) return stop("GTA ferme pendant attente FGNG"); }
            out("FGNG : crochet %s apres %d s\n", s == setflip ? "ABSENT" : "present", k * 2);
#ifdef KRM_CHAMPC
            if (s == setflip) return stop("FGNG pas pret : relance GTA");
            uint64_t sm = 0; rd(FGNG_LAUNCH - 0x800, &sm, 8);   /* struct ng_shared : fonctions systeme, memes adresses pour nous */
            rd(FGNG_LAUNCH - 0x800 + 0x30, &m.fg_alloc, 8); rd(FGNG_LAUNCH - 0x800 + 0x38, &m.fg_map, 8);
            rd(FGNG_LAUNCH - 0x800 + 0x58, &m.fg_nop, 8); rd(FGNG_LAUNCH - 0x800 + 0x228, &m.fg_end, 8);
            out("FGNG : bloc %#lx alloc %#lx map %#lx nop %#lx fin %#lx\n", (unsigned long)sm, (unsigned long)m.fg_alloc, (unsigned long)m.fg_map, (unsigned long)m.fg_nop, (unsigned long)m.fg_end);
            if (sm != 0x314e49474e354650ull || !m.fg_alloc || !m.fg_map || !m.fg_nop || !m.fg_end) return stop("FGNG : version pas geree");
            m.fg_launch = FGNG_LAUNCH;
            { FILE *vf = fopen(VID_FILE, "rb"); long z = 0; if (vf) { fseek(vf, 0, SEEK_END); z = ftell(vf); fclose(vf); } if (z > 0 && z <= (192l << 20) && z % VID_IMG == 0) m.vid_size = (uint32_t)z; out("video d'en-tete : %ld o%s\n", z, m.vid_size ? "" : ", film calcule"); }
#endif
        }
    }
    out("imports setflip %#lx pad %#lx mmap %#lx\n", (unsigned long)setflip, (unsigned long)padrs, (unsigned long)mm);
    if (!setflip || !padrs || !mm || !m.release_mem || !m.submit_flip || !m.pthread_create || !m.usleep || !m.proc_time) return stop("import manquant");

    uint64_t gsf = base + VA_SF_GOT, gpad = base + VA_PAD_GOT, cur_sf = 0, cur_pad = 0;
    {   /* LPZ Framegen : flip jeu passe par son blob qui appelle mh_state.fn_setflip (+0x30), plus la GOT -> crocheter la */
        uint64_t lpz_magic = 0; rd(base + 0xDC86000u, &lpz_magic, 8);
        if (lpz_magic == 0x38304C4F4E454D4DULL) { gsf = base + 0xDC86000u + 0x30; out("LPZ detecte : SetFlip via etat LPZ %#lx\n", (unsigned long)gsf); }
    }
    rd(gsf, &cur_sf, 8); rd(gpad, &cur_pad, 8);
    out("GOT setflip %#lx pad %#lx\n", (unsigned long)cur_sf, (unsigned long)cur_pad);
    if (cur_sf != setflip) {
        /* FGNG a crochete la GOT SetFlip en premier (comme LPZ via son etat).
           On chaine dessus : orig_setflip = cur_sf (stub FGNG) plus bas ->
           le menu dessine puis appelle FGNG. Sinon (krm_stop5, autre) : refus. */
        if (access("/data/ps5-fg-ng/status.txt", F_OK) == 0)
            out("FGNG detecte : chainage SetFlip sur stub FGNG %#lx\n", (unsigned long)cur_sf);
        else
            return stop("GOT SetFlip deja crochete (krm_stop5 ?)");
    }
    uint64_t champ = 0, cmag = 0;
    rd(CTRL, &cmag, 8);
#ifdef KRM_CHAMPC
    uint64_t champ_sz = 0;
    if (cmag == CH_MAGIC) return stop("ancien menu deja charge : ferme et relance GTA");
    if (cmag == CH2_MAGIC) {   /* deja charge puis arrete (krm_stop5) : meme memoire, image neuve */
        rd(CTRL + 0x20, &champ, 8); rd(CTRL + 0x28, &champ_sz, 8);
        if (!champ || champ_sz < KRM_CH2_TOTAL) return stop("CHAMPION plus grand qu'avant : relance GTA");
        if (cur_pad >= champ && cur_pad < champ + champ_sz) return stop("manette deja prise par CHAMPION (krm_stop5 ?)");
    }
#else
    if (cmag == CH_MAGIC) {
        rd(CTRL + 0x20, &champ, 8);
        if (champ && champ < 0x200000) {   /* ancienne page ctrl decalee (img a +0x18) : reparation */
            uint64_t o[6]; rd(CTRL + 0x8, o, sizeof o);   /* o = 0x400000, nid, img, taille, pad, acq */
            uint64_t n[6] = { o[0], o[1], o[2], o[3], o[4], o[5] };
            champ = o[2];
            uint64_t fix[6] = { n[0], n[1], champ, n[3], n[4], n[5] };
            uint64_t z = 0; wr(CTRL + 0x8, &z, 8); wr(CTRL + 0x10, fix, sizeof fix);
            out("page ctrl reparee\n");
        }
    }
#endif
    out("ChampionsMenu %#lx\n", (unsigned long)champ);
    if (cur_pad != padrs) out("GOT pad deja crochete (LPZ ?) -> chaine %#lx\n", (unsigned long)cur_pad);   /* chaine au lieu refus */
#ifndef KRM_CHAMPC
    if (champ) {   /* Champions deja en memoire : min niveau eau -> -500 (item page 36, .data.rel.ro +0x297d8) */
        int32_t mn = 0; rd(champ + 0x297d8, &mn, 4);
        int32_t dm = 0; rd(champ + 0x566b, &dm, 4);   /* water_tick : vague x 0.1 (rodata 0x38fb8) -> x 1.0 (0x38e9c) */
        if (dm == 0x33949) { dm = 0x3382d; wr(champ + 0x566b, &dm, 4); out("vagues x10\n"); }
        int32_t vx = 0; rd(champ + 0x2985c, &vx, 4);   /* hauteur vagues max 120 -> 2000 (item +0x29840) */
        if (vx == 120) { vx = 2000; wr(champ + 0x2985c, &vx, 4); out("vagues max 2000\n"); }
        if (mn == -50 || mn == -200 || mn == -500) { mn = -1000; wr(champ + 0x297d8, &mn, 4); out("niveau eau min -1000\n"); }
    }
    m.champ = champ;
    if (champ) leo_unhook(champ);   /* crochets Leonida -> ancien runtime : retires avant liberation */
#endif
    m.orig_setflip = cur_sf; m.orig_pad = cur_pad;

    /* 1 amorce */
    uint64_t cave = base + VA_CAVE;
    static uint8_t cv[4096];
    rd(cave, cv, sizeof cv);
    uint64_t mg; memcpy(&mg, cv + IMP_OFF, 8);
    int ours = mg == 0x313030545241524bull || mg == 0x31544f4f424d524bull;
    if (!ours) for (int i = 0; i < 4096; i++) if (cv[i] && cv[i] != 0xcc) return stop("cave pas vide");
    if (mprot(cave, 0x1000)) return stop("mprotect cave");
    static uint8_t bimg[4096];
    memset(bimg, 0, sizeof bimg);
    memcpy(bimg, KRM_BOOT, sizeof KRM_BOOT);
    uint8_t *emo = 0; uint32_t emo_n = 0;   /* 118 emotes Fortnite : /data/krm/emotes.bin (tools/vian2bin.py) garde en memoire loader ; clip copie a la demande (GTA refuse mmap > 1 Mo) */
    {   FILE *ef = fopen("/data/krm/emotes.bin", "rb");
        if (ef) {
            fseek(ef, 0, SEEK_END); long sz = ftell(ef); fseek(ef, 0, SEEK_SET);
            if (sz > 16 && sz < (32l << 20) && (emo = malloc((size_t)sz)) && fread(emo, 1, (size_t)sz, ef) == (size_t)sz && !memcmp(emo, "KEMO", 4)) emo_n = (uint32_t)sz;
            else out("emotes.bin invalide\n");
            fclose(ef);
        } else out("emotes.bin absent -> roue vide\n");
    }
    const uint64_t rt_sz = (KRM_RT2_TOTAL + 0xffffu) & ~0xffffull;
    boot_imp bi = { 0x31544f4f424d524bull, cur_sf, mm, rt_sz, 0, 0 };
    rtmem rm = { 0 };
    FILE *mf = fopen("/data/krm/rtmem.bin", "rb");
    if (mf) { if (fread(&rm, sizeof rm, 1, mf) != 1) memset(&rm, 0, sizeof rm); fclose(mf); }
    bi.munmap = sym("libkernel.sprx", "munmap");
    int load_ch = !champ;   /* Champions absent -> charge depuis blob (image, T, page ctrl fixe) */
#ifdef KRM_CHAMPC
    if (load_ch) {
        champ_sz = (KRM_CH2_TOTAL + 0xffffu) & ~0xffffull;
        bi.xn = 2;
        bi.xs[0] = champ_sz; bi.xf[0] = 0x1002;
        bi.xa[1] = CTRL; bi.xs[1] = 0x4000; bi.xf[1] = 0x1012;   /* MAP_FIXED */
    }
#else
    if (load_ch) {
        bi.xn = 3;
        bi.xs[0] = 0x100000; bi.xf[0] = 0x1002;
        bi.xs[1] = 0x10000; bi.xf[1] = 0x1002;
        bi.xa[2] = CTRL; bi.xs[2] = 0x4000; bi.xf[2] = 0x1012;   /* MAP_FIXED */
    }
#endif
    if (rm.pid == (uint64_t)P && bi.munmap) {
        bi.nfree = rm.n > 8 ? 8 : rm.n;
        for (unsigned i = 0; i < bi.nfree; i++) { bi.fa[i] = rm.a[i]; bi.fl[i] = rm.l[i]; out("libere %#lx (%#lx)\n", (unsigned long)rm.a[i], (unsigned long)rm.l[i]); }
    }
    memcpy(bimg + IMP_OFF, &bi, sizeof bi);
    if (wr(cave, bimg, sizeof bimg)) return stop("ecriture amorce");
    uint64_t hk = cave;
    if (wr(gsf, &hk, 8)) return stop("GOT amorce");
    uint64_t rt = 0, full = bi.size, got = 0;
    static const uint64_t probe[] = { 0, 16u << 20, 8u << 20, 4u << 20, 1u << 20, 0x10000 };
    for (unsigned k = 0; k < sizeof probe / sizeof *probe; k++) {
        uint64_t sz = k ? probe[k] : full, z = 0;
        if (k) { wr(cave + IMP_OFF + offsetof(boot_imp, size), &sz, 8); wr(cave + IMP_OFF + offsetof(boot_imp, ptr), &z, 8); }
        rt = 0;
        for (int i = 0; i < 300 && !rt; i++) { usleep(10000); rd(cave + IMP_OFF + offsetof(boot_imp, ptr), &rt, 8); }
        out("mmap %#lx octets -> %#lx\n", (unsigned long)sz, (unsigned long)rt);
        if (rt > 1 && rt != ~0ull) { got = sz; break; }
    }
    for (int j = 0, t = 0; got == full && j < 6 && t < 12; t++) {   /* reserve PNJ danses : amorce rearmee, blocs 1 Mo -> 64 Ko jusqu a refus (budget memoire GTA) */
        static const uint64_t szs[] = { 0x100000, 0x80000, 0x40000, 0x20000, 0x10000 };
        static unsigned si;
        if (si >= sizeof szs / sizeof *szs) break;
        uint64_t sz = szs[si], z = 0, p = 0;
        wr(cave + IMP_OFF + offsetof(boot_imp, size), &sz, 8); wr(cave + IMP_OFF + offsetof(boot_imp, ptr), &z, 8);
        for (int i = 0; i < 300 && !p; i++) { usleep(10000); rd(cave + IMP_OFF + offsetof(boot_imp, ptr), &p, 8); }
        out("reserve PNJ %#lx -> %#lx\n", (unsigned long)sz, (unsigned long)p);
        if (p > 1 && p != ~0ull) { m.npool[j] = p; m.npsz[j++] = sz; break; } else si++;   /* 1 bloc seul : 2e bloc (128 Ko) privait port audio (0x8026000d) */
    }
    wr(gsf, &cur_sf, 8);                      /* amorce retiree */
    if (!got) return stop("mmap dans GTA (toutes tailles)");
    rm.pid = (uint64_t)P; rm.n = 1; rm.a[0] = rt; rm.l[0] = got;
    for (int j = 0; j < 6 && rm.n < 8; j++) if (m.npool[j]) { rm.a[rm.n] = m.npool[j]; rm.l[rm.n++] = m.npsz[j]; }
    mf = fopen("/data/krm/rtmem.bin", "wb");
    if (mf) { fwrite(&rm, sizeof rm, 1, mf); fclose(mf); }
    if (got != full) return stop("mmap partiel seulement (diag)");
    if (mprot(rt, bi.size)) return stop("mprotect runtime");
    if (emo_n) out("emotes %u clips (%u o) en memoire loader\n", *(uint32_t *)(emo + 4), emo_n);
#ifdef KRM_CHAMPC
    if (load_ch) {
        uint64_t xp[3] = { 0 };
        rd(cave + IMP_OFF + offsetof(boot_imp, xp), xp, sizeof xp);
        out("CHAMPION mmap img %#lx ctrl %#lx\n", (unsigned long)xp[0], (unsigned long)xp[1]);
        if (xp[0] <= 1 || xp[0] == ~0ull || xp[1] != CTRL) return stop("memoire CHAMPION");
        champ = xp[0];
    }
    {
        int e = champ2_install(champ, champ_sz, cur_pad);   /* cur_pad : vraie manette ou chaine deja en place */
        if (e) { out("champ2_install %d\n", e); return stop("installation CHAMPION"); }
        m.champ = champ;
    }
#else
    if (load_ch) {
        uint64_t xp[3] = { 0 };
        rd(cave + IMP_OFF + offsetof(boot_imp, xp), xp, sizeof xp);
        out("Champions mmap img %#lx T %#lx ctrl %#lx\n", (unsigned long)xp[0], (unsigned long)xp[1], (unsigned long)xp[2]);
        if (xp[0] <= 1 || xp[0] == ~0ull || xp[1] <= 1 || xp[1] == ~0ull || xp[2] != CTRL) return stop("memoire Champions");
        int e = champ_install(xp[0], xp[1], cur_pad);
        if (e) { out("champ_install %d\n", e); return stop("installation Champions"); }
        champ = xp[0]; m.champ = champ;
    }

    /* Leonida : trampolines dans cave (apres amorce) */
    if (champ) {
        int e = leo_tramp(champ, cave + 0xC00, cave + 0xC80);
        if (!e) { m.leo_tr_pi = cave + 0xC00; m.leo_tr_gi = cave + 0xC80; }
        else out("Leonida : code Champions inattendu (%d) -> pas d'items\n", e);
    }
#endif

    /* 2 runtime v2 : relocs + imports */
    static uint8_t img[sizeof KRM_RT2];
    memcpy(img, KRM_RT2, sizeof img);
    for (unsigned i = 0; i < sizeof KRM_RT2_REL / sizeof *KRM_RT2_REL; i++) {
        uint64_t v; memcpy(&v, img + KRM_RT2_REL[i], 8); v += rt; memcpy(img + KRM_RT2_REL[i], &v, 8);
    }
#ifdef KRM_CHAMPC
    m.orig_pad = champ + CH2_OFF_PAD;   /* GOT -> krm_pad (roue) -> CHAMPION -> reel */
#else
    if (champ) m.orig_pad = champ + OFF_PAD_HOOK;   /* roue emotes : krm_pad devant Champions (GOT -> krm_pad -> Champions -> reel) */
#endif
    {   FILE *hf = fopen("/data/krm/homestead.txt", "r");   /* Homestead : maisons achetees (masque hex) */
        if (hf) { unsigned v = 0; if (fscanf(hf, "own=%x", &v) == 1) m.home_own = v; fclose(hf); }
        out("Homestead : maisons %#x\n", m.home_own); }
    if (champ) m.rent_va = rent_setup(m.npool[0], &m.npsz[0]);   /* apres rm : liberation garde taille entiere */
    m.enabled = 1;
    memcpy(img + IMP_OFF, &m, sizeof m);
    if (wr(rt, img, sizeof img)) return stop("ecriture runtime");
    out("runtime %u o ecrit + %u relocs\n", (unsigned)sizeof img, (unsigned)(sizeof KRM_RT2_REL / sizeof *KRM_RT2_REL));

    /* 3 crochets ; fusion Champions : UI Scaleform cachee (je -> jmp), manette laissee a Champions */
    uint32_t z = 0;
    wr(m.buf[0] + 33423360ull - 64, &z, 4);
    uint64_t hpad = rt + 8, hsf = rt;
#ifdef KRM_CHAMPC
    const int vid_att = m.vid_size && m.fg_launch;   /* menu ouvrable seulement une fois la 1re video arrivee : sinon ancien film 3D (elle ne charge que menu ferme) */
    if (!vid_att && wr(gpad, &hpad, 8)) return stop("GOT pad CHAMPION");
#else
    if (champ) {
        for (int i = 0; i < 4; i++) {
            uint64_t a = champ + CH_JE[i]; uint8_t b = 0, jmp = 0xEB;
            rd(a, &b, 1);
            if (b != 0x74 && b != 0xEB) return stop("Champions : code inattendu (version ?)");
            kernel_mprotect(P, (intptr_t)(a & ~0xfffull), 0x2000, 7);
            if (b == 0x74 && wr(a, &jmp, 1)) return stop("Champions : patch UI");
        }
        {   /* noclip Champions coupe (call 0x16f06 -> nop 5) : noclip KRM a la place */
            uint8_t b5[5], nop5[5] = { 0x0f, 0x1f, 0x44, 0x00, 0x00 };
            rd(champ + 0x16f06, b5, 5);
            if (b5[0] == 0xe8) wr(champ + 0x16f06, nop5, 5);
        }
        static const uint32_t RELCALL[2] = { 0x8d4b, 0x8e59 };   /* HUD relation jeu (icones gauche) neutralise */
        for (int i = 0; i < 2; i++) { uint8_t b2[2]; rd(champ + RELCALL[i], b2, 2); if (b2[0] == 0xff && b2[1] == 0xd0) { uint8_t n2[2] = { 0x66, 0x90 }; wr(champ + RELCALL[i], n2, 2); } }
        out("UI Champions cachee, rendu glass\n");
        if (m.leo_tr_pi) { int e = leo_hook(champ, rt); out(e ? "Leonida : crochet refuse (%d)\n" : "Leonida : items vehicule OK\n", e); }
        if (wr(gpad, &hpad, 8)) return stop("GOT pad Champions");   /* krm_pad (roue emotes) puis Champions (navigation + fonctions) */
    } else if (wr(gpad, &hpad, 8)) return stop("GOT pad");
#endif
    /* crochet script (menu autonome) : call 0x401050 dans PLAYER_PED_ID -> trampoline cave+0x800 -> runtime+0x10 */
    uint64_t ss_site = 0, ss_rel = 0;
    {
        const uint64_t PPID = 0x707c1d0ull;
        uint8_t f[0x40]; rd(PPID, f, sizeof f);
        int at = -1;
        for (int i = 0; i <= 0x3a && at < 0; i++) { int32_t r; memcpy(&r, f + i + 1, 4); if (f[i] == 0xe8 && PPID + i + 5 + (int64_t)r == 0x401050) at = i; }
        if (at < 0) out("crochet script : appel 0x401050 introuvable (autre mod ?) -> pas de fonctions\n");
        else {
            int32_t orel; memcpy(&orel, f + at + 1, 4);
            uint64_t tr = cave + 0x800, ptr = rt + 0x10, tgt = 0x401050;   /* krm_script : appelle Champions puis noclip KRM */
            uint8_t t[16] = { 0x57, 0xff, 0x15, 0, 0, 0, 0, 0x5f, 0xe9 };
            int32_t d1 = (int32_t)((cave + 0x840) - (tr + 7)), d2 = (int32_t)(tgt - (tr + 13));
            memcpy(t + 3, &d1, 4); memcpy(t + 9, &d2, 4);
            wr(cave + 0x840, &ptr, 8);
            wr(tr, t, 13);
            kernel_mprotect(P, (intptr_t)((PPID + at) & ~0xfffull), 0x2000, 7);
            int32_t nrel = (int32_t)(tr - (PPID + at + 5));
            if (wr(PPID + at + 1, &nrel, 4)) out("crochet script : ecriture refusee\n");
            else { ss_site = PPID + at + 1; ss_rel = (uint32_t)orel; out("crochet script OK (+%#x)\n", at); }
        }
    }
    {   /* roue emotes Fortnite : call eval_pose (job pose VA 0x8944ea0) -> cave+0xD00 (jmp [rip]) -> runtime+0x28 krm_pose */
        const uint64_t SITE = 0x8d44ea0ull, EVAL = 0x2aa5470ull;
        uint8_t c5[5]; rd(SITE, c5, 5);
        int32_t rel; memcpy(&rel, c5 + 1, 4);
        uint64_t tr = cave + 0xD00, tgt = rt + 0x28;
        if (c5[0] == 0xe8 && (SITE + 5 + (int64_t)rel == EVAL || SITE + 5 + (int64_t)rel == tr)) {
            uint8_t t[14] = { 0xff, 0x25, 0, 0, 0, 0 }; memcpy(t + 6, &tgt, 8);
            int32_t nrel = (int32_t)(tr - (SITE + 5));
            kernel_mprotect(P, (intptr_t)(SITE & ~0xfffull), 0x2000, 7);
            if (wr(tr, t, sizeof t) || wr(SITE + 1, &nrel, 4)) out("crochet pose : ecriture refusee\n");
            else out("crochet pose OK (eval_pose -> krm_pose)\n");
        } else out("crochet pose : site inattendu %02x (autre version ?)\n", c5[0]);
        /* 2026-12-18 : 2 autres appels eval_pose (VA 0x26a84be, 0x8b50764 : rdi state, rsi frame, rdx records apres verif 0x51c810)
         * -> camera libre : PNJ poses par ces chemins sans danse = clignotement (camera cinema : chemin job seul). Meme trampoline. */
        static const uint64_t XS[2] = { 0x2aa84beull, 0x8f50764ull };
        for (int k = 0; k < 2; k++) {
            uint8_t x5[5]; rd(XS[k], x5, 5);
            int32_t xr; memcpy(&xr, x5 + 1, 4);
            if (x5[0] == 0xe8 && (XS[k] + 5 + (int64_t)xr == EVAL || XS[k] + 5 + (int64_t)xr == tr)) {
                int32_t nrel = (int32_t)(tr - (XS[k] + 5));
                kernel_mprotect(P, (intptr_t)(XS[k] & ~0xfffull), 0x2000, 7);
                if (wr(XS[k] + 1, &nrel, 4)) out("crochet pose %d : ecriture refusee\n", k + 2);
                else out("crochet pose %d OK\n", k + 2);
            } else out("crochet pose %d : site inattendu %02x\n", k + 2, x5[0]);
        }
    }
    {   /* job crExpressions : lea r8,[job 0x88a0350] (enqueue VA 0x895eba3) -> cave+0xD20 (jmp [rip]) -> runtime+0x30 krm_expr (pose avant helpers ventre) */
        const uint64_t SITE = 0x8d5eba3ull, JOB = 0x8ca0350ull;
        uint8_t c7[7]; rd(SITE, c7, 7);
        int32_t rel; memcpy(&rel, c7 + 3, 4);
        uint64_t tr = cave + 0xD20, tgt = rt + 0x30;
        if (c7[0] == 0x4c && c7[1] == 0x8d && c7[2] == 0x05 && (SITE + 7 + (int64_t)rel == JOB || SITE + 7 + (int64_t)rel == tr)) {
            uint8_t t[14] = { 0xff, 0x25, 0, 0, 0, 0 }; memcpy(t + 6, &tgt, 8);
            int32_t nrel = (int32_t)(tr - (SITE + 7));
            kernel_mprotect(P, (intptr_t)(SITE & ~0xfffull), 0x2000, 7);
            if (wr(tr, t, sizeof t) || wr(SITE + 3, &nrel, 4)) out("crochet expr : ecriture refusee\n");
            else out("crochet expr OK (crExpressions -> krm_expr)\n");
        } else out("crochet expr : site inattendu %02x %02x %02x (autre version ?)\n", c7[0], c7[1], c7[2]);
    }
    {   /* 2026-12-18 job POSE RAPIDE (PNJ loin/foule) : lea r8 @0x895f3c0 -> job 0x8944ac0 -> runtime+0x38 krm_fast ; ancien : COUPE tissu (crash) ; job TISSU : lea r8,[job 0x894f310] (VA 0x8962fa2) -> cave+0xD40 (jmp [rip]) -> runtime+0x38 krm_fast (danse avant simulation veste) */
        const uint64_t SITE = 0x8d5f3c0ull, JOB = 0x8d44ac0ull;   /* pose rapide (tissu c2 0x8d5f5b0/0x8d447f0 coupe) */
        uint8_t c7[7]; rd(SITE, c7, 7);
        int32_t rel; memcpy(&rel, c7 + 3, 4);
        uint64_t tr = cave + 0xD40, tgt = rt + 0x38;
        if (c7[0] == 0x4c && c7[1] == 0x8d && c7[2] == 0x05 && (SITE + 7 + (int64_t)rel == JOB || SITE + 7 + (int64_t)rel == tr)) {
            uint8_t t[14] = { 0xff, 0x25, 0, 0, 0, 0 }; memcpy(t + 6, &tgt, 8);
            int32_t nrel = (int32_t)(tr - (SITE + 7));
            kernel_mprotect(P, (intptr_t)(SITE & ~0xfffull), 0x2000, 7);
            if (wr(tr, t, sizeof t) || wr(SITE + 3, &nrel, 4)) out("crochet rapide : ecriture refusee\n");
            else out("crochet pose rapide OK (PNJ loin -> krm_fast)\n");
        } else out("crochet rapide : site inattendu %02x %02x %02x\n", c7[0], c7[1], c7[2]);
    }
    {   /* 2026-12-18 job TISSU (veste / cheveux) : lea r8 @0x896984c -> job 0x894fb40 -> cave+0xD60 (jmp [rip]) -> runtime+0x40 krm_cloth */
        const uint64_t SITE = 0x8d6984cull, JOB = 0x8d4fb40ull;
        uint8_t c7[7]; rd(SITE, c7, 7);
        int32_t rel; memcpy(&rel, c7 + 3, 4);
        uint64_t tr = cave + 0xD60, tgt = rt + KRM_RT2_CLOTH;   /* table entrees pleine (.imp 0x40) : offset symbole (gen_rt2.py) */
        if (KRM_RT2_CLOTH && c7[0] == 0x4c && c7[1] == 0x8d && c7[2] == 0x05 && (SITE + 7 + (int64_t)rel == JOB || SITE + 7 + (int64_t)rel == tr)) {
            uint8_t t[14] = { 0xff, 0x25, 0, 0, 0, 0 }; memcpy(t + 6, &tgt, 8);
            int32_t nrel = (int32_t)(tr - (SITE + 7));
            kernel_mprotect(P, (intptr_t)(SITE & ~0xfffull), 0x2000, 7);
            if (wr(tr, t, sizeof t) || wr(SITE + 3, &nrel, 4)) out("crochet tissu : ecriture refusee\n");
            else out("crochet tissu OK (job 0x894fb40 -> krm_cloth)\n");
        } else out("crochet tissu : site inattendu %02x %02x %02x\n", c7[0], c7[1], c7[2]);
    }
    if (wr(gsf, &hsf, 8)) {
#ifndef KRM_CHAMPC
        if (!champ)
#endif
        wr(gpad, &cur_pad, 8); return stop("GOT SetFlip"); }
#ifdef KRM_CHAMPC
    state5 st = { base, rt, cur_sf, cur_pad, 0, ss_site, ss_rel };   /* champ = 0 : krm_stop5 ne remet pas les octets de l'ancien menu */
#else
    state5 st = { base, rt, cur_sf, cur_pad, champ, ss_site, ss_rel };   /* arret : manette reelle */
#endif
    FILE *f = fopen("/data/krm/state5.bin", "wb");
    if (f) { fwrite(&st, sizeof st, 1, f); fclose(f); }
#ifdef KRM_CHAMPC
    g_rt = rt;
    pthread_t vth; int vid_ok = m.vid_size && !pthread_create(&vth, 0, vid_main, &m.vid_size);
    if (vid_att) {
        const uint32_t im = m.vid_size / VID_IMG, ch = g_pref >> 8 & 3, un = im % 513 || ch * 513 > im ? m.vid_size : (ch ? ch : 1) * 513 * VID_IMG, nb = (m.vid_size + VID_CH - 1) / VID_CH;
        uint32_t veut = (un + VID_CH - 1) / VID_CH + 1, vu = 0; int t = 0, d = 0; if (veut > nb) veut = nb;   /* + 1 : morceau d'avant deja range par le runtime */
        for (; vid_ok && vid_livre < veut && t < 600 && t - d < 50; t++) {   /* 60 s au plus, 5 s sans rien : menu quand meme */
            usleep(100000); if (vid_livre != vu) { vu = vid_livre; d = t; }
            if (t % 10 == 9 && find_game() != P) { vid_stop = 1; pthread_join(vth, 0); return stop("GTA ferme pendant la video"); }
        }
        out("video avant menu : %u morceaux sur %u en %d.%d s\n", vid_livre, veut, t / 10, t % 10);
        if (wr(gpad, &hpad, 8)) { vid_stop = 1; if (vid_ok) pthread_join(vth, 0); return stop("GOT pad CHAMPION"); }
    }
#endif
    out("KRM actif : L1 + Droite | roue emotes v2 (Gauche) | noclip L3 maintenu\n");
#ifdef KRM_CHAMPC
    notify("CHAMPION charge\nL1 + Droite");
#else
    notify("KRM Menu charge\nL1 + Droite");
#endif
    uint32_t emo_cnt = emo_n ? *(uint32_t *)(emo + 4) : 0;
    uint32_t home_gen = 0, rent_gen = 0;
#ifdef KRM_CHAMPC
    uint32_t oc = 0;
#endif
    g_rt = rt;
    { uint64_t lpzst = 0; rd(rt + IMP_OFF + offsetof(krm_imp2, lpzst), &lpzst, 8); if (lpzst && !m.fg_launch) lzp_patch(); }
#ifdef KRM_HSUI
    hsui_start(rt);              /* page Homestead : dessinee ici, posee dans l'image LPZ */
#endif
    pthread_t aud; int aud_ok = emo_n && !pthread_create(&aud, 0, aud_main, 0);
#ifdef KRM_LUA
    pthread_t lua; pthread_attr_t la; int lua_ok = 0; g_ch2 = champ;
    if (!pthread_attr_init(&la)) { pthread_attr_setstacksize(&la, 1u << 20); lua_ok = !pthread_create(&lua, &la, lua_main, 0); pthread_attr_destroy(&la); }
    if (!lua_ok) out("plugins Lua : fil refuse\n");
#endif
    for (int t = 1; ; t++) {   /* service emotes (100 ms, lecture 16 o : copie noyau freine GTA -> menu clignotait a 20 ms) ; journal toutes 2 s pendant 60 s ; fin si GTA ferme / autre chargement / runtime arrete */
        usleep(100000);
        if (g_lzp_pid >= 0) { uint32_t lw = 0; rd(rt + IMP_OFF + offsetof(krm_imp2, lz_want), &lw, 4); lzp_tick(lw); }
#ifdef KRM_CHAMPC
        if (m.fg_launch) { krm_imp2 g; if (!rd(rt + IMP_OFF, &g, sizeof g)) garde(rt, g.lpzst, g.fg_state, g.fg_n, g.blend_us, t); }
        { static uint32_t o1, o2, nl; uint32_t a = o1, b = o2;   /* suivi : ce qui tourne juste avant un plantage */
          rd(champ + CH2_OFF_STATE + offsetof(ch_state, trace), &a, 4); rd(rt + IMP_OFF + offsetof(krm_imp2, hui_pad), &b, 4);
          static uint32_t o3, nh; uint32_t hd = o3; rd(rt + IMP_OFF + offsetof(krm_imp2, hui_req), &hd, 4);
          if (hd != o3 && nh < 200) { nh++; o3 = hd; out("maisons : proche %u, portes connues %u, ouvertes %u, reperes %u  %d.%ds\n", hd & 255, hd >> 8 & 255, hd >> 16 & 255, hd >> 24, t / 10, t % 10); }
          if ((a != o1 || b != o2) && nl < 400) { nl++; out("suivi : doubles %u (etape %u) gardes %u zombies %u creation %u | page %u app %u prete %u vue %u envois %u diag %#x envoi %u tel %u  %d.%ds\n", a >> 4 & 15, a & 15, a >> 8 & 255, a >> 16 & 255, a >> 24, b & 1, b >> 1 & 3, b >> 3 & 1, b >> 4 & 15, b >> 8 & 255, b >> 16 & 255, b >> 24 & 1, b >> 25 & 1, t / 10, t % 10); }
          o1 = a; o2 = b; }
        if (t % 50 == 0) { static uint32_t of, nf; uint32_t f = 0; rd(champ + CH2_OFF_STATE + offsetof(ch_state, film_us), &f, 4);   /* en-tete anime : cout, toutes les 5 s tant qu'il tourne */
          if (f && f != of && nf < 120) { nf++; out("film : %u us par image  %d s\n", f & 0x7fffffffu, t / 10); } of = f; }
#endif
        if (emo_n) {
            struct { uint64_t emo; uint32_t emo_req, emo_have, emo_play; } x;
            rd(rt + IMP_OFF + offsetof(krm_imp2, emo), &x, 20);
            g_play = x.emo_play;
#ifdef KRM_CHAMPC   /* temoins de plantage : roue / pose joueur / pose PNJ / son + derniere ligne validee, ecrits au changement */
            { static uint32_t oa; uint32_t cr = oc, ac = oa;
              rd(rt + IMP_OFF + offsetof(krm_imp2, rent_pad), &cr, 4); rd(champ + CH2_OFF_STATE + offsetof(ch_state, act), &ac, 4);
              if ((cr ^ oc) & 0xff0000ffu || !(oc >> 8 & 255) != !(cr >> 8 & 255) || !(oc >> 16 & 255) != !(cr >> 16 & 255)) out("temoin %08x (roue %u pose %u pnj %u son %u) %d.%ds\n", cr, cr & 255, cr >> 8 & 255, cr >> 16 & 255, cr >> 24, t / 10, t % 10);
              if (ac != oa) out("menu : page %u arg %u ligne %u (n %u) %d.%ds\n", ac >> 16 & 255, ac >> 8 & 255, ac & 255, ac >> 24, t / 10, t % 10);
              oc = cr; oa = ac; }
#endif
            if (x.emo && x.emo_req && x.emo_req != x.emo_have && x.emo_req <= emo_cnt) {
                uint32_t i = x.emo_req - 1, a = *(uint32_t *)(emo + 8 + 4 * i), b = i + 1 < emo_cnt ? *(uint32_t *)(emo + 12 + 4 * i) : emo_n;
                if (b > a && b - a <= 0x34000 && b <= emo_n && !wr(x.emo, emo + a, b - a)) wr(rt + IMP_OFF + offsetof(krm_imp2, emo_have), &x.emo_req, 4);
                else out("clip %u : copie refusee (%u o)\n", i, b - a);
            }
        }
        if (t % 10 == 0) {
            if (find_game() != P) break;
            FILE *sf = fopen("/data/krm/state5.bin", "rb"); state5 s5 = { 0 };
            if (sf) { if (fread(&s5, sizeof s5, 1, sf) != 1) s5.rt = 0; fclose(sf); }
            if (s5.rt != rt) break;
            uint32_t en = 0; rd(rt + IMP_OFF + offsetof(krm_imp2, enabled), &en, 4);
            if (!en) break;
            uint32_t hg[2] = { 0, 0 }; rd(rt + IMP_OFF + offsetof(krm_imp2, home_own), hg, 8);   /* Homestead : sauve si change (loader reste actif meme sans emotes) */
            uint32_t pr = 0; if (!rd(champ + CH2_OFF_STATE + offsetof(ch_state, pref), &pr, 4) && pr >> 16 == 1 && pr != g_pref) { FILE *pf = fopen("/data/krm/menu.txt", "w"); if (pf) { fprintf(pf, "pref=%x\n", pr); fclose(pf); g_pref = pr; } }
            if (hg[1] != home_gen) {
                FILE *hf = fopen("/data/krm/homestead.txt", "w");
                if (hf) { fprintf(hf, "own=%x\n", hg[0]); fclose(hf); home_gen = hg[1]; out("Homestead : sauve %#x\n", hg[0]); }
            }
            uint32_t rg = 0; if (m.rent_va) rd(rt + IMP_OFF + offsetof(krm_imp2, rent_gen), &rg, 4);
            if (rg != rent_gen) {
                int e = rent_store(m.rent_va);
                if (!e) rent_gen = rg;   /* echec : reessaie dans 1 s */
                out("Rent Mod : sauvegarde %s (gen %u)\n", e ? "REFUSEE" : "ok", rg);
            }
        }
        if (t % (t > 600 ? 100 : 20)) continue;   /* apres 60 s : 1 ligne / 10 s jusqu'a fin (heure crash) */
        int s = t / 10;
        krm_imp2 x; rd(rt + IMP_OFF, &x, sizeof x);
        out("[%ds] thread %u seq %lu done %lu timeouts %lu flip_err %lu rendus %lu (%u us) melange %u us ouvert %u boutons %#x\n", s,
            x.thread_state, (unsigned long)x.seq, (unsigned long)x.done, (unsigned long)x.timeouts, (unsigned long)x.flip_err,
            (unsigned long)x.renders, x.render_us, x.blend_us, x.menu_open, x.pad_held);
#ifdef KRM_CHAMPC
        if (x.menu_open) out("  dessin menu : dernier %u us, repos %u us, pire %u us, images %lu, lignes abimees %u (derniere %u, de %u a %u)\n", (unsigned)(x.seq & 65535), (unsigned)(x.seq >> 16 & 65535), (unsigned)(x.seq >> 32 & 65535), (unsigned long)x.drawn,
            x.last_label & 65535, x.last_label >> 16, (unsigned)x.last_rc & 65535, (unsigned)x.last_rc >> 16);
#endif
#ifdef KRM_CHAMPC
        if (x.fg_launch) { out("  FGNG : etat %u rc %#x images avec menu %u sautees %u film sur images ajoutees %u en retard %u\n", x.fg_state, (unsigned)x.fg_rc, x.fg_n, x.fg_skip, x.fg_gen, x.fg_late);
            static int dit; if (x.fg_state > 1 && !dit) { dit = 1; notify("CHAMPION\nmemoire refusee par GTA : menu pas affiche"); } }
#endif
        if (x.thread_state == 3) out("  creation thread refusee rc %#x\n", (unsigned)x.last_rc);
    }
#ifdef KRM_CHAMPC
    out("dernier temoin %08x (roue %u pose %u pnj %u son %u)\n", oc, oc & 255, oc >> 8 & 255, oc >> 16 & 255, oc >> 24);
#endif
    lzp_unpatch();
#ifdef KRM_CHAMPC
    vid_stop = 1; if (vid_ok) pthread_join(vth, 0);
#endif
#ifdef KRM_HSUI
    hsui_stop();
#endif
    g_play = 0; g_aud_stop = 1;
    if (aud_ok) pthread_join(aud, 0);
#ifdef KRM_LUA
    g_lua_stop = 1; if (lua_ok) pthread_join(lua, 0);
#endif
    out("service emotes fini\n");
    fclose(L);
    return 0;
}
