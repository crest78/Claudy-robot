# Base roulante : l'ESP32 qui fait le lien entre Claudy et la SKR

```
cerveau (tête) ── ESP-NOW ──► ESP32 de la base ── port TFT ──► SKR Mini E3 (Marlin) ──► 2 NEMA 17
                 ClaudyRouesMsg                     G-code
```

Pas de fil dans le cou : le cerveau envoie les ordres sans fil, comme pour les yeux et la bouche.
La mécanique est décrite dans `docs/base_roulante.md` (base v2.0, roues Ø80, voie 203 mm),
la SKR et Marlin dans [`../roues/README.md`](../roues/README.md).

## Flasher

```bash
cd firmware/base_roulante
pio run -t upload            # ESP32 DevKit classique
pio run -e base_s3 -t upload # si c'est un ESP32-S3 DevKitC-1
pio device monitor           # 115200 bauds
```

## Câblage vers le port TFT de la SKR

| ESP32 DevKit | ESP32-S3 DevKitC-1 | SKR, port TFT |
|---|---|---|
| GPIO 17 (TX) | GPIO 17 (TX) | **RX** |
| GPIO 16 (RX) | GPIO 18 (RX) | **TX** |
| GND | GND | **GND** |

Ne pas relier le 5 V du port TFT : l'ESP32 est alimenté par l'abaisseur 5 V de la base.

## Tester sans le cerveau

Dans le moniteur série : `a 20` (avancer 20 cm), `r 10`, `g 90` (gauche), `d 45` (droite),
`v 30 90` (virage), `c 30` (carré), `s` (stop), `l` (roue libre), `m` (adresse MAC, état de la SKR).

## Depuis le cerveau (ou la télécommande)

```cpp
#include "claudy_roues.h"      // dans firmware/commun/
void setup() { claudyEnvoiDemarrer(); }
...
claudyRouesAvancer(200);       // 20 cm, négatif = reculer
claudyRouesTourner(90);        // sur place, + = gauche
claudyRouesVirage(300, -90);   // rayon 30 cm, vers la droite
claudyRouesStop();
```

La base répond à chaque ordre par un `ClaudyRouesEtat` (ordre accepté, SKR qui répond ou non).
Les magics 0xCA et 0xCB sont ignorés par les yeux, la bouche et le panneau : rien à recopier dans
dalle-led-.

Les 2 résistances de 100 kΩ sur TH0 et THB prévues dans `docs/base_roulante.md` ne sont pas
nécessaires avec le Marlin de `../roues/marlin/` (capteurs de température factices).
