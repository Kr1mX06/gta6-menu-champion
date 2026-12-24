#include "../champ2/krm_champ2_blob.h"
#include "../../krm-loader/krm_menu.h"
static u8 *BB; static u8 ctrlp[0x4000]; static int P;
#define CTRL ((uint64_t)(uintptr_t)ctrlp)
static int rd(uint64_t a, void *b, uint32_t n) { memcpy(b, (void *)a, n); return 0; }
static int wr(uint64_t a, const void *b, uint32_t n) { memcpy((void *)a, b, n); return 0; }
static int kernel_mprotect(int p, intptr_t a, size_t n, int pr) { (void)p; return mprotect((void *)(a & ~0xfffl), n, pr); }
static void out(const char *f, ...) { va_list v; va_start(v, f); vprintf(f, v); va_end(v); }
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
static int mprot(uint64_t a, uint64_t n) { return mprotect((void *)(a & ~0xfffull), n, 7); }
@INSTALL@
#define ch_script(c) ((void (*)(void *))BB)(c)
#define ch_pad(h, d) ((int (*)(int, void *))(BB + 8))(h, d)
#define ch_view() ((const ch_viewd *(*)(void))(BB + 0x10))()
#define S (*(ch_state *)(BB + 0x40))
