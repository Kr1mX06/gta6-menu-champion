# Menu CHAMPION

**English:** CHAMPION is Krimo's single-player mod menu for GTA VI on a jailbroken PS5 (`PPSA38500` 01.002.001), with GTA V and PC versions. It includes real cars, outfits, a Spider-Man plugin, dances and benches to sit on. Source code only, menu and documentation in French.

Menu solo de Krimo pour GTA VI sur PS5 (`PPSA38500` 01.002.001), avec ses versions GTA V et PC.

| Dossier | Contenu |
|---|---|
| `krm-menu/` | GTA VI PS5 : menu (`champ2/`), moteur de dessin et fonctions (`rt/`), chargeur, plugins Lua (`lua/`), bancs d'essai (`test/`) |
| `krm-ui/` | dessin du menu : verre, film d'en-tête, police, icônes |
| `plugins/oppressor/` | Oppressor MK2 : une moto du jeu devient une moto volante (turbo, missiles) |
| `tenue-jason/` | vêtements de Jason : méthode et scripts |
| `krm-fan/` | réglage du ventilateur pendant GTA VI |
| `champion-gta6-pc/` | GTA VI PC : aperçu du menu, pas encore relié au jeu |
| `champion-gta5-pc/` | GTA V PC, Script Hook V |
| `champion-gta5-ps5/` | GTA V PS5 |

**Version 32** : titre CHAMPION animé, 11 vraies voitures, [vraies sapes](tenue-jason/PREUVES.md), Toile comprise, et s'asseoir sur les bancs. Projet en cours, évolution dans le [JOURNAL](JOURNAL.md).

Garder les dossiers côte à côte : ils se lisent entre eux.

## Compiler (GTA VI PS5)

Windows, LLVM (scoop), Python, ps5-payload-sdk (chemin en haut de `build.ps1`).

1. Danses : télécharger la version 1.1 de [VI Emotes](https://github.com/skicarver522/VI-Emotes), corriger `SRC` dans `krm-menu/tools/vian2h.py`, puis
   `python krm-menu/tools/vian2h.py krm-menu/rt/krm_emo_data.h`
2. `powershell -File krm-menu/build_champion.ps1` donne `krm-menu/krm_champion_toile.elf`.

Vérifié le 27/12/2026 : ces sources compilent, et les bancs d'essai sur PC passent sans erreur. La version 32 installée sur la PS5 de Krimo a en plus une page personnelle, absente d'ici : le programme obtenu n'est donc pas identique.

## S'asseoir

Menu fermé, à pied, près d'un banc :

| Touche | Effet |
|---|---|
| L1 + Bas | s'asseoir |
| encore L1 + Bas | monter sur le dossier, ou redescendre |
| Rond ou stick gauche | se lever |

![Jason assis en haut du dossier d'un banc](captures/banc_dossier.jpg)

Le haut du dossier est vu en jeu. Les murets sont dans le code, pas encore confirmés en jeu.

## Oppressor MK2

Mettre `plugins/oppressor/oppressor.lua` dans `/data/krm/plugins/`. Version 5.

| Touche, sur une moto | Effet |
|---|---|
| Croix | décoller, puis turbo tant qu'elle est tenue |
| R2 / L2 | avancer / freiner, atterrir près du sol |
| Stick gauche | tourner et monter |
| R1 | missile |

`banc.sh` l'essaie sur PC (WSL) avec le vrai moteur Lua et une fausse moto.

## Pas dans ce dépôt

Fichiers du jeu et de Sony, menu Leonida / Champions d'origine, danses et musiques, photos de Homestead, programmes compilés.

## Dépôts liés

- [gta6-vehicules](https://github.com/Kr1mX06/gta6-vehicules) : fabrication des 11 voitures de la page « Vraies voitures »
- [gta6-spider-man](https://github.com/Kr1mX06/gta6-spider-man) : plugin Toile, ses poses et ses essais

Licence [MIT](LICENSE) sur mon travail : garde mon nom, Rim-K06510. Le reste : [CREDITS.md](CREDITS.md)
