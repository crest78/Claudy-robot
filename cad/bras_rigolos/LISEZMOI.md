# Bras rigolos de Claudy (25 déc. 2026)

Six paires de bras sur la fixation aimantée v1.18, sans rien changer à Claudy, et six accessoires pour le poing du bras de poulet.

- `bras_*` : un STL droit et un STL gauche. Déjà posés à plat, sans support. 0,16 mm, 2 parois, 10 % de remplissage.
- `accessoires` : deux STL par accessoire (un par couleur), à glisser ENSEMBLE dans Bambu. Debout sur la tige, bordure de 5 mm, sans support. La spatule s'imprime à plat.
- Par bras : 3 aimants 6 x 3 collés dans les 3 trous. Vérifier le sens de chaque aimant sur le disque de l'épaule AVANT de coller. Bien coller : un aimant avalé est dangereux pour un enfant.
- Essai conseillé : un seul bras de poulet droit et le micro, avant le reste.
- Gant de boxe, pince et tentacule : ne pas descendre le bras plus bas que +10 degrés (ils toucheraient le socle à +20).
- Pas encore imprimé ni essayé en vrai.

## Série DJ et bras absurdes (25 déc., 2e lot)

- Trois paires de bras de plus : `bras_trex`, `bras_cartoon`, `bras_spaghetti`. Pour les deux dernières, les fichiers `2_couleurs_*` se glissent ensemble dans Bambu.
- `casque` : 1 `casque_arceau` + 2 fois `casque_coque_x2`. Rien à ouvrir ni à coller sur Claudy, les oreilles collées restent en place.
  1. Coller 2 aimants 6 x 3 dans l'arceau (dessus). 2. Poser une coque sur chaque oreille, glissière vers le haut. 3. Descendre l'arceau dans les deux glissières. Pour l'enlever, tirer l'arceau vers le haut.
  L'arceau s'imprime couché sur le flanc, les coques face extérieure sur le plateau.
- `chapeaux` : canard, boule disco, casquette à hélice, haut-de-forme, toque, œuf au plat. 2 aimants 6 x 3 collés dessous. Mêmes fichiers `nom_*` à glisser ensemble. L'hélice (`helice_pales`) s'imprime à part et se clipse sur l'axe.
- `accessoires` : vinyle, maraca, pizza, banane, sucette, débouche-WC. Vinyle, pizza et sucette s'impriment à plat.
- Le casque pèse environ 48 g (arceau 14 g, deux coques 17 g) et un chapeau 6 à 11 g : à surveiller avec le petit servo de la tête. Enlever le casque si la tête grogne ou descend.
- Petites pièces (hélice, aimants) : pas pour les petits enfants.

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
| T-Rex | 12 g | 16 |
| Main de cartoon | 17 g | 21 |
| Spaghetti | 17 g | 21 |

La coque de la base roulante n'est pas dans le calcul de collision.
