# Support « creux de vague » de l'écran LED (3 dalles P3 64x64)

![Vue avant](../renders/support_dalles/avant.png)

| Dos (la vague) | Vue éclatée | Intérieur | Niche connectique |
|---|---|---|---|
| ![](../renders/support_dalles/arriere.png) | ![](../renders/support_dalles/eclate.png) | ![](../renders/support_dalles/interieur.png) | ![](../renders/support_dalles/connectique.png) |

![Coupes du profil](../renders/support_dalles/coupe_profil.png)

Un liseré arrondi de 12 mm entoure l'écran, avec une crête qui ondule doucement sur le dessus. Derrière, une coque en forme de vague cache tout : le dos des dalles, l'ESP32 et son adaptateur, le fusible, les Wago et les nappes. Le bas est plus profond (c'est là que va l'électronique) et sert de pied : l'écran tient debout tout seul.

- **3 pièces principales**, une par dalle. Chaque module est **d'une seule pièce** (liseré + dos en vague), sans aucune vis visible.
- **Au dos, on ne voit aucun joint de pièces.** Les modules se rejoignent pile à la jonction des dalles, dans une fine rainure de 2 mm qui fait le tour de la coque : elle se lit comme une ligne de style. La seule autre chose visible est la plaque connectique, en bas au centre.
- Les **dalles tiennent par aimants** (12 aimants Ø 6 × 3). Elles se posent et s'enlèvent par l'avant, avec une ventouse.
- Les **modules sont boulonnés par l'intérieur**, sur des bagues de jonction intégrées.
- Encombrement : **652 × 226 × 93 mm** (L × H × P). Tout tient dans le plateau 256 × 256 de la X1C, **sans support**.
- Générateur paramétrique : [`cad/support_dalles.py`](../cad/support_dalles.py) (Python + manifold3d, comme le reste du robot). Toutes les cotes sont en haut du fichier.

```
pip install -r cad/requirements.txt
python3 cad/support_dalles.py            # régénère stl/support_dalles/
python3 cad/support_dalles.py --apercu   # + pièces montées pour les rendus
```

## Cotes de la dalle (P3-64x64-32S-V1.0)

Mesurées au réglet par matt le 1ᵉʳ décembre 2026, à environ ±1 mm près :

| Cote | Valeur | Paramètre |
|---|---|---|
| Épaisseur, face des LED → dos du cadre plastique | ≈ 14,1 mm | `EP_DALLE = 14.2` |
| Entraxe des 2 inserts laiton du haut (idem en bas) | ≈ 111-112 mm | `INSERT_X = 56` |
| Centre d'un insert → bord de la dalle | ≈ 8,5 mm | `INSERT_Y = 96 − 8,5 = 87.5` |
| Côté de la dalle | 192 mm | `DALLE`, avec 0,3 mm de jeu (`JEU`) |

**Tenue** : le poids de la dalle repose sur le liseré du bas, les aimants l'empêchent seulement de basculer vers l'avant. Un aimant Ø 6 × 3 tire environ 0,5 kg sur une rondelle acier au contact, donc environ 2 kg par dalle de 4 aimants, pour une dalle d'environ 0,5 kg : c'est largement assez (ordres de grandeur, à vérifier à la main). Si ça te semble mou, mets `AIMANT_H = 6` pour en empiler 2 par point.

Les aimants n'exigent pas de précision : la tête de vis et sa rondelle tombent dans une cuvette Ø 12,5. Ça laisse environ ±1,7 mm de marge sur la position des inserts, et la dalle est de toute façon guidée par le liseré tout autour.

## Les pièces (`stl/support_dalles/`, déjà orientées)

| Fichier | Qté | Taille d'impression | Remarque |
|---|---|---|---|
| `module_1_gauche` / `module_3_droite` | 1 + 1 | 89 × 226 × 230 | debout sur la face de jonction, bout arrondi en haut |
| `module_2_milieu` | 1 | 93 × 226 × 192 | debout sur une face de jonction |
| `plateau_electronique` | 1 | 136 × 180 × 9 | plaque perforée, trous M3 au pas de 10 mm |
| `plaque_connectique` | 1 | 58 × 40 × 3 | trou Ø 16,2 pour prise GX16 + découpe 12,5 × 7 pour rallonge USB-C femelle |
| `plaque_connectique_vierge` | 1 | 58 × 40 × 3 | sans trou, à percer pour une autre prise |

Réglages : PLA, 0,16 mm, 3 parois, 15 % gyroïde, **bordure (brim) de 5 mm** pour les 3 modules qui impriment debout. Le bout des modules gauche et droit est chanfreiné à 39° et les logements horizontaux sont en goutte d'eau : rien ne demande de support. Il reste seulement de petits ponts de 3 mm sur les fentes d'aération. Compte en gros 0,8 à 1 kg de PLA en tout (estimation, vérifie dans Bambu Studio).

## Fournitures

| Qté | Article | Où |
|---|---|---|
| 12 | aimants néodyme **Ø 6 × 3 mm** | collés (colle cyano ou époxy) dans les rails, 4 par dalle, 1 par point |
| 12 | vis M3 × 6 **en acier** (pas inox, il doit être magnétique) + **rondelle large Ø 9** acier | vissées dans les inserts laiton du haut et du bas des dalles : c'est ce que les aimants attirent |
| 12 | boulons M3 × 12 + écrous | bagues de jonction (6 par jonction) |
| 4 | M3 × 12 | plateau électronique → rails, posées par l'avant |
| 4 | M3 × 8 | plaque connectique → fond de la niche |
| 4 | bouts de filament 1,75 × 15 mm | pions d'alignement du liseré, aux jonctions |
| 1 | ventouse (type ventouse de démontage d'écran) | pour retirer une dalle |
| 1 | prise GX16 2 broches (embase femelle + fiche) | alim 5 V démontable |
| 1 | rallonge USB-C mâle → femelle à visser en façade | USB de l'ESP32 |
| 6 | inserts laiton M3 (Ø 4,2), facultatif | dessous des modules, pour fixer l'écran sur Claudy ou sur un pied |

Les vis se vissent directement dans le plastique (avant-trous Ø 2,7). Si tu préfères des inserts partout, mets `PERCAGE_VIS = 4.2`.

## Montage

1. **Aimants** : colle les 12 aimants au fond des logements des rails, tous **dans le même sens**. Laisse sécher.
2. **Dalles** : visse une vis M3 × 6 acier + rondelle Ø 9 dans chacun des 4 inserts laiton du haut et du bas de chaque dalle (pas à gauche ni à droite). Ne serre pas comme un sourd : c'est du laiton dans du plastique.
3. **Modules** : pose les 3 modules face avant contre la table, avec les pions en filament dans le liseré. Boulonne les bagues de jonction **par l'intérieur**, à travers les fenêtres des dalles (6 boulons M3 × 12 + écrous par jonction).
4. **Plateau électronique** : présente-le derrière la fenêtre du milieu et visse-le aux rails **par l'avant** (4 × M3 × 12, têtes noyées sous la dalle). Monte l'ESP32-S3 + adaptateur Seengreat, le porte-fusible et les Wago avec des entretoises M3 ou des colliers dans la grille. **Tout ce qui est haut (ESP32 sur adaptateur, ~30 mm) va dans la moitié basse**, à gauche ou à droite de la niche connectique.
5. **Câbles** : branche les nappes HUB75 et les câbles VH4 aux dalles. L'alim 5 V arrive par la prise GX16 de la plaque connectique, puis va au fusible et aux Wago. La rallonge USB-C relie la plaque à l'ESP32.
6. **Dalles** : présente chaque dalle par l'avant dans sa fenêtre, elle se plaque toute seule sur les aimants. Pour en retirer une, ventouse au milieu et tire droit.

**Connectique** : la niche est au dos du module du milieu, **en bas et au centre**, ouverte vers l'arrière et vers le bas. Les câbles partent au ras du pied, dans l'axe de l'écran : ils ne le font pas basculer et ne le tirent pas d'un côté. La **plaque connectique** se visse dans le fond de la niche (4 × M3 × 8). Pour changer de prise, réimprime seulement la plaque. La version vierge est faite pour ça, et `PRISES` règle les découpes dans le script.

Attention au courant : une GX16 2 broches supporte en général 5 à 7 A selon le modèle. Ça suffit pour une utilisation normale, mais 3 dalles en blanc à fond peuvent tirer jusqu'à environ 9 A. Dans ce cas, prends une prise plus costaud (par exemple une XT60 de façade) et découpe la plaque vierge.

**Aération** : des fentes dessous font entrer l'air frais et des fentes dessus laissent sortir l'air chaud. À pleine luminosité, 3 dalles consomment jusqu'à environ 45 W : ne bouche pas les fentes du dessus.

## Principaux réglages du script

| Paramètre | Défaut | Effet |
|---|---|---|
| `BORD` | 12 | largeur du liseré autour de l'écran |
| `CRETE`, `CRETE_ONDE`, `ONDE_LONG` | 4 / 5 / 300 | hauteur de la crête, amplitude et longueur de son ondulation |
| `CREUX` | 1.0 | profondeur du creux de vague au dos (0 = dos droit, 1,5 = très creusé) |
| `PROF_MILIEU`, `PROF_BOUTS` | 1.0 / 0.6 | profondeur de la coque au centre et aux extrémités |
| `R_BOUT`, `R_FACE`, `PENTE_BOUT` | 22 / 6 / 0.8 | arrondis des bouts et des arêtes avant, chanfrein d'impression des bouts |
| `AIMANT_D`, `AIMANT_H`, `CUVETTE_D` | 10.2 / 3 / 12.5 | logement des aimants et cuvette de la tête de vis |
| `COUPES`, `NB_BOULONS`, `BAGUE_*`, `RAINURE_*` | ±96 / 6 | jonctions entre modules et rainure de style |
| `NICHE_*`, `PLAQUE`, `PRISES` | | niche connectique et découpes de la plaque |
| `PLATEAU` | 256³ | le script signale toute pièce trop grande |
| `RESOLUTION` | 1.0 | 0,5 = brouillon rapide, 2 = très lisse |

Le script affiche les dimensions de chaque pièce et vérifie qu'elle tient sur le plateau.
