# Essai casquette Tn blanche a l'envers (prepare 26/12, RIEN pose)

Sacrifie : `Bob 007 003`, code `06ce9b27` (bob blanc leopard). Image propre `11f5c7ac06949605`, utilisee par 1 seule fiche.
Code menu : garde-robe → chapeaux → homme → `Bob 007 003` (`06ce9b27`). Menu pas modifie, nom reste "Bob".

| etape | fichier servi `/data/homebrew/backports/PPSA38500/` | taille | octets touches |
|---|---|---|---|
| 1 fiche | `packs.rpf` | 60898224 | 55 |
| 2 image | `data/ttdb/peds/ttdb_peds_1_3.ttpf` | 2802380800 | zone 786432 a 0xaff9000 |

`ampr_emu.index` : fichiers deja listes, memes tailles → PAS touche.

## Pose (apres accord patron, 1 envoi a la fois, fil voitures a l'arret)
1. GTA ouvert menu titre : `python pose_casquette.py prepare fiche`
2. GTA ferme : `python pose_casquette.py pose fiche`
3. GTA lance, porter `06ce9b27` → attendu : casquette envers, motif LEOPARD. Si non → retire, stop
4. seulement si 3 OK, GTA ouvert : `prepare image` (3 Go libres console minimum, 2.8 Go lus par morceaux 8 Mo)
5. GTA ferme : `pose image` → attendu : blanche + logos

## Retour
GTA ferme : `retire image` puis `retire fiche`. Originaux jamais modifies (dans paquet jeu), fichiers retires gardes dans `/data/krm/tenue`.
Si console refuse lancement : meme commande, ou renommer 2 fichiers ci-dessus par FTP.

## Voitures
Meme dossier `backports`, meme etat GTA ferme. Fichiers differents. Verifier aucun `pose_voitures.sh` en attente avant chaque etape.

Sommes : packs.rpf avant `be419053a316386a582545bceedcf00a57fb1a5ee42261f831b5dcc97fae790b`, apres `16a3fb9933bfb0935f984184302279c9ea4850b80a329d8e1e65da5f3fdf81eb`
