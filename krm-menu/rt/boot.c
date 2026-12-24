/* boot.c - amorce dans cave eboot : au 1er sceAgcDcbSetFlip, mmap memoire RW dans GTA pour runtime v2, puis passe. */
#include <stdint.h>
typedef uint64_t (*fn_setflip)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
typedef void *(*fn_mmap)(void *, uint64_t, int, int, int, int64_t);
typedef int (*fn_munmap)(void *, uint64_t);
typedef struct {
    uint64_t magic;        /* 'KRMBOOT1' */
    fn_setflip orig;
    fn_mmap mmap;
    uint64_t size;         /* demande injecteur */
    volatile uint64_t ptr; /* resultat */
    volatile uint64_t calls;
    fn_munmap munmap;      /* anciens runtimes a liberer avant mmap */
    uint64_t nfree, fa[8], fl[8];
    uint64_t xn, xa[3], xs[3], xf[3];   /* mmap supplementaires (Champions : image, T, page ctrl fixe) */
    volatile uint64_t xp[3];
} boot_imp;
__attribute__((section(".imp"), used)) boot_imp IMP = { 0x31544f4f424d524bull };

uint64_t krm_hook(uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e, uint64_t f)
{
    IMP.calls++;
    if (IMP.nfree && IMP.munmap) {
        for (uint64_t i = 0; i < IMP.nfree && i < 8; i++) IMP.munmap((void *)(uintptr_t)IMP.fa[i], IMP.fl[i]);
        IMP.nfree = 0;
    }
    if (IMP.size && !IMP.ptr) {
        void *p = IMP.mmap(0, IMP.size, 3 /* RW */, 0x1000 | 0x2 /* ANON|PRIVATE */, -1, 0);
        IMP.ptr = (uint64_t)(uintptr_t)p;
        if (!IMP.ptr) IMP.ptr = 1;  /* echec signale */
        for (uint64_t i = 0; i < IMP.xn && i < 3; i++) {
            void *q = IMP.mmap((void *)(uintptr_t)IMP.xa[i], IMP.xs[i], 3, (int)IMP.xf[i], -1, 0);
            IMP.xp[i] = q ? (uint64_t)(uintptr_t)q : 1;
        }
        IMP.xn = 0;
    }
    return IMP.orig(a, b, c, d, e, f);
}
