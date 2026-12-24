# Champion pour GTA V PC

Solo seulement. Le menu s'éteint tout seul en ligne.

## Installer
1. Installer Script Hook V (site officiel : dev-c.com) : `ScriptHookV.dll` et le chargeur `.asi` fourni avec, à côté de l'exe du jeu.
2. Copier `ChampionMenu.asi` à côté de l'exe du jeu.
3. Lancer sans BattlEye (Rockstar Games Launcher, réglages de GTA V), puis mode histoire.

Édition Legacy conseillée. Script Hook V doit accepter la version exacte du jeu.

## Touches
| Action | Clavier | Manette |
|---|---|---|
| Ouvrir, fermer | F6 | L1 + Droite |
| Choisir | Flèches, Entrée | Croix directionnelle, A / croix |
| Retour | Retour arrière | B / rond |
| Catégories | Page préc., Page suiv. | L1, R1 |
| Favori | F9 | X / carré |
| Noclip | F7 | dans le menu |
| Nitro, saut, rembobinage | X | L3 |
| Saut en l'air, planer | C | X / carré |
| Dash en l'air | R | B / rond |

## Testé, pas testé
- Testé hors jeu : 364 000 images de touches au hasard, chaque ligne fixe validée, aucun plantage, nombre d'arguments juste partout.
- Pas testé : dans GTA V, et sous Windows. Un effet peut donc ne rien faire ou se régler mal.

## Recompiler
`sh build.sh` avec MinGW-w64. Garder `champion-gta6-pc` à côté : le moteur du menu est commun aux deux jeux.
