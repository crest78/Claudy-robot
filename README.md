# Claudy, robot de bureau imprimé en 3D

![Claudy de face](renders/v1_3/v13_face.png)

Claudy est un petit robot de bureau expressif, entièrement imprimé en 3D sur une Bambu X1C, sans aucun support. Il a deux yeux ronds AMOLED, une bouche-écran, un cerveau ESP32-S3 caché dans la tête, une auréole et des oreilles lumineuses, une tête et des bras motorisés, et il posera bientôt la voix sur tout ça (accent bruxellois garanti).

- **Base roulante (13 décembre 2026, sous-module `deplacement/`)** : moteurs de matt = 2 × Creality 42-34 (600 mA), coque compacte Ø228 avec ailes élargies, jantes « mesh » bicolores à gros voile (centre blanc, voile gris) et pneus TPU étirés, voie **179 mm**. Les **20 LED restantes du ruban des oreilles** deviennent des néons sous la base, pilotés par l'ESP32 de la base (GPIO 4), chaîne séparée de celle du cerveau. Détails : `deplacement/docs/base_roulante.md`.
- **v1.9b (4 décembre 2026)** : chambres de lumière recalées sur le vrai ruban LED (Tesfish 12 mm) : auréole, oreilles, torse et socle (voir `docs/LISEZMOI_impression.md`).
- **v1.18 (15 décembre 2026)** : réimpression finale en PLA mat (ivoire, gris Nardo, charbon, rouge foncé), sans bouton ni réserve « bisou », zéro support (voir `docs/v1_18_reimpression_finale.md`, `stl/v1_18/`).
- **v1.10 (3 décembre 2026)** : bouton d'arcade « parle-moi » au milieu de l'avant du socle (voir `docs/LISEZMOI_impression.md`).
- **Version actuelle des pièces : v1.5** (2 décembre 2026), socle fixe. Nouveau : yeux, bouche et haut-parleur tenus par des clips souples, sans colle (3 clips par œil, 4 pour la bouche, 3 pour le HP), et encoche pour l'USB-C des yeux. v1.4 : cerveau ESP32-S3-DevKitC-1 dans la tête, USB-C au dos.
- **Feuille de route sur 12 mois** (une évolution par mois, de décembre 2026 à novembre 2027) : <https://claude.ai/artifact/WJkJNurwRy4Et1kgkzJYDJ>
- Notice d'impression et de montage complète : [docs/LISEZMOI_impression.md](docs/LISEZMOI_impression.md)
- Écran LED 192x64 (3 dalles) : firmware et support imprimé « creux de vague » dans le dépôt [crest78/dalle-led-](https://github.com/crest78/dalle-led-), rattaché ici en sous-module `panneau/` (voir [docs/depots.md](docs/depots.md))
- **Voix** : Claudy parle tout seul, en direct avec Gemini Live ou Grok (modes 😇 ange / 😈 démon), dépôt [crest78/claudy-voix](https://github.com/crest78/claudy-voix), rattaché ici en sous-module `voix/`
- Déplacement (base roulante, SKR Mini E3 sous Marlin, 2 NEMA 17, ESP32 de la base) : dépôt [crest78/robot-claudy-deplacement](https://github.com/crest78/robot-claudy-deplacement), rattaché ici en sous-module `deplacement/`

| Face | Dos | Vue éclatée |
|---|---|---|
| ![](renders/v1_3/v13_face.png) | ![](renders/v1_4/v14_dos_usb.png) | ![](renders/v1_3/assemblage_eclate.png) |

## Contenu du dépôt

| Dossier | Contenu |
|---|---|
| `cad/` | Générateur Python des pièces (`gen_claude.py`), pièces de test, export 3MF, scripts des visualiseurs, modèle d'assemblage `.glb` |
| `stl/` | Les 18 pièces v1.4, déjà orientées pour l'impression (`stl/tests/` : 3 pièces de test) |
| `3mf/` | 7 plateaux prêts à imprimer, en 3MF standard « géométrie seule » (filaments et préréglages à choisir dans Bambu Studio) |
| `docs/` | Notice détaillée, préréglages Bambu (`reglages_bambu/`), simulation 3D du câblage, visualiseur d'assemblage, concept 3D |
| `renders/` | Rendus de la v1.4 (`v1_4/`), de la v1.3 (`v1_3/`) et rendus du concept (`concept/`) |
| `firmware/` | Yeux, bouche, télécommande M5Stick et messages ESP-NOW communs (`commun/`). Le panneau LED est dans [dalle-led-](https://github.com/crest78/dalle-led-), la voix du cerveau dans [claudy-voix](https://github.com/crest78/claudy-voix) (`voix/`) |

### Pages 3D à ouvrir dans le navigateur

Télécharge le fichier puis ouvre-le en local (GitHub n'affiche pas les pages HTML).

- [docs/claude_simulation_cablage.html](docs/claude_simulation_cablage.html) : électronique et câblage en 3D, couleurs de fil et longueurs.
- [docs/claude_assemblage_3d.html](docs/claude_assemblage_3d.html) : assemblage avec servos animés et vue éclatée.
- [docs/claude_robot.html](docs/claude_robot.html) : le concept d'origine en 3D.

## Matériel

Tout est déjà commandé, rien d'autre à acheter pour la v1.

| Qté | Article | Rôle |
|---|---|---|
| 1 | ESP32-S3-DevKitC-1 N16R8 | **cerveau** au fond de la tête, USB-C au dos |
| 1 | ESP32-S3-Touch-LCD-1.9 | bouche, ordres reçus sans fil (ESP-NOW) |
| 2 | ESP32-S3 AMOLED 1.43 rond | yeux, ordres reçus sans fil (ESP-NOW) |
| 4 | Servos MG90S | cou, tête, 2 bras |
| 1 | PCA9685 | pilote les 3 servos du corps, son bornier sert de bornier 5 V |
| 1 | MAX98357A + petit haut-parleur | voix |
| 2 | Micros INMP441 | écoute |
| 1 | Radar LD2450 (fin décembre) | détection de présence |
| 1 m | Ruban WS2812B 144 LED/m | 142 LED en une seule chaîne |
| 1 | Bouton d'arcade rouge | |
| 1 | Embase jack + alim murale 5 V | alimentation |
| 24 | Aimants 6 × 3 mm | oreilles, fond du socle, accessoires |
| 4 + 4 | Inserts M3 + vis M3 × 40 | torse ↔ socle |
| — | Fil 26 AWG (kit 6 couleurs), fils Dupont, colle | |

Environ 0,45 kg de PLA, dont 60 % de blanc. Couleurs : corps et tête blancs, visage noir, socle, cou et lunettes gris, oreilles et mains rouges.

## Impression

Imprimante : Bambu X1C, AMS **1 gris, 2 noir, 3 rouge, 4 blanc**. Aucune pièce ne demande de support.

**Soir 1, les tests (environ 2 h 30)** avec `3mf/Claude_01_tests.3mf` :
1. `test3_aimants_inserts_GRIS` (15 min) : aimants, insert M3, avant-trous M2.
2. `cou_GRIS` (1 h, pièce définitive) : les palonniers doivent entrer.
3. `test1_epaule_BLANC` (30 min) : le MG90S doit se loger dans l'épaule ; v1.6 : encoche en haut des 2 colonnes pour la sortie du câble (servo posable dans les 2 sens).
4. `test4_clips_oeil_bouche_BLANC` (45 min) : l'œil et la bouche s'enfoncent par l'arrière jusqu'au clic des clips ; l'USB-C de l'œil (en bas) reste accessible par l'encoche.
5. `test5_clips_hp_BLANC` (15 min) : le haut-parleur Ø43 se clipse contre la grille (3 clips), cosse à souder placée entre 2 clips. Réglages `HP_D` et `HP_RIM` dans `cad/gen_claude.py`.
4b. `test4b_clip_oeil_BLANC` (15 min, v1.7b) : un seul œil, doigts plus souples pour une insertion plus douce.
6. `test6_clip_ampli_BLANC` (10 min, v1.7) : l'ampli MAX98357A bascule sous 2 becs puis claque dans 2 doigts (connecteur soudé broches vers le haut).
7. `test7_berceau_pca_GRIS` (20 min, v1.7) : même principe pour la PCA9685, composants vers le bas (posée telle qu'elle sera sous le plafond du socle).

**Ensuite, si tout va :**

| Ordre | Plateau | Contenu | Couche |
|---|---|---|---|
| 1 | `Claude_07_fond_et_noyaux` | fond du socle, 2 noyaux d'oreille, bouchon caméra | 0,16 |
| 2 | `Claude_06_socle` | socle | 0,16 |
| 3 | `Claude_05_torse` | torse (le plus long, environ 10 h) | 0,16 |
| 4 | `Claude_03_tete_3couleurs` | tête : coque blanche + visage noir + lunettes grises | 0,12 |
| 5 | `Claude_04_dos_et_bras` | dos de la tête + 2 bras | 0,12 |
| 6 | `Claude_02_rouge` | 2 oreilles, 2 mains, rivets | 0,12 |

## Réglages Bambu Studio

Trois préréglages « Processus » sont dans [docs/reglages_bambu/](docs/reglages_bambu/) : **Claudy 0.12 lisse**, **Claudy 0.12 bras et cou** (remplissage 25 %) et **Claudy 0.16 lisse**.

1. Bambu Studio → **Fichier → Importer → Importer des configurations** → choisis les 3 fichiers `.json`.
2. Ouvre un 3MF et garde **tes préréglages actuels** si on te le demande.
3. Choisis 0.12 lisse pour les plateaux 02, 03 et 04 ; 0.16 lisse pour 05, 06 et 07 ; 0.12 bras et cou pour les bras et le cou.
4. Torse et socle : **hauteur de couche variable → Adaptatif → Lisser**.
5. Paroi extérieure à 60 mm/s.

Résumé : 3 parois, gyroïde 15 %, couture arrière en biseau (scarf), parois intérieur → extérieur, sans support, sans ironing, plateau PEI lisse pour un rendu brillant.

## Câblage

À voir en 3D dans [docs/claude_simulation_cablage.html](docs/claude_simulation_cablage.html).

- **Alim** : alim murale 5 V sur l'embase jack, vers le bornier vert de la PCA9685. Avec l'alim 40 A, toujours un fusible 5 A.
- **Fils** : 26 AWG partout, 5 V et masse doublés (2 fils en parallèle).
- **Servos** : cou S0 et bras S2/S3 sur la PCA9685 ; tête S1 directement sur le cerveau.
- **LED** : une seule chaîne de 142 LED, data directe depuis le cerveau, puis auréole → oreille droite → oreille gauche → cou → torse → socle. Courant limité à 2 A dans le programme.
- **Cou** : 9 fils (5 V, masse, 3,3 V, SDA, SCL, data LED, radar × 2, bouton), boucle de 6 cm pour la rotation. Le passage fait Ø9,2 en v1.3 pour les futurs fils.
- **Cerveau** : ESP32-S3-DevKitC-1 couché au fond de la tête dans 2 rails, broches vers le haut ; ses 2 USB-C sortent par une fenêtre du dos. Il gère PCA9685, S1, LED, micros, ampli, bouton et radar.
- **Yeux et bouche** : écrans qui reçoivent leurs ordres du cerveau par ESP-NOW, alimentés en 5 V seulement.

![Cerveau dans la tête](renders/v1_4/v14_cerveau_tete.png)

![Simulation du câblage](renders/v1_3/simulation_cablage_face.png)

## Régénérer les pièces

```bash
cd cad
pip install -r requirements.txt
python3 gen_claude.py        # stl/*.stl + assemblage_claude.glb + rapport_pieces.json
python3 tests_impression.py  # stl/tests/*.stl
python3 make_3mf.py          # 3mf/*.3mf
python3 build_sim.py         # docs/claude_simulation_cablage.html
python3 build_viewer.py      # docs/claude_assemblage_3d.html
python3 check_overhangs.py   # contrôle des surplombs
```

Les cotes réglables (aimants `MAG_D`, `MAG_H`, etc.) sont en haut de `gen_claude.py`.

## Emplacements réservés pour la suite (v1.3)

Tout est déjà dans les pièces, pour ne rien réimprimer plus tard : trou de caméra au front avec bouchon, 2 trous de micro, 2 aimants sur le crâne pour les accessoires, 2 trous infrarouges dans le visage, zone amincie pour le toucher, 2 aimants dans le haut du torse, grille Ø40 au dos pour un 2ᵉ haut-parleur, passage du cou agrandi. Le socle est un module séparé qui pourra devenir une base à 2 roues.

Le détail mois par mois est dans la [feuille de route](https://claude.ai/artifact/WJkJNurwRy4Et1kgkzJYDJ).
