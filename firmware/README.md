# Firmware

| Dossier | Carte | État |
|---|---|---|
| [`panneau/`](panneau/) | ESP32-S3 DevKitC-1 N16R8 dédié + 3 dalles LED 64x64 HUB75 (192x64) | Mire de test + visage animé avec Pixel le chat, répliques et décor, piloté par ESP-NOW |
| [`commun/`](commun/) | toutes | `claudy_messages.h` (format ESP-NOW) et `claudy_envoi.h` (envoi côté robot) |
| [`yeux/`](yeux/) | 2 × Waveshare ESP32-S3-Touch-AMOLED-1.43 | œil animé : clignements, regards, 7 humeurs, tactile, piloté par ESP-NOW ; `.bin` prêts à flasher |
| [`bouche/`](bouche/) | Waveshare ESP32-S3-Touch-LCD-1.9 | bouche animée dans le style des yeux, synchro avec eux (humeurs, 25 animations, regard), parle avec la voix, tactile ; `.bin` prêt à flasher |
| [`telecommande/`](telecommande/) | M5StickC Plus2 | télécommande de poche : humeurs, animations, regard par inclinaison, secouer = tournis, push-to-talk et IR préparés ; `.bin` prêt à flasher |
| [`exemple_robot_envoi/`](exemple_robot_envoi/) | n'importe quel ESP32-S3 | télécommande de test du panneau, des yeux et de la bouche |
| cerveau | ESP32-S3 DevKitC-1 N16R8 (dans la tête) | à venir |

Programme prévu pour les autres ESP32-S3 de Claudy :

- **bouche** (ESP32-S3-Touch-LCD-1.9) : faite, voir [`bouche/`](bouche/). Elle suit l'œil gauche par ESP-NOW et bouge les lèvres avec la voix (`claudyEnvoyerParole`) ;
- **cerveau** (ESP32-S3 DevKitC-1 dans la tête) : servos via PCA9685, ruban LED (FastLED, limité à 2 A), son I2S (MAX98357A), micros INMP441, bouton, radar LD2450, et le volume de la voix envoyé à la bouche ;
- **yeux** (2 × ESP32-S3 AMOLED 1.43) : faits, voir [`yeux/`](yeux/). Ils reçoivent leurs ordres par ESP-NOW (même format que le panneau : `commun/claudy_messages.h`).

Prévu ensuite : lecture de sons depuis la carte SD, conversation via l'API Claude en Wi-Fi (micro → texte → Claude → voix) avec plafond de dépenses, voix originale à l'accent bruxellois.

Limites de mouvement à respecter : cou ±90°, tête ±25° (±20° si le cou dépasse 30°), bras −120°..+10°, environ 240°/s max avec rampe d'accélération.
