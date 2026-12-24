# Menu CHAMPION, GTA VI PC (solo)

- `ApercuChampion.exe` : le vrai menu dans une fenêtre, sans le jeu.
- Touches : flèches, Entrée (valider), Retour arrière (retour), A / E (catégories), F (favori), F4 (ouvrir, fermer).
- `menu/` et `ui/` : copies du menu PS5. Changé : `menu/ch_nat.h`, `menu/ch_menu.h`, un chemin dans `menu/champ2.c`.
- `jeu.h` : seul passage entre le menu et le jeu. `jeu_vide.c` = pas de jeu.
- Reste à faire : un `jeu_pc.c` qui relie `natives_a_relier.txt`, plus 46 données et 40 fonctions du moteur (adresses PS5, à retrouver sur PC).
- Compiler : `sh build.sh` (MinGW-w64).
