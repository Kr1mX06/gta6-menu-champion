# Tenues de Jason

Projet de Krimo : survêtement, casquette à l'envers et requins. D'abord en blanc, puis en bleu marine.

**Refaire avec une autre pièce : [METHODE.md](METHODE.md)**

**État au 27/12/2026 : images de vêtements modifiées vues en jeu. Couleurs et matières en cours. Suite dans le [JOURNAL](../JOURNAL.md).**

- Principe retenu : changer seulement l'image d'une pièce déjà peinte par le jeu. Le menu change aussi la teinte et la matière (`krm-menu/champ2/`). `tenue_blanche/PLAN.md` et `essai_image/` : plans d'avant. L'essai qui touchait `packs.rpf` (`essai_casquette/`) est abandonné : risque de blocage.
- Abandonnée : casquette femme `277ca394`, elle traverse le nez de Jason. Les plans en parlent encore.

| Où | Quoi |
|---|---|
| `candidats.md` | pièces repérées dans les tables du menu |
| `outils/` | scripts de recherche : catalogue, textures, rendus, position dans la garde-robe |
| `tenue_blanche/`, `choix/`, `essai_*/` : `pose_*.py` | pose et retour arrière |

Les scripts lisent les fichiers du jeu de ta propre console : donner `PS5_HOST`, et remplacer `UTILISATEUR` dans les chemins. Ils utilisent [openrage](https://github.com/ragetools/openrage).
Images et fichiers du jeu, logos et modèles ne sont pas ici.
