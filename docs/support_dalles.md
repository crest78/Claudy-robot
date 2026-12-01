# Support « creux de vague » de l'écran LED (3 dalles P3 64x64)

![Vue avant](../renders/support_dalles/avant.png)

| Dos (la vague) | Vue éclatée | Niche connectique (au dos, en bas au centre) |
|---|---|---|
| ![](../renders/support_dalles/arriere.png) | ![](../renders/support_dalles/eclate.png) | ![](../renders/support_dalles/connectique.png) |

![Coupes du profil](../renders/support_dalles/coupe_profil.png)

Un liseré arrondi de 12 mm entoure l'écran, avec une crête qui ondule doucement sur le dessus. Derrière, un capot en forme de vague cache tout : les dalles, l'ESP32 et son adaptateur, le fusible, les Wago et les nappes. Le bas du capot est plus profond (c'est là que va l'électronique) et sert de pied : l'écran tient debout tout seul.

- Encombrement : **625 × 226 × 95 mm** (L × H × P).
- **13 pièces** (dont 2 plaques connectiques au choix), toutes dans le plateau 256 × 256 de la X1C, **sans support** (il ne reste que des ponts, le plus long fait 28 mm au bout arrondi des capots).
- Les dalles se vissent **directement dans leurs inserts laiton** à travers les rails du cadre. Il n'y a pas de pièce intermédiaire.
- Générateur paramétrique : [`cad/support_dalles.py`](../cad/support_dalles.py) (Python + manifold3d, comme le reste du robot). Toutes les cotes sont en haut du fichier.

```
pip install -r cad/requirements.txt
python3 cad/support_dalles.py            # régénère stl/support_dalles/
python3 cad/support_dalles.py --apercu   # + pièces montées pour les rendus
```

## À vérifier avant d'imprimer

Le dos de la P3-64x64-32S-V1.0 porte **8 inserts laiton M3** en carré : 2 en haut, 2 en bas, 2 à gauche et 2 à droite. J'ai relevé leur position sur la photo de matt, à environ ±2 mm près : **x = ±57 mm, y = ±86 mm** depuis le centre de la dalle, pour ceux du haut et du bas. Ce sont eux qu'on utilise.

1. **`EP_DALLE = 14.7`** : épaisseur de la dalle, de la face des LED jusqu'au **dessus des inserts laiton** au dos. C'est une valeur supposée, d'après des fiches de dalles P3 similaires. Mesure-la au pied à coulisse.
2. **`INSERT_X = 57` et `INSERT_Y = 86`** : position des inserts du haut et du bas. Mesure l'entraxe des 2 inserts du haut (≈ 114 mm, à diviser par 2) et la distance entre le centre d'un insert et le bord du haut de la dalle (≈ 10 mm, alors `INSERT_Y = 96 − 10`). Les trous des rails sont **oblongs (14 × 6 mm)**. Avec une rondelle large Ø 9, ils rattrapent ±5 mm en largeur et ±1,3 mm en hauteur.
3. **192,0 mm** de côté par dalle, avec 0,3 mm de jeu autour (`JEU`).
4. Connecteurs au dos (HUB75, VH4) : ils sont au milieu de la dalle et restent libres. Les rails ne couvrent que les 17 mm du haut et du bas de la dalle.

## Les pièces (`stl/support_dalles/`, déjà orientées)

| Fichier | Qté | Taille d'impression | Remarque |
|---|---|---|---|
| `cadre_1_gauche` / `cadre_3_droite` | 1 + 1 | 217 × 226 × 22 | face des rails sur le plateau, liseré vers le haut |
| `cadre_2_milieu` | 1 | 192 × 226 × 22 | **2 morceaux** (bande haute + bande basse), imprimés ensemble |
| `capot_1_gauche` / `capot_3_droite` | 1 + 1 | 66 × 226 × 209 | debout sur la face de coupe, bout arrondi en haut |
| `capot_2_milieu` | 1 | 73 × 226 × 208 | debout sur une face de coupe |
| `eclisse_x4` | **4** | 40 × 12 × 4 | relient les segments du cadre |
| `plateau_electronique` | 1 | 136 × 206 × 9 | plaque perforée, trous M3 au pas de 10 mm |
| `plaque_connectique` | 1 | 58 × 40 × 3 | trou Ø 16,2 pour prise GX16 + découpe 12,5 × 7 pour rallonge USB-C femelle |
| `plaque_connectique_vierge` | 1 | 58 × 40 × 3 | sans trou, à percer pour une autre prise |

Réglages : PLA, 0,16 mm (0,12 pour le cadre si tu veux un liseré très lisse), 3 parois, 15 % gyroïde. Le cadre a sa face avant sur le dessus : **active le lissage (ironing) sur la surface supérieure** pour ce fichier-là. Les capots tiennent debout : mets une bordure (brim) de 5 mm. Le gros de la matière est dans le cadre, compte en gros 0,8 à 1 kg de PLA en tout (estimation, vérifie dans Bambu Studio).

Les coupes du capot (x = ±104) sont décalées de celles du cadre (x = ±96, aux jonctions des dalles), pour que chaque joint soit couvert par une pièce entière.

## Visserie

| Qté | Article | Où |
|---|---|---|
| 12 | M3 × 12 tête cylindrique + **rondelle large** (Ø 9, type DIN 9021) | rails → inserts laiton des dalles (4 par dalle) |
| 12 | M3 × 14 | capot → rails (6 en haut, 6 en bas) |
| 8 | M3 × 10 | éclisses → rails |
| 4 | M3 × 16 | plateau électronique → rails |
| 4 | M3 × 8 | plaque connectique → fond de la niche |
| 1 | prise GX16 2 broches (embase femelle + fiche) | alim 5 V démontable |
| 1 | rallonge USB-C mâle → femelle à visser en façade | USB de l'ESP32 |
| 6 | inserts laiton M3 (Ø 4,2), facultatif | dessous du cadre, pour fixer l'écran sur Claudy ou sur un pied |
| 8 | bouts de filament 1,75 × 15 mm | pions d'alignement dans les faces de coupe du cadre |

Les vis se vissent directement dans le plastique (avant-trous Ø 2,7). Si tu préfères des inserts partout, mets `PERCAGE_VIS = 4.2`.

## Montage

1. **Cadre** : emboîte les 3 segments avec les pions en filament, posés face avant contre la table. Visse les 4 éclisses au dos des rails, à cheval sur les coupes (2 en haut, 2 en bas).
2. **Dalles** : dévisse les aimants s'il y en a. Pose chaque dalle par l'avant dans la fenêtre, jusqu'à ce que ses inserts touchent les rails. Retourne l'écran et visse chaque dalle par l'arrière avec 4 vis M3 × 12 et des rondelles larges, à travers les trous oblongs des rails, dans les inserts du haut et du bas. Centre la dalle avant de serrer.
3. **Plateau électronique** : visse-le aux rails derrière la dalle du milieu (4 × M3 × 16, sur entretoises intégrées). Monte l'ESP32-S3 + adaptateur Seengreat, le porte-fusible et les Wago avec des entretoises M3 ou des colliers dans la grille. **Tout ce qui est haut (ESP32 sur adaptateur, ~30 mm) va dans la moitié basse** : il y a 50 mm de place en bas, 27 mm au milieu et 20 mm en haut. Au centre du bas, la niche connectique descend jusqu'à 25 mm au-dessus du plateau : mets l'ESP32 à gauche ou à droite de la niche.
4. **Câbles** : nappes HUB75 et câbles VH4 circulent librement derrière les dalles. L'alim 5 V arrive par la prise GX16 de la plaque connectique, puis va au fusible et aux Wago. La rallonge USB-C relie la plaque à l'ESP32. Ajoute un serre-câble à l'intérieur.
5. **Capot** : présente les 3 segments et visse-les aux rails, avec 2 vis en haut et 2 en bas par segment (M3 × 14, têtes noyées au fond des puits).

**Connectique** : une niche est creusée au dos du capot du milieu, **en bas et au centre**, ouverte vers l'arrière et vers le bas. Les câbles partent au ras du pied, dans l'axe de l'écran : ils ne le font pas basculer et ne le tirent pas d'un côté. On ne voit rien de face. La **plaque connectique** se visse dans le fond de la niche (4 × M3 × 8) : elle porte une **prise GX16** pour l'alim (démontable) et une **rallonge USB-C** pour l'ESP32. Pour changer de prise, réimprime seulement la plaque. La version vierge est faite pour ça, et `PRISES` règle les découpes dans le script.

Attention au courant : une GX16 2 broches supporte en général 5 à 7 A selon le modèle. Ça suffit pour une utilisation normale, mais 3 dalles en blanc à fond peuvent tirer jusqu'à environ 9 A. Dans ce cas, prends une prise plus costaud (par exemple une XT60 de façade) et découpe la plaque vierge.

**Aération** : des fentes dessous font entrer l'air frais et des fentes dessus laissent sortir l'air chaud. Elles sont réparties sur toute la longueur. À pleine luminosité, 3 dalles consomment jusqu'à environ 45 W : ne bouche pas les fentes du dessus.

## Principaux réglages du script

| Paramètre | Défaut | Effet |
|---|---|---|
| `BORD` | 12 | largeur du liseré autour de l'écran |
| `CRETE`, `CRETE_ONDE`, `ONDE_LONG` | 4 / 5 / 300 | hauteur de la crête, amplitude et longueur de son ondulation |
| `CREUX` | 1.0 | profondeur du creux de vague au dos (0 = dos droit, 1,5 = très creusé) |
| `PROF_MILIEU`, `PROF_BOUTS` | 1.0 / 0.6 | profondeur du capot au centre et aux extrémités |
| `R_BOUT`, `R_FACE` | 22 / 6 | arrondis des bouts et des arêtes avant |
| `PLATEAU` | 256³ | le script signale toute pièce trop grande |
| `COUPES_CADRE`, `COUPES_CAPOT` | ±96 / ±104 | positions des découpes |
| `NICHE_*`, `PLAQUE`, `PRISES` | | niche connectique et découpes de la plaque |
| `OBLONG_L`, `OBLONG_H` | 14 / 6 | trous oblongs de réglage des dalles |
| `RESOLUTION` | 1.0 | 0,5 = brouillon rapide, 2 = très lisse |

Le script affiche les dimensions de chaque pièce et vérifie qu'elle tient sur le plateau.
