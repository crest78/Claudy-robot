# Claudy v1.18 : la réimpression finale (fin décembre 2026)

Filament de matt (Bambu PLA Matte) : **Blanc Ivoire** (1 kg), **Gris Nardo** (2 kg), **Charbon** (2 kg), **Rouge foncé** (1 kg).
La couleur est dans le nom de chaque STL (`stl/v1_18/`, copié dans `1_ACTUEL`). Tout s'imprime **sans support**.

| Pièce | Couleur | Remarque |
|---|---|---|
| `tete_coque_v1_18_IVOIRE` | Ivoire | face sur le plateau |
| `tete_visage_v1_18_IVOIRE` + `tete_visage_v1_18_CHARBON` + `tete_lunettes_GRIS` | 3 couleurs | glisser les **3 STL ensemble** dans Bambu Studio → « un seul objet à plusieurs pièces » → face sur le plateau, imprimé d'un coup |
| `tete_dos_v1_18_IVOIRE` | Ivoire | face extérieure sur le plateau |
| `oreille_v1_17_x2_ROUGE` | Rouge | ×2 |
| `torse_v1_18_IVOIRE` | Ivoire | debout |
| `cou_chapeau_v1_18_GRIS` | Gris | debout |
| `socle_v1_18_GRIS`, `socle_fond_GRIS` | Gris | à l'envers |
| `fourchette_xt30_GRIS` | Gris | à plat (tient la prise XT30, v1.18i) |
| `bouchon_epaule_droit_GRIS`, `bouchon_epaule_gauche_GRIS` | Gris | collerette sur le plateau |
| `disque_aimants_x2_GRIS` | Gris | ×2, dents vers le haut |
| `bras_droit_v1_18_IVOIRE`, `bras_gauche_v1_18_IVOIRE` | Ivoire | face plate (aimants) sur le plateau |
| `main_droite/gauche_v1_18_ROUGE`, `rivets_x2_ROUGE` | Rouge | face plate sur le plateau |
| `rondelles_verrou_x3_GRIS` | Gris | 1,8 mm (v1.18i), sous les 3 vis M3×6 du verrou du cou |
| Base roulante (dépôt deplacement, v2.4) | coque **Charbon**, plateau/disque/pont/trappe Gris | |

## Ce qui change (relecture indépendante du 15 déc.)

- **Visage** : celui de `1_ACTUEL` datait d'avant la v1.12d et **ne clipsait pas** dans la coque v1.16c. Le visage v1.18 est à jour (doigts souples) ; l'insert charbon est sans jeu (plus de liseré blanc autour en multicolore).
- **Socle** : bouton « parle-moi » **supprimé** (demande de matt) → bande LED avant d'un seul arc (**32 LED conseillées**, 33 au plus) ; patte aimantée avant coupée à 45° ; chanfrein 0,5 au bord posé sur le plateau.
- **Tête** : réserve du bouton « bisou » **supprimée** ; dos du palier du cou à 45° (il pendait sur 20 mm), prolongé jusqu'au fond de la tête pour que la vis de verrou porte : **vis M3×50** (au lieu de M3×40) ; colonnes à aimants du haut retaillées hors du canal LED de l'auréole ; gousset 45° sous la butée de S1 ; colonnes à aimants du haut en vraie pente ; aimants des chapeaux 0,8 plus profonds (peau ≥ 1,2 : pas de tache à travers l'ivoire).
- **Dos de tête** : chanfrein 0,5 sur le bord posé sur le plateau.
- **Torse** : l'ancienne découpe du bouton coupait le tube du servo de cou (pont de 22 mm dans le vide) → tube entier.
- Vérifié après coup : aucun îlot, tête inclinée de −25° à +25° sans collision, pose de la tête et trajet de S1 sans collision, visage × coque 0 mm³.
- Servos Miuzei MF90 : même gabarit que le MG90S, rien à changer. Les palonniers Emax et les bras fixes ne servent plus (archivés).

## Pas encore fait

- Rien côté pièces (caméra = le nez, v1.18h/i). Le câblage et le firmware sont suivis dans `docs/cablage_esp_corps.md`.

## Générer

```
cd cad
for p in coque visage visage_noir lunettes visage_aligne dos cou socle socle_fond fourchette oreille; do
  python3 v1_18_finale.py $p; done
python3 v1_18_bras.py torse   # + bouchons, disques, bras, mains, rivets : voir la section bras
python3 v1_18_petites_pieces.py   # rondelles du verrou
python3 verif_impression.py ../stl/v1_18/*.stl     # surplombs > 47° et îlots
```

## Retouches du 15 déc. au soir (demandes de matt)

- **Câbles cou → tête par l'ARRIÈRE** : l'ancien passage (devant, 25 × 11) est rebouché ; nouveau passage 17 × 10 derrière la tige du chapeau (`cou_chapeau_v1_18_GRIS`, 2 fiches USB passent) et ouverture 16 × 17 dans le fond de la tête, derrière le palier (bout en pointe à 45°). On ne voit plus les fils de face.
- **Cerveau 3 mm plus profond** : rails prolongés vers l'avant, les USB-C ne touchent plus le dos.
- **Dos de tête** : fenêtre USB supprimée. Le petit trou rond Ø8 en bas reste : il laisse passer un câble USB pour flasher le cerveau sans ouvrir le dos.
- **Torse** : grille, rails et glissière d'ampli du 2ᵉ HP supprimés (Claudy reste en mono).

## Bras v1.18 : épaule à baïonnette + bras aimanté (choix de matt, 15 déc.)

Pièces (`cad/v1_18_bras.py`, une pièce par processus) : `bouchon_epaule_droit_GRIS` + `bouchon_epaule_gauche_GRIS`, `disque_aimants_x2_GRIS` (×2, le même des 2 côtés), `bras_droit/gauche_v1_18_IVOIRE`, `main_droite/gauche_v1_18_ROUGE`, `rivets_x2_ROUGE`. Le torse (`torse_v1_18_IVOIRE`) a un anneau rond à 3 encoches de chaque côté ; plus de fenêtre ni de module à clip.

Montage d'un bras (notice illustrée pas à pas : `docs/notice_bras/notice_montage_bras_v1_18.pdf` / `.png`) :
1. Visser le servo (MF90 / MG90S) dans le bouchon avec ses 2 vis d'origine, câble vers le bas.
2. Passer le câble dans le torse, présenter le bouchon penché de 40° (ergots en face des encoches), l'enfoncer à fond.
3. Tourner de 40° vers l'avant jusqu'au « clac » (la languette tombe dans son creux, les butées arrêtent).
4. Mettre le servo au milieu, poser le palonnier simple dans le disque puis visser le disque sur l'axe (vis centrale d'origine).
5. Coller 3 aimants 6×3 dans le disque et 3 dans le bras (**vérifier qu'ils s'attirent** avant la colle), main et rivet collés.
6. Poser le bras : il se colle et se centre tout seul sur les 3 dents. Si on force, il saute ou se décroche : le servo ne casse plus.

Démonter : enlever le bras (il se tire), appuyer sur la languette avec un tournevis et tourner de 40° en arrière.

À acheter : rien (12 aimants 6×3 de la commande du 19 déc.). Firmware : garder la course à ±80° et relâcher le servo au repos.

Vérifié (`python3 cad/v1_18_bras.py verif`) : entrée et rotation de 40° du bouchon + servo sans collision (seul le cliquet frotte, 1 mm³), bras de −90° à +90° sans toucher le torse, aucune pièce avec support (plafonds ≤ 9 mm en pont). Rendu : `1_ACTUEL/docs/rendus_v1_18/bras_baionnette.png`.

Aussi : trous IR du visage bouchés (à percer Ø5,2 à x ±50 mm, 24 mm du bas, si un jour on installe l'IR), ancienne fente USB du socle bouchée, passage arrière du cou en haricot (≈ 230 mm² : 4 câbles USB-C + les fils), ouverture du fond de tête 22 mm de large.

## Caméra, verrou du cou et conseils (15 déc. soir)

- ~~**Caméra** (`support_camera_GRIS`)~~ (remplacé par la caméra-nez v1.18h) : décoller la caméra OV3660 de sa carte ESP32-S3-CAM (la nappe reste branchée), la glisser par l'arrière dans le fourreau carré, objectif dans le trou du devant, un point de colle. Le support descend par le haut dans la glissière en U derrière le trou de la caméra (entre les yeux) et se pose au fond (vérifié en 3D : il glisse sans toucher). La carte ESP32-S3-CAM se pose derrière, au bout de la nappe (double-face mousse), son USB-C part avec les autres par le cou.
- **Verrou du cou** : une `rondelle` de 1,5 mm sous chaque vis M3×6, puis serrer franchement (sans rondelle la vis bute au fond de la gorge avant de serrer et se dévisse).
- **Soulever Claudy** : par le torse ou sous les bras, **jamais par la tête** (côté droit, la tête pivote sur l'axe du servo S1).
- **Visage ivoire** : les 8 petits bras des yeux sont à plat (déjà imprimés ainsi sans souci par matt) ; si ça pend, supports arborescents « sur le plateau uniquement ».
- **Base roulante** : bordure (brim) de 3 mm au plus (la coque fait 247 mm, le plateau du X1C 256).

## Socle : prise XT30 et rangement des câbles (15 déc., 20 h)

- **Alimentation tout en XT30** (choix de matt) : la powerCON du socle est remplacée par une **XT30U mâle** (Amass, 15 A),
  posée debout dans un fourreau 10,6 × 5,6 à l'arrière, à la même place. On l'enfonce par l'extérieur jusqu'à
  l'épaulement (seules les cosses passent), puis une goutte de colle chaude derrière. Vérifier le boîtier au pied à
  coulisse à réception (prévu ≈ 10,2 × 5,2).
- Même prise pour tout : cordon **XT30 femelle** sur la base roulante (à la place de la powerCON) et cordon XT30 femelle
  sur la Mean Well du bureau. Plus besoin d'adaptateur.
- **Passants pour colliers** : 8 barrettes sous le plafond du socle (couronne r 44, entre piliers, PCA et prise), pour des
  colliers de 3,6 mm max. Les câbles sont rangés en étoile vers le cou, rien ne pend sur le fond.
- Vérifié : prise × PCA, × passants, × fond du socle = 0 ; impression sans support (ponts de 5,6 et 4,5 seulement).

## Socle : ESP du corps à la place de la PCA (15 déc., 21 h)

- PCA abandonnée : son berceau est supprimé (`ESP_CORPS = True` dans gen_claude.py).
- **ESP32 DevKit 30 broches USB-C (CH340)** de matt : carte 51,5 × 28,6, 4 trous d'angle (entraxe ≈ 47,2 × 23,7, lu
  sur photo : **à vérifier au pied à coulisse avant d'imprimer**). Suspendue sous le plafond, à l'avant, hors du trou
  central : composants vers le plafond (entretoises 4,5), broches vers le bas (≈ 25 mm libres pour les Dupont).
- Tenue par **4 tétons fendus à cran** : fond ôté, on pousse la carte vers le haut jusqu'au clic. USB-C vers la droite
  de Claudy, accessible fond ôté pour le premier flash ; ensuite mises à jour par Wi-Fi.
- 2 passants avant supprimés (6 restent). Place libre pour 2 Wago et le condensateur 1000 µF sur les côtés.
- Plan : 1_ACTUEL/docs/rendus_v1_18/socle_esp_corps_plan.png. Vérifié : ESP × socle / fond / XT30 / passants = 0.

## Socle : Wago, interrupteur, fusible (16 déc.)

- **4 WAGO 221-415** (5 entrées, ≈ 31 × 18 × 9,7) : 2 × 5 V à droite, 2 × GND à gauche, dans des logements suspendus
  sous le plafond. Dos du Wago contre le plafond, **leviers vers le bas** (accessibles fond ôté), entrées face au trou
  central avec 15 mm libres. On pousse vers le haut jusqu'au clic (2 crans de 0,5 par Wago).
- **Interrupteur général à bascule KCD1** (découpe 13,2 × 19,2) à l'arrière droit, symétrique de la XT30 ; paroi
  amincie à 1,6 autour pour ses clips. Fusible 5 A et condensateur 1000 µF : colliers sur les 2 passants arrière.
- Passants avant et latéraux supprimés (place prise par l'ESP et les Wago).
- Vérifié : Wago (+ 15 mm devant) × socle / fond / ESP = 0 ; interrupteur × XT30 / ESP / Wago = 0 ; sans support.

## Tête : Wago sur le dos (16 déc.)

- **4 WAGO 221-415** clipsés sur la face intérieure du dos de tête : 2 × 5 V à droite de Claudy, 2 × GND à gauche,
  debout (31 mm en hauteur), leviers vers l'intérieur (on câble dos ouvert), entrées tournées vers le centre (15 mm libres).
  7 fils par polarité (cou, cerveau, ampli, S1, auréole, caméra, câble 3 USB-C) + pont entre les 2 Wago.
- L'**ampli MAX98357A descend sous le HP** (centré, z 30) pour libérer les flancs.
- Vérifié : Wago et ampli × coque / HP / cerveau / S1 = 0 ; dos sans support (seulement les crans de 0,5).
- Plan : 1_ACTUEL/docs/rendus_v1_18/tete_dos_wago_plan.png.

## Vérification finale + intérieur propre (16 déc. après-midi)

Relecture par 2 agents indépendants (robot et base), puis corrections :
- Logements Wago (socle et tête) : crans 0,8 (au lieu de 0,5), entrée en pente de 1,2.
- Tétons de l'ESP du corps : cran Ø ≈ 3,4 (tient même si le trou fait 3,0), entretoise 5,5 (place pour la fiche USB-C).
- **Passants de colliers** (matt : « je veux du clean dedans ») : 4 sur la paroi arrière du torse (faisceau socle → cou,
  z 74 et 96), 4 sur le fond de la tête (x ±22, faisceau du cou vers les écrans et la caméra), en plus de ceux du socle.
  Dessous à 45°, tunnel 4,4 × 2,2 : sans support. Vérifié : rien ne touche S1 (ni son trajet), le cerveau, le MPU, le verrou du cou ;
  inclinaison de la tête toujours ±25°.
- Alim de bureau : capot avec cordon fixe + fiche XT30 femelle (plus de powerCON).

## Carte ESP32-S3-CAM + interrupteur mesuré (16 déc. soir)

- ~~**Carte caméra (67,6 × 28,1)** : 2 rails sous le plafond de la tête (`rails_camb()`, dessous de carte à z 114). La carte se glisse par l'arrière, composants vers le bas, butée à l'avant, petit cran à l'arrière qui la retient. Vérifié : 0 contact avec les yeux, le support caméra et la coque (13,8 mm libres au-dessus, 9 mm dessous) ; trajet d'insertion libre.~~ (remplacé par v1.18h ci-dessous)
- **Support caméra** : 2e fente de nappe vers le haut (vers la carte).
- **Interrupteur** : mesuré par matt 11,4 × 18,27 avec 2 clips → découpe socle 11,7 × 18,6 (paroi 1,6 pour les clips).
- **Wago 5 voies PCT** : 3 voies = 18,7 × 17,9 × 9,7 (fiche du kit) → 5 voies ≈ 31 × 17,9 × 9,7. Logements socle + dos de tête : épaisseur 9,8 → 10,2 (0,5 de jeu pour passer derrière les crans), longueur 31,6, profondeur 18,4. Revérifié : 0 contact.

## v1.18h : caméra = le NEZ (16 déc. soir, matt : « je commande plus rien »)

La nappe de l'OV3660 fait ~1 cm : impossible de la mener jusqu'à une carte sous le plafond. La caméra est donc **collée sur le capot métal du module ESP** (montage d'origine de la carte) et la carte ESP32-S3-CAM est **debout juste derrière le visage, entre les yeux** :
- module + caméra **en bas** → l'objectif sort par un trou Ø10 au milieu, sous les yeux : **le nez** (z 69) ; USB-C en haut ; broches au dos (5 V / GND au bout USB, en haut, vers les Wago).
- tenue sans colle : 2 fentes en haut (coins côté USB, libres), 2 appuis + 1 butée arrière en bas, 1 butée avant sur le capot du module.
- montage : pousser le haut dans les fentes (6 mm de course), rentrer le bas par-dessus la butée arrière, laisser descendre. Coller la caméra sur le capot en la centrant sur le trou (carte en place, visage posé).
- bossages des yeux arasés à |x| < 14,85 (vis des yeux à |x| ≈ 21, intactes) ; ancienne glissière caméra entre les yeux, rails sous le plafond et `support_camera_GRIS` supprimés.
- Vérifié : 0 contact avec yeux (+ vis), cerveau, S1, HP, dos, Wago ; montage (levée 6 + recul du bas) libre ; tout dans la pièce visage (y < 22).
- Plan : 1_ACTUEL/docs/rendus_v1_18/camera_nez_plan.png. À flasher AVANT montage (USB-C inaccessible ensuite → mises à jour par Wi-Fi).

## v1.18i : corrections après la revue indépendante de toute la logique (16 déc. soir)

2 agents (mécanique, électrique) ont relu tout Claudy. Corrigé côté pièces :
- **Verrou du cou** : la M3×6 sur rondelle de 1,5 touchait le fond de la gorge (bout à r 23,5 = fond) → **rondelles de 1,8** (0,3 de jeu).
- **Prise XT30** : plus de colle chaude. Elle entre **par l'intérieur** et bute contre une **lèvre avant** de 1 mm (ouverture 9,2 × 4,2 : la fiche femelle passe, le boîtier mâle non). Derrière elle, la **`fourchette_xt30_GRIS`** glisse de bas en haut dans une fente du bossage (les cosses passent dans sa fente) ; le fond aimanté la tient en place. Souder les fils AVANT de mettre la prise.
- **ESP du corps** : les 4 tétons fendus (moitiés de 0,75 mm, entraxe lu sur photo) sont remplacés par un **berceau à clip** comme la PCA : 2 becs sous les coins côté antenne, butée aux coins côté USB (la fiche passe entre), 2 doigts souples au milieu des grands côtés. Ne dépend plus des trous. On clipse par-dessous, fond ôté.
- **Caméra-nez** : logement en U (ouvert en haut) qui centre la caméra sur le trou ; la caméra est coincée entre le visage et le capot du module (sert aussi de butée avant) → **plus de colle** (un bout de double-face si elle a du jeu).
- **Chapeau du cou** : surfaces confondues corrigées (52 arêtes non manifold → 1) ; le plafond plat de l'ancien passage reste (pont de 11 mm, imprimable ; un toit à 45° touchait le servo du cou).
- **Base v2.4** : la vis du pilier creux avait sa tête CHC (pas de vis fraisée dans le coffret) sous la paroi du socle → insert décalé de 7 mm, tête hors du socle.

À savoir (montage, fiabilité) :
- **Soulever Claudy par la tête** : OK au bureau, **S1 alimenté** (sinon le corps fait balancier sur S1). Sur la base, le socle ne tient que par 3 aimants → soulever par le corps, ou visser les M3×50 prévues.
- **Fils fins dans les Wago** (fils de servo ≈ 0,1 mm² < 0,2 mini) : dénuder 20 mm, replier en double, tirer pour vérifier, collier sur un passant juste avant.
- **Dos de tête** : ~17 fils vers la coque → laisser une boucle de 5 cm tenue par un collier côté coque (pas de fil pincé à la fermeture).
- **Visserie** : tout est en M3 CHC du coffret (6 à 40) + écrous + inserts ; vérifier aussi 12 × M2×5 (yeux, bouche) et 2 × M2×6 autotaraudeuses (palonnier de S1).
- Le câblage (polarité XT30 au multimètre, limite de courant des LED, démarrage doux des servos, ordre des rubans) est suivi dans le fil de l'ESP du corps.

## v1.18k : logement caméra recalé sur la vraie carte (19 déc.)

Carte de matt : **GOOUUU ESP32-S3-CAM V1.5** (OV3660 collée sur le module, 2 USB-C OTG + TTL, barrettes soudées).
Mesures de matt : circuit **62,7** (le logement supposait 67,6), **67,7 hors tout**, ≈ 19 d'épaisseur avec les broches.
Sur sa photo : l'antenne du module dépasse de ~4,4 sous le circuit, l'objectif est à ~12 mm du bord côté antenne et ~1,2 mm hors axe.

- Carte remontée (bas du circuit z 57, haut 119,7) et décalée de 1,2 mm en x → l'objectif reste au centre du nez.
- Socle de la butée arrière (devant, là où pend l'antenne) supprimé : appuis d'angle prolongés vers le bas + pont **derrière** le plan du circuit qui porte la butée (hauteur 2,5).
- Course de montage 6 → **8 mm** (fentes du haut creusées pour 9) : il faut lever la carte ~8 mm pour que l'antenne passe par-dessus la butée.
- Logement en U de la caméra élargi : ±0,7 mm de jeu en x, 1,2 mm sous la caméra (elle ne porte pas, c'est la carte qui pose sur les appuis).
- Vérifié : carte + module + antenne + caméra + broches × visage ivoire / insert charbon / yeux = 0, en place, levée de 0 à 8 mm et pendant le recul du bas. Surplombs ≈ comme avant, 0 îlot.
- Seul `tete_visage_v1_18_IVOIRE` change (charbon, lunettes, coque, dos identiques).

## v1.18l : berceau de l'ESP du corps à la vraie taille (19 déc.)

ESP32 DevKit CH340 mesuré par matt : **53,40 × 28,78** (le berceau supposait 51,5 × 28,6, lu sur photo). Berceau recalé sur 53,8 × 28,9 (marge pour le pied à coulisse). Vérifié : ESP × fond / Wago / XT30 / interrupteur = 0 ; surplombs identiques, 0 îlot. Seul `socle_v1_18_GRIS` change.
