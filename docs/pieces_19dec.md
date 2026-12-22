> ⚠ **Document en partie DÉPASSÉ (16 déc.)** : PCA, 2ᵉ ampli, radar et MPU sur le cerveau ont changé.
> Le câblage à jour est dans `cablage_esp_corps.md` + `cablage_socle_numerote.png`.
> Servo de la tête : GPIO 6 du cerveau (4 et 5 HS). Ruban du torse/socle : ESP du corps GPIO 23.

# Pièces du 19 décembre : câblage et test pas à pas

**Rien de ceci n'a pu être testé** : les pièces ne sont pas encore arrivées. Les programmes compilent et l'onglet 🧩 Pièces de l'appli a été vérifié dans un navigateur avec de fausses mesures. Le vrai test se fait à l'arrivée des pièces, une pièce à la fois, dans l'ordre ci-dessous.

## Ce qu'il faut flasher

| Carte | Fichier (dans `1_ACTUEL/firmwares/`) | Adresse |
|---|---|---|
| Cerveau | `claudy_test_web/claudy_test_web_pieces_0x10000.bin` | **0x10000** (garde réglages + Wi-Fi) |
| Base roulante | `base_roulante/claudy_base_pieces_0x10000.bin` | **0x10000** |
| Caméra (neuve) | `camera/claudy_camera_COMPLET_0x0.bin` | **0x0** (carte neuve : tout) |

Flasher sans rien brancher de nouveau d'abord : tout doit marcher comme avant (moteurs, radar, visage). Les pièces absentes sont juste marquées « absent ».

## Câblage

Couleurs Fermerry habituelles : rouge 5 V, noir GND, blanc 3,3 V, jaune horloge, vert LRC/WS, bleu données.

### Cerveau (ESP32-S3-DevKitC-1 de la tête)

| Pièce | Fil | Broche du cerveau |
|---|---|---|
| 2 × MAX98357A (tête + torse, en parallèle) | BCLK | GPIO 15 |
| | LRC | GPIO 16 |
| | DIN | GPIO 17 |
| | VIN | **5 V** du domino (pas le 3,3 V) |
| | GND | GND |
| | GAIN, SD | rien (9 dB, mono) |
| Micros INMP441 (déjà là) | SCK / WS / SD | GPIO 12 / 13 / 14, VDD 3,3 V, L/R gauche → GND, droit → 3,3 V |
| Ruban LED (95 LED) | DIN | GPIO 18, fil court vers l'auréole |
| | 5 V / GND | tronc 5 V (Wago), **pas** le cerveau ; GND commun |
| MPU6050 GY-521 (torse) | SDA / SCL | GPIO 4 / GPIO 5, sur les mêmes fils que la PCA |
| | VCC / GND | 3,3 V / GND (AD0 au GND ou en l'air = 0x68) |
| PCA9685 de secours | | même place que l'actuelle (SDA 4, SCL 5, 0x40) |

Ordre de la chaîne LED : auréole 17 → torse 50 → socle gauche 14 → socle droit 14 (modifiable dans l'appli).

**Broches libres du cerveau** (à vérifier sur ta carte) : 1, 2, 21, 39, 40, 41, 42, 47. À éviter : 0, 3, 45, 46 (démarrage), 19/20 (USB), 26 à 37 (mémoire), 43/44 (port série), 8/9 (suspectes), 38 ou 48 (LED RGB de la carte selon la version).

### Base roulante (ESP32-S3)

| Pièce | Fil | Broche de l'ESP32 de la base |
|---|---|---|
| VL53L5CX SparkFun (Qwiic) | bleu SDA | GPIO 8 |
| | jaune SCL | GPIO 9 |
| | rouge 3V3 | **3,3 V** |
| | noir GND | GND |

Broches libres de la base : 1, 2, 5, 6, 7, 10 à 16, 21, 39 à 42, 47.

### Caméra ESP32-S3-CAM

Aucun fil vers le cerveau : elle parle en Wi-Fi. Juste du 5 V (son USB-C, ou 5 V + GND du tronc). La nappe OV2640 bien enfoncée, verrou fermé.

### Servos MF90

Comme les MG90S : cou voie 0, tête voie 1, bras droit voie 2, bras gauche voie 3. **Avant de brancher un servo** : bip entre rouge et marron. S'il bipe, il est en court-circuit : ne pas le brancher (c'est ce qui a grillé la 1re PCA).

## Test pas à pas

Chaque étape : brancher **alimentation coupée**, rallumer, ouvrir l'appli (Wi-Fi « Claudy robot »), onglet 🧩 **Pièces**.

1. **Flash** : cerveau et base flashés, rien de nouveau branché. Moteurs, radar, visage marchent comme avant. Onglet Pièces : Son « Prêt », MPU « absent », c'est normal.
2. **Son** : brancher les 2 MAX98357A. Volume 20 %, puis 🔔 Bip. Ensuite 🎵 Gamme et « Grave → aigu » (note où ça grésille). Rien ? VIN bien en 5 V, GND, puis inverser BCLK/LRC. Monter le volume petit à petit.
3. **Micros** : « Écouter », taper dans les mains : les deux barres bougent. Une seule bouge : L/R du micro muet.
4. **LED** : alim 5 V branchée. Luminosité 10 %. Chaque zone a une couleur. Si les zones sont décalées : « Trouver les LED », avancer la LED verte, noter où commence chaque zone, corriger les chiffres, **Enregistrer**.
5. **MPU6050** : brancher sur SDA 4 / SCL 5. L'appli (Équilibre) montre la bulle. Claudy droit → « zéro ici ». Pencher Claudy : la bulle suit. Les servos doivent toujours répondre (même bus I2C).
6. **Servos MF90** : un à la fois. Test du bip d'abord. Page /test, « Voie libre » voie 4 à 1500 µs : le servo va au milieu, poser le palonnier droit. Puis le monter, et dans Moteurs → « Régler les moteurs » : zéro, butées, Enregistrer.
7. **VL53L5CX** : brancher sur la base (3,3 V !). Obstacles : la grille se remplit en ~3 s. Main devant le capteur : le carré du milieu devient rouge. Puis « Frein auto » à 20 cm, avancer doucement vers un mur : la base s'arrête, reculer marche toujours.
8. **Caméra** : flasher le bin complet à 0x0. Elle se met sur « Claudy robot » en 192.168.100.201 : onglet Caméra, l'image arrive (lente, c'est voulu). Image à l'envers : bouton Retourner dans ses réglages.
9. **Claude voit** : la caméra a besoin d'Internet. Dans ses réglages (bouton « Ouvrir les réglages de la caméra ») : clé API, plafond par jour (30 par défaut), Wi-Fi de la box. Elle redémarre sur la box : iPhone sur la box aussi, adresse de la caméra : `claudy-cam.local`. « Qu'est-ce que tu vois ? » → 2 phrases de Claudy.

Après chaque étape OK : le noter dans le fil, on corrige si besoin avant la suivante.
