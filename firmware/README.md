# Firmware

| Dossier | Carte | État |
|---|---|---|
| [`panneau/`](panneau/) | ESP32-S3 DevKitC-1 N16R8 + 3 dalles LED 64x64 HUB75 (192x64) | Mire de test + visage animé, piloté par ESP-NOW |
| [`commun/`](commun/) | toutes | `claudy_messages.h` : format des messages ESP-NOW entre les cartes |
| bouche, yeux | voir ci-dessous | à venir |

Programme prévu pour les autres ESP32-S3 de Claudy :

- **bouche** (ESP32-S3-Touch-LCD-1.9) = cerveau : servos via PCA9685, ruban LED (FastLED, limité à 2 A), son I2S (MAX98357A), micros INMP441, bouton, radar LD2450 ;
- **yeux** (2 × ESP32-S3 AMOLED 1.43) : animations reçues de la bouche par ESP-NOW (même format que le panneau : `commun/claudy_messages.h`).

Prévu ensuite : lecture de sons depuis la carte SD, conversation via l'API Claude en Wi-Fi (micro → texte → Claude → voix) avec plafond de dépenses, voix originale à l'accent bruxellois.

Limites de mouvement à respecter : cou ±90°, tête ±25° (±20° si le cou dépasse 30°), bras −120°..+10°, environ 240°/s max avec rampe d'accélération.
