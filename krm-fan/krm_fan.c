/* krm_fan - resident : ventilo plus tot seulement quand GTA VI (PPSA38500) tourne avec LPZ Framegen actif.
 * /dev/icc_fan ioctl 0xC01C8F07 = seuil temperature (one-shot, firmware reprend sa courbe) -> reecrit toutes 2 s.
 * Stock = 77 C. GTA + LPZ stage 5 -> KRM_FAN_C. Sinon : remet 77 une fois puis laisse firmware. */
#include <sys/types.h>
#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <ps5/kernel.h>
#include <signal.h>
#include <time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "../krm-fgng.h"

#define KRM_FAN_C 75          /* seuil pendant GTA + LPZ (stock 77) */
#define STOCK_C 77
#define LPZ_STATE (0x400000ULL + 0xDC86000ULL)
#define LPZ_MAGIC 0x38304C4F4E454D4DULL   /* "MMENOL08" */
#define LPZ_STAGE_OFF 0x70

typedef struct { uint32_t app_id; uint64_t u1; uint32_t app_type; char title_id[10]; char u2[0x3c]; } app_info_t;
int sceKernelGetAppInfo(pid_t pid, app_info_t *info);

static pid_t find_gta(void) {
  int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0}; size_t sz = 0; pid_t found = -1;
  if (sysctl(mib, 4, NULL, &sz, NULL, 0)) return -1;
  void *buf = malloc(sz); if (!buf) return -1;
  if (sysctl(mib, 4, buf, &sz, NULL, 0)) { free(buf); return -1; }
  for (char *p = buf; p < (char *)buf + sz;) {
    struct kinfo_proc *ki = (struct kinfo_proc *)p; if (ki->ki_structsize <= 0) break; p += ki->ki_structsize;
    app_info_t ai; memset(&ai, 0, sizeof ai);
    if (!strcmp(ki->ki_comm, "eboot.bin") && !sceKernelGetAppInfo(ki->ki_pid, &ai) && strstr(ai.title_id, "38500")) { found = ki->ki_pid; break; }
  }
  free(buf); return found;
}

static int lpz_running(pid_t pid) {
  uint64_t magic = 0; int32_t stage = 0;
  if (kernel_proc_copyout(pid, LPZ_STATE, &magic, 8) || magic != LPZ_MAGIC) return 0;
  if (kernel_proc_copyout(pid, LPZ_STATE + LPZ_STAGE_OFF, &stage, 4)) return 0;
  return stage == 5;
}

/* garde LPZ : launcher mort (crash / pas lance) -> renvoi elf au chargeur local. LPZ refuse un doublon : sans risque. */
#define LPZ_ELF "/data/AniketosHEN/payloads/lpz_framegen.elf"
static int pid_alive(int pid) {   /* scan liste (KERN_PROC_PID ne voit pas payloads) */
  int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0}; size_t sz = 0; int ok = 0;
  if (pid <= 0 || sysctl(mib, 4, NULL, &sz, NULL, 0)) return 0;
  void *buf = malloc(sz); if (!buf) return 0;
  if (sysctl(mib, 4, buf, &sz, NULL, 0)) { free(buf); return 0; }
  for (char *p = buf; p < (char *)buf + sz;) {
    struct kinfo_proc *ki = (struct kinfo_proc *)p; if (ki->ki_structsize <= 0) break; p += ki->ki_structsize;
    if (ki->ki_pid == pid && ki->ki_stat != 5 /* SZOMB */) { ok = 1; break; }
  }
  free(buf); return ok;
}
static int lpz_alive(void) {
  FILE *f = fopen("/data/lpz/auto.pid", "r"); int p = 0; long b = 0, t = 0;
  if (!f) return 0;
  if (fscanf(f, "%d %ld %ld", &p, &b, &t) != 3) p = 0;
  fclose(f); return pid_alive(p);
}
static int send_elf(const char *path) {
  FILE *f = fopen(path, "rb"); if (!f) return -1;
  fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
  char *b = n > 0 ? malloc((size_t)n) : NULL; if (!b || fread(b, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(b); return -2; }
  fclose(f);
  int s = socket(AF_INET, SOCK_STREAM, 0); if (s < 0) { free(b); return -3; }
  struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(9021); a.sin_addr.s_addr = htonl(0x7f000001);
  int rc = connect(s, (struct sockaddr *)&a, sizeof a);
  for (long o = 0; !rc && o < n; ) { long w = write(s, b + o, (size_t)(n - o)); if (w <= 0) { rc = -4; break; } o += w; }
  close(s); free(b); return rc;
}

/* Glass auto : 1 envoi par pid GTA des LPZ stage 5 ; loader attend lui-meme monde charge */
#define GLASS_ELF "/data/AniketosHEN/payloads/ChampionsGlass.elf"
#define GLASS_ELF2 "/data/ps5_autoloader/ChampionsGlass.elf"

static int fan_threshold(int c) {
  int fd = open("/dev/icc_fan", O_RDONLY, 0); if (fd < 0) return -1;
  char data[10] = {0}; data[5] = (char)c;
  int rc = ioctl(fd, 0xC01C8F07, data); close(fd); return rc;
}

int main(void) {
  {   /* instance unique (lance par AniketosHEN ET autoloader) */
    /* meme boot (kern.boottime) + vivant -> ancienne instance remplacee (MAJ sans reboot) */
    struct timeval bt = {0}; size_t bsz = sizeof bt; int bmib[2] = {CTL_KERN, KERN_BOOTTIME};
    sysctl(bmib, 2, &bt, &bsz, NULL, 0);
    FILE *pf = fopen("/data/krm/krm_fan.pid", "r"); int op; long ob;   /* 1 ligne "pid boottime" par instance */
    if (pf) {
      while (fscanf(pf, "%d %ld", &op, &ob) == 2)
        if (op != getpid() && ob == (long)bt.tv_sec && pid_alive(op)) kill(op, SIGKILL);
      fclose(pf);
    }
    pf = fopen("/data/krm/krm_fan.pid", "w"); if (pf) { fprintf(pf, "%d %ld\n", getpid(), (long)bt.tv_sec); fclose(pf); }
  }
  FILE *L = fopen("/data/krm/krm_fan.log", "w"); if (L) setvbuf(L, NULL, _IONBF, 0);
  if (L) fprintf(L, "krm_fan: resident, GTA+LPZ -> %d C (stock %d C)\n", KRM_FAN_C, STOCK_C);
  int on = 0; pid_t glass_pid = -1;
  time_t t0 = time(NULL), last_try = 0, gta_t = 0; int lpz_was = 1; pid_t gta_was = -1;
  for (;;) {
    pid_t pid = find_gta();
    int fg = fgng_boot();   /* FGNG a la place de LPZ : menu 20 s apres GTA (le chargeur attend le joueur), LPZ jamais relance */
    if (pid != gta_was) { gta_was = pid; gta_t = time(NULL); }
    int want = pid > 0 && (fg ? time(NULL) - gta_t >= 20 : lpz_running(pid));
    if (want && pid != glass_pid) {
      glass_pid = pid;
      const char *g = access(GLASS_ELF, F_OK) == 0 ? GLASS_ELF : GLASS_ELF2;
      int rc = send_elf(g);
      if (L) fprintf(L, "GTA pid %d : Glass auto %s rc=%d\n", pid, g, rc);
    }
    if (want) {
      int rc = fan_threshold(KRM_FAN_C);
      if (!on) { on = 1; if (L) fprintf(L, "GTA pid %d + %s -> seuil %d C rc=%d\n", pid, fg ? "FGNG" : "LPZ actif", KRM_FAN_C, rc); }
    } else if (on) {
      on = 0; int rc = fan_threshold(STOCK_C);
      if (L) fprintf(L, "fin GTA/LPZ -> seuil stock %d C rc=%d\n", STOCK_C, rc);
    }
    time_t now = time(NULL);
    if (!fg && now - t0 >= 60 && now - last_try >= 10) {   /* 60 s : laisser autostart AniketosHEN lancer LPZ */
      int al = lpz_alive();
      if (!al && access(LPZ_ELF, F_OK) == 0) { last_try = now; int rc = send_elf(LPZ_ELF); if (L) fprintf(L, "LPZ absent -> relance rc=%d\n", rc); }
      else if (al && !lpz_was && L) fprintf(L, "LPZ vivant\n");
      lpz_was = al;
    }
    sleep(2);
  }
  return 0;
}
