# Le survêt : comment il a été fait

**Un mod de Krimo** ([Kr1mX06](https://github.com/Kr1mX06)) : idée, choix, essais en jeu.

Premier survêt de marque repeint sur GTA VI PS5 **à ma connaissance**, au 27/12/2026. Recherche web rapide seulement : si quelqu'un l'a fait avant, dis-le et ce sera écrit ici.

## Avant, après

![À gauche les vêtements du jeu, à droite le survêt bleu](preuves/comparaison.jpg)

## En jeu, essai après essai

![Trois essais du 26 décembre 2026 : veste presque noire, veste encore teintée, puis bleue](preuves/etapes_jeu.jpg)

## Les dessins

![Premier dessin marine puis version entièrement repeinte](preuves/dessins_1.jpg)
![Deux dessins de dos et crocodile sur la cuisse](preuves/dessins_2.jpg)

## Le chemin

| Date | Étape |
|---|---|
| 26/12, nuit | recherche des pièces du jeu, premiers dessins en blanc |
| 26/12, 13 h 30 | premières images blanches prêtes, jamais posées |
| 26/12, 15 h | essais des pièces en jeu, passage au bleu marine. Des bottes repeintes sont dessinées puis refusées |
| 26/12, 16 h 56 | première pose sur la PS5 |
| 26/12, 20 h 21 | vu en jeu : la veste paraît presque noire |
| 26/12, 21 h 35 | veste, pantalon et casquette entièrement repeints |
| 26/12, 22 h 40 | raté : le jeu remet sa teinte sur la veste, et le pantalon ne change pas |
| 26/12, 23 h 44 | le menu enlève la teinte : bleu obtenu. Le bas brille encore trop |
| 27/12, 0 h 28 | choix du dos avec l'arc, crocodile remonté sur la cuisse |
| 27/12, 1 h 21 | version finale posée |
| 27/12, 1 h 28 | validée en jeu |
| 27/12, matin | crocodile refait façon broderie, veste en image 2048 |
| 27/12, 12 h 40 | nouveau crocodile validé en jeu |

Pas encore de capture de la version finale ici.

## Vérifier

- [EMPREINTES.txt](preuves/EMPREINTES.txt) : empreintes SHA-256 des captures d'origine, des dessins et des scripts. Les captures d'origine portent la date écrite par la PS5.
- Ces dates viennent de la console et du PC. La date de publication sur GitHub, elle, est donnée par GitHub.
- Scripts du dessin : `outils/uni.py`, `uni3.py`, `peint.py`, `logos.py`, puis `croco2.py` et `uni4.py` pour la broderie. Méthode : [METHODE.md](METHODE.md).

## Ce qui n'est pas à moi

- Le jeu, la forme des vêtements et le personnage : Rockstar Games.
- Les noms et logos Lacoste, Nike et Tn : à leurs marques. Projet de fan, sans lien avec elles. Premier crocodile : redessiné par un script, d'après le logo. Crocodile brodé : calculé par `outils/croco2.py` à partir du tracé officiel de la marque, qui n'est pas ici.
- Les baskets finales sont faites à partir d'une photo du vrai modèle Nike AJ2029-100 : la photo n'est pas à moi et n'est pas ici.
- [openrage](https://github.com/ragetools/openrage) (ragetools) lit et refait les images du jeu.

Le reste du dépôt : [ORIGINE.md](../ORIGINE.md).
