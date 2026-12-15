**v1.18 (15 déc.) : réimpression finale.** Bouton « parle-moi » du socle et réserve « bisou » de la tête **supprimés** (les sections v1.10 et suivantes qui en parlent sont historiques). Pièces, couleurs et montage : `docs/v1_18_reimpression_finale.md`, STL dans `stl/v1_18/`.

# Claude, version imprimable v1 (socle fixe)

**v1.13b (10 déc.) : powerCON du socle refaite proprement.** La première version (plan vertical sur une paroi conique) n'était pas d'équerre : en haut, la paroi passait derrière le plan, la collerette ne portait pas partout et un trou de vis tombait dans le vide. Maintenant l'embase est posée **comme le bouton** : son axe suit la pente du socle (11°), donc la collerette est à plat sur la paroi ; lamage de 1,7 mm (juste pour la courbure), plaque de 2,5 mm derrière, **4 trous M3** à 19 × 24 (cotes Neutrik, comme dalle-led-), trou Ø24,2 en goutte cachée sous la collerette. Tournée de 90° (31 de large × 26 de haut) pour que le corps passe au-dessus du fond. Vérifié en 3D : collerette, corps, écrous, PCA, bouton, fond et torse ne se touchent pas. Seul `socle_GRIS` change. Pièce test : `test19_powercon_GRIS` (6 g, le dos du socle autour de l'embase, imprimé à l'envers comme le socle). Vis M3×10 + écrous.

**v1.13 (9 déc.) : toute l'électronique a une vraie fixation.** Revue composant par composant avant d'imprimer le torse. Déjà fixés : yeux et bouche (vissés dans le visage), cerveau (rails de la tête), micros (support de la coque, collés), HP + ampli (clips du dos de tête `tete_dos_BLANC`), servos S0/S1/S2/S3, PCA9685 (berceau du socle), bouton « parle-moi » (socle), rubans LED (chambres), jack 5 V et USB-C (dos du socle), caméra (glissière R1 pour une XIAO ESP32-S3 Sense). Ce qui manquait, ajouté dans **`torse_BLANC`** (seule pièce qui change, +9 g, toujours sans support) :
- **2ᵉ HP** derrière la grille du dos : 2 rails à rainure. Le HP descend par le haut (main par le bas du torse), sa lèvre glisse dans les rainures et se pose au fond, centré sur la grille. Doigts de 1,2 mm devant la lèvre, comme les clips du dos de tête.
- **2ᵉ ampli MAX98357A** à gauche du HP (vu de dos, à x −38) : carte debout dans 2 glissières (fentes 2,0), connecteur 7 broches en haut, bornier en bas. Elle se glisse par le haut.
- **Radar LD2450** (15 × 44) derrière la fenêtre amincie de la façade : 2 glissières ouvertes en bas, butée en haut. La carte se glisse par le bas, antennes vers l'avant, et tient serrée (un point de colle chaude si elle a du jeu).
- L'ancien trou Ø24 du bouton au milieu de la poitrine (v1.3) est refermé : le bouton est sur le socle depuis la v1.10.
- **Tête** : le fond de la coque bloquait l'axe gauche du cou à la pose (défaut depuis la v1.11, invisible dans l'assemblage figé). Fond ouvert sous le palier en U (12,5 × 11,2 mm, côté opposé au servo S1) dans le code. Coque déjà imprimée : découpe ce rectangle au cutter / à la mini-perceuse, depuis le bord de la fente du cou jusque sous le palier.
- Pièces test (debout, telles quelles) : `test16_col_S0_BLANC` (26 g, col + servo S0), `test17_hp2_ampli2_BLANC` (14 g), `test18_radar_BLANC` (5 g).
- **Socle** (`socle_GRIS`) : (remplacé par la v1.13b) le jack 5 V est remplacé par une **embase powerCON** comme le boîtier des dalles (NAC3MPA-1 bleue en entrée, câble NAC3FCA ; découpe Ø24,2 + 4 vis M3 à 19 × 24, collerette 26 × 31), en bas du dos, à gauche vu de dos. Paroi mise à plat (lamage dehors, plaque de 2,5 mm dedans), trou en goutte cachée par la collerette : toujours sans support, imprimé à l'envers. 4 vis M3×10 + écrous. L'USB-C du cerveau garde son passage.

**v1.12d (7 déc.) : retours des tests 11 et 14 de matt.** Test 14b (rails du cerveau) validé tel quel. Test 14a (servo S1) : le servo tenait mais bougeait → il se visse maintenant **en haut et en bas** avec les 2 vis d'origine du MG90S (avant-trou Ø1,8 dans la colonne basse + passage Ø2,4 dans la griffe, qui reste). Test 11 (bord visage/coque) : ça s'emboîtait sans claquer (bossage de 0,5 sur une languette rigide) → chaque clip est maintenant un **doigt souple** (2 fentes de 0,8, doigt de 10 × 8 mm) avec un bossage de 0,7 au bout : entrée en pente douce, retenue à 45°, il claque dans une rainure de la coque et se déclipse au tournevis dans l'encoche. Languette du visage 6 → 8 mm. À réimprimer : `test11a_bord_visage_BLANC` + `test11b_bord_coque_BLANC` (≈ 4,5 g) et `test14a_servo_S1_BLANC`. `tete_coque_BLANC` et `tete_visage_BLANC` changent.

**v1.12c (7 déc.) : logement des micros INMP441.** Carte ronde Ø14 (mesure de matt) : elle glisse **par l'avant** (visage retiré) dans 2 rainures sur l'arrondi du dessus, de chaque côté, jusqu'à la butée. Côté **sans puce** contre la paroi, trou du micro en face du trou Ø2,5, barrette dans l'axe avant-arrière. Une goutte de colle si elle glisse. Pièce test : `stl/tests/test15_micro_BLANC.stl` (3,9 g). Tests de la coque : `test14a_servo_S1_BLANC` (logement de S1) et `test14b_rails_cerveau_BLANC` (rails de la DevKitC). Seule `tete_coque_BLANC` change.


**v1.12b (7 déc.) : bouche vissée comme les yeux.** Le test 12 de l'œil vissé est validé. La bouche flottait dans le visage v1.11 (ses broches gênaient les clips) : elle se visse maintenant aussi. Elle entre **par l'avant** (logement ouvert 55,6 × 32,0 à travers le visage noir), USB-C à droite vu de face, et ses **4 entretoises laiton** se posent sur 4 bras ; **4 vis M2×5** par l'arrière. Entretoises lues sur le plan Waveshare et la photo de matt : entraxe 40,75 × 25,00, à 8,7 mm du bord USB-C du PCB et 3,05 mm de l'autre bord. Trous oblongs (±0,5 mm) pour absorber l'incertitude. Bras à 12,3 mm de la vitre (6,7 + PCB 1,6 + entretoises 4), à 0,3 mm des barrettes.
- Clips de la bouche supprimés. **12 vis M2×5 en tout** (8 yeux + 4 bouche).
- Mêmes supports que les yeux (arborescents, « sur le plateau uniquement ») sous les 4 bras.
- Pièce test : `stl/tests/test13_bouche_vissee_BLANC.stl` (8,6 g, face sur le plateau) **avant** le visage complet. Coupe : `renders/v1_12/bouche_vissee_coupe.png`.
- Pièces qui changent : `tete_visage_BLANC`, `tete_visage_NOIR` (ouverture de la bouche 55,6 × 32,0).

**v1.12 (7 déc.) : yeux vissés (méthode TamaPoke).** Les clips des yeux ne tenaient pas : l'œil est maintenant fixé comme dans le TamaPoke 1.43 que matt a déjà monté sur sa carte. L'œil entre **par l'avant** (fenêtre Ø46,4 à travers la lunette grise et le visage noir), ses **4 entretoises laiton** se posent sur 4 bras du visage, et **4 vis M2×5** par l'arrière (en croix, sans forcer). Cotes reprises du 3MF TamaPoke : trous à ±16,25 / −11,5 (côté USB-C, en bas) et ±15,75 / +11,6, vitre → bout des entretoises 10,18 mm. Vitre à 1,2 mm en retrait dans la lunette (marge si les entretoises varient d'1 mm).
- Plus de clips ni de bague noire pour les yeux (`bague_oeil_*` supprimées). (La bouche est vissée aussi depuis la v1.12b.)
- **Supports** : les 8 bras sont en porte-à-faux au-dessus des fenêtres, comme dans le TamaPoke → dans Bambu Studio, supports **arborescents (auto)**, **« Sur le plateau uniquement »** (ils passent par la fenêtre de l'œil et s'enlèvent par devant). Rien d'autre n'en demande.
- Pièce test : `stl/tests/test12_oeil_visse_BLANC.stl` (7,7 g, un œil, face sur le plateau, mêmes supports). Coupe : `renders/v1_12/oeil_visse_coupe.png`.
- Pièces qui changent : `tete_visage_BLANC`, `tete_visage_NOIR`, `tete_lunettes_GRIS` (ouvertures des yeux Ø46,6).

**v1.11 (6 déc.) : tête plus simple à monter.** Notice en images : `docs/montage_tete.md` (PDF : `cad/notice/montage_tete.pdf`).
- **Visage séparé** : `tete_visage_BLANC` (face avant, yeux, bouche, 22 mm de profondeur) se clipse sur `tete_coque_BLANC` par 6 clips et une languette d'emboîtement. Pour le retirer : tournevis plat dans l'encoche du haut ou du bas. Une erreur sur le visage = on réimprime seulement le visage.
- **Servo S1** : glissé par l'arrière, la patte du bas passe sous une griffe, **une seule vis M2** (patte du haut). Plus de vis de palonnier à serrer à travers le cou.
- **Cou** : la poche du palonnier est ouverte vers le haut, la tête se pose d'aplomb sur le cou. **`cou_GRIS` est à réimprimer.** Une vis **M3×40** par l'arrière ferme le palier gauche (la tête ne peut plus se soulever).
- **Câblage sans fiche dans le visage** : 2 fils soudés par écran (yeux sur les pattes VBUS/GND de l'USB-C, bouche sur ses broches VBUS/GND), tout le 5 V et la masse en étoile sur un domino. Plan : `cad/notice/png/cablage_tete.png`.
- Plateaux : `3mf/Claude_03_visage_3couleurs.3mf` (visage + noir + lunettes) et `3mf/Claude_03b_tete_coque.3mf`. Pièce test : `test11a_bord_visage_BLANC` + `test11b_bord_coque_BLANC` (4,5 g en tout, un clip du haut).

**v1.9e (4 déc.) : bouche, retour au logement qui rentrait.** Les tests 10 et 10b forçaient : le cadre noir fait **55,0 × 31,4** (plan Waveshare ; 31,3 au pied à coulisse), le 29,0 était le PCB. Logement d'origine 55,6 × 32,0 (celui du test 4, qui rentrait), encoche USB-C gardée. 4 clips (x ±16) qui accrochent **le dos du cadre noir** (6,7 mm sous la vitre, rebord de 1,2 autour du PCB) : crochet de 0,4 mm, doigts de 6,9 mm enracinés à 2 mm de la face (flexion 1,5 %, comme les yeux). Pièce test `test10_cadre_bouche_BLANC` (5,7 g, 10 mm de haut). Coupe : `renders/v1_9c/bouche_v1_9e_coupe.png`.
**Câblage de la tête (v1.9e)** : bouche alimentée par ses broches **VBUS** et **GND** (fils 26 AWG soudés sur les longues broches), sans fiche USB-C dans la tête (l'USB-C sert seulement à la programmer, robot débranché) ; yeux en USB-C en bas via le câble USB-C à 3 sorties (prise USB-A coupée, rouge au 5 V, noir à la masse) : leurs fiches descendent à côté de la bouche (place vérifiée) ; cerveau sur 5V/GND.

**v1.9d (4 déc.) : bouche aux cotes du plan Waveshare.** (remplacée par la v1.9e) Le test v1.9c forçait : le boîtier noir fait **55,0 mm** de long (plan officiel ; les 54,1 mesurés étaient le PCB + l'USB-C). Logement 55,6 × 29,6, crochets des clips au dos du PCB (avant → dos du PCB 11,3) avec une rampe d'entrée plus douce. Les barrettes sont à 5,6 mm du bord (rangées Pico écartées de 17,78), loin des crochets. Pièce test : `test10_cadre_bouche_BLANC` régénérée.

**v1.9c (4 déc.) : USB-C de la bouche.** Encoche de 15 mm dans les 2 côtés du cadre de la bouche pour la fiche USB-C et son câble (l'écran 1,9" ne rentrait pas à fond avec la fiche branchée). Logement recalé sur les cotes de matt : 54,1 × 29,0 × 11,3 mm (boîtier + PCB) → 54,7 × 29,6, coins presque vifs. Les crochets des 4 clips tiennent le dos du plastique des barrettes à broches (2,5 mm standard). Si les broches longues du dos dépassent de plus de ~7 mm, celles de la rangée du haut près du milieu touchent la colonne du servo S1 : les raccourcir (elles ne servent pas, la bouche est en USB-C + ESP-NOW). Pièce test : `stl/tests/test10_cadre_bouche_BLANC.stl` (7 g, face visible sur le plateau tel quel). Seule `tete_coque_BLANC` change.

**v1.9b (4 déc.) : chambres de lumière pour le vrai ruban.** Ruban de matt : Tesfish WS2812B 144 LED/m, IP30 (nu, sans gaine), PCB noir, **12 mm de large** (fiche produit ; épaisseur pas encore mesurée, prévue ≤ 0,5 mm de circuit + adhésif et 1,8 mm de LED). Chaque zone a un rail imprimé avec la pièce : le ruban s'y colle par son propre adhésif, glisse sous une lèvre de 0,8 mm sur un bord (fente de 0,8 mm), LED à ~3 mm derrière la paroi amincie de 0,6 mm → lueur continue. Un ruban un peu plus épais rapproche juste les LED de la paroi ; si la fente est trop juste, un coup de cutter sur la lèvre suffit.
Répartition (123 LED sur 144, il en reste 21) :
- **torse** : anneau de **50 LED**, départ et fils au dos (fente de 24 mm) ;
- **socle** : **2 arcs de 14 LED** de part et d'autre du bouton « parle-moi » (v1.10) ;
- **auréole** : **17 LED**, le rail s'arrête au-dessus des colonnes à aimants du dos de tête ;
- **oreilles** : noyau noir ramené à r 16,2 → **14 LED** par oreille (l'ancien noyau r 17 ne laissait pas la place des LED).
- **reste (13 déc.)** : **20 des 21 LED** restantes vont sous la base roulante (4 bouts de 5, néons du dessous). Chaîne à part, pilotée par l'ESP32 de la base, pas par le cerveau : voir `deplacement/docs/base_roulante.md`, section « Néons sous la base ».

Pièces qui changent : `tete_coque_BLANC`, `torse_BLANC`, `socle_GRIS` (avec le bouton v1.10), `oreille_droite/gauche_noyau_NOIR`. `tete_dos_BLANC` ne change pas. Pièce test : `stl/tests/test9_chambre_led_BLANC.stl` (arc de 30 mm de la bande du torse, debout tel quel) → à imprimer quand le ruban arrive, avec 4 LED coupées du ruban. Coupes : `renders/v1_9b/coupes_chambres_led.png`.

**v1.10 (3 déc.) : bouton « parle-moi ».** Bouton d'arcade rouge lumineux à clips au milieu de l'avant du socle (il s'allume quand Claudy écoute). Son axe suit la pente du socle (11°), il regarde vers toi. Lamage plat de 1,2 mm pour que la collerette Ø27,4 se pose à plat malgré la courbure, trou Ø22,8 en goutte tronquée (sans support, pointe cachée sous la collerette), paroi de **2,4 mm** à l'endroit des clips. La bande LED avant devient **2 arcs de 16 LED** de part et d'autre du bouton (32 au lieu de 35/36). La patte aimantée avant du socle disparaît (le fond tient avec les 3 autres aimants ; son 4ᵉ aimant ne sert plus, rien à réimprimer). Pièce test : `stl/tests/test8_bouton_parle_moi_GRIS.stl` (4,5 g, 40 × 21 × 34 mm, à plat sur le plateau tel quel). Seul `socle_GRIS` change (plateau 06).

**v1.8 (2 déc.) : version validée par les tests.** Bague d'œil de **2,4 mm** (celle à 2 encoches), clips du HP, support de l'ampli et berceau de la PCA validés par matt. Pièces qui changent depuis la v1.6 :
- `tete_coque_BLANC` : clips des yeux recalés (plateau 03) ;
- `tete_dos_BLANC` : clips du HP Ø39,9 + support clipsé de l'ampli (plateau 04) ;
- `socle_GRIS` : berceau de la PCA9685 sous le plafond (plateau 06) ;
- `bague_oeil_droite_NOIR` et `bague_oeil_gauche_NOIR` : nouvelles (plateau 07).

**v1.7d** : HP validé par matt (clips parfaits, déjà dans le dos de la tête). Ampli validé (test6). PCA : le connecteur coudé est décalé vers un coin et son plastique arrive au ras du bord, la carte restait posée sur un bec → **becs déplacés côté droit (trous vides), doigts côté connecteur** (`test7_berceau_pca_GRIS` à réimprimer). Œil : la bague de 1,6 laisse du jeu → `test4c_bagues_x3_NOIR` (bagues 2,0 / 2,4 / 2,8 mm, 1 / 2 / 3 encoches) pour choisir l'épaisseur qui plaque l'œil.

**v1.7c** : pièces test réduites au strict nécessaire (anneau autour des clips, bouts du berceau PCA) : test5 3,4 cm³, test4b 5,4 cm³, test6 2,3 cm³, test7 2,9 cm³.

**v1.7b (2 déc.)** : l'œil et le HP tombaient des pièces test, les clips ne touchaient rien. Recalé sur les mesures de matt :
- **Œil** : la vitre fait Ø46 mais le boîtier derrière ne fait que Ø≈43,5 (PCB Ø41,4), et l'épaisseur au bord est de 11,2 mm. Les crochets passaient donc dans le vide. Une **bague noire** (Ø46,4 × Ø42 × 1,6, plateau 07, une par œil) se pose derrière l'œil, et ce sont les 3 clips qui la retiennent. Les crochets sont reculés de 1 mm, avec une rampe d'entrée plus douce. Pièces test : `test4b_clip_oeil_BLANC` + `test4b_bague_oeil_NOIR`.
- **HP** : il fait Ø39,9 et non 43, et sa lèvre (joint noir + bord roulé) fait ≈ 2,5 mm de haut. Les clips sont rapprochés (r 20,15), plus hauts (doigt de 9 mm) et leur crochet avance de 1,2 mm au-dessus de la lèvre. Pièce test : `test5_clips_hp_BLANC`.
- Coupe des 2 clips : `renders/v1_7/coupes_oeil_hp.png`.

**v1.7 (2 déc.)** : supports sans colle ni vis pour les 2 vraies cartes, sur le principe « bascule + clip » : on glisse un bout de la carte sous 2 becs d'angle, on rabat l'autre bout, 2 doigts souples claquent sur les bords. Démontage : écarter un doigt avec un petit tournevis.
- **Ampli MAX98357A (HW-792, 19,2 × 17,8)** : un seul ampli, désormais **clipsé sur le dos de la tête, à droite du HP** (2 fils de 3 cm vers le HP, et le dos se retire avec la carte). Bornier vert côté HP (sous les becs, l'entrée des fils reste libre), connecteur 7 broches vers l'extérieur. **Soude le connecteur avec le plastique côté composants et les grandes broches vers le haut** (pour les câbles Dupont) : dessous, il ne reste que 1,5 mm de picots, la carte est posée à 3 mm. Pièce test : `test6_clip_ampli_BLANC` (10 min).
- **PCA9685 (62,5 × 25,4)** : **suspendue sous le plafond du socle, composants vers le bas**, au-dessus du trou des câbles : en ôtant le fond aimanté, on voit et on branche les 16 sorties servo. Connecteur coudé (GND…V+) à gauche, sous les becs ; bornier vert vers l'arrière (jack 5 V) ; servos vers l'avant. Prévu pour une carte de 62,5 à 63,5 mm. Pièce test : `test7_berceau_pca_GRIS` (20 min). Le socle (plateau 06) et le dos de la tête (plateau 04) changent.

**v1.6 (2 déc.)** : crochets des clips d'yeux et de bouche à appui 45° (plus de dessous plat, que Bambu voyait comme une zone flottante), clips de bouche décalés à x ±20 (loin des colonnes du servo S1), plafond de la glissière caméra à 45°.

**v1.6c** : rainures des oreilles des servos d'épaule resserrées (jeu 0,15) avec 2 nervures écrasables par rainure (contact voulu de 0,2 mm³ dans le contrôle de collisions). Repère de montage : **l'axe du servo doit être au centre du trou rond** ; s'il est décalé, retourne le servo bout pour bout, sinon une oreille tombe à côté de sa colonne.

**Montage d'un servo d'épaule** (voir `renders/v1_6/montage_epaule.png`) : 1. palonnier simple enfoncé dans la fente du moyeu du bras. 2. Dans le torse, tiens le servo axe vers l'extérieur, 5 mm plus haut que sa place. 3. Pousse-le vers la paroi : l'axe entre dans la fente au-dessus du trou. 4. Laisse-le descendre de 5 mm : ses 2 oreilles tombent dans les rainures des 2 colonnes. 5. Dehors, emboîte le bras sur l'axe et serre la vis centrale par le trou du bras. Le bras empêche le servo de remonter : aucune vis sur les oreilles.

Aussi : épaules, encoche en haut des 2 colonnes de chaque servo pour la sortie du câble du MG90S (le câble se replie vers l'intérieur du torse). Haut-parleur passé à Ø43, cosse à souder entre 2 clips. Le torse (plateau 05) et le dos (plateau 04) changent.

**v1.5 (2 déc.)** : plus de colle pour les écrans. Chaque œil est tenu par 3 clips souples (doigts de 1,4 mm, crochet de 0,7 mm derrière le PCB, placés sur les trous de fixation du PCB), avec une encoche en bas pour brancher l'USB-C. La bouche a 4 clips sur ses grands côtés. Le haut-parleur Ø43 (« XLY 4Ω 3W D43 ») du dos de la tête est tenu par 3 clips contre la grille (appui à 45°, collerette de 2 mm prévue ; réglages `HP_D`, `HP_RIM`). Pièce test : `test5_clips_hp_BLANC` (15 min). La coque de la tête (plateau 03) et le dos (plateau 04) changent. Pièce test : `test4_clips_oeil_bouche_BLANC` (remplace test2, plateau 01).

**v1.4 (1ᵉʳ déc. soir)** : le cerveau devient un **ESP32-S3-DevKitC-1 N16R8** couché au fond de la tête, à gauche, retourné (broches vers le haut). Il glisse par l'arrière dans 2 rails à rainure, et ses 2 USB-C sortent par une fenêtre du dos : la tête se teste seule sur la table, alimentée en USB-C. Le cou garde ses 9 fils. Bouche et yeux deviennent des écrans pilotés par ESP-NOW. Seuls la coque de la tête (plateau 03) et le dos (plateau 04) changent ; les pièces déjà imprimées (tests, cou, rouges) restent bonnes.

**v1.3c** : 3MF standard « géométrie seule » (Bambu Studio 2.9 affichait des couches vides avec les métadonnées Bambu). Tu choisis le filament de chaque objet et le préréglage Claudy. Tête : clic droit sur chaque pièce → Filament : coque 4, visage 2, lunettes 1.

**v1.3 (1ᵉʳ déc. nuit)** : emplacements réservés pour les évolutions futures, à imprimer dès maintenant pour ne rien devoir réimprimer plus tard. Rien à acheter, tout reste vide pour l'instant.
- R1 caméra : trou d'objectif Ø8 au centre du front (z 90) dans la coque et le visage, berceau en U pour une petite carte caméra, et **bouchon_camera_NOIR** (plateau 07) pour fermer le trou en attendant.
- R2 micros : 2 trous de micro sur les côtés de la tête (x ±58).
- R3 : 2 aimants cachés sous le dessus du crâne (x ±40), pour accessoires (chapeau, antenne…).
- R4 : 2 petits trous Ø5,2 dans le visage (capteur infrarouge / lumière).
- R5 : paroi intérieure amincie (1,2 mm) en bas de la tête pour faire passer des câbles plus tard.
- R6 : 2 aimants dans le haut du torse (x ±12), pour un badge ou un écran.
- R7 : grille Ø40 + 2 fixations M2 au dos du torse (ventilateur ou haut-parleur).
- R8 : passage de câbles du cou agrandi à Ø9,2 → **réimprime le cou** (plateau 01, ~1 h). Les 3 pièces de test restent valables.

**v1.3b** : les 3MF avaient des sommets non partagés (« soupe de triangles »), ce qui faisait voir à Bambu des régions flottantes : corrigé. 2 vrais petits îlots ajoutés en v1.3 sont supprimés aussi (aimants R6 du torse, patte avant du socle). Contrôle couche par couche à 0,12 mm : aucune région flottante sur les 21 pièces.

**v1.2 (1ᵉʳ déc. soir)** : maillages en haute résolution (facettes < 0,005 mm) et correction des oreilles rouges, dont la paroi flottait au-dessus du disque. Les cotes ne changent pas.

**v1.1** : version revue avant impression. 6 défauts de montage sont corrigés (voir en bas).

Toutes les pièces sortent de `gen_claude.py` (Python + manifold3d). Les STL du dossier `stl/` sont déjà orientés pour l'impression. 18 pièces, toutes étanches, **sans support**.
Visualiseur 3D avec servos et vue éclatée : `../claude_assemblage_3d.html`.

## Réglages Bambu X1C pour un rendu lisse (PLA)
- **Couches** : 0,12 mm (profil « 0.12mm Fine ») pour la tête, le dos, les oreilles et les bras. Pour le torse et le socle : 0,16 mm avec **hauteur de couche variable → Adaptatif**, puis **Lisser**, pour affiner automatiquement l'épaule arrondie.
- **Couture** : « Arrière », avec **couture en biseau (scarf joint)** activée sur les contours.
- **Ordre des parois** : laisse intérieur → extérieur, car les épaules à 45° sont plus propres comme ça.
- **Paroi extérieure** : 60 mm/s, accélération 2 000 mm/s². 3 parois.
- **Remplissage** : 15 % gyroïde (25 % pour le cou et les bras). **Pas d'ironing** : aucune face visible n'est sur le dessus, les belles faces (avant de la tête, dos, dessus des oreilles) sont contre le plateau.
- **Plateau** : PEI lisse (ou Cool Plate) pour un rendu brillant des faces posées dessus, PEI texturé pour un grain mat.
- **Ne pas activer** : « une seule paroi sur le dessus », fuzzy skin. Aucun support.
- Filament mat : il cache encore mieux les lignes de couche si tu en as.

## Fichiers 3MF prêts (dossier `3mf/`, ou `claude_3mf_v1_3.zip`)
Il y a un fichier par plateau, avec les pièces déjà orientées et placées. Ce sont des 3MF standard « géométrie seule » : Bambu pose tout sur le plateau. Attribue le filament de chaque objet (AMS **1 gris, 2 noir, 3 rouge, 4 blanc**) et le préréglage Claudy (voir plus bas).

| Fichier | Contenu | Couche |
|---|---|---|
| Claude_01_tests | 3 pièces de test + cou | 0,16 |
| Claude_02_rouge | 2 oreilles, 2 mains, rivets | 0,12 |
| Claude_03_tete_3couleurs | tête : coque blanche + visage noir + lunettes grises (un seul objet) | 0,12 |
| Claude_04_dos_et_bras | dos de la tête + 2 bras | 0,12 |
| Claude_05_torse | torse (bordure extérieure) | 0,16 |
| Claude_06_socle | socle | 0,16 |
| Claude_07_fond_et_noyaux | fond du socle + 2 noyaux d'oreille noirs + bouchon caméra | 0,16 |

À faire toi-même dans Bambu Studio (2 clics) : activer la **couture en biseau (scarf)**, et pour le torse et le socle, **hauteur de couche variable → Adaptatif**. Ensuite, choisis le profil d'imprimante X1C et ton PLA si le logiciel te le demande. Régénère avec `python3 make_3mf.py`.

## Préréglages Bambu Studio à importer (dossier `reglages_bambu/`)
Trois préréglages « Processus » basés sur les profils X1C officiels : **Claudy 0.12 lisse**, **Claudy 0.12 bras et cou** (remplissage 25 %) et **Claudy 0.16 lisse**. Ils contiennent : 3 parois, gyroïde, couture arrière en biseau (scarf), parois intérieur → extérieur, sans support, sans ironing.
1. Bambu Studio → **Fichier → Importer → Importer des configurations** → sélectionne les 3 fichiers .json.
2. Ouvre un 3MF. S'il demande quoi faire des réglages du projet, garde **tes préréglages actuels**.
3. Dans la liste « Processus » (section Utilisateur), choisis le préréglage du plateau : 0.12 lisse pour 02, 03 et 04 ; 0.16 lisse pour 05, 06 et 07 ; 0.12 bras et cou pour les bras (clic droit sur l'objet) et le cou.
4. Torse et socle : **hauteur de couche variable → Adaptatif → Lisser**.
5. Paroi extérieure : mets 60 mm/s dans Vitesse (pas inclus dans le fichier pour rester compatible avec toutes les versions 2.x).

## Pièces et couleurs
| Pièce | Couleur | Taille (mm) | Note |
|---|---|---|---|
| socle_GRIS | gris | 176 × 176 × 40 | imprimé à l'envers |
| socle_fond_GRIS | gris | Ø170 × 2,4 | imprimé à l'envers (creux des patins vers le haut) |
| torse_BLANC | blanc | 132 × 132 × 147 | |
| cou_GRIS | gris | 47 × 47 × 48 | |
| **tete_coque_BLANC + tete_visage_NOIR + tete_lunettes_GRIS** | multi-couleur | 168 × 132 × 100 | **un seul objet** (voir plus bas) |
| tete_dos_BLANC | blanc | 168 × 132 × 8,8 | |
| oreille_gauche/droite_ROUGE | rouge | Ø41 × 17 | |
| oreille_..._noyau_NOIR | noir | Ø35 × 13 | porte l'anneau de 14 LED (v1.9b) |
| bras_gauche/droit_BLANC | blanc | 62 × 22 × 16 | |
| main_gauche/droite_ROUGE | rouge | 31 × 25 × 7,5 | |
| rivets_x2_ROUGE | rouge | Ø8 × 6 | |

Environ 0,45 kg de PLA en tout, dont environ 60 % blanc.

### Tête en multi-matière (AMS)
Dans Bambu Studio, importe `tete_coque_BLANC.stl`, `tete_visage_NOIR.stl` et `tete_lunettes_GRIS.stl` **en même temps**. Réponds « Oui » à « charger comme un seul objet avec plusieurs pièces ». Ensuite, attribue blanc, noir et gris. Le visage noir remplit le creux de 1,6 mm de la face avant. Sans ça, ce creux serait un surplomb.

## Version simplifiée : rien à acheter en plus
On garde tout ce que tu as commandé. On a juste retiré tout ce qui était en trop : pas d'ESP en plus, pas de 74AHCT125, pas de résistance, pas de condensateur, pas de bornier, pas de plaque à trous. **Les pièces imprimées ne changent pas.**

## Matériel (déjà commandé)
| Qté | Article | Rôle |
|---|---|---|
| 1 | ESP32-S3-DevKitC-1 N16R8 | **cerveau** au fond de la tête : servos (PCA + S1), LED, son, micros, bouton, radar |
| 1 | Écran bouche ESP32-S3-Touch-LCD-1.9 | bouche, reçoit ses ordres par ESP-NOW |
| 2 | Écrans ronds ESP32-S3 AMOLED 1.43 | yeux, ordres reçus sans fil (ESP-NOW) |
| 4 | MG90S (+ leurs vis et palonniers) | cou, tête, 2 bras |
| 1 sur 2 | PCA9685 | les 3 servos du corps s'y branchent ; son bornier vert sert de bornier 5 V |
| 1 sur 2 | MAX98357A + 1 petit HP | voix |
| 2 | Micros INMP441 | écoute |
| 1 | Radar LD2450 (fin décembre) | à brancher plus tard, son câble est fourni |
| 1 m | Ruban WS2812B 144/m (Tesfish IP30, 12 mm) | 123 LED en une seule chaîne (v1.9b) |
| 1 | Bouton d'arcade rouge | |
| 1 | Embase jack (lot) + ton alim 5 V murale | alimentation |
| 24 | Aimants 6×3 (12 paires) | marque une face au feutre pour respecter les pôles |
| 4 + 4 | Inserts M3 + vis M3 | torse ↔ socle (**dis-moi la longueur de tes vis M3** : j'adapte le lamage du socle, qui n'est pas encore imprimé) |
| — | Kit fil 26 AWG, fils Dupont, colle | |

Patins caoutchouc : facultatifs (les creux du fond peuvent rester vides).

## Électronique et câblage
À voir en 3D dans `claude_simulation_cablage.html` (couleurs de fil du kit et longueurs).

- **Alim** : prends ton **alim 5 V murale** sur l'embase jack. Elle limite d'elle-même le courant, donc pas besoin de fusible. Si tu testes avec l'alim 40 A, mets un fusible 5 A ou règle-la au plus bas : sans ça, un court-circuit fait fondre les fils.
- **Bornier** : le bornier vert de la PCA9685 reçoit le 5 V du jack. On en repart vers les rubans LED et vers la tête. Raccords soudés et isolés avec gaine ou scotch.
- **Fils** : tout en 26 AWG du kit. Pour le 5 V et la masse, **double les fils** (2 en parallèle). LED limitées à 2 A dans le programme (FastLED `setMaxPowerInVoltsAndMilliamps(5, 2000)`), ce qui suffit largement.
- **Servos** : S0, S2 et S3 se branchent directement sur la PCA9685, sans soudure. S1 (tête) se branche sur le cerveau DevKitC.
- **LED** : une seule chaîne de 123 (v1.9b : auréole 17, oreilles 14 + 14, torse 50, socle 14 + 14), sans composant. Le cerveau envoie la data par un fil court vers l'auréole. La chaîne passe ensuite par l'oreille droite et l'oreille gauche, descend par le cou vers le torse, puis finit au socle. Chaque LED regénère le signal, donc seul le premier fil compte. WLED n'est pas utile : FastLED tourne dans le programme du cerveau.
- **Bouton « parle-moi »** (v1.10) : 4 cosses, 2 pour l'interrupteur, 2 pour la LED. Interrupteur entre une broche du cerveau (en `INPUT_PULLUP`) et la masse. LED : regarde la tension marquée sur le bouton. En 5 V, essaie d'abord directement sur une broche du cerveau (+) et la masse (−) ; si c'est trop faible, il faudra un petit transistor. En 12 V, il restera éteint ou presque en 5 V. Les fils montent par le trou central du socle, le torse et le cou.
- **Cou** : 10 fils (5 V, masse, 3,3 V, SDA, SCL, data LED, radar ×2, bouton, LED du bouton) dans le trou Ø7,2. Laisse une boucle de 6 cm pour la rotation.
- **PC** : en Wi-Fi, ou avec ton câble USB-C coudé branché sur le cerveau DevKitC par la fenêtre USB du dos de la tête.
- **Cerveau** : la DevKitC a largement assez de broches (micros et ampli en I²S, I²C, LED, radar, bouton, S1). Elle glisse par l'arrière de la tête dans ses rails, composants vers le bas, avant de fermer le dos.

## Ordre de montage
0. **Centre les 4 servos à 90° avant de monter les palonniers.**
1. Inserts M3 dans les 4 bossages du bas du torse (fer à souder, 220 °C).
2. Rubans LED collés à l'intérieur du torse, du socle et de la tête, puis test.
3. Servo de cou S0 : par le trou du haut du torse, dans le tube, 2 vis M2 sur les pattes. Le palonnier double se loge sous le disque du cou ; sa vis se serre par le canal du poteau.
4. Épaules S2/S3, par le bas du torse : tiens le servo **5 mm plus haut** que sa place, pousse-le vers la paroi jusqu'à ce que l'axe sorte dans le creux rond, puis laisse-le descendre dans les 2 rainures. Le moyeu du bras, vissé sur le palonnier, l'empêche ensuite de remonter.
5. Écrans yeux et bouche par l'arrière de la tête : enfonce jusqu'au clic des clips (œil : USB-C en bas, face à l'encoche). Pour démonter, écarte un clip avec un petit tournevis plat.
6. Tête sur le cou : pose le palonnier simple de S1 dans sa poche (face droite du poteau), puis descends la tête d'aplomb. L'axe gauche du poteau entre dans le palier en U.
7. S1 par le dos ouvert : glisse-le à 4 mm à droite de sa place, puis pousse-le vers la gauche pour engager l'axe dans le palonnier. Serre 2 vis M2 dans les colonnes. Ensuite, passe la vis de palonnier d'origine du servo par le trou de l'axe gauche du cou (tournevis fin), et serre-la dans l'axe du servo.
8. Oreilles : noyau noir collé sur le flanc (câble dans le trou central), anneau LED autour, bouchon rouge tenu par les aimants.
9. Torse sur le socle (4 × M3×40 par-dessous), puis le fond aimanté.

## Ordre d'impression
**Soir 1 : les tests (environ 2 h 30 en tout)**, dans `stl_tests/` + le cou :
1. `test3_aimants_inserts_GRIS` (15 min) : un aimant doit entrer en force légère dans le trou de gauche. Le trou de droite fait +0,2. Teste aussi l'insert M3 et les avant-trous M2.
2. `cou_GRIS` (1 h, pièce définitive) : le palonnier double doit entrer dessous, et le simple sur la face droite.
3. `test1_epaule_BLANC` (30 min) : le MG90S doit se poser comme à l'étape 4 du montage, axe dans le creux rond.
4. `test4_clips_oeil_bouche_BLANC` (45 min) : l'œil et la bouche s'enfoncent par l'arrière jusqu'au clic des clips ; l'USB-C de l'œil (en bas) reste accessible par l'encoche.

**Ensuite, si tout va :** socle_fond → socle → torse (le plus long, environ 10 h) → tête 3 couleurs → dos de tête → petites pièces rouges et noires en un seul plateau.
Si un test est trop serré ou trop lâche, dis-le-moi avec la mesure. Sinon, ajuste les cotes en haut de `gen_claude.py` (par exemple `MAG_D, MAG_H` pour les aimants), puis relance `python3 gen_claude.py`.

## Limites de mouvement (firmware)
- Cou ±90°, tête ±25° (±20° si le cou dépasse 30°), bras −120°..+10°
- Environ 240°/s max avec rampe d'accélération. Tous vérifiés sans collision.

## Évolution prévue
Le socle est un module séparé. Plus tard, il pourra être remplacé par une base mobile (2 roues + jupe) qui reprend les mêmes 4 vis M3 et le même passage de câbles.

## Corrections de la v1.1
1. Fond du socle : son bord est maintenant conique comme la paroi du socle. L'ancien disque se coinçait 1,9 mm avant sa place.
2. Fond du socle : les 4 piliers des vis le traversaient. Ils s'arrêtent maintenant au-dessus de lui.
3. Épaules : on ne pouvait pas y loger le servo, car son axe devait traverser la paroi pendant qu'il glissait dans les rainures. Les colonnes sont raccourcies et un chemin de montage est ajouté (étape 4).
4. Cou : l'axe passif n'entrait pas dans le palier de la tête, et la tête pouvait glisser de côté et lâcher le palonnier. L'axe est allongé et le palier vient à 0,3 mm du poteau.
5. Oreilles : elles étaient centrées sur l'arête avant de la tête, à moitié dans le vide. Elles sont maintenant au milieu des flancs, avec leur vrai trou de câble.
6. Détails d'impression : l'arc LED avant du socle est dégagé, le plafond de l'auréole est fait en escalier à 45°, l'axe du cou a une vraie goutte, et le fond s'imprime à l'envers (plus de pont sous les patins).
