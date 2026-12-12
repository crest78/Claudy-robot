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
3. Passer le câble par la fenêtre de l'épaule et enfoncer le module **par l'extérieur** jusqu'au **clic** (enfoncer à fond) : le doigt du dessus passe sous le haut de la fenêtre puis se bloque derrière le renfort. La collerette du bas vient alors contre le torse. Pour le ressortir, appuyer sur le doigt (par le bas du torse).
4. Glisser le palonnier dans le bras, puis emboîter le bras : son **tourillon Ø23,9 tourne dans le trou Ø24,4** du torse, qui sert de palier : 4 à 5 mm de portée dans une paroi renforcée à 6 mm. Visser la vis centrale.

Le palier porte le bras, et le servo ne fait que le tourner. Le module est caché par le bras.

## Cou : chapeau qui tourne sur le col
- Le servo S0 se met dans le tube comme avant, par le col qui fait maintenant **Ø50** (au lieu de Ø46,4), avec 2 vis.
- Le haut du col a un **siège conique à 45°**. Le cône du chapeau s'y pose, se centre tout seul et porte le poids de la tête. Mettre de la vaseline sur le cône (obligatoire).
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
- MG90S mesuré par matt : 18,0 mm du dessous du boîtier au dessous des pattes (fiche : 18,5). Les modules et le chapeau sont recalés sur cette valeur.

## 2ᵉ revue par 2 agents (11 déc., MG90S mesuré à 18 mm) et corrections
- Le haut du boîtier de S0 pouvait aller jusqu'à 28,4 mm (bossage compris) et toucher le chapeau : le tube de S0 est abaissé de 2,5 mm. Le palonnier reste dans la fente.
- Le cliquet n'avait pas de marge : il fait maintenant 1,4 mm de haut avec 0,7 mm de course derrière le renfort. Le doigt fait 8,25 mm de large et part du plateau, et le jeu en haut de la fenêtre passe à 0,6 mm.
- Le plateau du chapeau était mince sous la tige d'inclinaison : le plafond intérieur est descendu à 186,5, ce qui donne environ 6,5 mm de matière.
- La jupe du chapeau a maintenant 0,3 mm de jeu. La poche du palonnier dans le bras va jusqu'à x 65,5. La fente du câble et le trou du tournevis sont réunis.
- Mettre de la vaseline sur le cône du cou (obligatoire). Le chapeau est posé, pas verrouillé : ne pas soulever Claudy par la tête.

## Vérifications faites (`cad/v1_14_servos.py`)
- Aucune collision entre le torse, les modules, les servos, les bras, le chapeau et S0.
- Trajet de montage des modules libre sur 40 mm, sauf le cran du doigt, qui plie de 0,4 mm sur les 7 derniers mm.
- Bras libres de −130° à +20°.
- Toutes les pièces sont étanches, sans support, avec seulement des petits ponts (le haut de la fenêtre fait 13 mm).
- Génération : `pip install manifold3d==3.2.1` (la version 4.x casse `gen_claude.py`), puis `python3 v1_14_servos.py [modules|bras|torse|test|cou]`. Lancer une pièce par commande, car le lancement complet peut planter avec manifold3d.

## v1.14d (12 déc.) : radar LD2450
- Les glissières du radar étaient trop serrées (fond à ±22,3, soit 44,6 pour une carte de 44). Le fond est maintenant à ±23 : 46 mm, soit 1 mm de jeu par côté. Un point de colle chaude suffit si la carte bouge.
- Place pour la fiche blanche (10 mm de large, au milieu du petit côté) et son câble qui sort sur le côté : le dos des 2 glissières est ouvert, avec seulement 2 lèvres de 1,5 mm en haut et en bas de la carte. Le câble sort derrière la glissière et se plie vers l'intérieur. La fiche peut être à gauche ou à droite. Un point de colle chaude en haut de la carte la tient contre la façade.
- `test21_radar_v1_14d_BLANC` : juste les 2 glissières (z 92 à 121), imprimé debout, pour tester avant de réimprimer le torse.

## v1.14e (12 déc.) : module d'épaule qui tient sans colle
Sur la pièce imprimée, l'ancien module « flottait » : pas de clic, il basculait et rentrait quand on appuyait sur l'axe. Le torse ne change pas, on réimprime seulement les 2 modules.
- **Butée en haut** : une lèvre de 1 mm se pose sur le torse au-dessus de la fenêtre. Avec la collerette du bas, le module ne peut plus rentrer.
- **2 clips** : celui du haut a un cran de 1,7 mm (1,3 de prise derrière le renfort), et un 2ᵉ doigt en bas claque derrière la paroi sous la fenêtre (1,25 de prise). Le jeu vers l'extérieur est de 0,3 à 0,7 mm.
- Fentes sous les doigts : 1,5 et 1,45, avec 1 mm de paroi autour des trous de vis. Fentes de côté de 1,2 pour éviter qu'un pont affaissé soude un doigt.
- L'avant-trou de la vis du haut s'arrête à x 60,5, pour que la vis ne touche pas le bras.
- Montage : visser le servo, passer le câble, puis enfoncer le module tout droit jusqu'aux 2 clics (environ 8 N). Pour le ressortir, il faut appuyer sur les 2 doigts depuis l'intérieur du torse.
- Vérifié (calcul + relecture par un agent indépendant) : montage libre sauf les 2 crans, aucune collision avec le servo, le bras (−130° à +20°) ou le torse, une seule pièce étanche, imprimable sur le flanc sans support (ponts de 21 mm au plus).
