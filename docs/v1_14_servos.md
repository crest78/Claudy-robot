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
2. Poser le MG90S dans le module, l'axe vers l'extérieur, le câble vers le bas dans l'encoche. Le fixer avec ses **2 vis d'origine** à travers les pattes.
3. Passer le câble par la fenêtre de l'épaule et enfoncer le module **par l'extérieur** jusqu'à ce que la collerette du bas touche le torse. Si le module a du jeu, mettre un point de colle chaude.
4. Glisser le palonnier dans le bras, puis emboîter le bras : son **tourillon Ø23,9 tourne dans le trou Ø24,4** du torse, qui sert de palier (paroi renforcée à 4,4 mm). Visser la vis centrale.

Le palier porte le bras, et le servo ne fait que le tourner. Le module est caché par le bras.

## Cou : chapeau qui tourne sur le col
- Le servo S0 se met dans le tube comme avant, par le col qui fait maintenant **Ø50** (au lieu de Ø46,4), avec 2 vis.
- Le haut du col a un **siège conique à 45°**. Le cône du chapeau s'y pose, se centre tout seul et porte le poids de la tête. Une trace de vaseline aide à tourner.
- Le palonnier double (jusqu'à 43 mm) entre dans une **fente** du chapeau. Il peut y monter et descendre librement, donc aucun effort ne passe par l'axe du servo, et sa hauteur exacte n'a pas d'importance.
- Les câbles de la tête passent par l'ouverture de 25 × 11 mm du chapeau. La tige d'inclinaison et la tête restent identiques.

![Coupe du cou](../renders/v1_14/v1_14_cou_coupe.png)

## Vérifications faites (`cad/v1_14_servos.py`)
- Aucune collision entre le torse, les modules, les servos, les bras, le chapeau et S0.
- Trajet de montage des modules libre sur 40 mm.
- Bras libres de −130° à +20°.
- Toutes les pièces sont étanches, sans support, avec seulement des petits ponts (le haut de la fenêtre fait 13 mm).
- Génération : `pip install manifold3d==3.2.1` (la version 4.x casse `gen_claude.py`), puis `python3 v1_14_servos.py [modules|bras|torse|test|cou]`. Lancer une pièce par commande, car le lancement complet peut planter avec manifold3d.
