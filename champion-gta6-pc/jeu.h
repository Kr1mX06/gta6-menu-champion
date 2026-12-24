/* jeu.h - le seul passage entre le menu CHAMPION et le jeu, version PC.
 * Les adresses PS5 (01.002.001) ne servent plus que de numeros : jeu_*.c dit a quoi elles correspondent sur PC.
 * jeu_vide.c = pas de jeu (fenetre d'apercu). Mode histoire seulement. */
#ifndef JEU_H
#define JEU_H
#include <stdint.h>
int   jeu_present(void);                       /* 1 = personnage charge, mode histoire */
void *jeu_mem(uint64_t adr);                   /* donnee du jeu */
void *jeu_fonction(uint64_t adr);              /* fonction interne du moteur */
void  jeu_natif(uint64_t adr, void *ctx);      /* native : ctx = { args, ret, argc } */
#endif
