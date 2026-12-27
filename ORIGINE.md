# Ce qui est à moi, ce qui est aux autres

Vérifié fichier par fichier le 27/12/2026 : en-têtes, notes de travail, et comparaison ligne à ligne avec les sources retrouvées (VI Emotes, fichiers texte de Leonida, Homestead et VI-Patch). Les sources de Rent Mod, de Swordpdf et de FGNG n'étaient pas là pour être comparées : pour elles, on se fie aux notes et aux commentaires du code.

« À moi » veut dire : idée, choix et essais de Krimo, et aucune source d'un autre trouvée.

## À moi

| Fichiers | Quoi |
|---|---|
| `krm-menu/champ2/champ2.c`, `ch_menu.h`, `ch_nat.h`, `ch_world.h`, `ch_api.h`, `entry_ch.S` | moteur et pages du menu |
| `ch_toile.h`, `ch_fil.h`, `ch_poss.h`, `ch_vraies.h`, `ch_banc.h`, `ch_lbr.h`, `ch_lua.h`, `ch_fr.h` | Toile, possession, vraies voitures, s'asseoir (les animations sont au jeu), passerelle des plugins, français |
| `krm-menu/champ2/outils/fr_*.py` | traduction française |
| `krm-menu/krm_load_champion_v130.c`, `krm_garde.h`, `reg_stub.S`, `rt/boot.c`, `rpc.c`, `krm_fg.h`, `krm_ovl.s` | chargeur et affichage |
| `krm-menu/lua/` sauf `lua549/` | machine à plugins et plugins |
| `plugins/oppressor/` | Oppressor MK2 (le nom et la moto sont à Rockstar) |
| `krm-ui/` sauf ce qui est cité plus bas | dessin du menu, film d'en-tête, icônes |
| `krm-fan/`, `krm-menu/test/`, `krm-menu/tools/toile_*.py` | ventilateur, bancs d'essai, poses de Toile |
| `tenue-jason/` | recherche, dessin et pose des tenues (images du jeu et logos exceptés) |
| `champion-gta5-pc/champion5.c`, `jeu5.h`, `champion-gta5-ps5/champ5v*.c`, `amorce.S`, `champion-gta6-pc/*.c` | versions GTA V et PC |

## Aux autres

| Fichiers | À qui | Part |
|---|---|---|
| `krm-menu/champ2/ch_data.h`, `ch_tdata.h`, `ch_wdata.h` (et la copie dans `champion-gta6-pc/menu/`) | **AlexZero (DarkAlex)**, menu Champions / Leonida | listes extraites de son menu, puis traduites en français |
| `krm-menu/lua/lua549/` | **Lua.org, PUC-Rio** ([lua.org](https://www.lua.org)) | copie complète, MIT |
| `krm-menu/rt/krm_rent_data.h` | **extralifemike**, [Rent Mod](https://github.com/extralifemike/gta6-rent-mod) | liste de ses 511 commerces |
| `krm-menu/rt/krm_hsdoor_data.h` | **seven (svnvs)**, Homestead | ses portes et panneaux |
| `champion-gta5-pc/donnees5.h` | **DurtyFree**, [gta-v-data-dumps](https://github.com/DurtyFree/gta-v-data-dumps) | listes du jeu |
| `champion-gta5-pc/natives5.h` | **alloc8or**, [gta5-nativedb-data](https://github.com/alloc8or/gta5-nativedb-data) | numéros des fonctions |
| `champion-gta5-pc/shv.h`, `shv.def` | **Alexander Blade**, [Script Hook V](http://dev-c.com) | noms de ses fonctions |
| `tp_data.h` (les deux versions GTA V) | **Rob Pridham et l'équipe ENT**, [Enhanced Native Trainer](https://github.com/gtav-ent/GTAV-EnhancedNativeTrainer) | leurs lieux, GPL-2.0 |
| `krm-ui/krm_font2.h` | **Rasmus Andersson**, [Inter](https://github.com/rsms/inter) | lettres de la police, OFL. Les icônes sont à moi |
| `krm-ui/krm_motif.h` | **Paris Saint-Germain, UEFA** | leurs écussons |

## Mélangé : leur travail, mon portage PS5

| Fichiers | À qui | À moi |
|---|---|---|
| `krm-menu/rt/krm_pose.h`, `krm_emo_list.h`, `tools/vian2*.py`, `wav2music.py` | **skicarver522**, [VI Emotes](https://github.com/skicarver522/VI-Emotes), MIT : moteur de poses, danses, sons | conversion et adaptation PS5 |
| `krm-menu/rt/krm_rent.h`, `krm_rent_blk.h` | **extralifemike**, Rent Mod : règles du jeu | réécriture en C pour PS5 |
| `krm-menu/rt/krm_home.h`, `krm_hsdoor.h`, `krm_hsph.h`, `krm_hsui*.h`, `krm_hsui_ld.h` | **seven (svnvs)**, Homestead : fonctions, maisons, dessin des pages | réécriture pour PS5, affichage |
| `krm-menu/rt/krm_leo.h`, `champ2/ch_new.h`, `ch_fun.h`, `ch_echo.h`, `ch_weap.h`, `ch_wear.h`, `ch_esp.h`, `ch_flood.h` | **AlexZero (DarkAlex)**, Leonida : fonctions étudiées dans son menu, réglages relevés | code réécrit, ajouts |
| `krm-menu/rt/krm_rt2.c`, `krm_rt.c`, `krm-ui/krm_ui.h` | **Swordpdf**, ps5-mvfg, devenu [ps5-fgng](https://github.com/Swordpdf/ps5-fgng), GPL-3.0 : une formule de rangement de l'image, idée de synchronisation et de calque | le reste |
| `krm-menu/rt/krm_fg.h`, `test/t_fg.c`, `t_rel.c` | **bsk193 et Sword (Swordpdf)**, [ps5-fgng](https://github.com/Swordpdf/ps5-fgng) : commandes graphiques à respecter | affichage du menu par-dessus |
| `krm-menu/rt/krm_vue.h` | **ZiZc3**, VI-Patch : réglage première personne | double-clic |
| `krm-menu/rt/krm_feat.h`, `noclip2_rt.S` | premières versions greffées sur le menu d'**AlexZero** | le vol libre et le rembobinage |
| `build.ps1` | **John Törnblom**, [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk), GPL-3.0 : son lanceur `prospero-clang` | version Windows |

Noms des fonctions du jeu, partout : **ragetools**, [vi-natives](https://github.com/ragetools/vi-natives).

## Origine à confirmer

| Fichiers | Pourquoi |
|---|---|
| `krm-menu/champ2/ch_self.h`, `ch_veh.h`, `ch_env.h`, `ch_look.h` | pages de base du menu, refaites d'après l'ancien menu : la part étudiée chez AlexZero n'est pas notée fonction par fonction |
| `krm-menu/rt/ntest_tbl.h`, `retcap_tbl.h`, `krm-loader/krm_menu.h` | adresses relevées dans le jeu et dans le menu Leonida |

Une erreur, un oubli : dis-le, ce sera corrigé. Licences et liens : [CREDITS.md](CREDITS.md).
