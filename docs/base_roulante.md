# Base roulante v2.0 : Claudy se déplace

Claudy se pose sur une galette de Ø242 mm qui roule, comme un aspirateur robot. Elle remplace le fond aimanté du socle. Le reste du robot ne change pas : seules les 4 vis du torse sont plus longues.

![Claudy sur sa base](../renders/base_v2_0/base_claudy_3q.png)

| Intérieur (plateau ôté) | Vue éclatée | Dessous |
|---|---|---|
| ![](../renders/base_v2_0/base_dessus_interieur.png) | ![](../renders/base_v2_0/base_eclatee.png) | ![](../renders/base_v2_0/base_dessous.png) |

## Ce qu'il y a dedans

- **2 roues motrices Ø80**, chacune sur un moteur NEMA 17 récupéré d'une Ender 3 ou d'une CR-10S Pro. Les roues sont à l'intérieur de la galette : seul le bas dépasse.
- **2 patins**, un à l'avant et un à l'arrière, à 1,5 mm du sol. Le robot ne peut basculer que de 0,8° avant de s'appuyer dessus.
- **La carte BTT SKR Mini E3 V3.0 au centre**, vissée par ses 5 trous d'origine (cotes du plan officiel de BTT).
- **La batterie LiPo 4S 2200 mAh à l'avant**, juste à côté du bornier POWER de la carte : les fils sont courts.
- **L'ESP32 et l'abaisseur 5 V à l'arrière**, tenus par des colliers.
- **Un interrupteur** à bascule à l'arrière gauche.

## Stabilité (calculée par `cad/gen_base_roulante.py`)

| | Valeur |
|---|---|
| Masse : base / Claudy / total | 1,44 kg / 0,81 kg / **2,25 kg** |
| Hauteur totale | 425 mm |
| Hauteur du centre de gravité | **118 mm** (la base lourde le tient bas) |
| Voie (entraxe des roues) | 203 mm |
| Basculement sur le côté | au-delà de **41°** |
| Basculement vers l'avant ou l'arrière (sur un patin) | au-delà de **40°** |
| Freinage maximal sans basculer | 8,4 m/s² (on règlera 0,4 à 1 m/s² dans Marlin) |
| Couple nécessaire par moteur | 0,03 N·m, pour environ 0,2 N·m disponibles : grosse marge |
| Réglage `M92 X Y` | **12.73** pas/mm (16 micropas) |
| Vitesse à 300 tr/min | 1,26 m/s (inutile d'aller aussi vite sur un bureau) |

La règle simple « centre de gravité plus bas que la moitié de la voie » n'est pas tout à fait tenue (118 mm pour 101 mm). Cette règle est très prudente : le calcul réel donne 40° avant de basculer, et un bureau penche rarement de plus de 2°. Claudy est donc très stable.

## Pièces à imprimer (`stl/base_roulante/`)

| Pièce | Qté | Matière | Couche | Remarque |
|---|---|---|---|---|
| `roue_jante_x2_ROUGE` | 2 | PLA ou PETG | 0,16 | **À imprimer en premier** pour tester l'ajustement sur l'arbre (environ 1 h). Face extérieure sur le plateau. |
| `roue_pneu_x2_TPU` | 2 | **TPU 95A** | 0,2 | Hors AMS (bobine extérieure), lentement (25 mm/s). Il est 0,4 mm plus petit que la jante : il se monte en le tendant. |
| `patin_x2_GRIS` | 2 | PLA ou PETG | 0,12 | Dôme vers le haut. |
| `base_plateau_GRIS` | 1 | PLA | 0,2 | À plat, le tenon du socle vers le haut. |
| `base_coque_BLANC` | 1 | PLA | 0,2 | Telle quelle, plancher sur le plateau. Ø242 : c'est presque tout le plateau du X1C. Bordure (brim) conseillée. |

Comptez environ 0,55 kg de PLA et 30 g de TPU. Aucune pièce ne demande de support : les trous horizontaux ont une forme de goutte.

## À acheter ou à récupérer

| Qté | Article |
|---|---|
| 2 | Moteurs NEMA 17 (42-40 d'Ender ou 42-48 de CR-10S Pro, arbre Ø5 avec méplat) |
| 1 | BTT SKR Mini E3 V3.0 |
| 1 | LiPo 4S 2200 mAh (110 × 35 × 36 mm au maximum), prise XT60 + sangle velcro de 20 mm |
| 1 | Abaisseur 12-24 V → 5 V **5 A** (XL4015 ou équivalent) : alimente Claudy à la place de l'alimentation murale |
| 1 | ESP32 (DevKit) |
| 1 | Interrupteur à bascule KCD1 (découpe 19 × 13) |
| 13 | Inserts M3 à chaud (6 pour le plateau, 5 pour la carte, 2 pour les patins) |
| 8 | Vis M3×8 (moteurs) |
| 6 | Vis M3×10 (plateau sur la coque) |
| 5 | Vis M3×6 (carte SKR) |
| 2 | Vis M3×8 (patins) |
| 2 | Vis pointeau M3×8 + 2 écrous M3 (roues) |
| 4 | **Vis M3×50** : elles remplacent les M3×40 qui tiennent le torse sur le socle |
| 4 | Colliers de serrage de 4,8 mm (moteurs) + 4 petits (ESP32 et abaisseur) |

## Montage

1. **Inserts** : posez-les au fer dans les 6 colonnes, les 5 plots de la carte et les 2 patins.
2. **Moteurs** : posez chaque moteur sur son berceau, prise vers le haut, et vissez-le contre le flasque par le puits de roue (4 × M3×8). Serrez le collier autour du moteur.
3. **Roues** : tendez le pneu TPU sur la jante. Glissez l'écrou M3 dans sa fente, côté moteur. Enfilez la roue sur l'arbre en mettant le **méplat face à la vis pointeau**, puis serrez la vis.
4. **Patins** : vissez-les par l'intérieur (M3×8).
5. **Électronique** : vissez la SKR (5 × M3×6), le bornier POWER vers l'avant. Branchez le moteur gauche sur **XM** et le moteur droit sur **YM**. Posez la batterie à l'avant avec sa sangle, puis l'ESP32 et l'abaisseur à l'arrière avec des colliers.
6. **Câblage** : batterie → interrupteur → bornier POWER de la SKR **et** entrée de l'abaisseur. Sortie 5 V de l'abaisseur → ESP32 et câble jack vers Claudy. Le câble jack sort par le trou du plateau, à l'arrière gauche, et se branche dans l'embase du socle.
7. **Claudy sur le plateau** : ôtez le fond aimanté du socle et les 4 vis M3×40. Posez le socle sur le tenon du plateau et revissez le torse **par-dessous le plateau** avec les 4 M3×50.
8. **Fermeture** : posez Claudy et son plateau sur la coque (6 × M3×10, têtes noyées).

Pour redonner à Claudy son socle fixe, il suffit de remettre le fond aimanté et les vis M3×40.

## Programmes

Les programmes de la SKR (Marlin réglé pour la base) et de l'ESP32 sont déjà compilés, prêts à flasher : voir [firmware/base_roues/](../firmware/base_roues/README.md). Avec ce Marlin, les résistances de 100 kΩ ne servent plus.

## Régénérer ou modifier

```bash
cd cad
python3 gen_base_roulante.py   # stl/base_roulante/*.stl + assemblage_base.glb + rapport_base.json (collisions + stabilité)
```

Toutes les cotes réglables sont en haut du fichier :
- `ROUE_D` : diamètre des roues (le réglage `M92` est recalculé) ;
- `MOT_L` : longueur des moteurs ;
- `BAT_L`, `BAT_W` : taille de la batterie ;
- `PATIN_JEU` : garde au sol des patins ;
- `SKR_TROUS` : position des trous de la carte.

Le script vérifie à chaque lancement qu'aucune pièce ne touche les roues, les moteurs, la carte ou la batterie, et recalcule le centre de gravité et les angles de basculement.
