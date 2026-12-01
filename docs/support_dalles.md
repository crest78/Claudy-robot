# Support « creux de vague » de l'écran LED (3 dalles P3 64x64)

![Vue avant](../renders/support_dalles/avant.png)

| Dos (la vague) | Vue éclatée | Dessous (USB + alim) |
|---|---|---|
| ![](../renders/support_dalles/arriere.png) | ![](../renders/support_dalles/eclate.png) | ![](../renders/support_dalles/dessous.png) |

![Coupes du profil](../renders/support_dalles/coupe_profil.png)

Un liseré arrondi de 12 mm entoure l'écran, avec une crête qui ondule doucement sur le dessus. Derrière, un capot en forme de vague cache tout : les dalles, l'ESP32 et son adaptateur, le fusible, les Wago et les nappes. Le bas du capot est plus profond (c'est là que va l'électronique) et sert de pied : l'écran tient debout tout seul.

- Encombrement : **625 × 226 × 95 mm** (L × H × P).
- **17 pièces**, toutes dans le plateau 256 × 256 de la X1C, **sans support** (il ne reste que des ponts de moins de 22 mm).
- Générateur paramétrique : [`cad/support_dalles.py`](../cad/support_dalles.py) (Python + manifold3d, comme le reste du robot). Toutes les cotes sont en haut du fichier.

```
pip install -r cad/requirements.txt
python3 cad/support_dalles.py            # régénère stl/support_dalles/
python3 cad/support_dalles.py --apercu   # + pièces montées pour les rendus
```

## À vérifier avant d'imprimer (cotes supposées)

Je n'ai pas trouvé de plan coté de cette dalle P3-6464-32S. Les fiches de dalles P3 192 × 192 du même type donnent 14,66 mm d'épaisseur sans les aimants. Les positions des trous M3 au dos ne sont données nulle part.

1. **`EP_DALLE = 14.7`** : épaisseur de la dalle, de la face des LED jusqu'au **sommet des plots M3** au dos, sans les aimants. Mesure-la au pied à coulisse. Si c'est différent, change la valeur et relance le script.
2. **Trous M3 au dos** : le support n'en dépend pas. Les barres ont une **fente de ±70 mm** en hauteur et se placent **où tu veux à ±75 mm du centre** de chaque dalle. Il faut juste que les trous de ta dalle tombent dans |y| ≤ 70 mm. Sinon, allonge la fente dans `barre()`.
3. **192,0 mm** de côté par dalle, avec 0,3 mm de jeu autour (`JEU`).
4. Connecteurs au dos (HUB75, VH4) : ils restent libres entre les barres. Les rails n'empiètent que sur les 17 mm du haut et du bas de la dalle, 6 mm derrière son dos.

Les aimants vissés au dos des dalles se dévissent : leur filetage est un M3, on y visse directement les vis des barres.

## Les pièces (`stl/support_dalles/`, déjà orientées)

| Fichier | Qté | Taille d'impression | Remarque |
|---|---|---|---|
| `cadre_1_gauche` / `cadre_3_droite` | 1 + 1 | 217 × 226 × 28 | face des rails sur le plateau, liseré vers le haut |
| `cadre_2_milieu` | 1 | 192 × 226 × 28 | **2 morceaux** (bande haute + bande basse), imprimés ensemble |
| `capot_1_gauche` / `capot_3_droite` | 1 + 1 | 60 × 225 × 209 | debout sur la face de coupe, bout arrondi en haut |
| `capot_2_milieu` | 1 | 67 × 225 × 208 | debout sur une face de coupe |
| `barre_x6` | **6** | 16 × 185 × 6 | 2 par dalle |
| `eclisse_x4` | **4** | 40 × 12 × 4 | relient les segments du cadre |
| `plateau_electronique` | 1 | 136 × 206 × 9 | plaque perforée, trous M3 au pas de 10 mm |

Réglages : PLA, 0,16 mm (0,12 pour le cadre si tu veux un liseré très lisse), 3 parois, 15 % gyroïde. Le cadre a sa face avant sur le dessus : **active le lissage (ironing) sur la surface supérieure** pour ce fichier-là. Les capots tiennent debout : mets une bordure (brim) de 5 mm. Le gros de la matière est dans le cadre, compte en gros 0,8 à 1 kg de PLA en tout (estimation, vérifie dans Bambu Studio).

Les coupes du capot (x = ±104) sont décalées de celles du cadre (x = ±96, aux jonctions des dalles), pour que chaque joint soit couvert par une pièce entière.

## Visserie

| Qté | Article | Où |
|---|---|---|
| 12 | M3 × 12 tête cylindrique | barres → dos des dalles (4 par dalle) |
| 12 | M3 × 12 | rails → bouts des barres (vissés par l'arrière) |
| 12 | M3 × 14 | capot → rails (6 en haut, 6 en bas) |
| 8 | M3 × 10 | éclisses → rails |
| 4 | M3 × 16 | plateau électronique → rails |
| 6 | inserts laiton M3 (Ø 4,2), facultatif | dessous du cadre, pour fixer l'écran sur Claudy ou sur un pied |
| 8 | bouts de filament 1,75 × 15 mm | pions d'alignement dans les faces de coupe du cadre |

Les vis se vissent directement dans le plastique (avant-trous Ø 2,7). Si tu préfères des inserts partout, mets `PERCAGE_VIS = 4.2`.

## Montage

1. **Cadre** : emboîte les 3 segments avec les pions en filament, posés face avant contre la table. Visse les 4 éclisses au dos des rails, à cheval sur les coupes (2 en haut, 2 en bas).
2. **Barres sur les dalles**, à l'établi : dévisse les aimants et visse 2 barres par dalle sur ses plots M3, à travers la fente, verticales, en gardant leurs trous de bout à 86 mm du centre de la dalle.
3. **Dalles dans le cadre** : par l'avant, chaque dalle et ses barres passent dans la fenêtre jusqu'à la butée. Retourne l'écran. Par l'arrière, visse chaque bout de barre à travers la fente du rail (M3 × 12). La fente laisse ±75 mm de réglage en largeur.
4. **Plateau électronique** : visse-le aux rails derrière la dalle du milieu (4 × M3 × 16, sur entretoises intégrées). Monte l'ESP32-S3 + adaptateur Seengreat, le porte-fusible et les Wago avec des entretoises M3 ou des colliers dans la grille. **Tout ce qui est haut (ESP32 sur adaptateur, ~30 mm) va dans la moitié basse** : il y a 45 mm de place en bas, 20 mm au milieu et 14 mm en haut. Oriente l'ESP32 avec ses **prises USB vers le bas**, au-dessus de la fenêtre USB.
5. **Câbles** : nappes HUB75 et câbles VH4 des dalles circulent librement derrière les dalles, entre les barres. L'alim 5 V entre par le **passe-câble Ø 12 sous le capot** (x = +18 mm). Ajoute un serre-câble à l'intérieur.
6. **Capot** : présente les 3 segments et visse-les aux rails, avec 2 vis en haut et 2 en bas par segment (M3 × 14, têtes noyées au fond des puits).

**Accès USB** : la fenêtre de 26 × 26 mm sous le capot du milieu (x de −32 à −6 mm) laisse brancher un câble USB-C sans rien démonter. On ne la voit pas de face.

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
| `USB_X`, `USB_Z`, `ALIM_X` … | | position des ouvertures du dessous |
| `RESOLUTION` | 1.0 | 0,5 = brouillon rapide, 2 = très lisse |

Le script affiche les dimensions de chaque pièce et vérifie qu'elle tient sur le plateau.
