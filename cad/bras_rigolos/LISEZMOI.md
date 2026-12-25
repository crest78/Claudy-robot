# Bras rigolos de Claudy (25 déc. 2026)

Six paires de bras sur la fixation aimantée v1.18, sans rien changer à Claudy, et six accessoires pour le poing du bras de poulet.

- `bras_*` : un STL droit et un STL gauche. Déjà posés à plat, sans support. 0,16 mm, 2 parois, 10 % de remplissage.
- `accessoires` : deux STL par accessoire (un par couleur), à glisser ENSEMBLE dans Bambu. Debout sur la tige, bordure de 5 mm, sans support. La spatule s'imprime à plat.
- Par bras : 3 aimants 6 x 3 collés dans les 3 trous. Vérifier le sens de chaque aimant sur le disque de l'épaule AVANT de coller. Bien coller : un aimant avalé est dangereux pour un enfant.
- Essai conseillé : un seul bras de poulet droit et le micro, avant le reste.
- Gant de boxe, pince et tentacule : ne pas descendre le bras plus bas que +10 degrés (ils toucheraient le socle à +20).
- Pas encore imprimé ni essayé en vrai.

## Refaire les pièces

Dépendances : numpy, scipy, scikit-image, trimesh, libigl, manifold3d 3.2.1. Le STL d'origine du bras de poulet n'est pas dans le dépôt : donner son chemin dans `POULET_STL`.

- `exporter.py` : STL d'impression ; `verif.py` : poids, porte-à-faux, collisions avec Claudy ; `resistance.py` : contraintes.

## Résultats des calculs (rien n'a été mesuré en vrai)

| Bras | Poids estimé | Coefficient de sécurité (10 N au bout, limite 25 MPa, matière pleine) |
| --- | --- | --- |
| Poulet | 29 g (33 à 41 g avec accessoire) | 72 |
| Pince de crabe | 24 g | 17 |
| Tentacule | 21 g | 52 |
| Gant de boxe | 20 g | 17 |
| Aile d'ange | 19 g | 9,6 |
| Aile de diable | 15 g | 10 |

La coque de la base roulante n'est pas dans le calcul de collision.
