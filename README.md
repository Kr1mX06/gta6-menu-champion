# Menu CHAMPION

Menu solo de Krimo pour GTA VI sur PS5 (`PPSA38500` 01.002.001), avec ses versions GTA V et PC.

| Dossier | Contenu |
|---|---|
| `krm-menu/` | GTA VI PS5 : menu (`champ2/`), moteur de dessin et fonctions (`rt/`), chargeur, plugins Lua (`lua/`), bancs d'essai (`test/`) |
| `krm-ui/` | dessin du menu : verre, film d'en-tête, police, icônes |
| `plugins/oppressor/` | Oppressor MK2 : une moto du jeu devient une moto volante (turbo, missiles) |
| `tenue-jason/` | tenue blanche de Jason, en recherche |
| `krm-fan/` | réglage du ventilateur pendant GTA VI |
| `champion-gta6-pc/` | GTA VI PC : aperçu du menu, pas encore relié au jeu |
| `champion-gta5-pc/` | GTA V PC, Script Hook V |
| `champion-gta5-ps5/` | GTA V PS5 |

**Version 17**, posée sur la PS5 le 25/12/2026 : titre CHAMPION animé au-dessus du menu, 9 vraies voitures, Toile comprise, mémoire protégée contre le blocage après Toile.

Garder les dossiers côte à côte : ils se lisent entre eux.

## Compiler (GTA VI PS5)

Windows, LLVM (scoop), Python, ps5-payload-sdk (chemin en haut de `build.ps1`).

1. Danses : télécharger la version 1.1 de [VI Emotes](https://github.com/skicarver522/VI-Emotes), corriger `SRC` dans `krm-menu/tools/vian2h.py`, puis
   `python krm-menu/tools/vian2h.py krm-menu/rt/krm_emo_data.h`
2. `powershell -File krm-menu/build_champion.ps1` donne `krm-menu/krm_champion_toile.elf`.

Vérifié le 26/12/2026 : ces sources redonnent la version 17 (`3e26edeb`), au numéro de compilation près (16 octets).

## Oppressor MK2

Mettre `plugins/oppressor/oppressor.lua` dans `/data/krm/plugins/`. Version 4, posée le 25/12/2026 ; la version 3 a volé en jeu, l'essai de la 4 reste à confirmer.

| Touche, sur une moto | Effet |
|---|---|
| Croix | décoller, puis turbo |
| R2 / L2 | avancer / freiner, atterrir près du sol |
| Stick gauche | tourner et monter |
| R1 | missile |

`banc.sh` l'essaie sur PC (WSL) avec le vrai moteur Lua et une fausse moto.

## Pas dans ce dépôt

Fichiers du jeu et de Sony, menu Leonida / Champions d'origine, danses et musiques, photos de Homestead, programmes compilés.

## Dépôts liés

- [gta6-vehicules](https://github.com/Kr1mX06/gta6-vehicules) : fabrication des 9 voitures de la page « Vraies voitures »
- [gta6-spider-man](https://github.com/Kr1mX06/gta6-spider-man) : plugin Toile, ses poses et ses essais

Auteurs : [CREDITS.md](CREDITS.md)
