# Cerveau : test des servos (tête + bras)

Premier programme du cerveau (ESP32-S3-DevKitC-1 N16R8) : il fait bouger le cou, la tête et les 2 bras.

## Où sont les servos (déjà prévus dans les pièces)

| Servo | Rôle | Emplacement | Branché sur |
|---|---|---|---|
| S0 | cou, tourne gauche/droite (±90°) | debout dans le tube « colonne vertébrale » en haut du torse, axe vers le haut, 2 vis M2 par le haut | PCA9685 voie 0 |
| S1 | tête, oui/non vertical (±25°) | dans la coque de tête v1.12, glissé par l'arrière, 1 vis M2 (voir `docs/montage_tete.md`) | PCA9685 voie 1 (ou GPIO 4 du cerveau : VOIE[1] = -1) |
| S2 | bras droit (−120..+10°) | couché dans l'épaule droite du torse (oreilles dans les rainures) | PCA9685 voie 2 |
| S3 | bras gauche (−120..+10°) | pareil, épaule gauche (monté en miroir) | PCA9685 voie 3 |

La PCA9685 est sous le plafond du socle (composants vers le bas, bornier vert vers l'arrière, côté jack 5 V). Le cerveau est au fond de la tête.

## Câblage

```
Alim 5 V (≥ 3 A) ─ jack du socle ─ bornier vert PCA9685 (V+ / GND)      (alim 40 A : fusible 5 A)

Cerveau (tête)            fils du cou             PCA9685 (socle)
  3V3   ───────────────────────────────────────── VCC
  GND   ───────────────────────────────────────── GND
  GPIO 8 ──────────────────────────────────────── SDA
  GPIO 9 ──────────────────────────────────────── SCL
  5V    ─── 5 V du cou (pas pendant un test sur USB)

Servo S1 (tête) : orange → GPIO 4, rouge → 5 V, marron → GND (domino de la tête)
S0, S2, S3 : prises sur la PCA voies 0, 2, 3, fil marron côté bord (GND)
```

- Masse commune obligatoire : GND de l'alim, de la PCA et du cerveau reliés.
- Le bus I2C (SDA 8, SCL 9) servira aussi au futur VL53L5CX (adresse 0x29, la PCA est en 0x40).
- Câbles de servo trop courts jusqu'au socle : rallonge en fil 26 AWG (3 fils).

## Tester (sur la table, avant le montage)

1. Branche le cerveau au PC par son USB-C **« UART »** (alim 5 V branchée sur la PCA, masse commune, 5V du cerveau non relié).
2. `compiler_arduino_cli.bat COM5` (ton port) : compile, envoie et ouvre le moniteur.
3. Au démarrage, le scan I2C doit afficher `0x40`, puis les servos vont en **position de montage**.
4. Visse les palonniers / bras **dans cette position** : tête droite, cou face avant, bras le long du corps.
5. Tape `d` pour la démo (oui, non, coucou, bras levés), ou appuie sur le bouton **BOOT** de la carte.

Commandes : `m` montage, `d` démo, `0 45` (servo 0 à 45°), `v 120` vitesse °/s, `t 2 5` réglage fin de +5° sur S2 (à recopier dans `REGLAGE[]`), `x` relâche tout, `i` scan I2C.

Un bras qui part dans le mauvais sens : change son `SENS[]` (1 ↔ −1) en haut du programme.
