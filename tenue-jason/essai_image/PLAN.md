# Tenue blanche, IMAGE SEULE (26/12, RIEN pose). Remplace `essai_casquette/` (abandonne : packs.rpf = archive ouverte au demarrage, common.rpf modifie a gele console)

| piece | code | qui | image | paquet | usages |
|---|---|---|---|---|---|
| casquette 008 envers drapeau US | `277ca394` | FEMME | `a72958f97bffef88` 512 | ttdb_peds_0_3 #4316 | 1 |
| veste survetement ouverte | `3ce8c9bc` | homme | `4e7b7190322c28cc` 1024 | ttdb_peds_0_3 #2081 | 1 |
| pantalon survetement 3 bandes | `3a96e69f` et `3db36a5d` | homme | `ebf709c8b06a7875` 512 | ttdb_peds_1_3 #5955 | 2 |
| baskets scratch | `f808ca61` | homme | `aa8dd0f56b218ba2` 512 | ttdb_peds_2_3 #4238 | 1 |

Casquette homme peinte `77324899` : endroit seulement, envers = image commune (interdite).

## Avant toute pose, sans rien envoyer
Porter 4 codes sur Jason dans menu. Casquette : facon de porter envers. Modele femme 10 cm plus bas dans fichier → voir si tombe bien sur tete.

## Pose casquette (accord patron obligatoire)
Fichier servi `/data/homebrew/backports/PPSA38500/data/ttdb/peds/ttdb_peds_0_3.ttpf`, 2787090432 octets, zone 217088 a 0x6dd05000. Index : deja liste meme taille, pas touche.
1. fil voitures a l'arret, 3 Go libres console
2. GTA ouvert menu titre : `python pose_image.py prepare casquette`
3. GTA ferme : `python pose_image.py pose casquette`
4. lancer GTA, porter `277ca394` envers
Retour : GTA ferme, `python pose_image.py retire casquette` (ou renommer fichier par FTP). Original dans paquet jeu jamais modifie.
Grouper casquette + veste dans meme envoi (meme paquet).

## Preuve
`ttdb_vehicles.ttpf` modifie = lu en jeu. Paquets `ttdb_peds_*` : meme format, meme index, NON PROUVE. Risque gel au demarrage inconnu.
