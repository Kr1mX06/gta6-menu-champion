/* FGNG (ps5-fgng 1.0.0) lance pendant ce demarrage de la console ? /data/ps5-fg-ng/state/loader.pid = "pid heure_us".
 * Oui -> LPZ Framegen ne doit ni etre attendu ni relance (les deux ensemble = conflit). 600 s de marge : horloge recalee. */
#include <sys/types.h>
#include <sys/sysctl.h>
#include <sys/time.h>
#include <stdio.h>
static int fgng_boot(void)
{
    struct timeval bt = {0}; size_t n = sizeof bt; int mib[2] = {CTL_KERN, KERN_BOOTTIME}, p = 0; long long us = 0;
    if (sysctl(mib, 2, &bt, &n, NULL, 0)) return 0;
    FILE *f = fopen("/data/ps5-fg-ng/state/loader.pid", "r"); if (!f) return 0;
    int ok = fscanf(f, "%d %lld", &p, &us) == 2; fclose(f);
    return ok && us / 1000000 >= (long long)bt.tv_sec - 600;
}
