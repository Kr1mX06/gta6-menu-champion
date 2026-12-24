/* dessin.h - menu CHAMPION : touches en entree, image RGB en sortie. Rien de Windows ici. */
#ifndef DESSIN_H
#define DESSIN_H
#include <stdint.h>
enum { B_HAUT = 0x10, B_DROITE = 0x20, B_BAS = 0x40, B_GAUCHE = 0x80, B_L1 = 0x400, B_R1 = 0x800, B_ROND = 0x2000, B_CROIX = 0x4000, B_CARRE = 0x8000 };   /* codes manette du menu */
extern int menu_w, menu_h;
void menu_init(void);
/* un tour : boutons tenus, heure en us. fond et img : menu_w x menu_h pixels 0x00RRGGBB. Retour 1 = menu ouvert, dessine dans img. */
int menu_tour(uint32_t boutons, uint64_t us, const uint32_t *fond, uint32_t *img);
#endif
