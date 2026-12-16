# Câblage : l'ESP du corps remplace la PCA9685 (16 déc.)

Dessin : `docs/cablage_esp_corps.png` (avec les contrôles au multimètre avant d'allumer).

La PCA9685 est retirée. Un ESP32 DevKit classique (CH340) dans le socle pilote
directement le cou et les bras, et lit le radar. Il parle au cerveau par ESP-NOW,
sans fil. **Dans le cou ne passent plus que le 5 V et la masse.**

Couleurs Fermerry : rouge 5 V, noir GND, blanc 3,3 V, jaune/vert/bleu signaux.
Servos : marron = GND, rouge = 5 V, orange = signal.

## 1. Fils à RETIRER

| Fil | Entre | Pourquoi |
|---|---|---|
| SDA (orange) | cerveau GPIO 4 ↔ PCA | plus d'I2C |
| SCL (gris) | cerveau GPIO 5 ↔ PCA | plus d'I2C |
| VCC 3,3 V + GND de la PCA | cerveau ↔ PCA | PCA retirée |
| radar TX/RX (blanc, rouge) | radar ↔ cerveau GPIO 10/11 | le radar passe sur l'ESP du corps |
| data LED vers le torse | auréole ↔ ruban du torse | la chaîne LED est coupée en deux |
| 5 fils du 2ᵉ ampli (torse) | tête ↔ torse | on reste en mono (1 ampli, 1 HP dans la tête) |
| câble du servo de la TÊTE vers le socle | tête ↔ PCA | il se branche maintenant dans la tête |

La PCA elle-même : on la sort du socle (garde-la en secours).

## 2. Ce qui reste dans le COU

| Fil | De → vers |
|---|---|
| 5 V (rouge, gros) | Wago 5 V du socle → domino 5 V de la tête |
| GND (noir, gros) | Wago GND du socle → domino GND de la tête |

C'est tout. Le cou peut tourner sans tirer sur des fils de signal.

## 3. Dans la TÊTE

| Élément | Branchement |
|---|---|
| Servo tête S1 orange (signal) | cerveau **GPIO 6** (juste à côté de 5 ; GPIO 4 et 5 du cerveau sont HS) |
| Servo tête S1 rouge / marron | domino 5 V / GND de la tête |
| Ampli MAX98357A | BCLK 15, LRC 16, DIN 17, VIN **5 V** du domino, GND |
| 2 micros INMP441 | SCK 12, WS 13, SD 14, VDD **3V3** du cerveau, L/R : gauche → GND, droit → 3V3 |
| Auréole LED (17) | DIN GPIO 18, 5 V/GND du domino |
| Caméra ESP32-S3-CAM | seulement 5 V + GND (elle parle en Wi-Fi) |
| Yeux + bouche | câble USB-C ×3 sur le 5 V du domino |

Le VL53L5CX va sur la base roulante (SDA 8, SCL 9, 3,3 V), pas sur Claudy.

## 4. Dans le SOCLE : l'ESP du corps

Vu par-dessous, fond ôté : ESP à l'avant, broches vers le bas, USB vers la droite
de Claudy. Wago à gauche, condensateur à droite, XT30 à l'arrière gauche.

### Alimentation

| Fil | De → vers |
|---|---|
| XT30 + (5 V) | → porte-fusible 5 A → interrupteur → Wago 5 V |
| XT30 − (GND) | → Wago GND |
| ESP **VIN** (ou 5V) | ← Wago 5 V (fil rouge) |
| ESP **GND** | ← Wago GND (fil noir) |
| Condensateur 1000 µF | + sur Wago 5 V, − (bande) sur Wago GND |

Si l'ESP ne démarre pas sur VIN : un câble USB coupé (rouge 5 V, noir GND), comme pour le cerveau.

### Servos (signal sur l'ESP, courant sur les Wago)

| Servo | Orange (signal) | Rouge | Marron |
|---|---|---|---|
| Cou S0 (Emax) | **GPIO 25** | Wago 5 V | Wago GND |
| Bras droit S2 | **GPIO 32** | Wago 5 V | Wago GND |
| Bras gauche S3 | **GPIO 33** | Wago 5 V | Wago GND |
| (libres) | GPIO 26, 27, 13, 4, 19 | | |

Le rouge des servos ne va **jamais** sur l'ESP : seulement sur le Wago.

### Radar LD2450 (façade du torse, 4 fils qui descendent au socle)

| Radar | ESP du corps |
|---|---|
| 5V | Wago 5 V |
| GND | Wago GND |
| TX (blanc) | **GPIO 16** |
| RX (rouge) | **GPIO 17** |

Si TX/RX sont inversés, l'ESP s'en rend compte tout seul.

### Ruban LED du torse et du socle

| Fil du ruban | Branchement |
|---|---|
| DIN (data) | ESP du corps **GPIO 23** (fil court) |
| 5 V | Wago 5 V |
| GND | Wago GND |

Réglages dans l'appli (onglet 🧩 Pièces > LED) comme avant : zone 0 = auréole (cerveau, GPIO 18),
zones 1 à 3 = torse et socle (ESP du corps). L'arc du socle v1.18 = 32 LED.

### MPU6050 (GY-521, dans le torse)

| MPU | ESP du corps |
|---|---|
| VCC | **3V3** (la seule chose sur cette broche) |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |
| AD0 | GND |

L'ESP du corps lit le MPU et envoie les mesures au cerveau : l'onglet Équilibre marche comme avant.

## 5. Comment ça marche

- L'ESP du corps rejoint le Wi-Fi « Claudy robot » (base, ou cerveau seul) en
  **192.168.4.215**. LED bleue de la carte : clignote vite = il reçoit le cerveau,
  lentement = Wi-Fi OK sans cerveau, éteinte = pas de Wi-Fi.
- Le cerveau garde tous les réglages (zéros, butées, vitesse, presets, suivi radar).
  Dans la page de test : pastille « Corps OK », bouton « Vérifier le corps ».
- Voies : 0 = cou, 2 = bras droit, 3 = bras gauche (ESP du corps), **8 = tête** (GPIO 6 du cerveau).
  Le cerveau convertit tout seul l'ancienne voie de la tête (1) en 8 au premier démarrage.
- Mise à jour sans câble : appli, Réglages > Mettre à jour une carte > « Corps »
  avec `claudy_corps_0x10000.bin`.
- Si le cerveau se tait, cou et bras gardent leur position.
