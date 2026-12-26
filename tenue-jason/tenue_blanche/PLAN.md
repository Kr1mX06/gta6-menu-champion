# Tenue blanche : pose IMAGE SEULE (26/12, RIEN pose). Remplace plans d'avant

| piece | code | paquet | position | octets |
|---|---|---|---|---|
| veste | `3CE8C9BC` | ttdb_peds_0_3.ttpf (2787090432) | 0x34f7a000 | 786432 |
| casquette 007 envers | `50F04C46` | ttdb_peds_0_3.ttpf | 0x953c5000 | 217088 |
| pantalon (`3DB36A5D` change aussi) | `3A96E69F` | ttdb_peds_1_3.ttpf (2802380800) | 0x9a38f000 | 434176 |
| baskets | `F808CA61` | ttdb_peds_2_3.ttpf (2717089792) | 0x6b8f8000 | 262144 |

Casquette : `10EA866F` et `967C1800` changent aussi. Couleur PAS sure. Avant pose, regarder `Casquette 007 008 001` envers en jeu : dessus visiere = zone B, dessous = zone R. Si dessus clair → `veste+capB`. Si dessous clair → `veste+capR`. Si aucun clair → veste seule, casquette blanche unie `422F937E`.

## Etape 1 : prouver lecture, 1 seul paquet
0. accord patron, sauvegarde partie, 3 Go libres console (Parametres → Stockage, FTP donne pas), aucun envoi du fil voitures
1. GTA ouvert menu titre : `python pose_blanche.py prepare veste` (lecture + envoi par morceaux 8 Mo, rien copie sur PC, relecture complete)
2. GTA ferme : `python pose_blanche.py pose veste`
3. lancer GTA, porter `Bomber C9BC` → attendu blanc + crocodile
4. gel ou couleur d'origine → GTA ferme : `python pose_blanche.py retire veste`. Si console gelee : redemarrer, retirer AVANT de relancer GTA
Etape 2, seulement si OK : pantalon, puis baskets, 1 par 1.
Casquette ajoutee plus tard = meme paquet, donc `retire veste` puis `prepare veste+capB`.

Fichier servi : `/data/homebrew/backports/PPSA38500/data/ttdb/peds/`. Index deja liste, pas touche. Original dans paquet du jeu jamais modifie.
Prouve : `ttdb_vehicles.ttpf` modifie lu en jeu. NON prouve : `ttdb_peds_*`. Partie ecriture du script jamais testee.
