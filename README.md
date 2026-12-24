# Menu CHAMPION

Menu solo de Krimo pour GTA VI sur PS5 (`PPSA38500` 01.002.001), avec ses versions GTA V et PC.

| Dossier | Contenu |
|---|---|
| `krm-menu/` | GTA VI PS5 : menu (`champ2/`), moteur de dessin et fonctions (`rt/`), chargeur, plugins Lua (`lua/`), bancs d'essai (`test/`) |
| `krm-ui/` | dessin du menu : verre, film d'en-tête, police, icônes |
| `krm-fan/` | réglage du ventilateur pendant GTA VI |
| `champion-gta6-pc/` | GTA VI PC : aperçu du menu, pas encore relié au jeu |
| `champion-gta5-pc/` | GTA V PC, Script Hook V |
| `champion-gta5-ps5/` | GTA V PS5 |

Garder les dossiers côte à côte : ils se lisent entre eux.

## Compiler (GTA VI PS5)

Windows, LLVM (scoop), Python, ps5-payload-sdk (chemin en haut de `build.ps1`).

1. Danses : télécharger la version 1.1 de [VI Emotes](https://github.com/skicarver522/VI-Emotes), corriger `SRC` dans `krm-menu/tools/vian2h.py`, puis
   `python krm-menu/tools/vian2h.py krm-menu/rt/krm_emo_data.h`
2. `powershell -File krm-menu/build_champion.ps1` donne `krm-menu/krm_champion.elf`.

Vérifié le 24/12/2026 : ces sources redonnent la version `ba71739a`, au numéro de compilation près (16 octets).

## Pas dans ce dépôt

Fichiers du jeu et de Sony, menu Leonida / Champions d'origine, danses et musiques, photos de Homestead, programmes compilés.

## Dépôts liés

- [gta6-vehicules](https://github.com/Kr1mX06/gta6-vehicules) : page « Vraies voitures »
- [gta6-spider-man](https://github.com/Kr1mX06/gta6-spider-man) : plugin Toile

Auteurs : [CREDITS.md](CREDITS.md)
