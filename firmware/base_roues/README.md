# Base roulante : programmes de la SKR et de l'ESP32

Deux cartes travaillent ensemble dans la base (voir [docs/base_roulante.md](../../docs/base_roulante.md)) :

| Carte | Programme | Fichier prêt à flasher |
|---|---|---|
| BTT SKR Mini E3 **V3.0** | Marlin 2.1.2.5 réglé pour 2 roues (dossier [`marlin/`](marlin/)) | `marlin/binaires/firmware.bin` |
| ESP32 de la base | pilote de la SKR : page web, ESP-NOW, HTTP (dossier [`src/`](src/)) | `binaires/claudy_base_roues_esp32.bin` (ESP32 « classique » DevKit WROOM-32)<br>`binaires/claudy_base_roues_esp32s3.bin` (ESP32-S3 DevKitC-1) |

## 1. Flasher la SKR (carte microSD)

1. Copie `marlin/binaires/firmware.bin` à la racine d'une carte microSD (FAT32). Garde exactement ce nom : `firmware.bin`.
2. Carte éteinte, glisse la microSD dans la SKR, puis mets le courant (12-24 V, ou simplement le câble USB).
3. Attends 20 secondes. C'est réussi quand le fichier de la carte SD s'appelle maintenant **`FIRMWARE.CUR`**.

Ce que change ce Marlin par rapport à celui d'une imprimante :
- **Pas de chauffe ni de thermistance.** Les résistances de 100 kΩ ne servent plus à rien, et l'erreur MINTEMP ne peut plus arriver.
- **Roue gauche = X (prise XM), roue droite = Y (prise YM)**, avec 12,73 pas/mm (roues Ø80), 800 mA et le mode spreadCycle (plus de couple).
- **Pas de limites de plateau ni de prise d'origine** : la base peut rouler aussi loin qu'elle veut.
- **Le connecteur TFT est réservé à l'ESP32** (115200 bauds). L'USB reste libre pour Pronterface.
- **L'EEPROM est remise à zéro au premier démarrage**, pour oublier les réglages de l'imprimante.
- **Les moteurs se coupent après 30 s à l'arrêt**, pour économiser la batterie.

Pour recompiler (Linux ou macOS, PlatformIO) : récupère Marlin `2.1.2.5` et le dépôt Configurations `release-2.1.2.5`. Lance `python3 marlin/configurer_marlin.py "<Configurations>/config/examples/Creality/Ender-3/BigTreeTech SKR Mini E3 3.0"`, copie les 2 fichiers `Configuration*.h` dans `Marlin/Marlin/`, puis lance `pio run -e STM32G0B1RE_btt`.

## 2. Flasher l'ESP32 (navigateur, rien à installer)

1. Branche l'ESP32 en USB et ouvre **https://espressif.github.io/esptool-js/** dans Chrome ou Edge.
2. Clique sur **Connect** et choisis le port de l'ESP32.
3. Dans la case **Flash Address**, mets **`0x0`** à la place de `0x1000`. Choisis le `.bin` qui correspond à ta carte, puis clique sur **Program**.
4. Ouvre le moniteur série à 115200 bauds : tu dois voir `Claudy base roulante — Wi-Fi « Claudy-roues »…`.

Quelle version prendre ? Si la puce est marquée « ESP32-WROOM-32 » ou « ESP32-WROVER », c'est `claudy_base_roues_esp32.bin`. Si elle est marquée « ESP32-S3 », c'est `claudy_base_roues_esp32s3.bin`.

## 3. Câblage

```
 SKR (connecteur TFT)        ESP32
   TX  ─────────────────►  GPIO16
   RX  ◄─────────────────  GPIO17
   GND ──────────────────  GND
 ESP32 alimenté en 5 V par l'abaisseur (ou par son USB pendant les essais)

 Moteur roue GAUCHE → XM      Moteur roue DROITE → YM
 12-24 V → bornier POWER de la SKR (+ et − : voir la sérigraphie)
```

## 4. Conduire

- Connecte ton téléphone au Wi-Fi **Claudy-roues** (mot de passe `claudy1234`) et ouvre **http://192.168.4.1**.
- **Joystick** : glisse le doigt, Claudy roule. Lâche, il s'arrête en douceur.
- **Boutons** : 20 cm en avant ou en arrière, ¼ de tour à gauche ou à droite. **STOP** arrête tout de suite.
- **Réglages** (en bas de la page) :
  - Si une roue tourne à l'envers, coche « inverser la roue … ».
  - Si gauche et droite sont échangées, coche « échanger ».
  - On y règle aussi la vitesse max, l'accélération et le courant des moteurs.

  Tout est gardé en mémoire, sans recompiler.
- **Depuis le cerveau ou la télécommande** (ESP-NOW, canal `CLAUDY_CANAL_ESPNOW`) : `#include "claudy_roues.h"`, puis `claudyRouesVitesse(50, 50)`, `claudyRouesAvancer(200)`, `claudyRouesTourner(90)`, `claudyRouesStop()`.
- **Depuis un script** : `http://192.168.4.1/v?g=50&d=50` (à répéter toutes les 0,5 s, sinon la base s'arrête), `/avancer?mm=200`, `/tourner?deg=-90`, `/stop`, `/urgence`, `/etat` (JSON), `/gcode?c=M114`.

**Sécurité** : en conduite continue (joystick, `ROUES_VITESSE`, `/v`), la base s'arrête toute seule si elle ne reçoit plus d'ordre pendant 0,5 s. Elle s'arrête donc si le Wi-Fi coupe ou si le téléphone se met en veille.

## 5. Alimentation pour les essais

| Source | Ça marche ? |
|---|---|
| Alimentation d'imprimante 24 V | ✅ **Idéal pour tester.** Branche-toi sur les bornes **V+ / V−** (sortie continue). Ne touche jamais aux bornes **L / N** (secteur 230 V) : capot fermé, prise débranchée pendant le câblage. |
| Alimentation d'imprimante 12 V | ✅ Ça marche, avec un peu moins de couple à vitesse élevée. |
| LiPo **3S** (11,1 V) de voiture RC | ⚠️ Juste en dessous des 12 V annoncés pour la SKR, mais ça fonctionne en pratique. Ne la décharge pas sous 10,5 V. |
| LiPo **4S** (14,8 V) à **6S** (22,2 V) | ✅ Parfait pour la version définitive. |
| LiPo **2S** (7,4 V) ou NiMH 7,2 V de voiture RC | ❌ Trop faible pour la SKR. |

Regarde l'étiquette de tes batteries RC : le nombre de « S », ou la tension (7,4 / 11,1 / 14,8 V). Le connecteur est souvent un XT60, un Deans (T) ou un Tamiya : il faudra un adaptateur vers le bornier.

## Recompiler l'ESP32

```bash
cd firmware/base_roues
pio run                        # les 2 cartes
python3 fusionner_binaires.py  # → binaires/*.bin à flasher à 0x0
```

Sous Windows avec arduino-cli : `compiler_arduino_cli.bat COM5` (ESP32 classique ; ajoute `s3` pour un ESP32-S3).
