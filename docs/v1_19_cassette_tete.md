# v1.20 (21 déc.) — coque neuve avec INSERTS : plus rien à percer

matt : « on arrête de percer ». **Coque `tete_coque_v1_20_IVOIRE`** = coque v1.18 + **2 logements d'insert M3 (Ø4 × 6,5) déjà imprimés**
au dos des 2 colonnes du servo, colonnes épaissies vers le cou. **Cassette `cassette_servo_tete_v1_20c_GRIS` (`stl/v1_19/`)** : tubes Ø3,4 (vis libre).
Vis : **2 × M3 × 20** dans les inserts. Visage, dos de tête, cou v1.19 et disques : inchangés (vérifié : 0 mm³ avec le visage et le dos).
Auréole (v1.20b) : le ruban se pose sur un rebord le long du flanc avant et glisse PAR L'ARRIÈRE sous 6 doigts verticaux (imprimés debout, sans pont ni support) : plus de colle ni de scotch. Dessin : `renders/v1_19/aureole_ruban_v1_20.png`.
Notice en images : `renders/v1_19/notice_montage_cassette.png`. Les étapes « percer » ci-dessous ne concernent que l'ancienne coque v1.18.

# Claudy v1.19 — cassette du servo de tête (démontable par le dos)

**Pourquoi** : le servo de tête était vissé dans l'axe gauche-droite, au fond de la tête : aucun tournevis n'y allait.
**Maintenant** : le servo se visse sur une cassette **sur la table**, la cassette glisse dans la tête **par le dos** et tient par
**2 vis M3 × 25 vissées depuis l'arrière** (clé Allen 2,5, chemin droit et libre). Pour changer le servo : dos enlevé, 2 vis, on tire.

La **coque de tête v1.18 imprimée et le visage ne changent pas** (rien à couper). Seul le **cou** est réimprimé.

## À imprimer (PLA gris, sans supports, orientation des STL telle quelle)
| Fichier | Quoi |
|---|---|
| `cou_chapeau_v1_19_GRIS.stl` | cou : même pièce que v1.18, l'ancien logement du palonnier est rebouché, une **rainure** (ouverte vers l'arrière) reçoit la languette |
| `cassette_servo_tete_GRIS.stl` (ancienne, rangée dans `stl/anciennes/`) | plaque 8 mm avec fenêtre pour le servo + 2 tubes de vis ; imprimée debout |
| `disque_servo_tete_x4_GRIS.stl` | 4 disques à languette, alésage 4,20 / 4,35 / 4,50 / 4,65 (1 à 4 encoches). Garder celui qui entre **dur** sur l'axe (MF90 Ø4,60 → n° 3 ou 4) |

Vis : 2 × M3 × 25 CHC (coffret), les 2 vis d'origine du servo, la vis du palonnier (M2 × 5 ou × 6) + 1 goutte de super glue.

## Une seule fois : percer les 2 avant-trous
1. Dos de tête enlevé, cassette **vide** posée à sa place (poussée contre les 2 colonnes, à plat sur le fond).
2. Foret **Ø2,5** dans chaque tube de la cassette (les tubes font Ø2,6 = guide) : percer ~12 mm dans le dos de la colonne.
3. Sortir la cassette, **repercer ses 2 tubes à Ø3,5** (la vis doit y passer libre). Optionnel : 1 goutte de colle fluide dans les trous des colonnes.

## Montage (et démontage = l'inverse)
1. **Sur la table** : servo dans la fenêtre (axe côté cou), 2 vis d'origine dans les pattes (tournevis normal).
2. Brancher le servo, appli → **« Tout droit »** : l'axe se met à la position « tête droite » (le réglage actuel reste bon).
   Poser le disque **languette à plat (horizontale)**, vis du palonnier + 1 goutte de colle. Débrancher.
3. Tête sur Claudy, **dos enlevé, tête droite** : glisser la cassette vers l'avant, servo vers la droite de Claudy.
   La languette entre seule dans la rainure du cou (entrée en V).
4. **2 vis M3 × 25** par l'arrière (clé Allen 2,5), serrer juste au contact. Rebrancher, remettre le dos.
5. Vérifier dans l'appli « Tout droit » ; ajuster le zéro tête si besoin. Garder les butées dans ±25°.

Image : `renders/v1_19/montage_cassette_tete.png`. Script : `cad/v1_19_cassette_tete.py [stl] [verif] [rendus]`.

## Vérifié (script + revue d'un agent indépendant)
0 collision au repos, sur tout le trajet de la cassette et jusqu'à ±27,5° d'inclinaison ; outil Ø7 libre jusqu'aux vis,
mandrin de perceuse Ø16 libre dès 26 mm derrière les tubes ; tige du cou pas affaiblie (section ≥ v1.18) ;
corrections de la revue : tubes-guides au lieu d'une douille, jeux de la rainure 0,2 + chanfreins 45°, vis basse remontée,
fenêtre plus juste (0,15), moyeu Ø10, alésage moins profond (vis du palonnier mieux prise).
Cotes du servo = MG90S (F mesuré 18,0) ; MF90 de même taille.
