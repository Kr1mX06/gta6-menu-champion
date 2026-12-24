// champ5v_load.c - charge Champions Menu dans GTA V PS5 (PPSA04264 v01.010.002), sans Beach.
// 1 verif version (octets DOES_CAM_EXIST attendus) ; 2 ptrace : mmap distant dans GTA ;
// 3 copie blob + relocs + imports ; 4 patch 14 octets debut DOES_CAM_EXIST -> blob (jeu arrete).
// Log /data/krm/champ5v.log
#include <sys/types.h>
#include <sys/mman.h>
#include <sys/ptrace.h>
#include <sys/sysctl.h>
#include <sys/stat.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <machine/reg.h>
#include <errno.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ps5/kernel.h>

#include "champ5v_blob.h"
#include "amorce_blob.h"
#define OFF_CAVE 0x3cb2d00u  /* fin page relro apres param proc (0x3cb2c70), pas XOM */

#define LOG_PATH "/data/krm/champ5v.log"
#define DEBUG_AUTHID 0x4800000000010003UL
#define OFF_DCE  0x1669710u   /* gestionnaire DOES_CAM_EXIST */
#define OFF_POOL 0x5087590u   /* global pool cameras lu par DOES_CAM_EXIST */
#define CALL_TIMEOUT_MS 10000

static const uint8_t DCE_ORIG[14] = { 0x48,0x8b,0x47,0x10, 0x8b,0x00, 0x85,0xc0, 0x78,0x25, 0x48,0x8b,0x0d,0x6f };

typedef struct { char unk[45]; char message[3075]; } notify_request_t;
int sceKernelSendNotificationRequest(int, notify_request_t*, size_t, int);
int sceKernelUsleep(unsigned int);

static FILE *L;
static pid_t P;
static uint64_t g_blob;
static void out(const char *f, ...) { va_list a; va_start(a, f); if (L) { vfprintf(L, f, a); fflush(L); } va_end(a); }
static void notify(const char *f, ...)
{
    notify_request_t r; va_list a; memset(&r, 0, sizeof r);
    va_start(a, f); vsnprintf(r.message, sizeof r.message, f, a); va_end(a);
    sceKernelSendNotificationRequest(0, &r, sizeof r, 0);
}
static int fail(const char *m) { out("STOP %s\n", m); notify("Champions V : %s", m); return 1; }

static pid_t find_gta(void)
{
    int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0 };
    size_t len = 0; pid_t pid = -1; long best = -1;
    if (sysctl(mib, 4, NULL, &len, NULL, 0)) return -1;
    char *buf = malloc(len); if (!buf) return -1;
    if (sysctl(mib, 4, buf, &len, NULL, 0)) { free(buf); return -1; }
    for (char *p = buf; p < buf + len;) {
        struct kinfo_proc *k = (struct kinfo_proc *)p;
        if (k->ki_structsize <= 0) break;
        p += k->ki_structsize;
        if (strcmp(k->ki_comm, "eboot.bin")) continue;
        if ((long)k->ki_size > best) { best = k->ki_size; pid = k->ki_pid; }
    }
    free(buf);
    return pid;
}
static int rd(uint64_t a, void *d, size_t n) { memset(d, 0, n); return kernel_proc_copyout(P, (intptr_t)a, d, n); }
static int wr(uint64_t a, const void *s, size_t n)
{
    static uint8_t chk[4096];
    const uint8_t *p = s;
    for (size_t o = 0; o < n; o += 4096) {
        size_t k = n - o < 4096 ? n - o : 4096;
        if (kernel_proc_copyin(P, p + o, (intptr_t)(a + o), k) || kernel_proc_copyout(P, (intptr_t)(a + o), chk, k) || memcmp(chk, p + o, k)) return -1;
    }
    return 0;
}
static uint64_t sym(const char *lib, const char *name)
{ uint32_t h = 0; if (kernel_dynlib_handle(P, lib, &h)) return 0; return (uint64_t)kernel_dynlib_dlsym(P, h, name); }

/* appel distant : thread stoppe -> fn(a..f), retour vers 0 -> SIGSEGV rip 0 -> rax */
static int remote_call(lwpid_t tid, const struct reg *bak, uint64_t fn, const uint64_t a[6], uint64_t *res)
{
    struct reg c = *bak;
    uint64_t sp = (((uint64_t)bak->r_rsp - 0x2000) & ~0xfull) - 8, zero = 0;
    if (wr(sp, &zero, 8)) { out("pile GTA ecriture KO\n"); return -1; }
    c.r_rip = fn; c.r_rsp = sp; c.r_rax = 0;
    c.r_rdi = a[0]; c.r_rsi = a[1]; c.r_rdx = a[2]; c.r_rcx = a[3]; c.r_r8 = a[4]; c.r_r9 = a[5];
    if (ptrace(PT_SETREGS, tid, (caddr_t)&c, 0)) { out("SETREGS errno %d\n", errno); return -1; }
    if (ptrace(PT_CONTINUE, P, (caddr_t)1, 0)) { out("CONTINUE errno %d\n", errno); return -1; }
    for (int w = 0; w < CALL_TIMEOUT_MS;) {
        int st = 0; pid_t r = waitpid(P, &st, WNOHANG);
        if (r == 0) { sceKernelUsleep(5000); w += 5; continue; }
        if (r < 0) { out("waitpid errno %d\n", errno); return -1; }
        if (WIFEXITED(st) || WIFSIGNALED(st)) { out("GTA termine pendant appel\n"); return -2; }
        if (!WIFSTOPPED(st)) continue;
        int sig = WSTOPSIG(st);
        struct ptrace_lwpinfo pl; memset(&pl, 0, sizeof pl);
        ptrace(PT_LWPINFO, P, (caddr_t)&pl, sizeof pl);
        struct reg g; memset(&g, 0, sizeof g);
        ptrace(PT_GETREGS, pl.pl_lwpid, (caddr_t)&g, 0);
        if (pl.pl_lwpid == tid && (sig == SIGSEGV || sig == SIGBUS)) {
            if (g.r_rip != 0) { out("crash pendant appel rip %#lx\n", (unsigned long)g.r_rip); return -1; }
            *res = g.r_rax; return 0;
        }
        ptrace(PT_CONTINUE, P, (caddr_t)1, sig == SIGSTOP ? 0 : sig);
    }
    out("timeout appel distant\n");
    return -3;
}

int main(void)
{
    mkdir("/data/krm", 0777);
    L = fopen(LOG_PATH, "w");
    out("=== champ5v_load (blob %u o, total %#x, %u relocs) ===\n", (unsigned)sizeof CHAMP5V, CHAMP5V_TOTAL,
        (unsigned)(sizeof CHAMP5V_REL / sizeof CHAMP5V_REL[0]));

    if ((P = find_gta()) < 0) return fail("GTA V pas lance");
    uint64_t base = (uint64_t)kernel_dynlib_mapbase_addr(P, 0);
    uint64_t dce = base + OFF_DCE;
    out("pid %d base %#lx DOES_CAM_EXIST %#lx\n", P, (unsigned long)base, (unsigned long)dce);

    /* page du crochet : protection d'origine, lecture (texte XOM -> RWX temporaire) */
    uint64_t pg = dce & ~0xfffull;
    int prot0 = kernel_get_vmem_protection(P, pg, 0x1000);
    int mp = -1;
    for (int t = 0; t < 30 && (mp = kernel_mprotect(P, pg, 0x1000, PROT_READ | PROT_WRITE | PROT_EXEC)); t++) {
        out("mprotect essai %d rc %d errno %d prot %d\n", t, mp, errno, kernel_get_vmem_protection(P, pg, 0x1000));
        sceKernelUsleep(1000000);
    }
    if (mp) return fail("mprotect page crochet");
    uint8_t cur[14];
    rd(dce, cur, sizeof cur);
    out("prot %d, octets %02x %02x %02x %02x %02x %02x\n", prot0, cur[0], cur[1], cur[2], cur[3], cur[4], cur[5]);
    if (cur[0] == 0xff && cur[1] == 0x25) { kernel_mprotect(P, pg, 0x1000, prot0); return fail("deja crochete (Champions ou Beach charge)"); }
    if (memcmp(cur, DCE_ORIG, sizeof cur)) { kernel_mprotect(P, pg, 0x1000, prot0); return fail("octets inattendus : mauvaise version GTA ?"); }

    uint64_t mm = sym("libkernel.sprx", "mmap");
    if (!mm) mm = sym("libkernel_sys.sprx", "mmap");
    if (!mm) { kernel_mprotect(P, pg, 0x1000, prot0); return fail("mmap introuvable"); }

    /* cave : page RWX (state ecrit par amorce), doit etre vide */
    uint64_t cave = base + OFF_CAVE, cpg = cave & ~0xfffull;
    if (kernel_mprotect(P, cpg, 0x1000, PROT_READ | PROT_WRITE | PROT_EXEC)) { kernel_mprotect(P, pg, 0x1000, prot0); return fail("mprotect cave"); }
    uint8_t z[256]; rd(cave, z, sizeof z);
    for (int k = 0; k < 256; k++) if (z[k]) { kernel_mprotect(P, pg, 0x1000, prot0); return fail("cave occupee"); }

    uint64_t size = (CHAMP5V_TOTAL + 0xfff) & ~0xfffull;
    uint8_t am[sizeof AMORCE]; memcpy(am, AMORCE, sizeof am);
    uint64_t *stv = (uint64_t *)am;   /* state mmap size res entry pool */
    stv[0] = 0; stv[1] = mm; stv[2] = size; stv[3] = 0; stv[4] = 0; stv[5] = base + OFF_POOL;
    if (wr(cave, am, sizeof am)) { kernel_mprotect(P, pg, 0x1000, prot0); return fail("ecriture amorce"); }
    {   uint64_t tgt = cave + 0x40; uint8_t j[14] = { 0xff, 0x25, 0, 0, 0, 0 }; memcpy(j + 6, &tgt, 8);
        if (wr(dce, j, sizeof j)) { kernel_mprotect(P, pg, 0x1000, prot0); return fail("patch crochet"); } }
    kernel_mprotect(P, pg, 0x1000, prot0 > 0 ? prot0 : PROT_READ | PROT_EXEC);
    out("amorce %#lx posee, attente mmap jeu\n", (unsigned long)cave);

    uint64_t st[4] = { 0 };
    for (int w = 0; w < 1200 && st[0] != 2; w++) { sceKernelUsleep(100000); rd(cave, st, sizeof st); }
    uint64_t blob = st[3];
    if (st[0] != 2 || !blob || blob == ~0ull) { out("state %lu res %#lx\n", (unsigned long)st[0], (unsigned long)blob); return fail("mmap jeu pas fait (amorce reste, DOES_CAM_EXIST intact)"); }
    out("mmap jeu %#lx o -> %#lx\n", (unsigned long)size, (unsigned long)blob);
    if (kernel_mprotect(P, blob, size, PROT_READ | PROT_WRITE | PROT_EXEC)) return fail("mprotect blob");
    {
        uint8_t *img = calloc(1, size);
        if (!img) return fail("calloc");
        memcpy(img, CHAMP5V, sizeof CHAMP5V);
        for (size_t i = 0; i < sizeof CHAMP5V_REL / sizeof CHAMP5V_REL[0]; i++) {
            uint64_t v; memcpy(&v, img + CHAMP5V_REL[i], 8); v += blob; memcpy(img + CHAMP5V_REL[i], &v, 8);
        }
        uint64_t *imp = (uint64_t *)(img + 0x40);
        if (imp[0] != 0x3156354d50414843ull) { free(img); return fail("blob sans IMP"); }
        imp[1] = base; imp[2] = base + OFF_POOL;
        int w = wr(blob, img, size); free(img);
        if (w) return fail("copie blob");
    }
    out("prot blob %d cave %d dce %d ; pause 5 s avant activation\n", kernel_get_vmem_protection(P, blob, 0x1000),
        kernel_get_vmem_protection(P, cpg, 0x1000), kernel_get_vmem_protection(P, pg, 0x1000));
    sceKernelUsleep(1000000);
    { uint64_t s2[4]; rd(cave, s2, sizeof s2); out("avant activation : state %lu (jeu vivant si lu)\n", (unsigned long)s2[0]); }
    { uint8_t three = 3; if (wr(cave, &three, 1)) return fail("activation blob"); }   /* 1 octet = atomique */
    g_blob = blob; int rc = 0;
    out("blob actif %#lx\n", (unsigned long)blob);
    for (int k = 0; k < 30; k++) { uint64_t q[5] = { 0 }; int e = rd(g_blob + 0x40, q, sizeof q); out("t+%d00ms rd %d magic %#lx ticks %lu\n", k, e, (unsigned long)q[0], (unsigned long)q[3]); sceKernelUsleep(100000); }
    uint64_t im[5] = { 0 };
    rd(g_blob + 0x40, im, sizeof im);
    out("verif 3 s : hooks %lu ticks %lu\n", (unsigned long)im[4], (unsigned long)im[3]);
    notify("Champions V charge. L1 + Droite");
    out("fin rc %d\n", rc);
    if (L) fclose(L);
    return rc;
}
