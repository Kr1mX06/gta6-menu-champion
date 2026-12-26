# Changer un vêtement : la méthode

Marche à suivre complète, réutilisable avec une autre pièce. Jeu : GTA VI `PPSA38500`, version 01.002.001.

**À savoir d'abord.** Prouvé en jeu le 26/12/2026 : le paquet de vêtements `ttdb_peds_2_3` modifié est bien lu. Les autres paquets n'ont pas été essayés. Une pièce teintée par le jeu garde sa teinte même avec une nouvelle image : le menu CHAMPION, à partir de la version 22, l'enlève pour les pièces de sa page « Vraies sapes ».

## 1. L'idée

On ne crée pas de vêtement. On prend une pièce que le jeu a **déjà peinte avec sa propre image**, et on remplace seulement cette image par une autre de même taille. La forme reste celle du jeu.

Modifier la fiche d'une pièce (`packs.rpf`) a été écarté : une archive lue au démarrage, `common.rpf`, a déjà gelé la console une fois modifiée.

## 2. Ce qu'il faut

- La même installation que pour les voitures : `openrage-cli`, WSL, `eboot.self.bin`, ShadowMount+ et `libSceAmpr`. Voir [METHODE.md de gta6-vehicules](https://github.com/Kr1mX06/gta6-vehicules/blob/main/METHODE.md), parties 1 et 3.
- Ce dossier copié dans `C:\ps5-autoloader\krims-menu\krm-tenue`, `PS5_HOST` donné, `UTILISATEUR` remplacé dans les chemins.
- 3 Go libres sur la console : les paquets font 2,7 à 2,8 Go. Rien de lourd sur le PC, tout passe en flux.

## 3. Où sont les choses

| Quoi | Où |
|---|---|
| Fiches des pièces (19 828) | `packs.rpf`, entrée `f06b207fe115dd02` |
| Modèles 3D | `packs_concat.rpf` |
| Images | `data/ttdb/peds/ttdb_peds_0_3` à `3_3.ttpf`, `peds_loose.ttpf` |
| Renvois (une clé qui en désigne une autre) | table dans `textures.rpf`, à 0x80000 |
| Couches de matière et teintes | `data.rpf`, entrée `4cea80659ef19fb7` |

Dans une fiche : `hash_EAD733FC` = image, `hash_41ACF8EB` = modèle, `Normal` = relief, `hash_080EEC39` = fiche parente. Ce qui manque dans une fiche vient de sa parente.

Lire les fiches, dans WSL, après avoir extrait l'entrée de `packs.rpf` avec `openrage-cli rpf9 extract … --decrypt` :

```sh
openrage-cli meta to-xml hash_f06b207fe115dd02 cat.xml --anyway
python3 outils/cat.py      # cat.xml -> catalogue
```

## 4. Choisir la pièce

La pièce est bonne si **tout** est vrai :

- [ ] **Homme.** Étiquette `pedType`. Les modèles femme sont 10 cm plus bas : une casquette femme a traversé le nez de Jason.
- [ ] **Image à elle**, pas l'image commune `2e67967223889f9d` (2 698 usages). **Ne jamais modifier celle-là.**
- [ ] **Vraie image peinte**, format sRGB (72 ou 99). Format 71, linéaire : c'est un masque de zones, il change où vont les couleurs, pas les couleurs.
- [ ] **Peu d'usages** : toutes les pièces qui partagent l'image changent aussi.
- [ ] **Essayée en jeu** sur Jason avant tout travail, dans la bonne façon de porter (casquette à l'envers = autre état, parfois autre image).

`outils/peintes.py` relie pièces et images et donne le genre, `outils/rang.py` la position approchée dans la garde-robe, `outils/prendre.py` sort le modèle en glTF.

Les noms du type `Baskets 001 005` ne sont pas ceux affichés par le jeu. Se repérer avec le code à 8 caractères.

## 5. Dessiner l'image

1. Exporter l'image d'origine : elle montre où tombe chaque morceau.
2. Dessiner aux **mêmes dimensions**, en PNG. `outils/blanche.py` part de la position de chaque point du modèle, garde plis et coutures, et place les logos (`peint.py`, `logos.py`).
3. Regarder le résultat sur le modèle : `outils/complet.py`, `outils/gros.py`.

Un détail peint reste plat : des vagues ou une bulle dessinées ne changent pas la forme de la chaussure.

## 6. Fabriquer le correctif

```sh
# WSL, GTA ouvert si on lit sur la console
python3 outils/remplace_image.py ftp://$PS5_HOST:2121/mnt/sandbox/PPSA38500_000/app0/data/ttdb/peds/ttdb_peds_0_3.ttpf 4e7b7190322c28cc veste.png sortie
```

Le paquet peut aussi être un fichier du PC, et l'image un numéro (`"#2081"`). Le script :

1. lit la table du paquet et seulement l'image voulue ;
2. fabrique un mini paquet d'une image et demande à openrage de la remplacer ;
3. **refuse** si un seul octet change hors de l'image, ou si la taille bouge ;
4. sort `origine.bin`, `neuve.bin`, `relue.png` à regarder, et `correctif.json` avec la position.

Essayé le 26/12/2026 sur le paquet des voitures : taille identique, image relue correcte.

Structure d'un `.ttpf` : nombre d'images à l'octet 8, puis 16 octets par image à partir de l'octet 16, puis 8 octets de clé par image. Position = (nombre à l'octet 8 de la ligne, 21 bits du bas) × 4096.

## 7. Poser et revenir en arrière

`tenue_blanche/pose_blanche.py` lit `correctifs.json` et les `.bin` à côté de lui. Pour une autre pièce : y ajouter son correctif, sous le nom choisi, avec `<nom>_origine.bin` et `<nom>_neuve.bin`, puis une ligne dans `PQ`.

| Ordre | GTA | Commande | Effet |
|---|---|---|---|
| 1 | ouvert, menu titre | `python pose_blanche.py blanc` | vérifie, n'écrit rien |
| 2 | ouvert, menu titre | `python pose_blanche.py prepare veste` | copie corrigée dans `/data/krm/tenue`, relue |
| 3 | **fermé** | `python pose_blanche.py pose veste` | la met en service |
| 4 | ouvert | porter la pièce | regarder |
| retour | **fermé** | `python pose_blanche.py retire veste` | le jeu reprend l'original |

L'original n'est lisible que jeu ouvert, et on ne pose que jeu fermé : d'où les deux temps. Le fichier du jeu n'est jamais modifié.

L'envoi du paquet entier prend environ 22 minutes. Ne pas envoyer seulement le morceau changé (`leger.py`) : le serveur FTP de la PS5 coupe alors le fichier.

**Une seule pièce la première fois**, sauvegarde de la partie faite avant. Console gelée : redémarrer, puis `retire` **avant** de relancer GTA. Plusieurs pièces du même paquet se posent ensemble. Aucune pose de voitures en même temps.

## 8. À garder si tu fais de la place

- Tes dessins (`tenue_blanche/*.png`) et `correctifs.json` : pas dans ce dépôt, à refaire à la main sinon.
- `catalogue.pkl.gz`, `index_images.pkl.gz`, `renvois_images.pkl.gz` : 1,3 Mo en tout. Beaucoup de scripts de `outils/` les lisent. Le catalogue se refait avec la partie 3 ; le script qui a fait les deux autres n'a pas été gardé.
- Le reste (`tetes/`, `candidats/`, `modeles/`, `origine/`) se relit depuis la console.

Beaucoup de scripts d'`outils/` sont des essais de recherche, gardés tels quels. Ceux cités ici sont les utiles.

## Crédits

[openrage](https://github.com/ragetools/openrage) (ragetools, MIT) lit et refait les images. Méthode et scripts : Krimo. Lacoste et Nike sont à leurs marques. Fichiers du jeu : ne pas les partager.
