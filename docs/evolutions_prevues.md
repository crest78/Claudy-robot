> ⚠️ **OBSOLÈTE** (écrit pour la v1.15) : pour la réimpression, suivre `docs/v1_18_reimpression_finale.md`.

# Claudy v1.15 : toutes les évolutions prévues dès la réimpression (13 déc. 2026)

Idée de matt : 90 % est déjà dessiné, donc la réimpression « propre » (dans ~2 semaines, pièces début janvier)
doit déjà avoir la place de tout ce qui viendra. Rien à acheter maintenant.

| Évolution | Où | État |
|---|---|---|
| Caméra ESP32-S3-CAM (OV2640, carte 40 × 27) | tête, objectif dans le trou Ø8 entre les yeux (R1), carte debout derrière (place libre derrière les yeux) | **déjà prévu** (v1.3), place vérifiée (0,6 mm de jeu). Limite : la carte ne peut pas avancer plus près que 12 mm du trou (bossages des yeux) → bords de l'image assombris. Mieux : module OV2640 à **nappe longue (75 mm)** glissé dans la glissière R1, carte derrière. Support collé dessiné à l'arrivée, au pied à coulisse |
| 2ᵉ HP + 2ᵉ ampli MAX98357A | dos du torse, grille R7 + rails du HP + glissière de l'ampli à x −38 | **déjà prévu** (v1.13/v1.14) |
| Radar LD2450 | façade du torse, fenêtre amincie + glissières | **déjà prévu** (v1.14d). Pas de filament métallique/pailleté devant |
| Capteurs tactiles en cuivre | tête : bande amincie à 1,2 mm derrière l'auréole (R5), feuille de cuivre collée dedans | **déjà prévu** (v1.3) |
| Chapeaux NFC aimantés | tête : zone libre 42 × 40 sous le crâne pour le PN532 (R2) + 2 aimants 6×3 dans le crâne (R3) | **déjà prévu** (v1.3). PN532 collé (double face) |
| Récepteur + LED IR (télé) | visage : 2 trous Ø5,2 en bas (R4) | **déjà prévu** (v1.3) |
| MPU6050 (tapotement, penché) | torse, côté droit (x +38) : glissière en miroir de celle de l'ampli, carte couchée (21 mm à l'horizontale, broches en haut), fond à z 86 | **NOUVEAU v1.15** : `torse_v1_15_BLANC.stl` (remplace `torse_v1_14d`) |
| VL53L5CX (anti-chute, obstacles) | base roulante, avant, z 50 : fenêtre 16 × 10 évasée + plaque d'appui plate 30 × 22 (carte collée, 24 mm de haut au plus) | **NOUVEAU base v2.1** : `base_coque_passages_BLANC.stl` |
| Station de recharge | base roulante, dessous à l'avant (x ±40, y 88) : 2 vis M3 à tête bombée = contacts, cosse + écrou dessus | **NOUVEAU base v2.1** |
| LiDAR LD06 | **dans la base**, au centre sous Claudy : fente de vision de 17 mm sur 360° (3 piliers seulement), plateau + disque de Claudy | **NOUVEAU base v2.1** : `base_plateau_GRIS`, `base_disque_GRIS` (Claudy 38 mm plus haut) |
| Batterie LiPo 4S HRB 5200 mAh XT60 (135 × 42 × 35) | **dans la base**, sur le plancher au centre ; SKR + ESP32 + LM2596 sur un pont au-dessus ; trappe arrière aimantée pour la charge (XT60 + équilibrage) | **NOUVEAU base v2.1** : `base_pont_electronique_GRIS`, `base_porte_trappe_GRIS`. Équilibre : basculement 35,8° (côté) / 40,6° (avant), mieux qu'avant |
| **Cou renforcé** (priorité de matt) | tige d'inclinaison 10 × 24 au lieu de 10 × 16 (×1,9 contre les secousses avant/arrière), gousset à 45° au pied, 2 vis M3×40 vissées de haut en bas dans la tige = broches d'acier à travers les couches ; fente du fond de la tête allongée de 4,5 mm par bout (inclinaison ±26°, plus de place pour les câbles) | **NOUVEAU v1.15** : `cou_chapeau_v1_15_GRIS.stl` + `tete_coque_v1_15_BLANC.stl` (le visage ne change pas) |
| Raspberry Pi Zero 2 W (cartographie, plus tard) | base : 4 plots M2,5 sur le plateau derrière le LD06, sous le faisceau, + passage de câble | **réservé** base v2.1 |
| Bus I2C (PCA9685, MPU6050, VL53L5CX…) et fils | cou R8 (15 fils), aimants col R6 | **déjà prévu** |

Toutes les autres pièces ne changent pas : on réimprime les fichiers de `1_ACTUEL` tels quels, dans la couleur choisie
(les suffixes `_BLANC`, `_GRIS` du nom indiquent seulement la couleur d'origine).

## MPU6050 (GY-521)
Carte debout, glissée par le haut du torse ouvert (avant de poser le cou), posée sur le fond des fentes à z 86.
Écart entre les fonds des fentes 16,4 mm pour une carte de 15,6 à 16,0 : un point de colle chaude si elle a du jeu.
Fils : VCC 3,3 V, GND, SDA GPIO 8, SCL GPIO 9 (même bus que la PCA9685, adresse 0x68).

Générer : `cd cad && python3 v1_14_servos.py torse15` (manifold3d 3.2.1).

Détail de la base : dépôt robot-claudy-deplacement, `docs/base_roulante.md` (section v2.1). La remorque reste pour le fun, sans alim.

## Cou v1.15
Imprimer `cou_chapeau_v1_15_GRIS` debout comme avant (sans support), 4 périmètres, 40 % de remplissage. Avant de poser la tête :
visser 2 vis M3×40 par le haut de la tige (avant-trous Ø2,5, têtes noyées dans les lamages) ; elles traversent la jonction
tige/plateau, là où une couche pourrait casser. Côté gauche/droite, la tige reste à 10 mm (palonnier de S1 et axe passif) :
c'est le seul sens où elle reste plus faible. Le chapeau est toujours posé sur son cône (ne pas soulever Claudy par la tête).
Vérifié : aucune collision avec la tête v1.15 de −25° à +25°.

Générer : `python3 v1_14_servos.py cou15` ; la coque de tête : `gen_claude.py` (pièce `tete_coque_BLANC`).
