# Firmware

| Dossier | Carte | État |
|---|---|---|
| panneau LED | ESP32-S3 DevKitC-1 N16R8 dédié + 3 dalles LED 64x64 HUB75 (192x64) | **déménagé dans son propre dépôt : [crest78/dalle-led-](https://github.com/crest78/dalle-led-)** (firmware, support 3D, plan de câblage) |
| [`commun/`](commun/) | toutes | `claudy_messages.h` (format ESP-NOW), `claudy_envoi.h` (envoi côté robot), `claudy_canal.h` (canal ESP-NOW automatique : tout le monde suit le cerveau) et `claudy_roues.h` (ordres de déplacement). **Référence** : dalle-led-, robot-claudy-deplacement et claudy-voix en ont une copie, à resynchroniser après chaque changement (`CLAUDY_MESSAGES_REVISION`, `outils/verifier_commun.sh --copier`) |
| [`yeux/`](yeux/) | 2 × Waveshare ESP32-S3-Touch-AMOLED-1.43 | œil animé : clignements, regards, 7 humeurs, tactile, piloté par ESP-NOW ; `.bin` prêts à flasher |
| [`bouche/`](bouche/) | Waveshare ESP32-S3-Touch-LCD-1.9 | bouche animée dans le style des yeux, synchro avec eux (humeurs, 25 animations, regard), parle avec la voix, tactile ; `.bin` prêt à flasher |
| [`telecommande/`](telecommande/) | M5StickC Plus2 | télécommande de poche : humeurs, animations, scènes du panneau LED (horloge, aquarium, Pong, messages, fêtes), regard par inclinaison, secouer = tournis, envoi de l'heure, push-to-talk et IR préparés |
| [`exemple_robot_envoi/`](exemple_robot_envoi/) | n'importe quel ESP32-S3 | télécommande de test du panneau, des yeux et de la bouche |
| déplacement | BTT SKR Mini E3 V3 + 2 NEMA 17, ESP32 de la base roulante | **dans son propre dépôt : [crest78/robot-claudy-deplacement](https://github.com/crest78/robot-claudy-deplacement)**, rattaché ici en sous-module `deplacement/` (Marlin, câblage, pilote PC, ESP32 ESP-NOW → SKR, pièces de la base). Les ordres ESP-NOW restent dans `commun/claudy_roues.h` |
| [`cerveau_servos/`](cerveau_servos/) | ESP32-S3 DevKitC-1 N16R8 (cerveau, dans la tête) | test des servos : cou S0, tête S1, bras S2/S3 (PCA9685 en I2C), position de montage, démo |
| voix du cerveau | ESP32-S3 DevKitC-1 N16R8 (dans la tête) | **dans son propre dépôt : [crest78/claudy-voix](https://github.com/crest78/claudy-voix)**, rattaché ici en sous-module `voix/` : Claudy parle en direct avec Gemini Live ou Grok (bouton « parle-moi », micros, ampli, synchro des lèvres, modes ange/démon, portail Wi-Fi). Compilé, pas encore essayé |
| cerveau | ESP32-S3 DevKitC-1 N16R8 (dans la tête) | programme complet à venir (voix + servos + LED + radar) |

Programme prévu pour les autres ESP32-S3 de Claudy :

- **bouche** (ESP32-S3-Touch-LCD-1.9) : faite, voir [`bouche/`](bouche/). Elle suit l'œil gauche par ESP-NOW et bouge les lèvres avec la voix (`claudyEnvoyerParole`) ;
- **cerveau** (ESP32-S3 DevKitC-1 dans la tête) : servos via PCA9685, ruban LED (FastLED, limité à 2 A), son I2S (MAX98357A), micros INMP441, bouton, radar LD2450, et le volume de la voix envoyé à la bouche ;
- **yeux** (2 × ESP32-S3 AMOLED 1.43) : faits, voir [`yeux/`](yeux/). Ils reçoivent leurs ordres par ESP-NOW (même format que le panneau : `commun/claudy_messages.h`).

Prévu ensuite : lecture de sons depuis la carte SD, voix originale à l'accent bruxellois. La conversation en Wi-Fi avec plafond de minutes est faite dans [claudy-voix](https://github.com/crest78/claudy-voix) (Gemini Live ou Grok, en direct).

Limites de mouvement à respecter : cou ±90°, tête ±25° (±20° si le cou dépasse 30°), bras −120°..+10°, environ 240°/s max avec rampe d'accélération.
