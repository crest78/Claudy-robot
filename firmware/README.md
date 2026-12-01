# Firmware (à venir)

Ce dossier accueillera le programme des ESP32-S3 de Claudy :

- **bouche** (ESP32-S3-Touch-LCD-1.9) = cerveau : servos via PCA9685, ruban LED (FastLED, limité à 2 A), son I2S (MAX98357A), micros INMP441, bouton, radar LD2450 ;
- **yeux** (2 × ESP32-S3 AMOLED 1.43) : animations reçues de la bouche par ESP-NOW.

Prévu ensuite : lecture de sons depuis la carte SD, conversation via l'API Claude en Wi-Fi (micro → texte → Claude → voix) avec plafond de dépenses, voix originale à l'accent bruxellois.

Limites de mouvement à respecter : cou ±90°, tête ±25° (±20° si le cou dépasse 30°), bras −120°..+10°, environ 240°/s max avec rampe d'accélération.
