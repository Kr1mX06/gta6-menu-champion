/* krm_rt.c - runtime KRM DANS GTA (blob position-independante, aucune lib, imports remplis par injecteur).
 *
 * Synchro (idee ps5-mvfg, code original) :
 *  crochet sceAgcDcbSetFlip(dcb, handle, index, mode, arg) : au lieu du flip, GPU ecrit label = n en fin d'image
 *  (2 ReleaseMem : vidage couleur + label bas de pipe), slot n = {handle, index, mode, arg}.
 *  thread KRM : attend label >= n -> dessine calque dans buffer[index] -> sceVideoOutSubmitFlip(handle, index, mode, arg).
 *  label = 4 o en fin buffer ecran 0 (ligne 2175, jamais rendue, memoire GPU + CPU).
 *  arret : imp.enabled = 0 -> crochet repasse au flip jeu, thread vide file puis sort.
 */
#include <stdint.h>

typedef uint32_t *(*fn_release_mem)(void *, uint8_t, int16_t, uint64_t, int8_t, void *, uint32_t, uint64_t, uint16_t,
                                    uint16_t, int8_t, int32_t);
typedef uint64_t (*fn_setflip)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
typedef int32_t (*fn_submit_flip)(int32_t, int32_t, uint32_t, int64_t);
typedef int32_t (*fn_pthread_create)(void *, const void *, void *(*)(void *), void *, const char *);
typedef int32_t (*fn_usleep)(uint32_t);
typedef uint64_t (*fn_time)(void);

/* imports + etat partage : offset fixe 0x40 (krm_rt.ld) */
typedef struct {
    uint64_t magic;               /* 'KRMRT001' */
    fn_setflip orig_setflip;
    fn_release_mem release_mem;
    fn_submit_flip submit_flip;
    fn_pthread_create pthread_create;
    fn_usleep usleep;
    fn_time proc_time;            /* sceKernelGetProcessTime (us) */
    uint64_t buf[2];              /* buffers ecran */
    volatile uint32_t enabled;    /* 1 = actif */
    volatile uint32_t thread_state; /* 0 rien, 1 demarre, 2 sorti, 3 echec creation */
    volatile uint64_t seq;        /* dernier n publie par crochet */
    volatile uint64_t done;       /* dernier n flippe par thread */
    volatile uint64_t timeouts, flip_err, passthru, drawn;
    volatile int32_t last_rc;
    volatile uint32_t last_label;
    volatile uint64_t waited, wait_us;
} krm_imp;

__attribute__((section(".imp"), used)) krm_imp IMP = { 0x313030545241524bull };

#define RING 16
typedef struct { uint64_t handle, index, mode, arg; } slot_t;
static slot_t g_slot[RING];

static inline void clflush(volatile void *p) { __asm__ volatile("clflush (%0)" ::"r"(p) : "memory"); }
static inline void sfence(void) { __asm__ volatile("sfence" ::: "memory"); }
static inline void mfence(void) { __asm__ volatile("mfence" ::: "memory"); }
static inline void nt_store32(uint32_t *p, uint32_t v) { __asm__ volatile("movnti %1, (%0)" ::"r"(p), "r"(v) : "memory"); }

#define BUF_BYTES 33423360ull
static inline volatile uint32_t *label_ptr(void) { return (volatile uint32_t *)(uintptr_t)(IMP.buf[0] + BUF_BYTES - 64); }

/* ---- dessin etape 4b : carre rouge 2x2 tuiles (x,y 256..511), tuiles entieres -> pas de swizzle ---- */
static void draw_overlay(uint64_t buf)
{
    for (uint32_t ty = 2; ty < 4; ty++)
        for (uint32_t tx = 2; tx < 4; tx++) {
            uint32_t *t = (uint32_t *)(uintptr_t)(buf + ((uint64_t)ty * 30 + tx) * 65536ull);
            for (uint32_t i = 0; i < 16384; i++) nt_store32(t + i, 0xC00002a0u);
        }
    sfence();
    IMP.drawn++;
}

static void *krm_thread(void *arg)
{
    (void)arg;
    IMP.thread_state = 1;
    volatile uint32_t *lab = label_ptr();
    for (;;) {
        uint64_t n = IMP.done + 1;
        if (n > IMP.seq) {
            if (!IMP.enabled) break;
            IMP.usleep(200);
            continue;
        }
        /* attendre image n finie par GPU (max 200 ms) */
        uint64_t t0 = IMP.proc_time();
        for (int it = 0;; it++) {
            clflush(lab);
            mfence();
            IMP.last_label = *lab;
            if ((int32_t)(*lab - (uint32_t)n) >= 0) { if (it) { IMP.waited++; IMP.wait_us += IMP.proc_time() - t0; } break; }
            if (IMP.proc_time() - t0 > 200000) { IMP.timeouts++; break; }
            IMP.usleep(100);
        }
        slot_t *s = &g_slot[n % RING];
        if (IMP.enabled) draw_overlay(IMP.buf[s->index & 1]);
        int32_t rc = 0;
        for (int k = 0; k < 20; k++) {
            rc = IMP.submit_flip((int32_t)s->handle, (int32_t)s->index, (uint32_t)s->mode, (int64_t)s->arg);
            if (rc != (int32_t)0x80290012) break; /* file flip pleine : attendre */
            IMP.usleep(2000);
        }
        if (rc) { IMP.flip_err++; IMP.last_rc = rc; }
        __atomic_store_n(&IMP.done, n, __ATOMIC_RELEASE);
    }
    IMP.thread_state = 2;
    return 0;
}

static volatile uint32_t g_started;

uint64_t krm_hook(uint64_t dcb, uint64_t handle, uint64_t index, uint64_t mode, uint64_t arg, uint64_t f)
{
    if (!g_started && IMP.enabled) {
        g_started = 1;
        uint64_t tid = 0;
        if (IMP.pthread_create(&tid, 0, krm_thread, 0, "krm_rt")) IMP.thread_state = 3;
    }
    /* passage direct : desactive, thread absent, ou file trop pleine */
    if (!IMP.enabled || IMP.thread_state != 1 || IMP.seq - IMP.done >= RING - 2) {
        IMP.passthru++;
        return IMP.orig_setflip(dcb, handle, index, mode, arg, f);
    }
    uint64_t n = IMP.seq + 1;
    uint32_t *flush = IMP.release_mem((void *)(uintptr_t)dcb, 45, 12, 1, 0, 0, 0, 0, 0, 1, 0, 0);
    uint32_t *lab = flush ? IMP.release_mem((void *)(uintptr_t)dcb, 40, 0x30c, 0, 0, (void *)label_ptr(), 1,
                                            (uint64_t)(uint32_t)n, 0, 0, 0, 0)
                          : 0;
    if (!lab) {
        IMP.passthru++;
        return IMP.orig_setflip(dcb, handle, index, mode, arg, f);
    }
    slot_t *s = &g_slot[n % RING];
    s->handle = handle; s->index = index; s->mode = mode; s->arg = arg;
    __atomic_store_n(&IMP.seq, n, __ATOMIC_RELEASE);
    return (uint64_t)(uintptr_t)lab;
}
