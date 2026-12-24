/* jeu_vide.c - aucun jeu : la memoire lue vaut 0, aucun appel ne part. Sert a l'apercu. */
#include "jeu.h"
static _Alignas(64) uint8_t rien[4096];
static uint64_t f_rien(void) { return 0; }
int   jeu_present(void) { return 0; }
void *jeu_mem(uint64_t adr) { return rien + (adr & 0x7f8); }
void *jeu_fonction(uint64_t adr) { (void)adr; return (void *)(uintptr_t)f_rien; }
void  jeu_natif(uint64_t adr, void *ctx) { (void)adr; (void)ctx; }
