# Tenue blanche de Jason

Projet de Krimo : survêtement blanc façon Lacoste, casquette Tn à l'envers, baskets blanches façon TN.

**Refaire avec une autre pièce : [METHODE.md](METHODE.md)**

**État au 26/12/2026 : quatre images blanches prêtes sur PC. Aucune image posée sur la PS5, écriture jamais essayée.**

- Principe retenu : changer seulement l'image d'une pièce déjà peinte par le jeu. Plan actuel : `tenue_blanche/PLAN.md` ; `essai_image/` est l'essai d'avant. L'essai qui touchait `packs.rpf` (`essai_casquette/`) est abandonné : risque de blocage.
- Abandonnée : casquette femme `277ca394`, elle traverse le nez de Jason. Les plans en parlent encore.
- Pièces retenues : veste zippée `3CE8C9BC`, pantalon `3A96E69F`, baskets `F808CA61`, casquette `50F04C46` (couleur à confirmer en jeu).

| Où | Quoi |
|---|---|
| `candidats.md` | pièces repérées dans les tables du menu |
| `outils/` | scripts de recherche : catalogue, textures, rendus, position dans la garde-robe |
| `tenue_blanche/`, `essai_*/` : `pose_*.py` | pose et retour arrière |

Les scripts lisent les fichiers du jeu de ta propre console : donner `PS5_HOST`, et remplacer `UTILISATEUR` dans les chemins. Ils utilisent [openrage](https://github.com/ragetools/openrage).
Images et fichiers du jeu, logos et modèles ne sont pas ici.
