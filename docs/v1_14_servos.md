# Claudy v1.14 — servos faciles à monter (épaules + cou)

La tête v1.12 ne change pas. Les servos ne **portent** plus rien : ils font seulement tourner les pièces.

![Vue éclatée](../renders/v1_14/v1_14_eclate.png)

## Pièces (`stl/v1_14/`, générées par `cad/v1_14_servos.py`)
| Pièce | Couleur | Orientation | ≈ |
|---|---|---|---|
| `torse_v1_14_BLANC` | blanc | debout, tel quel | 225 g |
| `module_epaule_droit_GRIS` / `gauche` | gris | couché sur le flanc (déjà orienté) | 5 g |
| `bras_droit_v1_14_BLANC` / `gauche` | blanc | face extérieure en bas (déjà orienté) | 17 g |
| `cou_chapeau_GRIS` (remplace `cou_GRIS`) | gris | debout, tel quel | 28 g |
| `test20_epaule_v1_14_BLANC` (facultatif) | blanc | debout | 7 g |

Aucun support. Le torse garde tout le reste de la v1.13 (2ᵉ HP, 2ᵉ ampli, radar, LED, aimants, vis du socle).

## Épaules : un module par côté, monté depuis l'extérieur
1. Régler le servo au milieu (firmware de test), puis raccourcir le **palonnier simple à 10 mm** de l'axe (2ᵉ trou).
2. Glisser le MG90S dans le module, l'axe vers l'extérieur, le câble vers le bas dans la fente. Le fixer avec ses **2 vis d'origine** à travers les pattes. Le tournevis passe par les 2 trous Ø5 du dos du module.
3. Passer le câble par la fenêtre de l'épaule et enfoncer le module **par l'extérieur** jusqu'au **clic** : le doigt du dessus passe sous le haut de la fenêtre puis se bloque derrière le renfort. La collerette du bas vient alors contre le torse. Pour le ressortir, appuyer sur le doigt (par le bas du torse).
4. Glisser le palonnier dans le bras, puis emboîter le bras : son **tourillon Ø23,9 tourne dans le trou Ø24,4** du torse, qui sert de palier : 4 à 5 mm de portée dans une paroi renforcée à 6 mm. Visser la vis centrale.

Le palier porte le bras, et le servo ne fait que le tourner. Le module est caché par le bras.

## Cou : chapeau qui tourne sur le col
- Le servo S0 se met dans le tube comme avant, par le col qui fait maintenant **Ø50** (au lieu de Ø46,4), avec 2 vis.
- Le haut du col a un **siège conique à 45°**. Le cône du chapeau s'y pose, se centre tout seul et porte le poids de la tête. Une trace de vaseline aide à tourner.
- Une **jupe de 6,5 mm** descend dans le col pour que le chapeau ne puisse pas basculer quand la tête s'incline vite. Le dessous est creux en forme de tente à 45°, pour passer au-dessus du servo et de ses vis. Le bord du plateau est chanfreiné : la tête s'incline à ±25° avec 0,7 mm de marge, comme en v1.13.
- Le palonnier double (jusqu'à 43,5 × 6,5 mm) entre dans une **fente** du chapeau. Il peut y monter et descendre librement, donc aucun effort ne passe par l'axe du servo, et sa hauteur exacte n'a pas d'importance.
- Les câbles de la tête passent par l'ouverture de 25 × 11 mm du chapeau. La tige d'inclinaison et la tête restent identiques.

![Coupe du cou](../renders/v1_14/v1_14_cou_coupe.png)

## Revue par 3 agents indépendants (11 déc.) et corrections
- Le câble du servo d'épaule était écrasé dans la fenêtre : la fente passe maintenant aussi à travers le dos du module.
- Les vis des pattes n'étaient pas accessibles : il y a maintenant 2 trous Ø5 pour le tournevis. Les avant-trous passent à Ø1,8.
- La tête touchait le plateau Ø56 à ±23° : le plateau est maintenant chanfreiné.
- Le chapeau pouvait basculer : il a maintenant une jupe de 6,5 mm. C'est le cône qui porte, et non plus le bord plat.
- Rien ne retenait le module vers l'extérieur : il y a maintenant un doigt à cliquet. Le jeu en haut de la fenêtre passe à 0,4 mm, à cause du pont.
- Le palier était trop court : renfort de 6 mm et tourillon plus long (portée 4 à 5 mm). La poche du palonnier est plus profonde (6 mm) et plus large (6,8).
- Le rail intérieur de l'ampli n'était plus tenu : une nervure le relie maintenant à la paroi, au-dessus des LED.
- **À mesurer sur un MG90S** : la distance du dessous du boîtier au **dessous des pattes**. Le modèle suppose 18,5 mm, la lecture de la fiche TowerPro. Si c'est 16 mm, l'axe est décalé de 2,5 mm : à vérifier avec le test20 avant le torse.

## Vérifications faites (`cad/v1_14_servos.py`)
- Aucune collision entre le torse, les modules, les servos, les bras, le chapeau et S0.
- Trajet de montage des modules libre sur 40 mm, sauf le cran du doigt, qui plie de 0,4 mm sur les 7 derniers mm.
- Bras libres de −130° à +20°.
- Toutes les pièces sont étanches, sans support, avec seulement des petits ponts (le haut de la fenêtre fait 13 mm).
- Génération : `pip install manifold3d==3.2.1` (la version 4.x casse `gen_claude.py`), puis `python3 v1_14_servos.py [modules|bras|torse|test|cou]`. Lancer une pièce par commande, car le lancement complet peut planter avec manifold3d.
