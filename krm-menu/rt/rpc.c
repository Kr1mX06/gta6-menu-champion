/* rpc.c - stub cave eboot : crochet sceAgcDcbSetFlip execute 1 appel GTA demande par injecteur (state 1 -> 2), puis passe.
 * Build : comme boot (krm_rt.ld + entry.S). Zone libre cave+0x800 = memoire scratch pour pointeurs sortie. */
#include <stdint.h>
typedef uint64_t (*fn6)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
typedef struct {
    uint64_t magic;            /* 'KRMRPC01' */
    fn6 orig;
    fn6 fn;
    uint64_t a[6];
    volatile uint64_t ret;
    volatile uint64_t state;   /* 1 = demande, 2 = fait */
    volatile uint64_t calls;
} rpc_imp;
__attribute__((section(".imp"), used)) rpc_imp IMP = { 0x3130435052524d4bull };

uint64_t krm_hook(uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e, uint64_t f)
{
    IMP.calls++;
    if (IMP.state == 1) {
        IMP.ret = IMP.fn(IMP.a[0], IMP.a[1], IMP.a[2], IMP.a[3], IMP.a[4], IMP.a[5]);
        __atomic_store_n(&IMP.state, 2, __ATOMIC_RELEASE);
    }
    return IMP.orig(a, b, c, d, e, f);
}
